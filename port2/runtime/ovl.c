/* Overlay dispatch and relocation (docs/PORT.md "M3", phase 2).
 *
 * The overlay region (0x800E8028..0x80140000, the array port_x000_image + port_x000_bss) holds one of the area
 * overlays X0nn or one of the SYSTEM overlays at a time; the game loads them with its own CD reads.  Every function
 * start inside the region has a dispatch thunk (build/port2/gen/thunks.S, `port_thunk_<addr>`): a call to it pushes
 * the retail address and asks port_resolve_call for the native code of the overlay resident now (recognised by its
 * header id for the SYSTEM set, by two signature words of its own code for the areas), then jumps there with the
 * caller's stack intact.
 *
 * A file the game reads into the region arrives with retail pointers in its data (handler tables, the entry-point
 * table at its start): port_relocate_overlay turns every aligned word outside the overlay's code ranges that
 * holds a RAM address into the native pointer: a MAIN0/X000 function, a thunk, or the byte of the data image. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "port_runtime.h"

/* Real pointer to an address of the game, or 0 if it is not in memory. */
void *port_ram_ptr(u32p a) {
    if (0xA0000000u <= a && a < 0xA0200000u) a -= 0x20000000u;
    if (0x80000000u <= a && a < 0x80200000u) return (unsigned char *)port_ram + (a - 0x80000000u);
    if (0x1F800000u <= a && a < 0x1F800400u) return (unsigned char *)port_scratch + (a - 0x1F800000u);
    if (0x1F801000u <= a && a < 0x1F803000u) return (unsigned char *)port_io + (a - 0x1F801000u);
    return 0;
}
/* 1 when p points into RAM or the scratchpad (diagnostics that follow the game's pointers) */
int port_is_ram_ptr(const void *p) {
    const unsigned char *b = p;
    return (b >= (const unsigned char *)port_ram && b < (const unsigned char *)port_ram + 0x200000) ||
           (b >= (const unsigned char *)port_scratch && b < (const unsigned char *)port_scratch + 0x400);
}

/* ------------------------------------------------------------------ which overlay is resident */
static int sysovl_index(u32p id) {
    for (int i = 0; port_ovls[i].name; i++) if (port_ovls[i].id == id) return i;
    return -1;
}
/* The game area whose code and data are loaded. */
int port_current_area(void) {
    for (int i = 0; i < port_areas_count; i++) {
        const PortArea *a = &port_areas[i];
        if (*(u32p *)port_ram_ptr(a->sig[0][0]) == a->sig[0][1] && *(u32p *)port_ram_ptr(a->sig[1][0]) == a->sig[1][1])
            return i;
    }
    return -1;
}
/* Name of the program that is loaded in the overlay area. */
const char *port_resident_overlay(void) {
    int s = sysovl_index(port_x000_image[0]);
    if (s >= 0) return port_ovls[s].name;
    int a = port_current_area();
    return a >= 0 ? port_areas[a].name : "(none)";
}

/* the bytes of a WFM3 bank (loadMessageGlyph, subScreenOpenMessage): +8 the offset of the message offset table,
   +0xC the message count (+0xE is the glyph count: read as the message count, D0SPSUB3's bank measured 17176 bytes of
   22168 and D5SPSUB3's 16008 of 22368, so --lang 5 copied only the head of the Spanish bank in place and the item
   descriptions past it read garbage, and glyph pairs in the tail were relocated as pointers), texts of u16 codes ended
   by -1, the glyph images (u16 w, h, a, b, w*h texels) at the offsets of the table at +0x90; the bank ends where its
   last text or glyph image ends.  0: not a bank. */
unsigned port_wfm3_len(const unsigned char *p, unsigned n) {
    if (n < 0x200 || memcmp(p, "WFM3", 4)) return 0;
    unsigned off8 = p[8] | p[9] << 8,
             nmsg = p[0xC] | p[0xD] << 8,
             end = 0;
    if (off8 < 0x90 || nmsg > 1024 || off8 + 2 * nmsg > n) return 0;
    for (unsigned k = 0; k < nmsg; k++) {
        unsigned t = off8 + (p[off8 + 2 * k] | p[off8 + 2 * k + 1] << 8);
        while (t + 2 <= n && (p[t] | p[t + 1] << 8) != 0xFFFF) t += 2;
        if (t + 2 > n) return 0;
        if (t + 2 > end) end = t + 2;
    }
    /* the glyph table has the header's glyph count (+0xE) entries, and the first glyph image follows it: walking it up
       to the message table (as this did) read image texels as offsets, and one that looked like an image could put
       the end past the next bank of the file (D0SPSUB's item bank reached into its event bank once a text patch
       added letters: the second bank was then never found and its glyph pairs were relocated as pointers) */
    unsigned ng = p[0xE] | p[0xF] << 8;
    if (ng > (off8 - 0x90) / 2) ng = (off8 - 0x90) / 2;
    for (unsigned k = 0; k < ng; k++) {
        unsigned g = p[0x90 + 2 * k] | p[0x91 + 2 * k] << 8;
        if (!g || g + 8 > n) continue;
        unsigned w = p[g] | p[g + 1] << 8,
                 h = p[g + 2] | p[g + 3] << 8;
        if (w > 64 || h > 64 || g + 8 + 2 * w * h > n) continue;
        if (g + 8 + 2 * w * h > end) end = g + 8 + 2 * w * h;
    }
    return (end + 3) & ~3u;
}

/* ------------------------------------------------------------------ dispatch */
static const PortFunc *funcmap_find(u32p addr) {
    int lo = 0, hi = port_funcmap_count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (port_funcmap[m].addr == addr) return &port_funcmap[m];
        if (port_funcmap[m].addr < addr)
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}
/* Finds the function of an area at an address. */
static void *areamap_find(int area, u32p addr) {
    int lo = 0, hi = port_areamap_count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        const PortAreaFunc *e = &port_areamap[m];
        if (e->area == area && e->addr == addr) return e->fn;
        if (e->area < area || (e->area == area && e->addr < addr))
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}
/* Finds the function of a menu program at an address. */
static void *ovlmap_find(u32p id, u32p addr) {
    int lo = 0, hi = port_ovlmap_count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        const PortOvlFunc *e = &port_ovlmap[m];
        if (e->id == id && e->addr == addr) return e->fn;
        if (e->id < id || (e->id == id && e->addr < addr))
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}
/* -v: a copy of the overlay region taken at every vblank, so a miss can say which words changed since the
   frame began (the region was overwritten by a task or a buffer, not swapped by a CD read) */
static unsigned char *ovl_snap;
static int ovl_diff(void);
/* Keeps a copy of the loaded program, to see later if it has changed. */
void port_ovl_snapshot(void) {
    if (!port_verbose) return;
    if (!ovl_snap) ovl_snap = malloc(PORT_OVL_END - PORT_OVL_BASE);
    else if (port_verbose > 1) {
        int c = ovl_diff();
        if (c) port_printf("[port2]   (frame %d, %s resident)\n", port_frame, port_resident_overlay());
    }
    memcpy(ovl_snap, port_ram_ptr(PORT_OVL_BASE), PORT_OVL_END - PORT_OVL_BASE);
}
/* First place where the loaded program has changed, for the report. */
static int ovl_diff(void) {
    if (!ovl_snap) return 0;
    const u32p *now = port_ram_ptr(PORT_OVL_BASE),
               *old = (const u32p *)ovl_snap;
    int n = (PORT_OVL_END - PORT_OVL_BASE) / 4,
        first = -1,
        last = -1,
        changed_words = 0;
    for (int i = 0; i < n; i++)
        if (now[i] != old[i]) {
            if (first < 0) first = i;
            last = i;
            changed_words++;
        }
    if (first < 0) {
        port_printf("[port2]   the overlay region is unchanged since the vblank\n");
        return 0;
    }
    port_printf("[port2]   %d words of the overlay region changed since the vblank: %08x..%08x, "
                "first %08x->%08x, last %08x->%08x\n",
                changed_words, PORT_OVL_BASE + 4 * first, PORT_OVL_BASE + 4 * last,
                old[first], now[first], old[last], now[last]);
    return changed_words;
}
static int missing_calls;
static u32p missing_addr[64];
static int missing_n;
/* Used in place of a function that the port does not have: returns 0. */
static int port_missing(void) { return 0; }
/* Notes a function that the port does not have. */
static void note_missing(u32p addr, const char *who) {
    missing_calls++;
    for (int i = 0; i < missing_n; i++) if (missing_addr[i] == addr) return;
    if (missing_n < 64) missing_addr[missing_n++] = addr;
    port_printf("[port2] call to %08x: no native code in %s (frame %d)\n", addr, who, port_frame);
    if (port_verbose) {
        /* which signature words differ from the resident image (a task or a buffer that overwrote the region) */
        port_printf("[port2]   region id word %08x; signatures:", port_x000_image[0]);
        for (int i = 0; i < port_areas_count; i++) {
            const PortArea *a = &port_areas[i];
            u32p w0 = *(u32p *)port_ram_ptr(a->sig[0][0]),
                 w1 = *(u32p *)port_ram_ptr(a->sig[1][0]);
            if (w0 == a->sig[0][1] || w1 == a->sig[1][1])
                port_printf(" %s[%08x=%08x/%08x %08x=%08x/%08x]", a->name, a->sig[0][0], w0, a->sig[0][1], a->sig[1][0],
                            w1, a->sig[1][1]);
        }
        port_printf("\n");
        ovl_diff();
    }
}
/* How many calls went to functions that the port does not have. */
int port_missing_calls(void) { return missing_calls; }
/* Checks if a function is one that the port does not have. */
int port_is_missing(void *fn) { return fn == (void *)port_missing; }

#define CACHE 1024
static struct {
    u32p addr, key;
    void *fn;
} cache[CACHE];
/* Finds the function for a call to an address, or stops with an error. */
void *port_resolve_call(u32p addr) {
    u32p id = port_x000_image[0];
    int s = sysovl_index(id);
    u32p key;
    int area = -1;
    if (s >= 0) key = 0x10000u | id;
    else {
        area = port_current_area();
        key = (u32p)(area + 1);
    }
    unsigned h = (addr >> 2 ^ key * 2654435761u) & (CACHE - 1);
    if (cache[h].addr == addr && cache[h].key == key && cache[h].fn) return cache[h].fn;
    void *fn = 0;
    if (s >= 0) fn = ovlmap_find(id, addr);
    else {
        if (area >= 0) fn = areamap_find(area, addr);
        /* X000 code every area shares */
        if (!fn) {
            const PortFunc *f = funcmap_find(addr);
            if (f) fn = f->fn;
        }
        if (!fn && area < 0) fn = areamap_find(0, addr);
    }
    if (!fn) {
        note_missing(addr, port_resident_overlay());
        fn = (void *)port_missing;
    } else if (port_verbose > 2)
        port_printf("[port2] dispatch %08x -> %s (%s)\n", addr, port_sym_near(fn, 0), port_resident_overlay());
    cache[h].addr = addr;
    cache[h].key = key;
    cache[h].fn = fn;
    return fn;
}

/* ------------------------------------------------------------------ relocation of a loaded overlay */
static const PortAddr *addr_find(const PortAddr *t, int n, u32p addr) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (t[m].addr == addr) return &t[m];
        if (t[m].addr < addr)
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}
/* Where the code of the loaded program is. */
static const PortOvlCode *ovlcode_for(void) {
    u32p id = port_x000_image[0];
    if (sysovl_index(id) >= 0) {
        for (int i = 0; i < port_ovlcode_count; i++)
            if (port_ovlcode[i].kind == 1 && port_ovlcode[i].key == id) return &port_ovlcode[i];
        return 0;
    }
    int a = port_current_area();
    if (a < 0) return 0;
    for (int i = 0; i < port_ovlcode_count; i++)
        if (port_ovlcode[i].kind == 0 && (int)port_ovlcode[i].key == a) return &port_ovlcode[i];
    return 0;
}
/* Where the code of the loaded program is. */
const PortOvlCode *port_ovl_code_ranges(void) { return ovlcode_for(); }
/* Checks if an address is inside the code. */
static int in_ranges(const PortOvlCode *c, u32p a) {
    int lo = 0, hi = c->n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (a < c->ranges[2 * m]) hi = m - 1;
        else if (a >= c->ranges[2 * m + 1]) lo = m + 1;
        else return 1;
    }
    return 0;
}
/* Checks if an address is inside the code of a program. */
int port_ovl_in_ranges(const PortOvlCode *c, u32p a) { return in_ranges(c, a); }
/* Checks if an address is the start of a function. */
static int in_starts(const PortOvlCode *c, u32p a) {
    int lo = 0, hi = c->nstarts - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (c->starts[m] == a) return 1;
        if (c->starts[m] < a)
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}
/* Changes the addresses in a program that has just been loaded. */
void port_relocate_overlay(void *dst, int bytes) {
    u32p base = 0x80000000u + (u32p)((unsigned char *)dst - (unsigned char *)port_ram);
    int ovl = base >= PORT_OVL_BASE && base < PORT_OVL_END;
    const PortOvlCode *c = ovl ? ovlcode_for() : 0;
    /* --lang: a load list (or an overlay that could not be composed, lang.c) holds the language's addresses */
    int xlate = port_lang && !port_lang_take_composed();
    if (ovl && !c) {
        port_printf("[port2] frame %d: %d bytes read into the overlay region at %08x: "
                    "unknown overlay (id %08x), not relocated\n",
                    port_frame, bytes, base, port_x000_image[0]);
        return;
    }
    u32p *w = dst;
    int n = bytes / 4,
        func_relocs = 0,
        thunk_relocs = 0,
        data_relocs = 0,
        labels_kept = 0;
    memset(cache, 0, sizeof cache);
    /* the message banks inside the image (D0SPSUB3's WFM3 at 0x800EF600): u16 glyph codes 0x80NN, whose pairs
       read as aligned RAM addresses (0x80088004 = "this"), and never a pointer: left untouched */
    int bank_start[8], bank_end[8], bank_count = 0;
    for (int i = 0; i + 4 <= n && bank_count < 8; i++) {
        unsigned len = port_wfm3_len((const unsigned char *)(w + i), (unsigned)(n - i) * 4);
        if (len) {
            bank_start[bank_count] = i;
            bank_end[bank_count] = i + (int)(len / 4);
            bank_count++;
            i += (int)(len / 4) - 1;
        }
    }
    /* the end entry of an animation script ({index, b, 0x8000 | duration}, AnimAdvance) reads as a RAM address
       when b != 0 and the duration is short (gen2.py anim_ends, player anim 0xF): every script a word of the
       file points at is walked, and its end word is left as it is */
    static unsigned char keep[0x80000 / 4];
    int ends_kept = 0;
    memset(keep, 0, (size_t)(n < (int)sizeof keep ? n : (int)sizeof keep));
    for (int i = 0; i < n && n <= (int)sizeof keep; i++) {
        u32p v = w[i];
        if (v < base || v >= base + 4u * (u32p)n || (v & 3) || (c && in_ranges(c, base + 4 * i)) ||
            (c && in_ranges(c, v)))
            continue;
        int j = (int)((v - base) / 4);
        for (int k = 0; k < 64 && j + 1 < n; k++, j += 2) {
            u32p i0 = w[j],
                 w1 = w[j + 1],
                 f = w1 >> 16;
            if (i0 >= 0x400) break;
            if (f & 0x8000) {
                /* (PAL Rev 0 also relocates a round word inside the overlay, see below: a one-entry script's end
                   {index, 0, 0x8000 | duration} there is kept too, AREA09's dining-room backdrop 0x80100000, whose
                   relocation ran its anim on into the next script and put the clock over the table) */
                if (!(f & 0x4000) && (f & 0x3FFF) && w1 < 0x80200000u &&
                    (((w1 & 0xFFFF) && k >= 2) ||
                     (PORT_VERSION_REV0 && !(w1 & 0xFFFF) && w1 >= base && w1 < base + (u32p)bytes))) {
                    keep[j + 1] = 1;
                    ends_kept++;
                }
                break;
            }
            if ((f & 0x4000) || !(f & 0x3FFF)) break;
        }
    }
    for (int i = 0; i < n; i++) {
        u32p a = base + 4 * i, v = w[i];
        if (c && in_ranges(c, a)) continue;
        if (n <= (int)sizeof keep && keep[i]) continue;
        {
            int k;
            for (k = 0; k < bank_count; k++)
                if (i >= bank_start[k] && i < bank_end[k]) break;
            if (k < bank_count) continue;
        }
        if (0x1F800000u <= v && v < 0x1F800400u) {
            w[i] = (u32p)port_ram_ptr(v);
            data_relocs++;
            continue;
        }
        if (v < PORT_MAIN0_LOAD || v >= 0x80200000u || (v & 3)) continue;
        /* a round word 0x80NN0000 of an overlay is a constant, as emit_data keeps it for MAIN0's data: the last
           entry of an animation script is {index, 0, 0x8000 | duration}, whose second word reads as a RAM address
           when the duration is below 0x20 (0x80050000); relocated, the end flag went and the chest of AREA09 ran
           its anim into the pointer words that follow, drawObjectSprite drew 10000 packets from garbage and the
           primitive buffer overran the overlay region (the "(none)" lead of docs/PORT.md) */
        /* PAL Rev 0 (overlays 0x500 lower than Rev 1): a pointer into the overlay's own bytes can be round (AREA04's
           camera scroll table entry 0x80130000, Rev 1 0x80130500; skipped, cameraEventScrollHandler read the PSX
           address natively in the Sunny Room); its animation end words are the keep list's (gen2) */
        if (c && (v & 0xFFFFu) == 0 && !(PORT_VERSION_REV0 && v >= base && v < base + (u32p)bytes)) continue;
        if (xlate) {
            void *nat;
            u32p v0 = v;
            int spilled = port_lang_xlate_word(&v, &nat);
            if (port_verbose > 1)
                port_printf("[port2]   list word +%04x: %08x -> %08x%s\n", 4 * i, v0, v, spilled ? " (spill)" : "");
            if (spilled) {
                w[i] = (u32p)nat;
                data_relocs++;
                continue;
            }
        }
        if (c && c->kind == 1 && v >= PORT_OVL_BASE && v < PORT_OVL_END) {
            /* a SYSTEM overlay's own word pointing into the overlay region: one of its functions (never an X000
               function or a thunk: X000 is not resident), a label inside one, or its own data (D0SPSUB's icon
               table at 0x800FE89C holds 0x800FE13C, which is also an X000 function start) */
            void *fn = ovlmap_find(port_x000_image[0], v);
            if (fn) {
                w[i] = (u32p)fn;
                func_relocs++;
                continue;
            }
            if (in_ranges(c, v)) {
                labels_kept++;
                continue;
            }
            w[i] = (u32p)port_ram_ptr(v);
            data_relocs++;
            continue;
        }
        if (c && c->kind == 0 && v >= PORT_OVL_BASE && v < PORT_OVL_END && !in_starts(c, v)) {
            /* an area's own word pointing into the region at no function start of this area (its units and the
               X000 units it shares): a label inside its code, or its data, which may be another overlay's
               function start (BITING_PLANT_ANIMS[0] = 0x8013BAB0 is X001's updatePuppyRumorNpc): never a thunk */
            if (in_ranges(c, v)) {
                labels_kept++;
                continue;
            }
            w[i] = (u32p)port_ram_ptr(v);
            data_relocs++;
            continue;
        }
        const PortAddr *e = addr_find(port_addrmap, port_addrmap_count, v);
        if (e) {
            w[i] = (u32p)e->fn;
            func_relocs++;
            continue;
        }
        e = addr_find(port_thunkmap, port_thunkmap_count, v);
        if (e) {
            w[i] = (u32p)e->fn;
            thunk_relocs++;
            continue;
        }
        /* a native X000 function the address tables missed (funcmap.c is written at configure time, addrmap.c at
           link time) */
        if (c && c->kind == 0) {
            const PortFunc *f = funcmap_find(v);
            if (f) {
                port_printf("[port2] frame %d: %s +%04x: %08x is %s in the function map but not in the address map "
                            "(stale gen tables?): relocated\n",
                            port_frame, c->name, 4 * i, v, f->name);
                w[i] = (u32p)f->fn;
                func_relocs++;
                continue;
            }
        }
        /* a label inside a function of this overlay: left as is */
        if (c && in_ranges(c, v)) {
            labels_kept++;
            continue;
        }
        w[i] = (u32p)port_ram_ptr(v);
        data_relocs++;
    }
    /* --skip-intro: the first area overlay (X0nn) loaded = gameplay has started */
    {
        extern int port_in_game;
        if (c && c->name[0] == 'X' && c->name[1] == '0') port_in_game = 1;
    }
    if (port_verbose || ovl)
        port_printf("[port2] frame %d: %s loaded (%d bytes at %08x): %d function, %d thunk, %d data pointers "
                    "relocated, %d code labels and %d animation end words kept\n",
                    port_frame, c ? c->name : "a file below the heap", bytes, base,
                    func_relocs, thunk_relocs, data_relocs, labels_kept, ends_kept);
}

/* nearest native function at or below fn (the generated tables) */
const char *port_sym_near(void *fn, unsigned long *off) {
    unsigned long a = (unsigned long)fn, best = 0;
    const char *name = 0;
    for (int i = 0; i < port_funcmap_count; i++) {
        unsigned long f = (unsigned long)port_funcmap[i].fn;
        if (f <= a && f > best) {
            best = f;
            name = port_funcmap[i].name;
        }
    }
    for (int i = 0; i < port_ovlmap_count; i++) {
        unsigned long f = (unsigned long)port_ovlmap[i].fn;
        if (f <= a && f > best) {
            best = f;
            name = port_ovlmap[i].name;
        }
    }
    int ai = -1;
    for (int i = 0; i < port_areamap_count; i++) {
        unsigned long f = (unsigned long)port_areamap[i].fn;
        if (f <= a && f > best) {
            best = f;
            ai = i;
        }
    }
    if (off) *off = a - best;
    if (ai >= 0) {                      /* an area variant: name the area and the PSX address of the variant */
        static char buf[4][32];
        static int k;
        char *b = buf[k++ & 3];
        snprintf(b, sizeof buf[0], "%s:%08x", port_areas[port_areamap[ai].area].name, (unsigned)port_areamap[ai].addr);
        return b;
    }
    return name ? name : "?";
}
