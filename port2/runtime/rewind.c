/* The rewind action (docs/PORT.md "Rewind"): hold it and the game goes back in time, one vblank per vblank.
 *
 * What a state is.  The port runs the game natively, so there is no emulated machine to copy as a whole; the state
 * of the game is the PS1 RAM / scratchpad / I/O window (the data image, the game's heap and every object), the
 * coroutine stacks of its tasks (runtime/threads.c: native stacks on the 32-bit builds; the wasm2c build's shadow
 * stacks plus the host's native ones, port2/wasm/host.c), and the state of the emulated hardware and libraries the
 * shims keep: VRAM, the GPU's drawing state, the GTE registers, the SPU with its sound RAM, voices and the libsnd
 * sequencer, the CD's position / mode / callbacks, the BIOS events and card files, the Psy-Q rand() seed.  Each of
 * those files lists its own state (port_*_rw: port_rw_add).  What is the port's own (the window, the renderer's
 * textures, the widescreen strips, the panel, the launcher's options, the memory card images, the achievements) is
 * not part of it: the widescreen modules build again when the room changes (ws_heap.c), the cards keep what was
 * saved, the achievements keep what was earned.
 *
 * When.  A state is taken at one point only: the main thread's frame-pacing wait (runtime/main.c game_main, the
 * matched mains of the other versions through port/fixes.txt), which port_vblank reaches with every task parked in
 * ChangeTh, nothing on a coroutine stack running, the CD idle (its reads are synchronous) and the frame's drawing
 * done.  Restoring at the same point makes the main thread's own frames (which are not copied: it runs on them)
 * the same as when the state was taken.  Not during a movie (the St* ring), with a card file open, nor in the port's
 * own screens (achievements, debug menu), and only once the game has reached an area (port_in_game).
 *
 * How it is kept.  `ref` holds the newest state; each vblank the live state is compared with it in 256-byte blocks
 * and the blocks that changed go to a ring as their XOR (old ^ new, zero runs packed): a record that turns the newest
 * state back into the one before.  Rewinding copies `ref` back over the live state (only the blocks that differ),
 * then the next vblank undoes the newest record into `ref` and copies again, and so on: one vblank back per vblank
 * held.  When the ring is full the oldest records go.  --rewind-mb N sets the ring (default 64 MB, 0 = off).
 *
 * VRAM: the OpenGL renderer draws on the GPU and vram[] is its CPU mirror (what the host wrote: textures, CLUTs);
 * the rows whose mirror changed are uploaded again (port_gpu_vram_restored), the frame itself is drawn again by the
 * frame that runs next. */
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

#ifdef __3DS__
int port_rewind_mb = 0;           /* (the console's memory is the game's and the widescreen tables') */
#else
int port_rewind_mb = 64;          /* --rewind-mb N: the history's size; 0 = no rewind */
#endif
int port_rewind_held;             /* the rewind action is held (shims/pad.c) */
int port_rewind_active;           /* this vblank went back (sound muted: shims/sound.c) */
int port_rewind_used;             /* rewound at least once in this run (the achievements: runtime/ach_record.inc) */
int port_vblank_nested;           /* a vblank wait inside a call (VSync, the movie spin): not the main loop's */

#define BLK 256
#define MAXREG 96
typedef struct {
    unsigned char *p;
    size_t n, off;                /* size; offset in ref */
    int kind;
    const char *name;
} Region;
static Region reg[MAXREG];
static int nreg, ready, failed;
static size_t total;
static unsigned char *ref, *tmp, *ring;
static size_t ring_cap, tmp_cap;
#define MAXREC 16384
static size_t roff[MAXREC], rlen[MAXREC];
static int rfirst, rcount;
static int have_ref, going_back, back_steps;
static unsigned long long kept_bytes;
static int rows_dirty[512][2];   /* VRAM rows to upload again after a restore: [y] = {x0, x1} in pixels */

/* Adds a block of memory to what is kept to go back in time. */
void port_rw_add(void *p, unsigned long n, int kind, const char *name) {
    if (!p || !n) return;
    if (nreg == MAXREG) {
        port_printf("[rewind] too many regions (%s)\n", name);
        failed = 1;
        return;
    }
    reg[nreg].p = p;
    reg[nreg].n = n;
    reg[nreg].kind = kind;
    reg[nreg].name = name;
    reg[nreg].off = total;
    total += (n + BLK - 1) / BLK * BLK;
    nreg++;
}

/* Lists all the memory that has to be kept. */
static void setup(void) {
    extern void port_threads_rw(void), port_psyq_rw(void), port_gpu_rw(void), port_sound_rw(void), port_card_rw(void),
        port_gte_rw(void), port_libc_rw(void), port_leftovers_rw(void), port_ws_scenery_rw(void);
    ready = 1;
    port_rw_add(port_ram, 0x200000, PORT_RW_PLAIN, "RAM");
    port_rw_add(port_scratch, 0x400, PORT_RW_PLAIN, "scratchpad");
    port_rw_add(port_io, 0x2000, PORT_RW_PLAIN, "I/O");
    port_threads_rw();
    port_psyq_rw();
    port_gpu_rw();
    port_card_rw();
    port_gte_rw();
    port_libc_rw();
    port_leftovers_rw();
    port_ws_scenery_rw();
    port_sound_rw();   /* (last: the regions under the audio lock) */
    ring_cap = (size_t)port_rewind_mb << 20;
    tmp_cap = total + total / 16 + 4096;
    ref = malloc(total);
    tmp = malloc(tmp_cap);
    ring = malloc(ring_cap);
    if (failed || !ref || !tmp || !ring) {
        port_printf("[rewind] no memory for the history (%u MB): off\n", (unsigned)port_rewind_mb);
        free(ref), free(tmp), free(ring);
        ref = tmp = ring = 0;
        failed = 1;
        return;
    }
    memset(ref, 0, total);
    port_printf("[rewind] %d regions, %u KB a state, a history of %u MB\n", nreg, (unsigned)(total >> 10),
                (unsigned)port_rewind_mb);
}

/* the XOR of a and b (n bytes) packed: c < 0x80 = c + 1 bytes follow, c >= 0x80 = c - 0x7F zero bytes */
static size_t pack(const unsigned char *a, const unsigned char *b, size_t n, unsigned char *o) {
    size_t i = 0, k = 0;
    while (i < n) {
        if (a[i] == b[i]) {
            size_t r = 0;
            while (i + r < n && r < 128 && a[i + r] == b[i + r]) r++;
            o[k++] = (unsigned char)(0x7F + r);
            i += r;
        } else {
            size_t r = 0, at = k++;
            /* (a literal ends at two equal bytes in a row: one is cheaper inside the literal) */
            while (i + r < n && r < 128 && (a[i + r] != b[i + r] || (i + r + 1 < n && a[i + r + 1] != b[i + r + 1])))
                o[k++] = a[i + r] ^ b[i + r], r++;
            o[at] = (unsigned char)(r - 1);
            i += r;
        }
    }
    return k;
}
/* dst ^= the packed XOR at s (n bytes of dst); returns the bytes of s read */
static size_t unpack(unsigned char *dst, size_t n, const unsigned char *s) {
    size_t i = 0, k = 0;
    while (i < n) {
        unsigned c = s[k++];
        if (c >= 0x80) i += c - 0x7F;
        else
            for (unsigned r = 0; r <= c && i < n; r++) dst[i++] ^= s[k++];
    }
    return k;
}

/* Forgets the oldest moment. */
static void drop_oldest(void) {
    kept_bytes -= rlen[rfirst];
    rfirst = (rfirst + 1) % MAXREC;
    rcount--;
}
/* the ring's place for a record of len bytes after the newest one, dropping the oldest ones in the way */
static unsigned char *ring_place(size_t len) {
    size_t at;
    if (len > ring_cap) return 0;
    for (;;) {
        if (!rcount) {
            at = 0;
            break;
        }
        if (rcount < MAXREC) {
            int nw = (rfirst + rcount - 1) % MAXREC;
            size_t o = roff[rfirst], e = roff[nw] + rlen[nw];
            if (o < e) {   /* the records in [o, e): free after e, then before o */
                if (e + len <= ring_cap) {
                    at = e;
                    break;
                }
                if (len <= o) {
                    at = 0;
                    break;
                }
            } else if (e + len <= o) {   /* they went round: [o, end) and [0, e); free between e and o */
                at = e;
                break;
            }
        }
        drop_oldest();
    }
    int k = (rfirst + rcount) % MAXREC;
    roff[k] = at;
    rlen[k] = len;
    rcount++;
    kept_bytes += len;
    return ring + at;
}

/* Stops the sound while its memory is copied. */
static void lock_for(int kind, int *locked) {
    if ((kind & PORT_RW_LOCKED) && !*locked) {
        port_audio_lock();
        *locked = 1;
    }
}

/* the live state into ref; the change goes to the ring */
static void take(void) {
    extern int port_threads_rw_save(void);
    int locked = 0;
    size_t k = 0;
    if (!port_threads_rw_save()) {   /* (the wasm2c build's native task stacks did not fit: no state this vblank) */
        static int said;
        if (!said++) port_printf("[rewind] frame %d: the task stacks do not fit, no state\n", port_frame);
        return;
    }
    if (!have_ref) {
        for (int r = 0; r < nreg; r++) {
            lock_for(reg[r].kind, &locked);
            memcpy(ref + reg[r].off, reg[r].p, reg[r].n);
        }
        if (locked) port_audio_unlock();
        have_ref = 1;
        return;
    }
    for (int r = 0; r < nreg; r++) {
        const Region *g = &reg[r];
        lock_for(g->kind, &locked);
        for (size_t i = 0; i < g->n; i += BLK) {
            size_t L = g->n - i < BLK ? g->n - i : BLK;
            unsigned char *live = g->p + i, *old = ref + g->off + i;
            if (!memcmp(live, old, L)) continue;
            unsigned id = (unsigned)((g->off + i) / BLK);
            memcpy(tmp + k, &id, 4);
            k += 4;
            k += pack(live, old, L, tmp + k);
            memcpy(old, live, L);
        }
    }
    if (locked) port_audio_unlock();
    if (!k) return;   /* (nothing changed: no record, the same state) */
    unsigned char *dst = ring_place(k);
    if (!dst) {   /* (more than the whole ring: the history starts again from here) */
        rcount = 0;
        kept_bytes = 0;
        return;
    }
    memcpy(dst, tmp, k);
}

/* the region and the length of block id */
static size_t block_len(unsigned id, const Region **out) {
    size_t at = (size_t)id * BLK;
    for (int r = 0; r < nreg; r++)
        if (at >= reg[r].off && at < reg[r].off + reg[r].n) {
            *out = &reg[r];
            return reg[r].n - (at - reg[r].off) < BLK ? reg[r].n - (at - reg[r].off) : BLK;
        }
    return 0;
}
/* ref goes back one record */
static int undo_newest(void) {
    if (!rcount) return 0;
    int nw = (rfirst + rcount - 1) % MAXREC;
    const unsigned char *s = ring + roff[nw], *end = s + rlen[nw];
    while (s < end) {
        unsigned id;
        const Region *g = 0;
        memcpy(&id, s, 4);
        s += 4;
        size_t L = block_len(id, &g);
        if (!L) break;   /* (cannot happen) */
        s += unpack(ref + (size_t)id * BLK, L, s);
    }
    kept_bytes -= rlen[nw];
    rcount--;
    return 1;
}
/* ref over the live state */
static void restore(void) {
    extern void port_threads_rw_load(void);
    extern void port_gpu_vram_restored(int x, int y, int w, int h);
    int locked = 0, any_vram = 0;
    for (int y = 0; y < 512; y++) rows_dirty[y][0] = 1024, rows_dirty[y][1] = 0;
    for (int r = 0; r < nreg; r++) {
        const Region *g = &reg[r];
        lock_for(g->kind, &locked);
        for (size_t i = 0; i < g->n; i += BLK) {
            size_t L = g->n - i < BLK ? g->n - i : BLK;
            unsigned char *live = g->p + i, *old = ref + g->off + i;
            if (!memcmp(live, old, L)) continue;
            memcpy(live, old, L);
            if (g->kind & PORT_RW_VRAM) {   /* (1024 words a row: a block is 128 pixels of one row) */
                int y = (int)(i / 2048), x0 = (int)(i % 2048 / 2), x1 = x0 + (int)(L / 2);
                if (x0 < rows_dirty[y][0]) rows_dirty[y][0] = x0;
                if (x1 > rows_dirty[y][1]) rows_dirty[y][1] = x1;
                any_vram = 1;
            }
        }
    }
    if (locked) port_audio_unlock();
    port_threads_rw_load();
    {
        extern void port_sound_rw_restored(void);
        port_sound_rw_restored();
    }
    if (any_vram)   /* rows with the same span go up as one rectangle */
        for (int y = 0; y < 512;) {
            int h = 1;
            if (rows_dirty[y][1] <= rows_dirty[y][0]) {
                y++;
                continue;
            }
            while (y + h < 512 && rows_dirty[y + h][0] == rows_dirty[y][0] && rows_dirty[y + h][1] == rows_dirty[y][1]) h++;
            port_gpu_vram_restored(rows_dirty[y][0], y, rows_dirty[y][1] - rows_dirty[y][0], h);
            y += h;
        }
}

/* may a state be taken / put back now (the main thread's pacing wait in gameplay) */
static int at_safe_point(void) {
    extern int port_in_game, port_st_busy(void), port_card_busy(void), port_am_is_open(void), port_debug_menu_open(void);
    return port_in_game && port_thread_current() == 0 && !port_vblank_nested && !port_st_busy() && !port_card_busy() &&
           !port_am_is_open() && !port_debug_menu_open();
}

/* psyq.c port_vblank, before the pad is read and the game's vblank handler runs */
void port_rewind_vblank(void) {
    port_rewind_active = 0;
    if (port_rewind_mb <= 0 || failed) return;
    if (!at_safe_point()) {
        if (going_back) {
            going_back = 0;
            port_printf("[rewind] frame %d: stopped (left the game's main loop)\n", port_frame);
        }
        return;
    }
    if (!ready) setup();
    if (failed) return;
    if (port_rewind_held && have_ref) {
        if (!going_back) {
            going_back = 1;
            back_steps = 0;
            if (!port_rewind_used) port_printf("[rewind] first use in this run\n");
            port_rewind_used = 1;
            {
                extern void port_ach_rewound(void);
                port_ach_rewound();   /* (the save's record remembers it: before the clock jumps back) */
            }
            port_printf("[rewind] frame %d: going back (%d states, %u KB kept)\n", port_frame, rcount + 1,
                        (unsigned)(kept_bytes >> 10));
        } else if (undo_newest())
            back_steps++;
        restore();
        port_rewind_active = 1;
        {   /* the room may have changed: the widescreen tables of the other one go now (ws_heap.c) */
            extern void port_ws_heap_vblank(void);
            port_ws_heap_vblank();
        }
        {
            extern void port_ach_restored(void);
            port_ach_restored();
        }
        return;
    }
    if (going_back) {
        going_back = 0;
        port_printf("[rewind] frame %d: back %d vblanks, %d states left\n", port_frame, back_steps, rcount + 1);
    }
    take();
}
/* (--show-fps / the log: the seconds kept now, at this vblank rate) */
int port_rewind_states(void) { return have_ref ? rcount + 1 : 0; }
