/* Entry of the native-pointer port: command line, host helpers, and the game's main() in C.
 *
 * main() (0x800163F4, 1396 bytes) is the one game function the matching decomp keeps as Psy-Q-classified asm, so
 * the port carries this C translation of it (port/runtime/main_port.c, from
 * build/full/asm/main0/nonmatchings/main0/main.s).  The only changes: the vblank busy-wait calls port_vblank()
 * (there is no interrupt to advance the counter), and the frame limit / exit is handled by the runtime.  The
 * scratchpad is the port_scratch array of the data image. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

int port_verbose;
int port_ntsc;               /* the US build's 320x224 picture (--picture, port_prelude.h PORT_NTSC) */

/* The log goes to stderr, unbuffered (setvbuf below, and an fflush after every write in case a CRT ignores it),
   so a hard kill loses nothing.  The watchdog's report must leave the process even when the game thread sits
   inside an fprintf (suspended there on Windows, or interrupted there by SIGUSR1 on Linux) holding the stream's
   lock: while port_log_direct is set, or from the thread port_log_direct_tid (Win32), the line is formatted into a
   local buffer and written with the raw write / WriteFile of port_log_write_raw (host_win32.c on Windows). */
volatile int port_log_direct;
unsigned long port_log_direct_tid;
#if defined(__3DS__)
/* (newlib's stdio reaches the SD card through its devoptab, not through the game's Psy-Q `write` stub) */
static int log_is_direct(void) { return port_log_direct > 0; }
/* (a report that must not be lost) */
static void port_log_write_raw(const char *s, int n) {
    fwrite(s, 1, n, stderr);
    fflush(stderr);
}
#elif !defined(_WIN32)
#include <unistd.h>
#include <sys/syscall.h>
/* Checks if the log is written without buffers. */
static int log_is_direct(void) { return port_log_direct > 0; }
/* (the raw syscall: `write` is the game's Psy-Q stub in this binary, gen/stubs.c, not libc's) */
static void port_log_write_raw(const char *s, int n) {
    while (n > 0) {
        long w = syscall(SYS_write, 2, s, n);
        if (w <= 0) break;
        s += w;
        n -= w;
    }
}
#else
int port_log_is_direct(void);
void port_log_write_raw(const char *s, int n);
#define log_is_direct port_log_is_direct
#endif
/* Writes a formatted text to the log. */
void port_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (log_is_direct()) {
        char buf[2048];
        int n = vsnprintf(buf, sizeof buf, fmt, ap);
        if (n > (int)sizeof buf - 1) n = sizeof buf - 1;
        if (n > 0) port_log_write_raw(buf, n);
    } else {
        vfprintf(stderr, fmt, ap);
#ifdef __3DS__
        /* (the log is a file on the SD card there, and a write to it a request to the card's service, milliseconds
           each: buffered (main), and written out a second apart at most; port_flush_log and the fault reports write at
           once; every line during the first 40 seconds: a start that fails leaves its last lines on the card) */
        {
            extern unsigned long long port_time_us(void);
            static unsigned long long last, first;
            unsigned long long now = port_time_us();
            if (!first) first = now;
            if (now - first < 40000000ull || now - last > 1000000ull) {
                last = now;
                fflush(stderr);
            }
        }
#else
        fflush(stderr);
#endif
    }
    va_end(ap);
}
int port_audio_main; /* --audio-main (3DS): the sound is mixed in the device's callback, on the game's core, not by a
                        thread on the second (runtime/sdl.c) */
int port_exit_status = -1; /* what port_fatal / port_quit exit with (android/loader.c reads it in its atexit handler) */
static void exit_h(void *u) {
    (void)u;
    exit(1);
}
/* Writes an error and ends the program. */
void port_fatal(const char *fmt, ...) {
    port_exit_status = 1;
    va_list ap;
    va_start(ap, fmt);
    fputs("[port2] FATAL: ", stderr);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    port_host_call(exit_h, 0);
    exit(1);
}
static int stub_count;
static const char *stub_names[64];
static int stub_hits[64];
static int stub_n;
/* Counts a call to a function that the port does not have. */
void port_stub_hit(const char *name) {
    stub_count++;
    for (int i = 0; i < stub_n; i++)
        if (stub_names[i] == name) {
            stub_hits[i]++;
            return;
        }
    if (stub_n < 64) {
        stub_names[stub_n] = name;
        stub_hits[stub_n++] = 1;
    }
    if (stub_n <= 64) fprintf(stderr, "[port2] stub: %s (frame %d)\n", name, port_frame);
}
/* Writes the functions that were missing or ran in the interpreter. */
void port_stub_report(void) {
    extern int port_missing_calls(void);
    if (!stub_count && !port_missing_calls()) {
        port_printf("[port2] no stub was called\n");
        return;
    }
    port_printf("[port2] %d stub calls (%d distinct), %d calls into the overlay region without native code:",
                stub_count, stub_n, port_missing_calls());
    for (int i = 0; i < stub_n; i++) port_printf(" %s=%d", stub_names[i], stub_hits[i]);
    port_printf("\n");
    if (port_exec_from_ram_calls())
        port_printf("[port2] %d calls into RAM dispatched through the fault handler\n", port_exec_from_ram_calls());
}
/* Writes what is left of the log. */
void port_flush_log(void) { fflush(stderr); }
/* (on the thread's own stack: SDL_Quit and the exit handlers may call Java on Android, threads.c port_host_call) */
static void quit_h(void *a) {
    int code = *(int *)a;
    port_exit_status = code;
    port_gpu_stop();
    port_window_stop();
    exit(code);
}
/* Ends the program, from the main thread. */
void port_quit(int code) {
    port_host_call(quit_h, &code);
    exit(code);
}

#if !defined(_WIN32) && !defined(__3DS__)    /* (Windows: runtime/host_win32.c; 3DS: n3ds/main_3ds.c) */
unsigned long long port_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000ull + ts.tv_nsec / 1000;
}
/* Waits some microseconds. */
void port_sleep_us(unsigned long long us) {
    struct timespec ts = { us / 1000000ull, (us % 1000000ull) * 1000 };
    while (nanosleep(&ts, &ts) && errno == EINTR) ;
}
#endif
/* Waits until a time, in microseconds. */
void port_sleep_until_us(unsigned long long deadline) {
    unsigned long long now = port_time_us();
    if (deadline > now) port_sleep_us(deadline - now);
}

/* Phase 1 keeps the ordering-table links as 24-bit addresses, which is exact only while every game datum sits
   below 16 MB (see port_otaddr in port_prelude.h). */
int port_check_layout(void) {
    return (unsigned long)port_ram + 0x200000 < 0x1000000ul && (unsigned long)port_scratch + 0x400 < 0x1000000ul;
}

/* ------------------------------------------------------------------ the game's main() */
extern void __main(void);
extern void SetDispMask(int);
extern int SetVideoMode(int);
extern int ResetCallback(void);
extern void initGlobalState(void);
extern int ResetGraph(int);
extern int SetGraphDebug(int);
extern void InitGeom(void);
extern int CdInit(void);
extern int CdControl(u8, u8 *, u8 *);
extern void DecDCTReset(int);
extern void initGraphics(void);
extern void setDrawSyncParams(int, int);
extern void SoundInit(void);
extern void *SetDefDispEnv(void *, int, int, int, int);
extern void MemCardInit(void);
extern void joypadInit(void);
extern void initTasks(void);
extern void startTask(int, void *);
extern void func_80019244(void);
extern int EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern int OpenEvent(u32, int, int, void *);
extern int EnableEvent(int);
extern void vblankHandler(void);
extern void ThreadTableRun(void);
extern int DrawSync(int);
extern void FlipFrame(void);
extern void tickTaskTimers(void);
extern int VSync(int);
extern void *PutDispEnv(void *);
extern u8 D_8009BC80[];          /* DISPENV */
extern u16 D_8009F7F2;           /* pad 2 buttons (active low): debug screen offset */
extern u8 D_800A2528[];
extern void *D_8009D540;

#if PORT_VERSION_PAL     /* PAL: main() (0x800163F4) is asm in the decomp; another version runs its matched C main */
static void game_main(void) {
    u8 param[8];
    u16 *dispx, *dispy;

    __main();
    SetDispMask(0);
    SetVideoMode(1);
    ResetCallback();
    initGlobalState();
    ResetGraph(0);
    SetGraphDebug(0);
    InitGeom();
    CdInit();
    param[0] = 0x80;
    while (CdControl(14 /* CdlSetmode */, param, 0) == 0) {}
    DecDCTReset(0);
    SPAD32(0x2A0) = 0;
    SPAD32(0x29C) = 0;
    initGraphics();
    setDrawSyncParams(1, 1);
    SoundInit();
    SetDefDispEnv(D_8009BC80, 0, 0, 0x200, 0x100);
    dispx = (u16 *)D_8009BC80;            /* disp.x / disp.y: moved with pad 2 in debug mode */
    dispy = (u16 *)(D_8009BC80 + 2);
    MemCardInit();
    joypadInit();
    initTasks();
    startTask(0, (void *)func_80019244);
    EnterCriticalSection();
    SPAD32(0x1D8) = OpenEvent(0xF2000003u, 2, 0x1000, (void *)vblankHandler);
    ExitCriticalSection();
    EnableEvent(SPAD32(0x1D8));
    SetDispMask(1);
    port_printf("[port2] game main: init done, entering the main loop\n");

    for (;;) {
        SPAD16(0x1E8) = 0;
        if (SPAD16(0x1F0) <= 0x4000) {
            D_8009D540 = D_800A2528 + (s16)SPAD16(0x1F4) * 0x780;
            ThreadTableRun();
        }
        if (SPAD16(0x1EC)) DrawSync(0);
        while (SPAD16(0x1E8) < SPAD16(0x1EA)) port_vblank();     /* frame pacing: vblank counter */
        if (!SPAD16(0x1EC)) ResetGraph(1);
        if (SPAD8(0x1BD) && (SPAD8(0x1D1) | SPAD8(0x1D0))) {
            while (~D_8009F7F2 & 0x200) {                          /* debug: pad 2 moves the display */
                if (~D_8009F7F2 & 0x80) *dispx -= 4;
                if (~D_8009F7F2 & 0x20) *dispx += 4;
                if (~D_8009F7F2 & 0x10) *dispy -= 4;
                if (~D_8009F7F2 & 0x40) *dispy += 4;
                VSync(0);
                PutDispEnv(D_8009BC80);
            }
        }
        {
            int m = (signed char)SPAD8(0x1CC);
            int flip = 0;
            if (m == 3) {
                SPAD8(0x1CC) = 2;
                flip = SPAD16(0x1F0) <= 0x4000;
            } else if (m >= 0 && m < 2)
                flip = SPAD16(0x1F0) <= 0x4000;
            if (flip) {
                FlipFrame();
                tickTaskTimers();
            }
        }
        if (SPAD8(0x1BF)) {
            if (!SPAD8(0x1CC) && (SPAD8(0x1D1) | SPAD8(0x1D0)) && SPAD8(0x1CE) == 1 && (SPAD16(0x1FC) & 0x400))
                SPAD16(0x1F0) = 0x8000 - SPAD16(0x1F0);
        } else if (SPAD8(0x1BE) && !SPAD8(0x1CC) && (SPAD8(0x1D1) | SPAD8(0x1D0)) && SPAD8(0x1CE) == 1) {
            u16 pad = SPAD16(0x1FC);
            if (pad & 0x400) {
                SPAD16(0x1EE) = 1 - SPAD16(0x1EE);
                SPAD16(0x1F0) = SPAD16(0x1EE) << 15;
            }
            if (SPAD16(0x1EE)) {
                SPAD16(0x1F0) = 0x8000;
                if (pad & 0x100) SPAD16(0x1F0) = 0;
            } else if (pad & 0x100) {
                u16 v = SPAD16(0x1F0);
                v = (~v & 0x4000) | (v & 0xBFFF);
                SPAD16(0x1F0) = v;
                if (!(v & 0x4000)) SPAD16(0x1F0) = v & 0xFFF0;
            } else if (SPAD16(0x1F0) & 0x4000) {
                SPAD16(0x1F0) = (SPAD16(0x1F0) + 1) & 0xFFF3;
            }
        }
    }
}

#endif

/* ------------------------------------------------------------------ command line */
const char *port_disc_path = 0; /* --disc: the disc image (default game/disc/Tombi.bin when there is no data/) */
/* --data: the folder of tools/extract_data.py (default data/ next to the exe, or in the cwd) */
const char *port_data_dir = 0;
/* the game data: --data DIR, else --disc IMAGE, else data/manifest.txt in the cwd or next to the executable, else
   the default image path (docs/PORT.md "Running without the disc image") */
static void open_game_data(const char *argv0) {
    static char buf[1200];
    if (port_data_dir) {
        if (port_cd_open_data(port_data_dir) < 0)
            port_fatal("no data/manifest.txt in %s (run tools/extract_data.py on your disc image first)",
                       port_data_dir);
        return;
    }
    if (port_disc_path) {
        if (port_cd_open(port_disc_path) < 0)
            port_printf("[port2] warning: no disc image at %s: CD reads will fail\n", port_disc_path);
        return;
    }
    if (port_cd_open_data("data") == 0) {
        port_data_dir = "data";
        return;
    }
    {   /* next to the executable (argv[0] carries the directory when the shell did not search PATH) */
        int n = (int)strlen(argv0);
        while (n > 0 && argv0[n - 1] != '/' && argv0[n - 1] != '\\') n--;
        if (n > 0 && n < (int)sizeof buf - 8) {
            memcpy(buf, argv0, n);
            strcpy(buf + n, "data");
            if (port_cd_open_data(buf) == 0) {
                port_data_dir = buf;
                return;
            }
        }
    }
    port_disc_path = "game/disc/Tombi.bin";
    if (port_cd_open(port_disc_path) < 0)
        port_printf("[port2] warning: no data/ folder (tools/extract_data.py) and no disc image at %s: "
                    "CD reads will fail\n", port_disc_path);
}
/* --text-patch FILE (repeatable) / --patch-dir DIR: text patches in memory (shims/tpatch.c, docs/PORT.md "Standalone
   (no launcher) mode").  As the PC launcher does: with --cut-content in English and no other text patch, the bundled
   en_cut_content.tpatch (English text of the cut lines) from --patch-dir, else patches/ in the cwd or next to the
   exe. */
static const char *port_text_patches[8];
static int port_text_patch_n;
int port_gfx_es = 1;          /* --no-gfx-es: no native graphic redraws (--lang 1-8) */
int port_gfx_loc;             /* the localized redraws and text layouts of a --patch-tex pack: --lang 5, or --gfx-loc
                                 with a --patch-tex pack of another language (tools/gfx_es) */
int port_gfx_redraw;          /* NOW LOADING, LOAD / SAVE and TRY AGAIN redraws are drawn where their rects are loaded
                                 (port/fixes.txt): the native ones of --lang 1-8 (shims/gfx_es.c), or port_gfx_loc */
int port_gfx_es_load(int lang);
void port_gfx_recipe_load(const char *path);
static const char *port_gfx_recipe; /* --gfx-recipe FILE: the graphics pack of a language the disc does not have,
                                       rebuilt from the disc data at startup (shims/gfx_recipe.c, tools/tbtx_recipe.py) */
static const char *port_patch_dir;
extern int port_cut_content, port_lang;
int port_tpatch_load(const char *path);
/* The player's own translation (docs/PORT.md "Your own translation file"): translation.tpatch (or
   translation.tombipatch.json with its compiled translation.tpatch beside it), made with the text editor
   (tools/text_editor.py, "Install in the game"), in the current folder or next to the executable.  It is loaded before
   every --text-patch, and tpatch.c skips a later patch that rebuilds any of its files, so it takes priority over the
   improved translation a launcher passes.
   --no-translation-file: not looked for (the PC launcher, which applies the JSON to data/ itself). */
static int port_no_translation_file;
/* Opens the player's own translation file, if there is one. */
static int open_translation_file(const char *argv0) {
    static const char *names[2] = { "translation.tpatch", "translation.tombipatch.json" };
    char dirs[2][1100] = { "", "" };
    char buf[1200];
    FILE *f;
    int n = (int)strlen(argv0);
    while (n > 0 && argv0[n - 1] != '/' && argv0[n - 1] != '\\') n--;
    if (n > 0 && n < 1000) {
        memcpy(dirs[1], argv0, n);
        dirs[1][n] = 0;
    }
    for (int d = 0; d < 2; d++) {
        if (d == 1 && !dirs[1][0]) break;
        for (int k = 0; k < 2; k++) {
            snprintf(buf, sizeof buf, "%s%s", dirs[d], names[k]);
            if (!(f = fopen(buf, "rb"))) continue;
            fclose(f);
            port_printf("[port2] translation file %s found: loaded first, it wins over other text patches\n", buf);
            return port_tpatch_load(buf) > 0;
        }
    }
    return 0;
}
/* Opens the text patches. */
static void open_text_patches(const char *argv0) {
    int own = port_no_translation_file ? 0 : open_translation_file(argv0);
    for (int i = 0; i < port_text_patch_n; i++) port_tpatch_load(port_text_patches[i]);
    { extern void port_tpatch_fix_links(void), port_tpatch_install_pause(void); extern int port_lang;
      if (!port_lang) { port_tpatch_fix_links(); if (port_gfx_loc) { extern void port_tpatch_install_status(void); port_tpatch_install_pause(); port_tpatch_install_status(); } } }
    if (own || port_text_patch_n || !port_cut_content || port_lang) return;
    char buf[1200];
    FILE *f;
    int n = (int)strlen(argv0);
    while (n > 0 && argv0[n - 1] != '/' && argv0[n - 1] != '\\') n--;
    const char *dirs[3] = { port_patch_dir, "patches", 0 };
    static char exe_dir[1100];
    if (n > 0 && n < 1000) {
        memcpy(exe_dir, argv0, n);
        strcpy(exe_dir + n, "patches");
        dirs[2] = exe_dir;
    }
    for (int i = 0; i < 3; i++) {
        if (!dirs[i]) continue;
        snprintf(buf, sizeof buf, "%s/en_cut_content%s.tpatch", dirs[i], PORT_VERSION_USA ? "_usa" : "");
        if ((f = fopen(buf, "rb"))) {
            fclose(f);
            port_tpatch_load(buf);
            return;
        }
    }
}
/* --widescreen auto / --aspect auto: the pad that fills the real display. The port shows 320 columns as 4:3, so a
   W x H screen wants 320 * (W/H) / (4/3) columns: pad = (that - 320) / 2, rounded (16:9 -> 53, 21:9 -> 120,
   32:9 -> 267), 0 below 4:3 (letterboxed), at most 267 (the widest mode tested; wvram allows up to 352) */
static int port_ws_auto, port_ws_disp_w, port_ws_disp_h;
/* The 224-line picture (the USA / JP builds, --picture ntsc) is 4:3 too, so its pads are PAL's.
   --pixels square (the default is tv, the shape of a 4:3 TV's dots): the wide frame has square pixels instead, lines *
   W / H columns (224 lines: 16:9 -> 39, 21:9 -> 101, 32:9 -> 238; PAL's 256: 68, 139 and the 267 limit, which leaves
   a bar at each side of a 32:9 screen).  Until 2026-12-31 the 224-line picture always had square ones (dimx, Steam forum) */
static int port_pixels_square;
static int port_ws_224(void) { return !PORT_VERSION_PAL50 || port_ntsc; }
/* How many columns to add on each side for a window of that size. */
int port_ws_pad_for(int W, int H) {
    if (W <= 0 || H <= 0) return 0;
    double cols = (port_pixels_square ? port_ws_224() ? 224.0 : 256.0 : 240.0) * W / H;
    int pad = (int)((cols - 320.0) / 2.0 + 0.5);
    if (cols <= 320.0 || pad < 0) pad = 0;
    return pad > 267 ? 267 : pad;
}
/* Works out the aspect ratio, from the options or from the screen. */
static int port_ws_resolve(void) {
    int W = port_ws_disp_w, H = port_ws_disp_h;
    const char *src = "--display-size";
    if (W <= 0 || H <= 0) {
        src = "desktop display mode";
        extern int port_display_size(int *w, int *h);
        if (port_display_size(&W, &H)) {
            W = H = 0;
            src = "no display";
        }
        /* (a handheld may report its panel in portrait before rotating) */
        if (W < H) {
            int t = W;
            W = H;
            H = t;
        }
    }
    int pad = port_ws_pad_for(W, H);
    port_printf("[port2] widescreen auto: display %dx%d (%s) -> pad %d (%d columns)\n", W, H, src, pad, 320 + 2 * pad);
    return pad;
}

/* Shows the options of the program. */
static int usage(const char *argv0) {
    port_printf("usage: %s [--data DIR | --disc Tombi.bin|.cue|.iso] [--lang N] [--cut-content] [--crawler-patrol] "
                "[--no-save-heal] [--memcard-mono] [--memcard-prop [GAP[,SPACE]]] [--log-anim [FILE]] "
                "[--log-anim-force CAT:TYPE,...] [--noclip] [--frames N] [--headless] [--window [--scale N] [--fit] "
                "[--aspect 4:3|square|16:9|21:9|32:9|auto] [--widescreen [16:9|21:9|32:9|auto]] [--pixels tv|square] [--display-size WxH] [--zoom-out ROWS[:BELOW] [--zoom-start on|off]] [--rewind-mb N] "
                "[--fullscreen] [--keys up=Up,cross=X,...] [--pad-map r1=rightshoulder,l2=lefttrigger,...]]\n"
                "       [--renderer gl|soft] [--internal-res 1..8] [--crt off|scanlines|aperture|tv] [--aa off|fxaa|ssaa] "
                "[--texture-filter off|bilinear|3d] [--shader PRESET.glslp [--shader-param NAME=VALUE]...] [--dump-window DIR] [--fps N|auto|unlimited] "
                "[--dump-presents DIR[:FROM:TO]] [--realtime] [--hz 50|60] [--picture ntsc|pal] [--show-fps [1|2]] "
                "[--log-fps [1|2]] [--patch-tex FILE]... [--no-gfx-es] [--gfx-loc] [--gfx-recipe FILE.tbtr] [--movie-audio NAME=FILE.wav]... [--music-pak ost.pak] [--subtitles] [--lrg-videos DIR] [--lrg-fixed DIR] [--lrg-no-fix] [--fix-lrg-video IN.ogv OUT.ogv] [--subscreen-labels "
                "item=..,event=..,status=..,exit=..,map=..,use=..|..,view=..,sort=..] "
                "[--text-patch FILE.tpatch|.tombipatch.json]... [--no-translation-file] [--patch-dir DIR] "
                "[--title-bg FILE|off] [--rewilded-logo] [--early-title PREPRE8_DIR] [--wings-glide JPDEMO_DIR --wings-pre9 PRE9_DIR] [--tomba3d TOMBI2_DISC] [--pigs3d TOMBI2_DISC] [--birds3d TOMBI2_DISC]\n"
                "       [--dump-frames DIR [--dump-every N] [--dump-from N] [--dump-vram]] [--dump-draws FILE] "
                "[--dump-textures DIR] [--texture-pack DIR] [--pad-script FRAME:BUTTONS[:LEN[xCOUNT/PERIOD]],...]\n"
                "       [--poke FRAME:ADDR:VALUE[:SIZE[xCOUNT]]] [--poke-every INTERVAL:ADDR:VALUE[:SIZE]] "
                "[--menu FRAME:N] [--title FRAME:ID[:start]] [--movie FRAME:ID]\n"
                "       [--dump-audio PATH] [--skip-movies] [--skip-intro] [--logo-only] [--audio-half] [--frameskip] "
                "[--title-debug] [--launcher-exit] [--debug-menu] [--log-events] [--second-screen] [--hud-bottom] "
                "[--dump-panel DIR] [--panel-size WxH] [--panel-input FRAME:ACTION,...] [--trace-cd] [--fast-load] [--save-dir DIR] [--cache-dir DIR] "
                "[-v]\n"
                "  --subscreen-labels KEY=TEXT,... writes the Select sub-screen's tabs (item event status exit map) "
                "and leaf buttons (use view\n"
                "         sort; | breaks the leaf's line) with --lang 5, in the disc's own lettering plus our letters "
                "for the rest (docs/PORT.md)\n"
                "  --lang N plays in the language of EXE/MAINn.EXE: 0 English (default), 1 Francais, 2 Deutsch, 3 "
                "Italiano, 4 Nederlands,\n"
                "         5 Espanol, 6 Portugues, 7 Svenska, 8 Dansk (every PAL disc carries all nine)\n"
                "  --data DIR reads the game files extracted once from your disc by tools/extract_data.py (default: "
                "data/ in the\n"
                "  current folder or next to the executable); --disc reads the disc image itself\n"
                "  the default is a window (SDL2) paced at 50 Hz; --headless runs as fast as possible without one\n"
                "  --renderer gl (default with a window) draws with OpenGL, soft with the software rasteriser "
                "(headless default)\n"
                "  --internal-res N (OpenGL) renders at N x the PS1 resolution (1 = original); --dump-frames also "
                "writes hd_*.png\n"
                "  --crt, --aa, --texture-filter (OpenGL): a CRT look (scan lines; aperture grille; TV with slot mask "
                "and curvature),\n"
                "         anti-aliasing (FXAA; SSAA = twice the internal resolution averaged down), bilinear textures "
                "(3d: not the\n"
                "         2D sprites); --dump-window DIR writes what the window shows every --dump-every frames\n"
                "  --shader PRESET.glslp|SHADER.glsl (OpenGL) draws the picture through a RetroArch GLSL shader preset "
                "(libretro's\n"
                "         glsl-shaders); --shader-param NAME=VALUE sets one of its parameters\n"
                "  --fps N|auto|unlimited presents N frames a second (auto: the display's refresh rate; unlimited: no "
                "vsync), the\n"
                "  in-between ones interpolated between the 50 Hz logic steps; the game runs at its normal speed (both "
                "renderers;\n"
                "  50 or off = one frame per vblank, the default; --fps60 = --fps auto)\n"
                "  --pixels tv|square (default tv): the wide frame with the pixels of a 4:3 TV, or square ones\n"
                "  --vsync on|off (default on): off shows each frame at once, without waiting for the display (less "
                "delay, may tear)\n"
                "  --dump-textures DIR writes every texture drawn as PNG; --texture-pack DIR (OpenGL) draws the PNGs "
                "of a pack\n"
                "  instead (any integer scale; docs/PORT.md \"Texture packs\")\n",
                argv0);
    return 2;
}
/* --civ-test (dev): stand-in load list for the cut AREA11 section 0, a copy of SYS/LD0AR08.BIN list 1 (AREA08 s0),
   with its sprite page replaced by the surviving Lumberjack page (file 155 = SYSTEM/A06100, as SYS list 61 loads it)
   and its CLUT block by AREA11/CLUT02 (file 839): {file id, slot, kind, addr, size, w, h, type}; file ids are global
   (FILE_LINKS), so they load from any area. AREA08's villager page B000 (file 699, at x 64 in AREA08) is also loaded at
   VRAM x 512 for the stand-ins (w1e + 7). spawnSectionObjectsAlt skips the area-wide APD pass for it (fixes.txt):
   AREA11 would read slot 5, never loaded here */
int port_civ_test;
int port_crawler_patrol; /* --crawler-patrol (dev): the segmented crawler (AREA01) runs its unreferenced patrol route */
extern int port_fuzzy_arg(const char *a); /* runtime/fuzzy_mods.c */
int port_no_save_heal; /* --no-save-heal (mod): loading a save keeps the vitality it was saved with (port/fixes.txt
                          memCardFileListStep: retail PAL/USA set GAME.playerHealth = playerMaxHealth after the load) */
static const struct { short id; unsigned char slot, kind; unsigned addr, size; short w, h; unsigned type; } port_civ_recs[] = {
    {155, 128, 0x10, 0, 0x40, 448, 256, 16}, {700, 128, 0x10, 0, 0x3c0, 64, 256, 1}, {839, 128, 0x10, 0, 0x1e00080, 256, 32, 1},
    {702, 128, 0x8e, 0, 0x4008, 0, 0, 4}, {0, 255, 0x8f, 0, 0x3ba20, 0, 0, 0xffffffffu}, {0, 255, 0x62, 0, 0xca3c, 0, 0, 0xffffffffu},
    {703, 255, 0x3a, 0, 0x11dc, 0, 0, 3}, {0, 255, 0x3b, 0, 0x2654, 0, 0, 0xffffffffu}, {0, 255, 0x3c, 0, 0x260, 0, 0, 0xffffffffu},
    {0, 255, 0x3d, 0, 0x190, 0, 0, 0xffffffffu}, {0, 255, 0x3e, 0, 0xc7c, 0, 0, 0xffffffffu}, {0, 255, 0x80, 0, 0x80, 0, 0, 0xffffffffu},
    {0, 255, 0x84, 0, 0x20, 0, 0, 0xffffffffu},
    {699, 128, 0x10, 0, 0x200, 192, 256, 1}, {704, 255, 0xf0, 0, 0x218dc, 0, 0, 2}, {-1, 0, 0, 0, 0, 0, 0, 0}};
static unsigned char port_civ_buf[sizeof port_civ_recs];
/* --civ-test spawn: AREA08 s0's row, optionally moved with --civ-spawn X,Y (world) to stand next to a resident */
/* SPR table for AREA11 subtype 0 (frames 0..29 of its scripts: idle 0-2, walk 3-20, talk 21-29), built at runtime from
   boxes on the surviving A06100 4 bpp page (page 0 relative, w1e 1 = VRAM x 0x40), CLUT AREA11/CLUT02 row 4 (VRAM
   (192, 480)): port_civ_fig(11, 0), frame order from the worker's GIFs (port_civ_worker below). Boxes from
   tools/civ_sheets.py comps(); no pixels. */
int port_civ_fig(int area, int sub);
/* The figure of the Village of Civilization's worker. */
int port_civ_spr(void) { return port_civ_fig(11, 0); }
/* Real sprites of AREA16 subtypes 0..2 and AREA17 subtype 0 (docs/CIVILIZATION.md): one standing figure of the
   surviving page (w1e 1 = VRAM x 64, boxes from tools/civ_sheets.py comps()) with its real CLUT row (VRAM
   (128 + 16 * (r % 16), 480 + r / 16)): AREA16/CLUT07 rows 21 / 37 / 53, AREA17/CLUT03 row 1. Their tables are lost;
   a frame index of the anim scripts with no entry in port_civ_anim points to this part (the figure stands still). */
static const struct { unsigned char area, sub, u, v, w, h, row; } port_civ_figs[] = {
    {16, 0, 67, 48, 36, 45, 21}, {16, 1, 145, 148, 24, 35, 37}, {16, 2, 75, 203, 50, 52, 53}, {17, 0, 25, 3, 22, 45, 1}};
static unsigned char port_civ_fig_buf[5][128 * 4 + 32 * 16];
/* Rebuilt frame tables (tools/civ_anim.py): frame ids first..first+n-1 of the I0NFO2 anim scripts (idle 3, walk 3x6,
   talk 3x2 or 3x3; facing order back, side, front) -> part box on the page, flip = mirrored (texels at u - 1). The
   order comes from the community's GIFs of these residents, matched pixel-exact against the page; the walk-back/front
   frames 4..6 are frames 1..3 mirrored, as in the worker's GIFs. */
struct port_civ_part { unsigned char u, v, w, h, flip, ax; };   /* ax: anchor column (head centre), tools/civ_anim.py */
static const struct port_civ_part port_civ_worker[30] = {
    {1,0,22,43,0,10}, {27,0,17,45,0,9}, {49,0,22,44,0,11}, {74,0,19,43,0,10}, {97,0,21,43,0,11}, {121,0,22,43,0,10}, {74,0,19,43,1,10}, {97,0,21,43,1,11}, {121,0,22,43,1,10}, {151,0,24,43,0,13}, {179,0,17,43,0,9}, {203,0,18,43,0,10}, {231,0,24,43,0,13}, {3,48,17,44,0,9}, {27,48,18,44,0,10}, {51,48,19,45,0,8}, {73,48,22,45,0,10}, {97,48,22,43,0,11}, {51,48,19,45,1,8}, {73,48,22,45,1,10}, {97,48,22,43,1,11}, {124,48,23,43,0,11}, {153,48,21,43,0,11}, {177,49,22,42,0,10}, {201,48,20,45,0,12}, {225,48,24,45,0,16}, {1,96,26,45,0,18}, {36,96,24,44,0,11}, {66,96,21,44,0,9}, {89,96,22,45,0,10}
};
static const struct port_civ_part port_civ_woman[27] = {
    {225,48,29,45,0,15}, {234,96,18,46,0,9}, {49,144,29,46,0,14}, {2,0,37,45,0,17}, {42,0,35,45,0,13}, {81,0,37,43,0,17}, {2,0,37,45,1,17}, {42,0,35,45,1,13}, {81,0,37,43,1,17}, {122,0,23,45,0,14}, {153,0,24,46,0,15}, {186,0,26,45,0,16}, {217,0,24,45,0,15}, {2,48,23,44,0,14}, {33,48,28,43,0,16}, {67,48,36,45,0,15}, {107,48,36,44,0,18}, {147,48,32,44,0,18}, {67,48,36,45,1,15}, {107,48,36,44,1,18}, {147,48,32,44,1,18}, {186,49,37,44,0,18}, {2,96,37,45,0,17}, {65,96,20,47,0,11}, {234,96,18,46,0,9}, {91,97,39,45,0,19}, {138,96,41,46,0,20}
};
/* AREA16 sub 1 (the boy), frames 60..86: walk front = figures 1, 2, 2, 1, 2 mirrored, 2 mirrored (the mirrored step
   rebuilds the missing other-leg frame), walk side = 3-6 (frame order given by the project owner from the page); no
   back, idle or talk drawings on the page, so idle/talk reuse 1 (front) and 3 (side) */
static const struct port_civ_part port_civ_boy[27] = {
    {113,148,26,35,0,14}, {176,146,20,37,0,12}, {113,148,26,35,0,14}, {113,148,26,35,0,14}, {145,148,24,35,0,13}, {145,148,24,35,0,13}, {113,148,26,35,0,14}, {145,148,24,35,1,13}, {145,148,24,35,1,13}, {176,146,20,37,0,12}, {226,147,21,37,0,12}, {209,185,21,36,0,12}, {232,186,23,36,0,15}, {176,146,20,37,0,12}, {226,147,21,37,0,12}, {113,148,26,35,0,14}, {145,148,24,35,0,13}, {145,148,24,35,0,13}, {113,148,26,35,0,14}, {145,148,24,35,1,13}, {145,148,24,35,1,13}, {113,148,26,35,0,14}, {113,148,26,35,0,14}, {176,146,20,37,0,12}, {176,146,20,37,0,12}, {113,148,26,35,0,14}, {113,148,26,35,0,14}
};
/* AREA17 sub 0 (Iron Town resident), frames 0..29: walk down 1-6, up 7-12, side 13-18, idle front 20, wave front
   21-23, side 24-26, back 27-29 (figure numbers of the A08000 sheet, order given by the project owner) */
static const struct port_civ_part port_civ_iron[30] = {
    {145,2,21,46,0,10}, {49,51,26,45,0,14}, {33,97,22,47,0,10}, {145,2,21,46,0,10}, {169,3,21,44,0,10}, {193,4,22,44,0,11}, {217,2,21,46,0,10}, {1,51,20,44,0,9}, {25,52,21,44,0,10}, {49,51,26,45,0,14}, {81,51,24,45,0,12}, {114,51,24,45,0,12}, {145,51,25,45,0,13}, {177,51,24,44,0,12}, {210,51,24,45,0,12}, {1,4,20,43,0,9}, {25,3,22,45,0,11}, {49,3,22,45,0,11}, {73,4,20,43,0,10}, {97,3,22,45,0,10}, {121,3,22,45,0,10}, {5,148,26,44,0,13}, {36,149,27,43,0,15}, {71,150,24,42,0,12}, {154,98,24,46,0,12}, {185,99,22,45,0,10}, {211,98,24,46,0,11}, {59,99,28,45,0,11}, {92,99,27,45,0,11}, {126,99,25,45,0,11}
};
static const struct { unsigned char area, sub, first, n, row; const struct port_civ_part *t; } port_civ_anim[] = {
    {11, 0, 0, 30, 4, port_civ_worker}, {16, 0, 30, 27, 21, port_civ_woman}, {16, 1, 60, 27, 37, port_civ_boy},
    {17, 0, 0, 30, 1, port_civ_iron}};
/* Writes one part of a figure into its table. */
static void port_civ_put_part(unsigned char *e, const struct port_civ_part *q, unsigned clut) {
    int u0 = q->flip ? q->u + q->w - 1 : q->u,
        u1 = q->flip ? q->u - 1 : q->u + q->w;
    e[0] = u0;
    e[1] = q->v;
    e[2] = clut & 0xFF;
    e[3] = clut >> 8;
    e[4] = u1;
    e[5] = q->v;
    e[6] = 0;
    e[7] = 0;
    e[8] = u0;
    e[9] = q->v + q->h;
    e[10] = q->w;
    e[11] = q->h;
    e[12] = u1;
    e[13] = q->v + q->h;
    e[14] = (unsigned char)(-(q->flip ? q->w - 1 - q->ax : q->ax));
    e[15] = (unsigned char)(-q->h);
}
/* stand-in villager CLUT (b0d 1, w08): one real resident row of the town's CLUT block, since the villager's own rows
   (AREA08/CLUT01 1, 17, 49, 97, 113, 129) are not loaded: AREA11 row 36 (the old man), AREA16 row 54 and AREA17
   row 49 (the red-shirt resident of the FMV, docs/CIVILIZATION.md) */
int port_civ_standin_clut(int area) {
    int r = area == 11 ? 36 : area == 16 ? 54 : 49;
    return ((480 + r / 16) << 6) | ((128 + 16 * (r % 16)) >> 4);
}
/* AREA11 subtype 4 (resident 12, house H3) = the fortune-teller: its I0NFO2 scripts (frames 204..240: idle 3,
   walk 3x6, talk 3x3, extras 234 / 235-237 / 238-240) have exactly the layout of the retail Blue Fortune Teller of the
   AREA02 s3 tunnels (TUNNEL_ACTOR_DEFS[1]: SPR_DATA[3] frames 10..46, w1e 3), frame f = retail frame f - 194. Its page
   was w1e 0x11 = VRAM (64, 256), which no AREA11 file fills; the same drawings survive in AREA02/B300 (words 64..127,
   the turbaned man) and the green palette in AREA02/CLUT04 row 21 (row 5 = the blue teller, row 37 = shadow).
   Port only: the page is copied from the disc to (64, 256), rows 21 / 37 to (0, 510) / (0, 511) (unused in AREA11),
   and the table is rebuilt from the retail parts of AREA02/D305 (SPR chunk at 0x143C), CLUT words relinked. */
/* a GAM (LZ) file of the disc, unpacked (*n = its size): 16-bit flag words, 1 = (offset, length) copy, 0 = literal */
static unsigned char *port_civ_gam(const char *name, unsigned *n) {
    unsigned gam_size;
    unsigned char *gam = port_cd_read_named(name, &gam_size), *unpacked;
    unsigned in_pos = 8, unpacked_size, i, flag_bits = 0, left = 0;
    if (!gam || gam_size < 8 || memcmp(gam, "GAM", 4)) {
        free(gam);
        return 0;
    }
    unpacked_size = gam[4] | gam[5] << 8 | gam[6] << 16 | (unsigned)gam[7] << 24;
    unpacked = malloc(unpacked_size + 16);
    for (i = 0; i < unpacked_size && in_pos + 1 < gam_size;) {
        if (!left) {
            flag_bits = gam[in_pos] | gam[in_pos + 1] << 8;
            in_pos += 2;
            left = 16;
        }
        if (flag_bits & 1) {
            unsigned off = gam[in_pos],
                     run_len = gam[in_pos + 1],
                     k;
            in_pos += 2;
            for (k = 0; k < run_len && i < unpacked_size; k++, i++) unpacked[i] = unpacked[i - off];
        } else
            unpacked[i++] = gam[in_pos++];
        flag_bits >>= 1;
        left--;
    }
    free(gam);
    *n = unpacked_size;
    return unpacked;
}
/* Builds the figure of the fortune teller. */
static int port_civ_teller(void) {
    static unsigned char *t;
    unsigned nb, nc, ns, f, k;
    unsigned char *b, *c, *s, *spr;
    struct {
        short x, y, w, h;
    } r;
    extern int LoadImage(void *, unsigned *);
    b = port_civ_gam("AREA02/B300.GAM", &nb);
    c = port_civ_gam("AREA02/CLUT04.GAM", &nc);
    s = port_civ_gam("AREA02/D305.GAM", &ns);
    if (!b || !c || !s || nb < 384 * 256 || nc < 38 * 32 || ns < 0x143C + 47 * 4) {
        free(b);
        free(c);
        free(s);
        return 0;
    }
    {   /* page: words 64..127 of the 192-word B300 */
        static unsigned short pg[64 * 256];
        for (k = 0; k < 256; k++) memcpy(pg + 64 * k, b + 384 * k + 128, 128);
        r.x = 64;
        r.y = 256;
        r.w = 64;
        r.h = 256;
        LoadImage(&r, (unsigned *)pg);
        r.x = 0;
        r.y = 510;
        r.w = 16;
        r.h = 1;
        LoadImage(&r, (unsigned *)(c + 21 * 32));
        r.y = 511;
        LoadImage(&r, (unsigned *)(c + 37 * 32));
    }
    if (!t) {
        spr = s + 0x143C;
        t = calloc(1, 241 * 4 + 37 * 32);
        for (f = 0; f < 37; f++) {
            unsigned fo = spr[4 * (10 + f) + 2] | spr[4 * (10 + f) + 3] << 8,
                     cnt = spr[4 * (10 + f)],
                     o = 241 * 4 + 32 * f;
            if (cnt > 2) cnt = 2;
            memcpy(t + o, spr + fo, 16 * cnt);
            for (k = 0; k < cnt; k++) {   /* 0x780D (row 5) -> (0, 510); 0xF88D (row 37 | 0x8000) -> (0, 511) */
                unsigned w = t[o + 16 * k + 2] | t[o + 16 * k + 3] << 8,
                         nw = ((w & 0x7FFF) == 0x788D ? (511 << 6) : (510 << 6)) | (w & 0x8000);
                t[o + 16 * k + 2] = nw & 0xFF;
                t[o + 16 * k + 3] = nw >> 8;
            }
            t[4 * (204 + f)] = cnt;
            t[4 * (204 + f) + 2] = o & 0xFF;
            t[4 * (204 + f) + 3] = o >> 8;
        }
        for (f = 0; f < 204; f++) memcpy(t + 4 * f, t + 4 * 205, 4);
    }
    free(b);
    free(c);
    free(s);
    return (int)(long)t;
}
/* Gives the figure of a character whose graphics table is lost. */
int port_civ_fig(int area, int sub) {
    int i, f, a, k = -1;
    if (area == 11 && sub == 4) return port_civ_teller();
    const struct port_civ_part *t = 0;
    struct port_civ_part q;
    unsigned clut, off = 128 * 4;
    unsigned char *p;
    for (i = 0; i < 4; i++) if (port_civ_figs[i].area == area && port_civ_figs[i].sub == sub) break;
    for (a = 0; a < 4; a++)
        if (port_civ_anim[a].area == area && port_civ_anim[a].sub == sub) t = port_civ_anim[a].t, k = a;
    if (i == 4 && !t) return 0;
    p = port_civ_fig_buf[i == 4 ? 4 : i];
    if (i < 4) {
        q.u = port_civ_figs[i].u;
        q.v = port_civ_figs[i].v;
        q.w = port_civ_figs[i].w;
        q.h = port_civ_figs[i].h;
    } else
        q = t[0];
    if (i < 4) q.ax = q.w / 2;
    q.flip = 0;
    {
        int r = i < 4 ? port_civ_figs[i].row : port_civ_anim[k].row;
        clut = ((480u + r / 16) << 6) | ((128u + 16 * (r % 16)) >> 4);
    }
    port_civ_put_part(p + off, &q, clut);
    for (f = 0; f < 128; f++) {
        p[4 * f] = 1;
        p[4 * f + 1] = 0;
        p[4 * f + 2] = off & 0xFF;
        p[4 * f + 3] = off >> 8;
    }
    if (t)
        for (f = 0; f < port_civ_anim[k].n; f++) {
            unsigned o = off + 16 * (f + 1),
                     id = port_civ_anim[k].first + f;
            port_civ_put_part(p + o, &t[f], clut);
            p[4 * id + 2] = o & 0xFF;
            p[4 * id + 3] = o >> 8;
        }
    return (int)(long)p;
}
/* --civ-wfm FILE: replaces AREA11's dialogue bank (WFM3_DATA[0] = scratchpad 0x1F800398) before a set-0D resident
   talks */
static const char *port_civ_wfm_path;
int port_civ_line = -1;   /* --civ-line N: bank-4 line shown by every set-0D resident (dev) */
/* The Green Fortune Teller (AREA11 resident 12, dlg 11): neither PAL nor JP topdownA11ActorOpenDialogue has a case 11
   (both switch on dlg < 11), but his four lines survive in every bank: k3 dx16..19 (PAL MFNT110 #243-#246, JP A002
   #226-#229): "I am one of the fortune-tellers who tell a person's experience" / "I only talk to those with 300,000 AP"
   / "you have enough... let's see" / the colour hint.  Reconstructed flow (docs/CIVILIZATION.md): dx16, then dx17 and
   event 89 started (AP < 300,000), or dx18, dx19 and event 89 completed.  port_civ_teller_next is called from
   topdownA11ActorTalkStep each time a box closes: 1 = next box opened, 2 = the last box opened and event 89 must start
   when it closes (TalkStep state 2, the game's own path), 0 = done. */
static int port_civ_tq[3], port_civ_tn, port_civ_ti, port_civ_tev;
static short port_civ_tpos[6];
/* Checks if the player talks to the fortune teller. */
short port_civ_teller_talk(void *o, void *pos) {
    extern void *port_ram_ptr(unsigned);
    extern void *showMessageBoxDirect(int, int, void *);
    unsigned ap = *(unsigned *)port_ram_ptr(PORT_A_GAME + 0xC);
    memcpy(port_civ_tpos, pos, sizeof port_civ_tpos);
    port_civ_tn = 0;
    port_civ_ti = 0;
    if (ap >= 300000) {
        port_civ_tq[port_civ_tn++] = 18;
        port_civ_tq[port_civ_tn++] = 19;
        port_civ_tev = 2;
    } else {
        port_civ_tq[port_civ_tn++] = 17;
        port_civ_tev = 1;
    }
    *(int *)((char *)o + 0x90) = (int)(long)showMessageBoxDirect(3, 16, port_civ_tpos);
    return 1;
}
/* Shows the fortune teller's next message. */
int port_civ_teller_next(void *o) {
    extern void *port_ram_ptr(unsigned);
    extern void *showMessageBoxDirect(int, int, void *);
    extern void setEventComplete(int, int);
    unsigned char *ev = (unsigned char *)port_ram_ptr(PORT_A_SCRIPT_FLAGS + 89);
    if (port_civ_ti >= port_civ_tn) {
        if (port_civ_tn && port_civ_tev == 2 && *ev != 0xFF) setEventComplete(89, 0);
        port_civ_tn = port_civ_ti = 0;
        return 0;
    }
    *(int *)((char *)o + 0x90) = (int)(long)showMessageBoxDirect(3, port_civ_tq[port_civ_ti++], port_civ_tpos);
    return port_civ_ti >= port_civ_tn && port_civ_tev == 1 ? (port_civ_tn = port_civ_ti = 0, 2) : 1;
}
static unsigned char *port_civ_wfm_buf;
/* Loads the texts of the restored characters when the area changes. */
void port_civ_wfm_swap(void) {
    /* --civ-wfm FILE (AREA11's bank) or DIR (DIR/civ_MFNTnn0<L>.WFM of the current town and --lang) */
    extern void *port_ram_ptr(unsigned);
    static int warea = -1;
    int area = *(unsigned short *)port_ram_ptr(PORT_A_GAME);
    char path[1024];
    struct stat st;
    if (!port_civ_test || !port_civ_wfm_path) return;
    if (!port_civ_wfm_buf || warea != area) {
        FILE *f;
        long n;
        if (!stat(port_civ_wfm_path, &st) && S_ISDIR(st.st_mode)) {
            /* the bank of the current --lang (BFGIHSPWD = 0..8, tools/civ_test_data.py), else English, else Spanish */
            const char *try_ = "BS", *letters = "BFGIHSPWD";
            char want[3];
            int k;
            want[0] = letters[port_lang >= 0 && port_lang < 9 ? port_lang : 0];
            want[1] = try_[0];
            want[2] = try_[1];
            for (k = 0; k < 3; k++) {
                snprintf(path, sizeof path, "%s/civ_MFNT%02d0%c.WFM", port_civ_wfm_path, area, want[k]);
                if (!stat(path, &st)) break;
            }
        } else if (area == 11) snprintf(path, sizeof path, "%s", port_civ_wfm_path);
        else return;
        f = fopen(path, "rb");
        if (!f) {
            port_printf("[port] --civ-wfm: cannot open %s\n", path);
            return;
        }
        fseek(f, 0, SEEK_END);
        n = ftell(f);
        fseek(f, 0, SEEK_SET);
        free(port_civ_wfm_buf);
        port_civ_wfm_buf = malloc(n + 16);
        if (fread(port_civ_wfm_buf, 1, n, f) != (size_t)n) {
            fclose(f);
            free(port_civ_wfm_buf);
            port_civ_wfm_buf = 0;
            return;
        }
        fclose(f);
        warea = area;
        if (port_verbose) port_printf("[port] --civ-wfm: %s (%ld bytes)\n", path, n);
    }
    *(unsigned char **)port_ram_ptr(0x1F800398u) = port_civ_wfm_buf;
}
/* The current area. */
static int port_civ_cur_area(void) {
    extern void *port_ram_ptr(unsigned);
    return *(unsigned short *)port_ram_ptr(PORT_A_GAME);
}
/* which cut town is being tested: AREA11, AREA16 or AREA17 s0, all with the AREA08 s0 stand-in list (--civ-town N
   opens the debug area select on it) */
int port_civ_on(int area, int sec) {
    /* area: GAME.selectedArea (the load list index may add AREA_VARIANT: re-read it) */
    extern void *port_ram_ptr(unsigned);
    area = *(unsigned short *)port_ram_ptr(PORT_A_GAME);
    return port_civ_test && sec == 0 && (area == 11 || area == 16 || area == 17);
}
/* --civ-maps DIR: DIR/AREAnn/map8E.bin and map8F.tim (tools/civ_rebuild.py) replace APD_DATA[14] / [15] */
static const char *port_civ_maps_dir;
/* Extra title carousel entries right of OPTIONS (port only, port/fixes.txt titleDrawMenuCarousel / loopTitleScreen):
   --title-debug adds "DEBUG", --launcher-exit (given by the launchers) "BACK TO LAUNCHER" / "VOLVER AL LAUNCHER"...
   (runtime/launcher_exit.c). The glyph list is the language's TITLE_MENU_GLYPHS with the words appended (each one
   window right after the last glyph, the word 6 glyphs in like OPTIONS); their palette bytes are 2 (the orange of
   PULSA).  port_title_angles[k] is the carousel angle of entry 3 + k.  DEBUG sets the debug flag 1F8001B4
   (introSequenceHandler then opens the game's area select instead of the story) and, with --civ-maps, --civ-test so
   sections 0 of AREA11/16/17 load the rebuilt towns; the launcher entry opens a Yes / No box (port_lx_title_open). */
int port_title_debug, port_title_extra;
unsigned char port_title_angles[2];
/* the title font's glyph of an ASCII letter c is c - BASE: PAL 'A' = 33, USA 'A' = 32 (its TITLE_MENU_GLYPHS: NEW = 45
 * 36 54) */
#define PORT_TITLE_GLYPH_BASE (PORT_VERSION_PAL50 ? 32 : 33)   /* (PAL Rev 0: the Rev 1 glyphs) */
extern int port_launcher_exit;
static int port_title_quit_index = -1;   /* b69 of the QUIT entry, -1: none */
/* the title font is ASCII: a letter with a diaeresis (Ä Ö Ü of a label) is its base letter, marked here, and
   port_title_dots draws the two dots over it (titleDrawMenuCarousel, port/fixes.txt) */
static short title_list[200];
static unsigned char title_umlaut[200];
/* Plain letter for a letter with two dots, because the title's font has no accents. */
static int title_base(int c, int *um) {
    *um = 1;
    switch (c) {
    case 0xC4: case 0xE4:
        return 'A';
    case 0xD6: case 0xF6:
        return 'O';
    case 0xDC: case 0xFC:
        return 'U';
    }
    *um = 0;
    return c;
}
/* The carousel's selected word is centred on the screen in every language (port/fixes.txt titleDrawMenuCarousel): the
   retail lists place each word by its leading spaces, which the translators did not count the same way (NIEUW SPEL,
   NOUVELLE PARTIE, LAAD SPEL... sat off centre, the arrows over their first or last letter).  port_title_relayout
   returns a copy of the glyph list with each word moved by whole cells (it stays a word: two or more spaces apart
   from its neighbours) so that at its entry's resting angle (port_title_angle_tab, set by loopTitleScreen;
   port_title_angles for the port's extra entries) it lies inside the flat front window as near the middle as cells
   allow; the rotation and the perspective sides draw the same list, so the carousel turns as before.  The half cell
   left by a word of an odd length is port_title_dx (0 or 4 px), added to the flat glyphs while the carousel rests on
   that entry (titleDrawCarouselGlyph, port_lx_title_dots).  Trailing spaces are dropped, so the last glyph is still the
   one before the -3 (MAIN5's palette rule).  Words and entries are paired in order; any mismatch keeps the list. */
const unsigned short *port_title_angle_tab;
int port_title_dx, port_title_x0, port_title_x1;   /* x0 / x1: the resting word's span (the arrows), 0: none */
int port_title_hide;                               /* the next flat glyph is not drawn (port_title_flat) */
static int rl_rest = -1;                           /* the entry the carousel rests on, -1: turning */
static short rl_list[256];
static unsigned char rl_um[256];
static short rl_src[256];
static int rl_n = -1, rl_nent, rl_dx[8], rl_x0[8], rl_x1[8], rl_lo[8], rl_hi[8];
static unsigned rl_ang[8];
static const unsigned char *rl_font;
/* x of the flat glyph at list position k when the carousel's angle is A (titleDrawMenuCarousel's loop), or 0x7FFF
   when that position is drawn in perspective */
static int rl_x(int A, int k, int w, int r) {
    extern int port_title_extra;
    int idx = -1;
    for (int j = 0; j <= k; j++) {
        int flat;
        if (port_title_extra && ((short)(A + 4 * j) < 0x40 || (short)(A + 4 * j) > 0x1C0)) {   /* not drawn, idx kept */
            if (j == k) return 0x7FFF;
            continue;
        }
        flat = (((short)(A + 4 * j) + 0x20) & 0xFF) < 0x40;
        if (flat && idx == -1) idx = 0;
        if (j == k) return flat ? w * idx - r + 0xA0 - (w > 8 ? (w - 8) * 8 : 0) : 0x7FFF;
        if (idx >= 0) idx++;
    }
    return 0x7FFF;
}
/* does any glyph of g[a..b], moved by d, lie in the flat front window at angle A? */
static int rl_any_flat(int A, const short *g, int a, int b, int d, int r) {
    for (int k = a; k <= b; k++) if (g[k] > 0 && rl_x(A, k + d, 8, r) != 0x7FFF) return 1;
    return 0;
}
/* how many glyphs of g[a..b], moved by d, the carousel draws at angle A (flat or on the front half of the ring; the
   port's extra entries skip a glyph whose unwrapped angle is past the ring's front half twice) */
static int rl_shown(int A, const short *g, int a, int b, int d) {
    extern int port_title_extra;
    int n = 0;
    for (int k = a; k <= b; k++) if (g[k] > 0) {
        short an = (short)(A + 4 * (k + d));
        int e = an & 0xFF;
        if (port_title_extra && (an < 0x40 || an > 0x1C0)) continue;
        if (((e + 0x20) & 0xFF) < 0x40 || !(((e + 4) & 0xFF) > 0x40 && ((e + 4) & 0xFF) < 0xC0)) n++;
    }
    return n;
}
/* Left and right edge of a part of a title. Returns 0 if it does not fit. */
static int rl_span(int A, const short *g, int a, int b, int d, int r, int *x0, int *x1) {
    *x0 = 0x7FFF;
    *x1 = -0x7FFF;
    for (int k = a; k <= b; k++) if (g[k] > 0) {
        int w = rl_font[g[k] * 5 + 2], x = rl_x(A, k + d, w, r);
        if (x == 0x7FFF) return 0;
        if (x < *x0) *x0 = x;
        if (x + w > *x1) *x1 = x + w;
    }
    return *x1 > *x0;
}
/* a flat glyph s of the list port_title_relayout returned: while the carousel rests, only the resting word is drawn
   flat; a neighbour's end that reaches into the front window (CHARGER PARTIE's E beside OPTIONS) is left to the sides */
void port_title_flat(const short *s) {
    port_title_hide = rl_rest >= 0 && s >= rl_list && s < rl_list + 256 && (s - rl_list < rl_lo[rl_rest] || s - rl_list > rl_hi[rl_rest]);
}
/* a glyph on the ring's side (x0..x1) that would cover an arrow of the resting word is not drawn: a long word
   (NOUVELLE PARTIE, CHARGER PARTIE) fills the front window and the neighbour's first letters sit where its arrow goes */
int port_title_cyl_hidden(int x0, int x1) {
    if (rl_rest < 0 || !port_title_x1) return 0;
    if (x1 < x0) { int t = x0; x0 = x1; x1 = t; }
    if (rl_rest > 0 && x1 > port_title_x0 - 20 && x0 < port_title_x0 - 4) return 1;            /* the left arrow */
    if (rl_rest < rl_nent - 1 && x0 < port_title_x1 + 20 && x1 > port_title_x1 + 4) return 1;  /* the right arrow */
    return 0;
}
/* Places the letters of a title that is too long for its curve. */
const short *port_title_relayout(const short *s, int angle, const unsigned char *font) {
    extern int MulNegSin(int a, int b);
    extern unsigned char port_title_angles[];
    int n = 0, nent = 3 + port_title_extra, same, i, k;
    unsigned ang[8] = {0};
    port_title_dx = port_title_x0 = port_title_x1 = 0;
    if (!port_title_angle_tab || !font) return s;
    while (s[n] != -3 && n < 250) n++;
    if (s[n] != -3) return s;
    for (i = 0; i < nent && i < 8; i++) ang[i] = i < 3 ? port_title_angle_tab[i] & 0xFF : port_title_angles[i - 3];
    same = rl_n == n && rl_nent == nent && rl_font == font && !memcmp(rl_src, s, n * sizeof *s) && !memcmp(rl_ang, ang, sizeof ang);
    if (!same) {
        int wa[8], wb[8], nw = 0, r = MulNegSin(0xE0, 0x5A), end;
        memcpy(rl_src, s, n * sizeof *s);
        memcpy(rl_ang, ang, sizeof ang);
        rl_n = n;
        rl_nent = nent;
        rl_font = font;
        memset(rl_dx, 0, sizeof rl_dx);
        memset(rl_x0, 0, sizeof rl_x0);
        memset(rl_x1, 0, sizeof rl_x1);
        memset(rl_lo, 0, sizeof rl_lo);
        memset(rl_hi, 0, sizeof rl_hi);
        rl_rest = -1;
        memcpy(rl_list, s, n * sizeof *s);
        rl_list[n] = -3;
        memset(rl_um, 0, sizeof rl_um);
        if (s >= title_list && s < title_list + 200) memcpy(rl_um, title_umlaut, n < 200 ? n : 200);
        for (k = 0; k < n && nw < 9; ) {                        /* words: glyphs joined by single spaces */
            if (!s[k]) { k++; continue; }
            if (nw == 8) { nw = 9; break; }
            wa[nw] = k;
            while (k + 1 < n && (s[k + 1] || (k + 2 < n && s[k + 2]))) k += s[k + 1] ? 1 : 2;
            wb[nw++] = k++;
        }
        if (nw == nent) {
            short g[256];
            unsigned char um[256];
            int prev_end = -100, pd[8] = {0};
            memset(g, 0, sizeof g);
            memcpy(g, s, n * sizeof *s);
            memcpy(um, rl_um, sizeof um);
            for (i = 0; i < nw; i++) {
                int best = 0, bestc = 0x7FFF, bestdx = 0, x0, x1, d,
                    next = i + 1 < nw ? wa[i + 1] : 250;
                /* the best place: the whole word flat at its own angle and as near the middle as cells allow; then
                   (pass 0) no glyph of it flat at another entry's angle and no glyph of a word placed before it flat
                   at its angle, as the retail lists have it (a neighbour's flat tail would jump at the window's edge
                   and meet the arrow); pass 1, only if pass 0 found nothing, without that */
                for (int pass = 0; pass < 2 && bestc == 0x7FFF; pass++) for (d = -10; d <= 10; d++) {
                    int c, j, bad = 0, lo = wa[i] + d, hi = wb[i] + d;
                    if (lo < 0 || lo < prev_end + 3 || hi > next - 3 || hi >= 250) continue;
                    if (!rl_span(ang[i], g, wa[i], wb[i], d, r, &x0, &x1)) continue;
                    for (j = 0; j < nw && !bad; j++) {
                        /* (both passes) the port's last entry (QUIT / DEBUG) must not come round onto the far side of another */
                        if (port_title_extra && i == nw - 1 && j != i && rl_shown(ang[j], g, wa[i], wb[i], d) > rl_shown(ang[j], g, wa[i], wb[i], 0)) bad = 1;
                        if (pass) continue;
                        if (j != i && rl_any_flat(ang[j], g, wa[i], wb[i], d, r)) bad = 1;
                        if (j < i && rl_any_flat(ang[i], g, wa[j] + pd[j], wb[j] + pd[j], 0, r)) bad = 1;
                    }
                    if (bad) continue;
                    c = 0xA0 - (x0 + x1) / 2;
                    if (abs(c) < abs(bestc) || (abs(c) == abs(bestc) && abs(d) < abs(best))) {
                        best = d;
                        bestc = c;
                        bestdx = c;
                        rl_x0[i] = x0 + c;
                        rl_x1[i] = x1 + c;
                    }
                }
                if (bestc == 0x7FFF) best = 0;
                else rl_dx[i] = bestdx;
                if (best) {
                    short w[64];
                    unsigned char u[64];
                    int len = wb[i] - wa[i] + 1;
                    if (len > 64) { prev_end = wb[i]; continue; }
                    memcpy(w, g + wa[i], len * sizeof *w);
                    memcpy(u, um + wa[i], len);
                    for (k = wa[i]; k <= wb[i]; k++) { g[k] = 0; um[k] = 0; }
                    for (k = 0; k < len; k++) { g[wa[i] + best + k] = w[k]; um[wa[i] + best + k] = u[k]; }
                }
                pd[i] = best;
                rl_lo[i] = wa[i] + best;
                rl_hi[i] = wb[i] + best;
                prev_end = wb[i] + best;
            }
            end = prev_end + 1;                                 /* trailing spaces dropped */
            memcpy(rl_list, g, end * sizeof *g);
            memcpy(rl_um, um, end);
            rl_list[end] = -3;
            rl_list[end + 1] = -1;
        }
    }
    port_title_x0 = port_title_x1 = 0;
    rl_rest = -1;
    for (i = 0; i < nent && i < 8; i++) if ((unsigned)(angle & 0xFF) == rl_ang[i]) {
        if (rl_hi[i]) rl_rest = i;
        port_title_dx = rl_dx[i];
        port_title_x0 = rl_x0[i];
        port_title_x1 = rl_x1[i];
    }
    return rl_list;
}
/* The options screen's green box fits the word it sits on (port/fixes.txt optionsMenuDrawCursor): the retail rects
   (OPTIONS_CURSOR_RECTS) were sized for the longest value of a row, so SNEL, SNABB, HURTIG... sat at the left of a
   box twice their width.  optionsDrawLabel reports each label it draws (port_opt_label: where, and its width in
   OPTIONS_FONT); a rect 4 px up-left of a label is that label's box: the label's width plus 4 px each side. */
static struct { short x, y, w; } opt_lab[24];
static int opt_nlab;
/* Notes the size of a label of the options and centres it. */
void port_opt_label(int x, int y, const short *s, const unsigned char *font) {
    int w = 0, i;
    if (!s || !font) return;
    for (; *s != -1 && *s != -3; s++) {
        if (*s == -6) { s += 3; continue; }
        if (*s >= 0 && !font[*s * 5 + 4]) w += font[*s * 5 + 2];
    }
    for (i = 0; i < opt_nlab; i++) if (opt_lab[i].x == x && opt_lab[i].y == y) break;
    if (i == opt_nlab) {
        if (opt_nlab == 24) return;
        opt_nlab++;
    }
    opt_lab[i].x = (short)x;
    opt_lab[i].y = (short)y;
    opt_lab[i].w = (short)w;
}
/* Width of the box around a label of the options. */
int port_opt_box(int x, int y, int w) {
    for (int i = 0; i < opt_nlab; i++)
        if (opt_lab[i].x == x + 4 && opt_lab[i].y == y + 4 && opt_lab[i].w > 0) return opt_lab[i].w + 8;
    return w;
}
/* The screen adjust rows HORIZONTAL: / VERTICAL : (options strings 0xD / 0xE, drawn at x 0xA0, the numbers at 0x100):
   the retail strings pad the shorter word with spaces to line the colons up, which several languages did not
   (VERTIKAL: under HORIZONTAL:, LODRET  : under VANDRET:), and the longer words reach the number (ORIZZONTALE:,
   HORIZONTAAL:).  port_adj_layout splits each string at its last colon (glyph 26), drops the spaces before it and
   lays both out again: words from one left edge, colons in one column 2 px after the longer word, the numbers 4 px
   after the colons and never left of 0x100; the words start at 0xA0 or further left (not past 0x70, the right
   arrow's end) so that the numbers stay at 0x100 when they can.  Returns 0 (draw as retail) when a string has no
   colon.  x0 / xc / xn: word, colon and number x; n0 / n1: the glyphs of each word. */
int port_adj_x0, port_adj_xc, port_adj_xn, port_adj_n[2];
/* Places the words, colons and numbers of the screen position menu. */
int port_adj_layout(const short *a, const short *b, const unsigned char *font) {
    const short *s[2] = {a, b};
    int w[2], maxw = 0, cw = 8;
    if (!a || !b || !font) return 0;
    for (int k = 0; k < 2; k++) {
        int n = 0, colon = -1, e;
        while (s[k][n] != -1 && s[k][n] != -3 && n < 64) {
            if (s[k][n] == 26) colon = n;
            n++;
        }
        if (colon < 0) return 0;
        for (e = colon; e > 0 && s[k][e - 1] == 0; e--) ;
        port_adj_n[k] = e;
        w[k] = 0;
        for (int i = 0; i < e; i++) if (s[k][i] >= 0 && !font[s[k][i] * 5 + 4]) w[k] += font[s[k][i] * 5 + 2];
        if (w[k] > maxw) maxw = w[k];
        cw = font[26 * 5 + 2];
    }
    port_adj_x0 = 0x100 - 4 - cw - 2 - maxw;
    if (port_adj_x0 > 0xA0) port_adj_x0 = 0xA0;
    if (port_adj_x0 < 0x70) port_adj_x0 = 0x70;
    port_adj_xc = port_adj_x0 + maxw + 2;
    port_adj_xn = port_adj_xc + cw + 4;
    if (port_adj_xn < 0x100) port_adj_xn = 0x100;
    return 1;
}
/* Draws the two dots over the letters that need them. */
void port_title_dots(const short *s, int idx, int pal) {
    extern void port_lx_title_dots(int c, int idx, int pal);
    if (port_title_hide) return;
    if (s >= rl_list && s < rl_list + 256 && rl_um[s - rl_list]) port_lx_title_dots(*s, idx, pal);
    else if (s >= title_list && s < title_list + 200 && title_umlaut[s - title_list]) port_lx_title_dots(*s, idx, pal);
}
/* Adds the debug menu to the list of the title. */
void port_title_debug_list(short **ps, unsigned char **ppal) {
    short *list = title_list;
    static unsigned char pal[200];
    static const short *src;
    static const unsigned char *srcp;
    short *s = *ps;
    unsigned char *p = *ppal;
    if (s != src || p != srcp) {
        const char *words[2];
        int nw = 0;
        int n = 0, nz = 0, last = -1, k, w, np;
        if (port_title_debug) words[nw++] = "DEBUG";
        if (port_launcher_exit) {
            extern const char *port_lx_title_label(void);
            port_title_quit_index = 3 + nw;
            words[nw++] = port_lx_title_label();
        }
        while (s[n] != -3 && n < 140) {
            if (s[n]) {
                nz++;
                last = n;
            }
            n++;
        }
        np = nz - (port_lang == 5);                 /* MAIN5's list has one glyph more than palette bytes */
        memcpy(list, s, n * sizeof *s);
        memcpy(pal, p, np > 0 ? np : 0);
        if (np < nz && np > 0) pal[np] = pal[np - 1];
        k = n;
        for (int j = 0; j < nw; j++) {
            w = last + 1;
            if (w > 0x37) w = 0x37;
            for (; k < w + 6; k++) list[k] = 0;
            for (int i = 0; words[j][i]; i++) {
                int um, c = title_base((unsigned char)words[j][i], &um);
                last = k;
                title_umlaut[k] = (unsigned char)um;
                if (c == ' ') {         /* glyph 0, no palette byte (USA: ' ' - 33 was glyph -1, a stray width that
                                           sent the entry's left arrow off the screen) */
                    list[k++] = 0;
                    continue;
                }
                list[k++] = (short)(c - PORT_TITLE_GLYPH_BASE);
                pal[nz++] = 2;
            }
            { /* the carousel draws its front 16 cells flat (titleDrawMenuCarousel: angle 0xE0..0x1F), the rest in
                 perspective: the word starts 6 cells in as OPTIONS does, or earlier for a long word so it ends inside
                 (2 cells kept for the left arrow) */
                int len = (int)strlen(words[j]),
                    s0 = len > 10 ? (16 - len > 2 ? 16 - len : 2) : 6;
                port_title_angles[j] = (unsigned char)(0xE0 - 4 * w - 4 * (6 - s0));
            }
        }
        list[k++] = -3;
        list[k] = -1;
        port_title_extra = nw;
        src = s;
        srcp = p;
    }
    *ps = list;
    *ppal = pal;
}
/* loopTitleScreen: Cross / Start on entry b69.  The launcher entry: its Yes / No box opens (returns 1: the title does
 * nothing more) */
int port_title_quit_go(int b69) {
    extern void port_lx_title_open(void);
    if (b69 != port_title_quit_index || !port_title_extra) return 0;
    port_lx_title_open();
    return 1;
}
/* Starts the debug menu from the title. */
void port_title_debug_go(void) {
    if (port_civ_maps_dir) port_civ_test = 1;
    port_printf("[port] --title-debug: DEBUG chosen, the area select opens%s\n",
                port_civ_maps_dir ? " (rebuilt towns on: AREA11/16/17 section 0)" : "");
}
/* debug area select (src/displayDebugScreen.c, port/fixes.txt): place names under the AREA / SECTION numbers.
   Built-in table from include/tomba/game.h's AREAnn_SECTIONnn names and tools/port_mods.py AREA_NAMES, English or
   (--lang 5) Spanish; ASCII only (the debug font has no accents). Unknown rooms read "Section N" / "Seccion N". */
static const char *const port_dbg_area[2][20] = {
 { "Village of All Beginnings", "Forest of 100 Flowers", "Dwarf Village", "Phoenix Mountain", "Haunted Mansion",
   "Baccus Village", "Mermaid Singing Rock", "Forest of 100 Flowers 2", "Baccus Lake", "Mushroom Forest",
   "Masakari Jungle", "Lumberjack Town/Factory", "Haunted Mansion (pure)", "Pig Island", "Evil Pigs", "(unused)",
   "Stonetown/Clock Tower", "Iron Town/Iron Castle", "Civilization Village", "Civilization (pure)" },
 { "Aldea del Principio", "Bosque de 100 Flores", "Aldea de los Enanos", "Montana Fenix", "Mansion Encantada",
   "Ciudad Baco", "Roca de la Sirena", "Bosque de 100 Flores 2", "Lago Baco", "Bosque de Setas",
   "Jungla Masakari", "Lenadores/Fabrica", "Mansion (purificada)", "Isla de los Cerdos", "Cerdos Malvados", "(sin uso)",
   "Ciudad de Piedra/Reloj", "Ciudad de Hierro/Castillo", "Aldea Civilizacion", "Civilizacion (purif.)" } };
static const char *const port_dbg_sec[2][20][20] = { {
 { "Village", "Forest of All Beginnings", "Forest: hut entrance", "100 Year Old Man's Hut", "Behind the Hut", "Ol' Pond" },
 { "Forest of 100 Flowers", "Forest: right entrance", "Wobbly Wharf", "Watch Tower", "Charity Square" },
 { "Dwarf Village", "Dwarf Elder's Hut", "Underground Prison", "Underground Maze", "Million Year Old Man", "Small Strange Room" },
 { "Stormy Mountain", "Stormy Mountain 2", "Lava Caves", "Phoenix Nest", "Stormy Mtn (purified)", "Stormy Mtn 2 (purified)" },
 { "North side of Mansion", "West side of Mansion", "South side of Mansion", "East side of Mansion", "Sunny Room",
   "Thief's Room 1", "Swimming Room", "Keyhole Room", "Hiding Room", "Room of Tribulation", "Laughing Room",
   "Civilization Room", "Trap Room", "Trick Room", "Sun Torch Stand", "1000 Year Old Man", "Shadow Room",
   "Thief's Room 2", "Thief's Room 3", "Crying Room" },
 { "Baccus Village", "Central Park", "Baccus Village 2", "Central Park 2" },
 { "Beach", "Mermaid" },
 { "Forest of 100 Flowers", "Forest: right entrance", "Wobbly Wharf", "Watch Tower", "Charity Square" },
 { "Baccus Lake", "Baccus Pier", "Baccus Lake 2", "Baccus Pier 2" },
 { "Mushroom Forest", "Lake", "Mansion: clock room", "Mansion: chandelier", "Mansion: stairs down", "Mansion: stairs up", "Leaf Slider" },
 { "Masakari Jungle", "Masakari River", "Old Tree Hill", "Trick Village", "Jungle (purified)", "River (purified)",
   "Old Tree Hill (purified)", "Trick Village (purified)", "10000 Year Old Man" },
 { "Lumberjack Town", "Lumberjack Factory", "Dried Wishing Well" },
 { "North side of Mansion", "West side of Mansion", "South side of Mansion", "East side of Mansion", "Sunny Room",
   "Thief's Room 1", "Swimming Room", "Keyhole Room", "Hiding Room", "Room of Tribulation", "Laughing Room",
   "Civilization Room", "Trap Room", "Trick Room", "Sun Torch Stand", "1000 Year Old Man", "Shadow Room",
   "Thief's Room 2", "Thief's Room 3", "Crying Room" },
 { "Pig Island", "Pig Island Cave", "Pig Island Cave end" },
 { "Evil Pig area 1", "Evil Pig area 2", "Evil Pig area 3", "Evil Pig area 4", "Evil Pig area 5", "Evil Pig area 6", "Evil Pig area 7", "Evil Pig area 8" },
 { 0 },
 { "Stonetown", "Clock Tower (softlock)", "Clock Tower (crash)", "Clock Tower engines", "Clock Tower entrance", "Clock Tower halfway", "Engines (no exit)" },
 { "Iron Town", "Iron Castle entrance", "Iron Castle main room", "Iron Castle left room", "Iron Castle right room",
   "Iron Castle engine room", "Iron Castle (softlock)", "Iron Castle (softlock)", "Iron Castle (softlock)",
   "Iron Castle (crash)", "Iron Castle (softlock)", "Iron Castle (softlock)" },
 { "Civilization Village", "Y Crossing", "Witch's Hut" },
 { "Dwarf Elder's Hut", "Dwarf Elder's Hut 2", "Hidden Village" } }, {
 { "Aldea", "Bosque del Principio", "Bosque: entrada cabana", "Cabana del Anciano", "Detras de la cabana", "Estanque" },
 { "Bosque de 100 Flores", "Bosque: entrada dcha.", "Muelle tambaleante", "Torre vigia", "Plaza de la Caridad" },
 { "Aldea de los Enanos", "Cabana del jefe enano", "Prision subterranea", "Laberinto subterraneo", "Anciano millonario", "Cuarto extrano" },
 { "Montana tormentosa", "Montana tormentosa 2", "Cuevas de lava", "Nido del Fenix", "Montana (purificada)", "Montana 2 (purificada)" },
 { "Mansion: lado norte", "Mansion: lado oeste", "Mansion: lado sur", "Mansion: lado este", "Sala soleada",
   "Sala del ladron 1", "Sala de la piscina", "Sala de la cerradura", "Sala escondite", "Sala de la tribulacion", "Sala de la risa",
   "Sala de la civilizacion", "Sala trampa", "Sala del truco", "Pedestal antorcha solar", "Anciano milenario", "Sala de las sombras",
   "Sala del ladron 2", "Sala del ladron 3", "Sala del llanto" },
 { "Ciudad Baco", "Parque central", "Ciudad Baco 2", "Parque central 2" },
 { "Playa", "Sirena" },
 { "Bosque de 100 Flores", "Bosque: entrada dcha.", "Muelle tambaleante", "Torre vigia", "Plaza de la Caridad" },
 { "Lago Baco", "Embarcadero Baco", "Lago Baco 2", "Embarcadero Baco 2" },
 { "Bosque de Setas", "Lago", "Mansion: sala del reloj", "Mansion: sala lampara", "Mansion: escalera baja", "Mansion: escalera sube", "Tobogan de hojas" },
 { "Jungla Masakari", "Rio Masakari", "Colina del Arbol Viejo", "Aldea del Truco", "Jungla (purificada)", "Rio (purificado)",
   "Colina (purificada)", "Aldea Truco (purif.)", "Anciano de 10000 anos" },
 { "Pueblo de lenadores", "Fabrica de lenadores", "Pozo seco" },
 { "Mansion: lado norte", "Mansion: lado oeste", "Mansion: lado sur", "Mansion: lado este", "Sala soleada",
   "Sala del ladron 1", "Sala de la piscina", "Sala de la cerradura", "Sala escondite", "Sala de la tribulacion", "Sala de la risa",
   "Sala de la civilizacion", "Sala trampa", "Sala del truco", "Pedestal antorcha solar", "Anciano milenario", "Sala de las sombras",
   "Sala del ladron 2", "Sala del ladron 3", "Sala del llanto" },
 { "Isla de los Cerdos", "Cueva de la isla", "Fondo de la cueva" },
 { "Cerdo Malvado 1", "Cerdo Malvado 2", "Cerdo Malvado 3", "Cerdo Malvado 4", "Cerdo Malvado 5", "Cerdo Malvado 6", "Cerdo Malvado 7", "Cerdo Malvado 8" },
 { 0 },
 { "Ciudad de Piedra", "Torre reloj (bloqueo)", "Torre reloj (cuelgue)", "Torre reloj: motores", "Torre reloj: entrada", "Torre reloj: mitad", "Motores (sin salida)" },
 { "Ciudad de Hierro", "Castillo: entrada", "Castillo: sala central", "Castillo: sala izq.", "Castillo: sala dcha.",
   "Castillo: motores", "Castillo (bloqueo)", "Castillo (bloqueo)", "Castillo (bloqueo)",
   "Castillo (cuelgue)", "Castillo (bloqueo)", "Castillo (bloqueo)" },
 { "Aldea Civilizacion", "Cruce en Y", "Cabana de la bruja" },
 { "Cabana del jefe enano", "Cabana del jefe enano 2", "Aldea oculta" } } };
/* Draws the names of the area and the room in the debug area select. */
void port_debug_select_names(int area, int sec) {
    extern void fontDebugPrintf(short, short, short, char *);
    static char b[2][48];
    int es = port_lang == 5;
    const char *a = (area >= 0 && area < 20) ? port_dbg_area[es][area] : 0;
    const char *s = (area >= 0 && area < 20 && sec >= 0 && sec < 20) ? port_dbg_sec[es][area][sec] : 0;
    snprintf(b[0], sizeof b[0], "%s", a ? a : es ? "Area ?" : "Area ?");
    if (s)
        snprintf(b[1], sizeof b[1], "%s%s", s,
                 sec == 0 && port_civ_maps_dir && (area == 11 || area == 16 || area == 17) ? " [port]" : "");
    else snprintf(b[1], sizeof b[1], es ? "Seccion %d" : "Section %d", sec);
    fontDebugPrintf(32, 120, 0, b[0]);
    fontDebugPrintf(32, 128, 0, b[1]);
}
static int port_civ_map_w, port_civ_map_h;   /* rebuilt picture size in px (0: the stand-in AREA08 one) */
#define PORT_CIV_PAD_PRE (64 * 1024)
#define PORT_CIV_PAD_POST (1024 * 1024)
/* Reads a whole file. */
static void *port_civ_slurp(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    void *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    /* zeroed margins: topdownBuildMapStrip reads up to 24 rows above and 232 below the camera's tile row, which the
       retail pictures cover and a rebuilt one cut to the walkable area does not (crash walking to the bottom edge) */
    b = calloc(1, PORT_CIV_PAD_PRE + n + PORT_CIV_PAD_POST);
    if (!b || fread((char *)b + PORT_CIV_PAD_PRE, 1, n, f) != (size_t)n) {
        fclose(f);
        free(b);
        return 0;
    }
    fclose(f);
    return (char *)b + PORT_CIV_PAD_PRE;
}
/* --civ-collision: the debug pictures (map8F_cells.tim / map8F_in_cells.tim: the cell map tinted over the picture,
   red solid, orange diagonal, cyan trigger) replace the pictures. The room view (map8F_in.tim, the house interiors on
   black) is shown while Tomba is inside a house (port_civ_room_pixels, topdownRefreshMap rule in fixes.txt). */
int port_civ_collision;
static void *port_civ_tim_out, *port_civ_tim_in;
/* Name of the picture of the village's map. */
static const char *port_civ_tim_name(int in) {
    return port_civ_collision ? (in ? "map8F_in_cells.tim" : "map8F_cells.tim") : (in ? "map8F_in.tim" : "map8F.tim");
}
/* Pixels of a room of the restored village. */
unsigned long *port_civ_room_pixels(int room) {
    void *t = room ? port_civ_tim_in : port_civ_tim_out;
    if (!port_civ_test || !t) return 0;
    return (unsigned long *)((char *)t + 0x220);
}
/* Loads the maps of the restored village. */
void port_civ_maps(void) {
    extern void *port_ram_ptr(unsigned);
    char path[1024];
    void *e, *t;
    int area = *(unsigned short *)port_ram_ptr(PORT_A_GAME);
    static void *ce, *ct;
    static int carea = -1;
    if (!port_civ_maps_dir || !port_civ_on(area, *(unsigned short *)port_ram_ptr(PORT_A_GAME + 2))) return;
    if (carea != area) {
        snprintf(path, sizeof path, "%s/AREA%02d/map8E.bin", port_civ_maps_dir, area);
        e = port_civ_slurp(path);
        snprintf(path, sizeof path, "%s/AREA%02d/%s", port_civ_maps_dir, area, port_civ_tim_name(0));
        t = port_civ_slurp(path);
        if (!e || !t) {
            /* the cut town has no picture of its own: drawing it reads past nothing (topdownBuildMapStrip) */
            port_printf("[port] --civ-maps: no rebuilt map for AREA%02d in %s (map8E.bin + %s); "
                        "the cut town cannot be drawn without it, quitting "
                        "(rebuild it: tools/civ_rebuild.py, or let the launcher regenerate civ_cache)\n",
                        area, port_civ_maps_dir, port_civ_tim_name(0));
            exit(1);
        }
        ce = e;
        ct = t;
        carea = area;
        snprintf(path, sizeof path, "%s/AREA%02d/%s", port_civ_maps_dir, area, port_civ_tim_name(1));
        /* none: rooms keep the engine's hidden map */
        port_civ_tim_out = t;
        port_civ_tim_in = port_civ_slurp(path);
        port_civ_map_w = ((unsigned short *)ce)[0] * 8;
        port_civ_map_h = ((unsigned short *)ce)[1] * 8;
        port_printf("[port] --civ-maps: AREA%02d rebuilt map %dx%d px loaded from %s\n", area, port_civ_map_w,
                    port_civ_map_h, port_civ_maps_dir);
    }
    *(void **)port_ram_ptr(0x1F800390u) = ce;
    *(void **)port_ram_ptr(0x1F800394u) = ct;
}
/* topdownBuildMapStrip rule (fixes.txt): keeps the strip of a rebuilt picture inside it (rows of `stride` words,
   port_civ_map_h rows); logs the first clamp with the tile index, so a bad camera position can be traced */
unsigned long *port_civ_clamp_strip(unsigned long *base, unsigned long *s, int stride, int rows, unsigned v,
                                    unsigned w) {
    static int said;
    long lo, hi, off;
    if (!port_civ_test || !port_civ_map_h || stride <= 0) return s;
    off = (long)(s - base);
    lo = 0;
    hi = (long)stride * (port_civ_map_h - rows);
    if (hi < 0) hi = 0;
    if (off >= lo && off <= hi) return s;
    if (!said++)
        port_printf("[port] --civ-maps: map strip clamped (tile %u, width %u tiles, offset %ld words, picture %dx%d)\n",
                    v, w, off, port_civ_map_w, port_civ_map_h);
    return base + (off < lo ? lo : hi) - (off < lo ? 0 : 0);
}
/* camera limits {xmin, xmax, ymin, ymax} and start for the rebuilt picture (AREA08's rows follow xmax = W - 288,
   ymax about H - 112); spawn at the bottom exit of AREA17 (the way in from Civilization Town) */
static short port_civ_lim[4], port_civ_campos[8];
static int port_civ_spawn_set, port_civ_spawn_x, port_civ_spawn_y;
/* Place where the player starts in the restored village. */
static void port_civ_default_spawn(int *x, int *y) {
    if (port_civ_spawn_set) {
        *x = port_civ_spawn_x;
        *y = port_civ_spawn_y;
        return;
    }
    if (port_civ_maps_dir) switch (port_civ_cur_area()) {   /* just inside the exit from Civilization Town (AREA18) */
        case 17: /* above exit 0 (y > 0x23A) */
            *x = 223;
            *y = 540;
            return;
        case 11: /* west of exit 0 (x > 555, y 361..460) */
            *x = 530;
            *y = 410;
            return;
        case 16: /* east of exit 0 (x < -116, y 520..529) */
            *x = -95;
            *y = 524;
            return;
    }
    /* AREA08 s0 spawn 0 */
    *x = 60;
    *y = 468;
}
/* Limits of the camera in the restored village. */
short *port_civ_limits(short *row) {
    memcpy(port_civ_lim, row, sizeof port_civ_lim);
    port_civ_maps();   /* size of the rebuilt picture (loads the files once) */
    /* x max = W - 288; y range such that topdownBuildVisibleTileList's 9 tile rows (from ((y + 128 - 0xEF) >> 5) - 1)
       and topdownBuildMapStrip's -24 / +32 row margins stay inside the picture (no strip clamp at the edges) */
    if (port_civ_map_w) {
        int ymax = 32 * ((port_civ_map_h - 8) / 32 - 7) + 31 + 111;
        port_civ_lim[1] = port_civ_map_w - 288;
        if (port_civ_lim[2] < 175) port_civ_lim[2] = 175;
        port_civ_lim[3] = ymax < port_civ_map_h - 112 ? ymax : port_civ_map_h - 112;
        if (port_civ_lim[3] < port_civ_lim[2]) port_civ_lim[3] = port_civ_lim[2];
    }
    return port_civ_lim;
}
/* Start of the camera in the restored village. */
short *port_civ_cam(short *row) {
    int x, y;
    memcpy(port_civ_campos, row, sizeof port_civ_campos);
    /* the camera follows Tomba's world position (AREA08's camera row = its spawn row); start it there, inside the
     * limits */
    port_civ_default_spawn(&x, &y);
    if (x < port_civ_lim[0]) x = port_civ_lim[0];
    if (x > port_civ_lim[1]) x = port_civ_lim[1];
    if (y < port_civ_lim[2]) y = port_civ_lim[2];
    if (y > port_civ_lim[3]) y = port_civ_lim[3];
    port_civ_campos[0] = x;
    port_civ_campos[1] = y;
    return port_civ_campos;
}
static short port_civ_row_buf[4];
/* Start of the player in the restored village. */
short *port_civ_row(short *row) {
    int x, y;
    memcpy(port_civ_row_buf, row, sizeof port_civ_row_buf);
    port_civ_default_spawn(&x, &y);
    port_civ_row_buf[0] = x;
    port_civ_row_buf[1] = y;
    return port_civ_row_buf;
}
/* The list of characters of the restored village. */
int port_civ_list(void) {
    memcpy(port_civ_buf, port_civ_recs, sizeof port_civ_recs);
    /* each town's surviving page (file id, VRAM x 64) and its area CLUT block: Stonetown SYSTEM/A07600 (320 words) +
       AREA16/CLUT07, Iron Town SYSTEM/A08000 + AREA17/CLUT03 (AREA11: A06100 + AREA11/CLUT02, the table's default) */
    if (port_civ_cur_area() == 16) {
        port_civ_buf[0] = 182 & 0xFF;
        port_civ_buf[1] = 182 >> 8;
        port_civ_buf[12] = 320 & 0xFF;
        port_civ_buf[13] = 320 >> 8;
        port_civ_buf[40] = 1027 & 0xFF;
        port_civ_buf[41] = 1027 >> 8;
    } else if (port_civ_cur_area() == 17) {
        port_civ_buf[0] = 192 & 0xFF;
        port_civ_buf[1] = 192 >> 8;
        port_civ_buf[40] = 1046 & 0xFF;
        port_civ_buf[41] = 1046 >> 8;
    }
    if (port_verbose)
        port_printf("[port] --civ-test: AREA%02d s0 loads AREA08 s0's map, sprites and I0NFO2\n", port_civ_cur_area());
    return (int)(long)port_civ_buf;
}
/* --civ-route / --civ-town: rewrite a field of the MAIN0 exit records (D_80079A48 area, PAL Rev 1 address) every
   second; Rev 0 keeps the same records 0x514 bytes lower */
static void port_civ_exit_poke(unsigned addr, int val) {
    extern void port_poke_add_every(const char *, int);
    char b[48];
    snprintf(b, sizeof b, "50:%X:%X", addr - (PORT_VERSION_REV0 ? 0x514u : 0u), val);
    port_poke_add_every(b, 1);
}
int port_noclip; /* --noclip: research only; I0NFO3 tunnels (AREA02 s3): no walls, gates, pushes, slide zones, triggers,
                    exits */
int port_cut_content; /* --cut-content[=LIST]: opt-in cut content (port/fixes.txt), a bit per item: 1 boatman (AREA00
                         extra lines), 2 letter (AREA03 sign), 4 board (AREA05 notice board + extra save points), 8
                         berries (silver / golden), 16 bubble (big "?"), 32 titles (event titles PAL left empty), 64
                         funga (AREA10 s2: the unused Funga stage behind the palisade gate); --cut-content alone = all
                         (0xFF) */
int port_cut_content_parse(const char *list) {
    static const struct { const char *name; int bit; } items[] = {{"boatman", 1}, {"letter", 2}, {"board", 4}, {"berries", 8}, {"bubble", 16}, {"titles", 32}, {"funga", 64}, {"all", 0xFF}};
    int mask = 0;
    const char *p = list;
    while (*p) {
        const char *e = p;
        size_t i, n;
        int hit = 0;
        while (*e && *e != ',') e++;
        n = (size_t)(e - p);
        for (i = 0; i < sizeof items / sizeof items[0]; i++)
            if (n == strlen(items[i].name) && !strncmp(p, items[i].name, n)) {
                mask |= items[i].bit;
                hit = 1;
            }
        if (!hit && n)
            port_printf("[port] --cut-content: unknown item '%.*s' (boatman, letter, board, berries, bubble, titles, "
                        "funga, all)\n",
                        (int)n, p);
        p = *e ? e + 1 : e;
    }
    return mask;
}
int port_cc_boatman = 3;  /* AREA00 boatman: extra lines (7,3..5) still to show */
/* --cut-content berries: objects spawnItemFromEntry made (table drops) that initItemObject has not set up yet */
static void *port_cc_drops[16];
static unsigned port_cc_drop_n, port_cc_rng = 0x7a3b1c9u;
/* Notes that an object leaves the restored item. */
void port_cc_drop_mark(void *o) {
    if (port_cut_content & 8) port_cc_drops[port_cc_drop_n++ & 15] = o;
}
/* Checks if an object leaves the restored item, and forgets it. */
int port_cc_drop_take(void *o) {
    int i;
    for (i = 0; i < 16; i++)
        if (port_cc_drops[i] == o) {
            port_cc_drops[i] = 0;
            return port_cut_content & 8;
        }
    return 0;
}
/* fruit drop colour: 1/32 gold (b0c 3), 4/32 = 1/8 silver (b0c 2), else plain (0); own LCG, game RNG untouched */
int port_cc_berry_roll(void) {
    unsigned r;
    port_cc_rng = port_cc_rng * 1103515245u + 12345u;
    r = (port_cc_rng >> 16) & 31;
    if (r == 0) {
        if (port_verbose) port_printf("[port] --cut-content: golden berry\n");
        return 3;
    }
    if (r <= 4) {
        if (port_verbose) port_printf("[port] --cut-content: silver berry\n");
        return 2;
    }
    return 0;
}
/* --cut-content signs (port/fixes.txt 2b, updateL4Type1AObject). A sign object: type 0x1A, subtype = row of the MAIN0
   sign table D_80079EBC (text group, line), x/y/z whole parts at +0x12/+0x16/+0x1a. Port-made signs use subtypes
   0x40+i (no table row): port_cc_sign_text gives them their (group, line) from port_cc_saves[i]. */
struct port_cc_save {
    short area, section, anchor, dx, dy, k, line;
    const char *what;
};
static const struct port_cc_save port_cc_saves[] = {
    /* AREA06 s1 (Dirt Motocross finish beach): MFNT060 (1,0) "The Mermaid's Singing Rock / Save DATA?", which no
       sign shows; the race man's (1,1) says the finish line is near the rock. 48 px left of the record board
       (subtype 36). */
    { 6, 1, 36, -48, 0, 1, 0, "AREA06 Mermaid's Singing Rock save" },
    { -1, 0, 0, 0, 0, 0, 0, 0 },
};
static void *port_cc_chain_obj;
static unsigned short port_cc_chain_k, port_cc_chain_l;
/* Creates an object of the restored content. */
static void port_cc_spawn(unsigned char *o, int sub, int dx, int dy, int dz, const char *what) {
    extern char *allocObjectLayer4(void);
    unsigned char *n = (unsigned char *)allocObjectLayer4();
    int i;
    if (!n) return;
    for (i = 0; i < 0x20; i++) n[i] = o[i];
    n[3] = sub;
    n[4] = 0;
    n[0x2e] = o[0x2e];
    n[0x6b] = o[0x6b];
    *(int *)(n + 0xa0) = *(int *)(o + 0xa0);
    n[0xa4] = o[0xa4];
    *(short *)(n + 0x12) += dx;
    *(short *)(n + 0x16) += dy;
    *(short *)(n + 0x1a) += dz;
    if (port_verbose)
        port_printf("[port] --cut-content: %s sign spawned at %d,%d,%d\n", what, *(short *)(n + 0x12),
                    *(short *)(n + 0x16), *(short *)(n + 0x1a));
}
/* Restored content: changes the signs of a room. */
void port_cc_sign(void *obj, int area, int section) {
    unsigned char *o = obj;
    int i;
    if (port_verbose > 1)
        port_printf("[port] --cut-content: sign AREA%02d s%d subtype %d at %d,%d,%d\n", area, section, o[3],
                    *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
    if (area == 5 && (o[3] == 19 || o[3] == 20) && *(short *)(o + 0x16) == -144 && *(short *)(o + 0x1a) == 90) {
        /* AREA05 s1 notice board: its sign is at depth 90 and the ledge it stands on is walked at depth 144, out of
           the sign's reach (|dz| 54 > 45).  Moved to depth 117, so Tomba reads it standing by the board, on the ledge
           (up to 2026-11-17 it was moved down to the ground under the board and read from the lower lane: "it is read
           from below instead of from above", the user) */
        *(short *)(o + 0x1a) = 117;
        if (port_verbose)
            port_printf("[port] --cut-content: AREA05 notice board (subtype %d) at %d,%d moved to depth 117\n", o[3],
                        *(short *)(o + 0x12), *(short *)(o + 0x16));
        return;
    }
    for (i = 0; port_cc_saves[i].area >= 0; i++) {
        const struct port_cc_save *s = &port_cc_saves[i];
        if (s->area == area && s->section == section && s->anchor == o[3])
            port_cc_spawn(o, 0x40 + i, s->dx, s->dy, 0, s->what);
    }
}
/* Restored content: chooses the text of a sign. */
void port_cc_sign_text(void *obj, int area, int bceed, int ev49, unsigned short *text, unsigned short *opt) {
    unsigned char *o = obj;
    if (!(port_cut_content & 4)) return;
    if (o[3] >= 0x40) {
        *text = port_cc_saves[o[3] - 0x40].k;
        *opt = port_cc_saves[o[3] - 0x40].line;
        return;
    }
    if (area == 5 && o[3] == 20 && bceed == 2 && ev49 == 0) {
        /* the baby mouse is back and the pump notice was never read: CONGRATULATIONS (1,6) first, then (1,7) */
        *text = 1;
        *opt = 6;
        port_cc_chain_obj = obj;
        port_cc_chain_k = 1;
        port_cc_chain_l = 7;
    }
}
/* Restored content: shows the next message of a sign. */
void *port_cc_sign_next(void *obj) {
    extern void *showMessageBox(short, short, int, int);
    if (!(port_cut_content & 4) || obj != port_cc_chain_obj) return 0;
    port_cc_chain_obj = 0;
    {
        void *m = showMessageBox(port_cc_chain_k, port_cc_chain_l, 0xa0, 0x8c);
        if (port_verbose)
            port_printf("[port] --cut-content: notice board continues with (%d,%d) box %p\n", port_cc_chain_k,
                        port_cc_chain_l, m);
        return m;
    }
}
#ifdef __ANDROID__
/* Android: libtombi.so is a shared library loaded by the small libmain.so (port2/android/loader.c: SDL_main reserves
   the low address range, android_dlopen_ext()s this library into it and calls port_main with the PC flags) */
#define main port_main
#elif defined(__3DS__)
/* Nintendo 3DS: port2/n3ds/main_3ds.c is the entry point (the SD card's paths, the log file) and calls this */
#define main port_main
#endif
/* Start of the port: reads the options, loads the game and runs it. */
int main(int argc, char **argv) {
    extern void port_pad_script(const char *), port_poke_add(const char *), port_poke_add_every(const char *, int),
        port_menu_add(const char *), port_title_add(const char *), port_dump_ram_add(const char *);
    extern const char *port_audio_path, *port_save_dir;
    extern int port_skip_movies, port_show_fps, port_stall_frame, port_stall_ms;
    int headless = 0, test_null = 0;
#ifdef _WIN32
    {   /* started by the Steam hook: Steam's overlay before SDL's window, the port's own line to Steam
           (runtime/host_win32.c, runtime/steam_win32.c; nothing without their environment variables) */
        extern void port_steam_overlay(void), port_steam_client(void);
        int scenes = 0;   /* (the scene pictures' run, runtime/ach_scenes.c: no Steam) */
        for (int i = 1; i < argc; i++) scenes |= !strcmp(argv[i], "--ach-scenes-make");
        if (!scenes) {
            port_steam_overlay();
            port_steam_client();
        }
    }
#endif
    port_window = 1;
    int picture = -1;                      /* --picture ntsc|pal (default: pal; ntsc is experimental) */
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i],
                   *v = i + 1 < argc ? argv[i + 1] : 0;
        if (!strcmp(a, "--disc") && v) port_disc_path = argv[++i];
        else if (!strcmp(a, "--data") && v) port_data_dir = argv[++i];
        else if (!strcmp(a, "--no-translation-file")) port_no_translation_file = 1;
        else if (!strcmp(a, "--text-patch") && v) {
            if (port_text_patch_n < 8) port_text_patches[port_text_patch_n++] = argv[i + 1];
            i++;
        } else if (!strcmp(a, "--patch-dir") && v)
            port_patch_dir = argv[++i];
        else if (!strcmp(a, "--cut-content")) port_cut_content = 0xFF;
        else if (!strncmp(a, "--cut-content=", 14))
            port_cut_content = port_cut_content_parse(a + 14); /* a comma list of items */
        else if (!strcmp(a, "--noclip")) port_noclip = 1;
        else if (!strcmp(a, "--civ-test")) port_civ_test = 1;
        else if (!strcmp(a, "--log-anim")) {
            /* runtime/animlog.c: animation-script pointers and drawn frames, optional summary FILE */
            extern int port_log_anim;
            extern const char *port_log_anim_path;
            port_log_anim = 1;
            if (v && *v != '-') port_log_anim_path = argv[++i];
        } else if (!strcmp(a, "--log-anim-force") && v) {
            /* runtime/animlog.c: cycle mode/step of objects CAT:TYPE,... */
            extern int port_log_anim;
            extern void port_log_anim_force(const char *);
            port_log_anim = 1;
            port_log_anim_force(argv[++i]);
        } else if (!strcmp(a, "--crawler-patrol"))
            port_crawler_patrol = 1; /* port/fixes.txt: the unused segmentedCrawlerWander route */
        else if (port_fuzzy_arg(a))
            ; /* runtime/fuzzy_mods.c: the FuzzynessUK mods' switches */
        else if (!strcmp(a, "--no-save-heal"))
            port_no_save_heal = 1; /* port/fixes.txt: no vitality refill when a save is loaded */
        /* runtime/mcprop.c: retail 8-px place names */
        else if (!strcmp(a, "--memcard-mono")) {
            extern int port_mc_prop;
            port_mc_prop = 0;
        } else if (!strcmp(a, "--memcard-prop")) {
            /* runtime/mcprop.c: proportional place names on the save list [GAP[,SPACE]] */
            extern int port_mc_prop, port_mc_prop_gap, port_mc_prop_space;
            port_mc_prop = 1;
            if (v && *v >= '0' && *v <= '9') sscanf(argv[++i], "%d,%d", &port_mc_prop_gap, &port_mc_prop_space);
        }
        /* runtime/panel.c */
        else if (!strcmp(a, "--log-events")) {
            extern int port_log_events;
            port_log_events = 1;
        }
        /* runtime/debugmenu.c */
        else if (!strcmp(a, "--debug-menu")) {
            extern int port_debug_menu;
            port_debug_menu = 1;
        }
        /* runtime/ws_backdrop.c: default = the approved rooms, on = every room (previews too), mirror = AREA02 s5's
           first preview */
        else if (!strcmp(a, "--ws-backdrop") && v) {
            extern int port_ws_backdrop_on;
            const char *m = argv[++i];
            port_ws_backdrop_on = !strcmp(m, "on") ? 3 : !strcmp(m, "mirror") ? 2 : !strcmp(m, "approved") ? 1 : 0;
        }
        /* exactly these rooms: A:S,A:S,... (decimal) or all */
        else if (!strcmp(a, "--ws-backdrop-rooms") && v) {
            extern const char *port_ws_backdrop_rooms;
            port_ws_backdrop_rooms = argv[++i];
        }
        /* runtime/ws_cache.c: the picture strips made once per room, kept in memory and in ws_cache/ (on, default), in
           memory only (mem), or made on every visit (off) */
        else if (!strcmp(a, "--ws-cache") && v) {
            extern int port_ws_cache;
            const char *m = argv[++i];
            port_ws_cache = !strcmp(m, "off") ? 0 : !strcmp(m, "mem") ? 1 : 2;
        } else if (!strcmp(a, "--no-ws-cache")) {
            extern int port_ws_cache;
            port_ws_cache = 0;
        } else if (!strcmp(a, "--ws-as-gl")) {   /* strips (and their ws_cache keys) as --renderer gl makes them */
            extern int port_ws_as_gl;
            port_ws_as_gl = 1;
        }
        /* runtime/ws_room3d.c: default = the approved rooms, on = every room of its table */
        else if (!strcmp(a, "--ws-room3d") && v) {
            extern int port_ws_room3d_on;
            const char *m = argv[++i];
            port_ws_room3d_on = !strcmp(m, "on") ? 3 : !strcmp(m, "off") ? 0 : 1;
        }
        /* exactly these rooms: A:S,A:S,... (decimal) or all */
        else if (!strcmp(a, "--ws-room3d-rooms") && v) {
            extern const char *port_ws_room3d_rooms;
            port_ws_room3d_rooms = argv[++i];
        }
        /* runtime/ws_pigs.c: the Evil Pig rooms past their model's ends; on = previews too */
        else if (!strcmp(a, "--ws-pigs") && v) {
            extern int port_ws_pigs_on;
            const char *m = argv[++i];
            port_ws_pigs_on = !strcmp(m, "on") ? 3 : !strcmp(m, "off") ? 0 : 1;
        }
        /* runtime/ws_trick.c: Trick Village's left end carried on; on = previews too */
        else if (!strcmp(a, "--ws-trick") && v) {
            extern int port_ws_trick_on;
            const char *m = argv[++i];
            port_ws_trick_on = !strcmp(m, "on") ? 3 : !strcmp(m, "off") ? 0 : 1;
        }
        /* exactly these rooms: A:S,A:S,... (decimal) or all */
        else if (!strcmp(a, "--ws-trick-rooms") && v) {
            extern const char *port_ws_trick_rooms;
            port_ws_trick_rooms = argv[++i];
        }
        /* exactly these rooms: A:S,A:S,... (decimal) or all */
        else if (!strcmp(a, "--ws-pigs-rooms") && v) {
            extern const char *port_ws_pigs_rooms;
            port_ws_pigs_rooms = argv[++i];
        }
        /* runtime/ws_topdown_gen.inc: top-down map margins; default = the approved rooms, on = previews too */
        else if (!strcmp(a, "--ws-topdown-gen") && v) {
            extern int port_ws_topdown_gen;
            const char *m = argv[++i];
            port_ws_topdown_gen = !strcmp(m, "on") ? 3 : !strcmp(m, "off") ? 0 : 1;
        }
        /* runtime/ws_exits.c */
        else if (!strcmp(a, "--ws-exits") && v) {
            extern int port_ws_exits;
            port_ws_exits = strcmp(argv[++i], "off") != 0;
        }
        /* runtime/ws_edge.c */
        else if (!strcmp(a, "--ws-edge") && v) {
            extern int port_ws_edge;
            const char *m = argv[++i];
            port_ws_edge = !strcmp(m, "off") ? 0 : !strcmp(m, "all") ? 2 : 1;
        }
        /* runtime/panel_hud.c */
        else if (!strcmp(a, "--hud-bottom")) {
            extern int port_hud_bottom;
            port_hud_bottom = 1;
        }
        /* runtime/panel.c */
        else if (!strcmp(a, "--second-screen")) {
            extern int port_panel_on, port_panel_window;
            port_panel_on = port_panel_window = 1;
        } else if (!strcmp(a, "--dump-panel") && v) {
            extern int port_panel_on;
            extern const char *port_panel_dump_dir;
            port_panel_on = 1;
            port_panel_dump_dir = argv[++i];
        } else if (!strcmp(a, "--panel-input") && v) {
            extern void port_panel_input_script(const char *);
            port_panel_input_script(argv[++i]);
        } else if (!strcmp(a, "--panel-size") && v) {
            extern void port_panel_size(int, int);
            int w = 0, h = 0;
            sscanf(argv[++i], "%dx%d", &w, &h);
            port_panel_size(w, h);
        } else if (!strcmp(a, "--title-debug"))
            port_title_debug = 1; /* title carousel DEBUG entry: the area select */
        /* bold 8 x 10 letters on the button prompts (shims/prompts.c) */
        else if (!strcmp(a, "--prompt-big")) {
            extern int port_prompt_big;
            port_prompt_big = i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '6' && !argv[i + 1][1] ?
                    atoi(argv[++i]) : 1;
        }
        /* the movies' inverse transform by a fast factorisation (shims/mdec.c) */
        else if (!strcmp(a, "--mdec-fast")) {
            extern int port_mdec_fast;
            port_mdec_fast = 1;
        } else if (!strcmp(a, "--audio-main"))
            port_audio_main = 1; /* 3DS: no mixer thread on the second core (runtime/sdl.c) */
        /* the second-screen panel without its map tab (runtime/panel.c) */
        else if (!strcmp(a, "--panel-no-map")) {
            extern int port_panel_no_map;
            port_panel_no_map = 1;
        } else if (!strcmp(a, "--launcher-exit"))
            port_launcher_exit = 1; /* QUIT entries (title, pause menu): back to the launcher */
        else if (!strcmp(a, "--civ-route")) {
            /* opt-in cut route (port only): the Civilization Town hub (AREA18 s1) exits 0/1/2 lead into the cut
               section 0 of AREA11 / AREA17 / AREA16 instead of 11:1 / 17:1 / 16:4, and Stonetown's top exit
               (AREA16 s0 exit 2, to the cut 16:1) continues to 16:4; the other town exits already lead on to 11:1
               and 17:1 and back to 18:1. Exit records D_80079A48 {x, y, kind, area, section, spawn}, rewritten every
               second (MAIN0 data). Needs --civ-maps. */
            port_civ_test = 1;
            port_civ_exit_poke(0x800799E6u, 0);
            port_civ_exit_poke(0x800799EEu, 0);
            port_civ_exit_poke(0x800799F6u, 0);
            port_civ_exit_poke(0x80079906u, 4);
        }
        else if (!strcmp(a, "--civ-town") && v) {   /* --civ-test + the debug area select opened on AREA N s0 */
            char b[48];
            int n = atoi(argv[++i]);
            if (n != 11 && n != 16 && n != 17) return usage(argv[0]);
            port_civ_test = 1;
            port_poke_add("900:1F8001B4:1");
            snprintf(b, sizeof b, "1250:%X:%X:2", PORT_A_GAME, n);
            port_poke_add(b);
            snprintf(b, sizeof b, "1250:%X:0:2", PORT_A_GAME + 2);
            port_poke_add(b);
            port_pad_script("1000:start,1300:circle:3");
            /* Stonetown's top exit (AREA16 s0 exit 2) leads to the cut 16:1, which has no data (the game hangs in the
               load): send it on to 16:4 as --civ-route does */
            port_civ_exit_poke(0x80079906u, 4);
            port_printf("[port] --civ-town %d: the debug area select opens by itself and enters the rebuilt town at "
                        "about frame 1300 (~26 s); don't press anything until then\n",
                        n);
        }
        else if (!strcmp(a, "--civ-wfm") && v) port_civ_wfm_path = argv[++i];
        else if (!strcmp(a, "--civ-line") && v) port_civ_line = atoi(argv[++i]);
        else if (!strcmp(a, "--civ-maps") && v) {
            port_civ_maps_dir = argv[++i];
            port_printf("[port] --civ-maps %s\n", port_civ_maps_dir);
        } else if (!strcmp(a, "--civ-collision"))
            port_civ_collision = 1;
        else if (!strcmp(a, "--show-collision")) {
            extern int port_show_collision;
            port_show_collision = 1;
        } else if (!strcmp(a, "--civ-spawn") && v) {
            port_civ_spawn_set = sscanf(argv[++i], "%d,%d", &port_civ_spawn_x, &port_civ_spawn_y) == 2;
        } else if (!strcmp(a, "--lang") && v) {
            port_lang = atoi(argv[++i]);
            if (port_lang < 0 || port_lang > 8) return usage(argv[0]);
        } else if (!strcmp(a, "--frames") && v)
            port_max_frames = atoi(argv[++i]);
        else if (!strcmp(a, "--headless")) headless = 1;
        else if (!strcmp(a, "--window")) headless = 0;
        else if (!strcmp(a, "--scale") && v) port_window_scale = atoi(argv[++i]);
        else if (!strcmp(a, "--fit")) {
            extern int port_window_fill;
            port_window_fill = 1;
        } else if (!strcmp(a, "--vsync") && v) {      /* on (default) / off: the presents do not wait for the display */
            extern int port_no_vsync;
            port_no_vsync = !strcmp(argv[++i], "off");
        } else if (!strcmp(a, "--fps60")) {
            extern int port_hfr_fps;
            port_hfr_fps = -1;
        } else if (!strcmp(a, "--fps") && v) {
            extern int port_hfr_fps;
            const char *f = argv[++i];
            port_hfr_fps = !strcmp(f, "auto") ? -1 : !strcmp(f, "unlimited") ? -2 : !strcmp(f, "off") ? 0 : atoi(f);
            if (port_hfr_fps > 0 && port_hfr_fps <= 50) port_hfr_fps = 0; /* (the game's own rate: nothing to add) */
            if (port_hfr_fps > 1000) port_hfr_fps = 1000;
        } else if (!strcmp(a, "--dump-presents") && v) {
            extern const char *port_hfr_dump_dir;
            extern int port_hfr_dump_from, port_hfr_dump_to;
            static char dbuf[512];
            snprintf(dbuf, sizeof dbuf, "%s", argv[++i]);
            char *c = strrchr(dbuf, ':');
            if (c && c > dbuf && strchr(dbuf, ':') != c) {           /* DIR:FROM:TO */
                *c = 0;
                port_hfr_dump_to = atoi(c + 1);
                c = strrchr(dbuf, ':');
                *c = 0;
                port_hfr_dump_from = atoi(c + 1);
            }
            port_hfr_dump_dir = dbuf;
        } else if (!strcmp(a, "--crt") && v) {   /* docs/PORT.md "Graphics options" (OpenGL) */
            extern int port_crt;
            const char *m = argv[++i];
            port_crt = !strcmp(m, "scanlines") ? 1 : !strcmp(m, "aperture") ? 2 : !strcmp(m, "tv") ? 3 : atoi(m);
            if (port_crt < 0 || port_crt > 3) port_crt = 0;
        } else if (!strcmp(a, "--aa") && v) {
            extern int port_aa;
            const char *m = argv[++i];
            port_aa = !strcmp(m, "fxaa") ? 1 : !strcmp(m, "ssaa") ? 2 : 0;
        } else if (!strcmp(a, "--texture-filter") && v) {
            extern int port_tex_filter;
            const char *m = argv[++i];
            port_tex_filter = !strcmp(m, "bilinear") || !strcmp(m, "all") ? 1 : !strcmp(m, "3d") ? 2 : 0;
        } else if (!strcmp(a, "--shader") && v) {   /* docs/PORT.md "RetroArch shaders" (OpenGL) */
            extern const char *port_shader_path;
            port_shader_path = argv[++i];
            if (!*port_shader_path || !strcmp(port_shader_path, "off")) port_shader_path = 0;
        } else if (!strcmp(a, "--shader-preview") && v) {   /* (the launchers' previews; exits) */
            extern const char *port_shader_preview;
            port_shader_preview = argv[++i];
        } else if (!strcmp(a, "--shader-param") && v) {
            extern char port_shader_params[32][96];
            extern int port_n_shader_params;
            const char *kv = argv[++i];
            if (port_n_shader_params < 32 && strlen(kv) < 96) strcpy(port_shader_params[port_n_shader_params++], kv);
        } else if (!strcmp(a, "--dump-window") && v) {
            extern const char *port_dump_window_dir;
            port_dump_window_dir = argv[++i];
        } else if (!strcmp(a, "--internal-res") && v) {
            extern int port_internal_res;
            port_internal_res = atoi(argv[++i]);
            if (port_internal_res < 1) port_internal_res = 1;
            if (port_internal_res > 8) port_internal_res = 8;   /* gpu_backend.h PORT_MAX_INTERNAL_RES */
        } else if (!strcmp(a, "--renderer") && v) {
            extern int port_renderer;
            i++;
            if (!strcmp(argv[i], "gl") || !strcmp(argv[i], "opengl")) port_renderer = 1;
            else if (!strcmp(argv[i], "soft") || !strcmp(argv[i], "software")) port_renderer = 0;
            else if (!strcmp(argv[i], "pica")) port_renderer = 2;    /* shims/gpu_pica.c: the 3DS renderer's model */
            else return usage(argv[0]);
        } else if (!strcmp(a, "--realtime"))
            port_realtime = 1;
        else if (!strcmp(a, "--fullscreen")) port_window_fullscreen = 1;
        else if (!strcmp(a, "--aspect") && v) {
            extern int port_widescreen;
            const char *as = argv[++i];
            port_window_square = !strcmp(as, "square");
            port_ws_auto = 0;
            if (!strcmp(as, "4:3") || port_window_square) port_widescreen = 0;
            if (!strcmp(as, "16:9"))
                port_widescreen = 53;
            else if (!strcmp(as, "21:9"))
                port_widescreen = 120;
            else if (!strcmp(as, "32:9"))
                port_widescreen = 267;
            else if (!strcmp(as, "auto")) port_ws_auto = 1;
        } else if (!strcmp(a, "--pixels") && v) {   /* tv | square: the pixels of the wide frame (port_ws_pad_for) */
            port_pixels_square = !strcmp(argv[++i], "square");
        } else if (!strcmp(a, "--widescreen")) {
            /* docs/PORT.md "Widescreen": 16:9, 21:9, 32:9 or auto */
            extern int port_widescreen;
            port_widescreen = 53;
            port_ws_auto = 0;
            if (v && (!strcmp(v, "16:9") || !strcmp(v, "21:9") || !strcmp(v, "32:9") || !strcmp(v, "auto") ||
                      !strcmp(v, "5:3"))) {
                const char *ws = argv[++i];
                if (!strcmp(ws, "21:9"))
                    port_widescreen = 120;
                else if (!strcmp(ws, "5:3"))
                    port_widescreen = 40; /* (400 columns: the 3DS's top screen) */
                else if (!strcmp(ws, "32:9"))
                    port_widescreen = 267;
                else if (!strcmp(ws, "auto"))
                    port_ws_auto = 1;
            }
        } else if (!strcmp(a, "--zoom-out") && v) {
            /* (docs/PORT.md "Zoom out"): ROWS more picture above the frame (and BELOW under it), the
               frame wider in proportion, so the camera looks further away on the same screen */
            extern int port_zoom_top, port_zoom_bot;
            int t = 0, b = 0;
            if (sscanf(argv[++i], "%d:%d", &t, &b) < 1) return usage(argv[0]);
            port_zoom_top = t < 0 ? 0 : t > 128 ? 128 : t;
            port_zoom_bot = b < 0 ? 0 : b > 128 ? 128 : b;
        } else if (!strcmp(a, "--zoom-start") && v) {
            /* off: --zoom-out set up but not shown until the zoom action (L2 by default, shims/pad.c) turns it on */
            extern int port_zoom_user_off;
            port_zoom_user_off = !strcmp(argv[++i], "off");
        } else if (!strcmp(a, "--rewind-mb") && v) {
            /* the rewind action's history (runtime/rewind.c), in MB; 0 = no rewind (no state is taken) */
            port_rewind_mb = atoi(argv[++i]);
            if (port_rewind_mb > 1024) port_rewind_mb = 1024;
        } else if (!strcmp(a, "--display-size") && v) { /* testing --widescreen auto: pretend the display is W x H */
            if (sscanf(argv[++i], "%dx%d", &port_ws_disp_w, &port_ws_disp_h) != 2) return usage(argv[0]);
        } else if (!strcmp(a, "--keys") && v)
            port_window_keys(argv[++i]);
        else if (!strcmp(a, "--pad-map") && v) port_window_pad_map(argv[++i]);
        else if (!strcmp(a, "--show-fps")) {
            extern int port_fps_on_screen;
            port_fps_on_screen = 1;
            port_show_fps = port_show_fps ? port_show_fps : 1;
            if (v && (*v == '1' || *v == '2') && !v[1]) port_show_fps = atoi(argv[++i]);
        }
        /* the log lines only, no counter on screen */
        else if (!strcmp(a, "--log-fps")) {
            port_show_fps = 1;
            if (v && (*v == '1' || *v == '2') && !v[1]) port_show_fps = atoi(argv[++i]);
        } else if (!strcmp(a, "--patch-tex") && v) {
            extern const char *port_patch_tex_path, *port_patch_tex_paths[];
            extern int port_patch_tex_count;
            port_patch_tex_path = argv[++i];
            if (port_patch_tex_count < 4) port_patch_tex_paths[port_patch_tex_count++] = port_patch_tex_path;
        } else if (!strcmp(a, "--early-title") && v) {
            extern const char *port_early_title_dir;
            port_early_title_dir = argv[++i];
        }
        /* Tombi! 2's 3D Tomba from the player's Tombi! 2 disc (runtime/tomba3d.c) */
        else if (!strcmp(a, "--tomba3d") && v) {
            extern const char *port_tomba3d_path;
            port_tomba3d_path = argv[++i];
        }
        /* and its pigs (runtime/pigs3d.c) */
        else if (!strcmp(a, "--pigs3d") && v) {
            extern const char *port_pigs3d_path;
            port_pigs3d_path = argv[++i];
        }
        /* and its Kokka bird (runtime/birds3d.c) */
        else if (!strcmp(a, "--birds3d") && v) {
            extern const char *port_birds3d_path;
            port_birds3d_path = argv[++i];
        }
        /* --cut-content: the JP demo's top-down Charity Wings glide (runtime/wings.c) */
        else if (!strcmp(a, "--wings-glide") && v) {
            extern const char *port_wings_dir;
            port_wings_dir = argv[++i];
        }
        /* its feather page, from the PrePre Vol. 9 extraction */
        else if (!strcmp(a, "--wings-pre9") && v) {
            extern const char *port_wings_pre9_dir;
            port_wings_pre9_dir = argv[++i];
        }
        /* experimental: "Tombi! Rewilded" / "Tomba! Rewilded" as the title's logo (runtime/rewilded.c) */
        else if (!strcmp(a, "--rewilded-logo")) {
            extern int port_rewilded_on;
            port_rewilded_on = 1;
        }
        /* widescreen: wide title background (runtime/titlebg.c) */
        else if (!strcmp(a, "--title-bg") && v) {
            extern const char *port_title_bg_path;
            extern int port_title_bg_auto;
            if (!strcmp(v, "off")) port_title_bg_auto = 0, i++;      /* no generated margins either */
            else port_title_bg_path = argv[++i];
        } else if (!strcmp(a, "--test-null"))
            test_null = 1;
        else if (!strcmp(a, "--hz") && v) {
            port_hz = atoi(argv[++i]);
            if (port_hz != 50 && port_hz != 60) return usage(argv[0]);
        } else if (!strcmp(a, "--picture") && v) { /* ntsc: the US 320x224 picture; pal: 320x256 */
            if (!strcmp(v, "ntsc"))
                picture = 1;
            else if (!strcmp(v, "pal"))
                picture = 0;
            else
                return usage(argv[0]);
            i++;
        } else if (!strcmp(a, "--stall") && v) {
            port_stall_frame = atoi(argv[++i]);
            const char *s = strchr(argv[i], ':');
            if (s) port_stall_ms = atoi(s + 1);
        } else if (!strcmp(a, "--pad-script") && v)
            port_pad_script(argv[++i]);
        else if (!strcmp(a, "--dump-frames") && v) port_dump_dir = argv[++i];
        else if (!strcmp(a, "--dump-every") && v) port_dump_every = atoi(argv[++i]);
        else if (!strcmp(a, "--dump-from") && v) {
            extern int port_dump_from;
            port_dump_from = atoi(argv[++i]);
        } else if (!strcmp(a, "--dump-vram"))
            port_dump_vram = 1;
        else if ((!strcmp(a, "--dump-textures") || !strcmp(a, "--texture-pack")) && v) {   /* shims/texpack.c */
            extern const char *port_texdump_dir, *port_texpack_dir;
            extern int port_texpack_on;
            extern void port_texpack_stop(void);
            if (a[2] == 'd')
                port_texdump_dir = argv[++i];
            else
                port_texpack_dir = argv[++i];
            if (!port_texpack_on) atexit(port_texpack_stop);
            port_texpack_on = 1;
        } else if (!strcmp(a, "--dump-draws") && v) {
            extern const char *port_drawdump_path;
            port_drawdump_path = argv[++i];
        } else if (!strcmp(a, "--log-pop") && v) {
            extern const char *port_poplog_path;
            port_poplog_path = argv[++i];
        } else if (!strcmp(a, "--sweep-x") && v) {
            extern void port_sweep_add(const char *);
            port_sweep_add(argv[++i]);
        } else if (!strcmp(a, "--sweep-fly") && v) {
            extern void port_sweep_fly(int);
            port_sweep_fly(atoi(argv[++i]));
        } else if (!strcmp(a, "--dump-ram") && v)
            port_dump_ram_add(argv[++i]);
        else if (!strcmp(a, "--dump-audio") && v) port_audio_path = argv[++i];
        else if (!strcmp(a, "--gfx-es")) port_gfx_es = 1;
        else if (!strcmp(a, "--no-gfx-es")) port_gfx_es = 0;
        else if (!strcmp(a, "--achievements") || !strcmp(a, "--no-achievements")) {
            extern int port_ach_off;
            port_ach_off = a[2] == 'n';   /* runtime/achievements.c */
        }
        else if (!strcmp(a, "--gfx-loc")) port_gfx_loc = 1;
        else if (!strcmp(a, "--gfx-recipe") && v) port_gfx_recipe = argv[++i];
        else if (!strcmp(a, "--music-pak") && v) {   /* shims/sound_remaster.inc: Tomba! Special Edition's assets/ost.pak */
            extern const char *port_music_pak;
            port_music_pak = argv[++i];
        }
        else if (!strcmp(a, "--ach-lang") && v) {   /* runtime/achievements.c: the pop-up's language (testing languages) */
            extern char port_ach_lang[8];
            snprintf(port_ach_lang, sizeof port_ach_lang, "%s", argv[++i]);
        }
        else if (!strcmp(a, "--no-achievement-popup")) {   /* runtime/ach_toast.c: no pop-up of our own */
            extern int port_toast_off;
            port_toast_off = 1;
        }
        else if (!strcmp(a, "--ach-icons-dump") && v) {   /* runtime/ach_icons.c: the achievements' pictures (tests) */
            extern int port_ach_icons_dump_set(const char *);
            port_ach_icons_dump_set(argv[++i]);
        }
        else if (!strcmp(a, "--ach-scenes-make")) {   /* runtime/ach_scenes.c: the scene pictures, then exit */
            extern void port_ach_scenes_make(const char *);
            port_ach_scenes_make(v && argv[i + 1][0] != '-' ? argv[++i] : 0);
        }
        else if (!strcmp(a, "--am-test") && v) {   /* runtime/ach_menu.c: the achievements screen opened (tests) */
            extern int port_am_test(const char *);
            if (!port_am_test(argv[++i])) return usage(argv[0]);
        }
        else if (!strcmp(a, "--am-dump") && v) {   /* runtime/ach_menu.c: its frames as PPM files (tests) */
            extern void port_am_dump_set(const char *);
            port_am_dump_set(argv[++i]);
        }
        else if (!strcmp(a, "--toast-test") && v) {   /* runtime/ach_toast.c: an achievement pop-up (tests) */
            extern int port_toast_test(const char *);
            if (!port_toast_test(argv[++i])) return usage(argv[0]);
        }
        else if (!strcmp(a, "--toast-sound") && v) {   /* runtime/ach_toast.c: the pop-up's sound (a 16-bit WAV) */
            extern int port_toast_sound_file(const char *);
            if (!port_toast_sound_file(argv[++i])) port_printf("[port] --toast-sound: cannot read %s\n", argv[i]);
        }
        else if (!strcmp(a, "--subtitles")) {   /* runtime/movie_subs.c: subtitles under the 100 year old man's movie */
            extern int port_subtitles;
            port_subtitles = 1;
        } else if (!strcmp(a, "--no-subtitles")) {
            extern int port_subtitles;
            port_subtitles = 0;
        }
        else if (!strcmp(a, "--movie-audio") && v) {
            if (!port_movie_audio_add(argv[++i])) return usage(argv[0]);
        }
        else if (!strcmp(a, "--subscreen-labels") && v) {
            extern int port_subscreen_labels(const char *);
            if (!port_subscreen_labels(argv[++i])) return usage(argv[0]);
        } else if (!strcmp(a, "--skip-movies"))
            port_skip_movies = 1;
        else if (!strcmp(a, "--skip-intro")) port_skip_movies = 2;
        /* (experimental: the pica renderer's 3D, shims/gpu.c) */
        else if (!strcmp(a, "--stereo")) {
            extern int port_stereo_on;
            port_stereo_on = 1;
        }
        /* both: straight to the title screen, and no movie in the game either (the 3DS's "Movies: skip") */
        else if (!strcmp(a, "--no-movies")) {
            extern int port_skip_all;
            port_skip_movies = 2;
            port_skip_all = 1;
        } else if (!strcmp(a, "--logo-only"))
            port_skip_movies = 3; /* (the 3DS's default: n3ds/main_3ds.c) */
        /* (shims/sound.c: an Old 3DS) */
        else if (!strcmp(a, "--audio-half")) {
            extern int port_sound_half;
            port_sound_half = 1;
        } else if (!strcmp(a, "--audio-dry")) {
            extern int port_sound_dry;
            port_sound_dry = 1;
        }
        /* (shims/gpu_pica.c) */
        else if (!strcmp(a, "--lazy-clut") && i + 1 < argc) {
            extern int pica_lazy_clut;
            pica_lazy_clut = atoi(argv[++i]);
        } else if (!strcmp(a, "--frameskip")) {
            extern int port_frameskip;
            port_frameskip = 1;
            if (i + 1 < argc && !strcmp(argv[i + 1], "test")) {
                port_frameskip = 2;
                i++;
            }
        } else if (!strcmp(a, "--play-movies"))
            port_skip_movies = 0; /* (the default now; kept for old scripts) */
        else if (!strcmp(a, "--poke") && v) port_poke_add(argv[++i]);
        else if (!strcmp(a, "--poke-every") && v) port_poke_add_every(argv[++i], 1);
        else if (!strcmp(a, "--menu") && v) port_menu_add(argv[++i]);
        else if (!strcmp(a, "--prompts") && v) {   /* shims/prompts.c */
            extern int port_prompt_option, port_prompt_style, port_prompt_parse_style(const char *);
            int st = port_prompt_parse_style(argv[++i]);
            if (st < -1)
                port_printf("[port] --prompts: unknown style '%s' (auto playstation xbox nintendo thor thor-black "
                            "thor-white custom keyboard generic)\n",
                            argv[i]);
            else {
                port_prompt_option = st;
                if (st >= 0) port_prompt_style = st;
            }
        } else if (!strcmp(a, "--prompt-colors") && v) {
            extern void port_prompt_colors(const char *);
            port_prompt_colors(argv[++i]);
        } else if (!strcmp(a, "--prompt-map") && v) {
            extern void port_prompt_map(const char *);
            port_prompt_map(argv[++i]);
        }
        /* shims/pad.c */
        else if (!strcmp(a, "--dualshock")) {
            extern int port_dualshock;
            port_dualshock = 1;
        } else if (!strcmp(a, "--rumble") && v) { /* runtime/sdl.c: vibration intensity, 0..200 % */
            extern int port_rumble_pct;
            int n = atoi(argv[++i]);
            port_rumble_pct = n < 0 ? 0 : n > 200 ? 200 : n;
        } else if (!strcmp(a, "--test-message") && v) {
            extern void port_test_message_add(const char *);
            port_test_message_add(argv[++i]);
        } else if (!strcmp(a, "--test-item") && v) {
            extern void port_test_item_add(const char *);
            port_test_item_add(argv[++i]);
        } else if (!strcmp(a, "--title") && v)
            port_title_add(argv[++i]);
        else if (!strcmp(a, "--lrg-no-fix")) {   /* Limited Run's movies as they are unless --lrg-fixed has a copy */
            extern int port_lrg_no_fix;
            port_lrg_no_fix = 1;
        }
        else if (!strcmp(a, "--lrg-fixed") && v) {   /* copies made by --fix-lrg-video, played instead (lrg_video.c) */
            extern const char *port_lrg_fixed;
            port_lrg_fixed = argv[++i];
        }
#ifndef __wasm__
        else if (!strcmp(a, "--fix-lrg-video") && i + 2 < argc) {   /* the Steam patcher's copy of a movie, then exit */
            extern int port_lrg_fix_video(const char *in, const char *out);
            return port_lrg_fix_video(argv[i + 1], argv[i + 2]) ? 0 : 1;
        }
#endif
        else if (!strcmp(a, "--lrg-videos") && v) {   /* Limited Run's HD movies (Steam assets/videos), lrg_video.c */
            extern const char *port_lrg_videos;
            port_lrg_videos = argv[++i];
        } else if (!strcmp(a, "--movie") && v) {
            extern void port_movie_add(const char *);
            port_movie_add(argv[++i]);
        } else if (!strcmp(a, "--save-dir") && v)
            port_save_dir = argv[++i];
        else if (!strcmp(a, "--cache-dir") && v) {   /* the folder of ws_cache/ (default: the save folder) */
            extern const char *port_cache_dir;
            port_cache_dir = argv[++i];
        }
        else if (!strcmp(a, "--trace-cd")) port_trace_cd = 1;
        else if (!strcmp(a, "--fast-load")) {   /* the loader's steps without a vblank between them (shims/psyq.c) */
            extern int port_fast_load;
            port_fast_load = 1;
        }
        else if (!strcmp(a, "-v")) port_verbose++;
        else return usage(argv[0]);
    }
    if (headless) port_window = 0;
    {   /* --ach-scenes-make (runtime/ach_scenes.c): the plain 4:3 picture of the game, headless, whatever else the
           command line asks for (a launcher may pass its usual flags) */
        extern int port_ach_scenes_making(void);
        if (port_ach_scenes_making() && !getenv("TOMBI_ACH_SCENES_ACH")) {   /* (the env: one scene played as is, the
                                                                           achievements on: videos) */
            extern int port_widescreen, port_zoom_top, port_zoom_bot, port_renderer, port_hfr_fps, port_panel_on,
                port_panel_window, port_ach_off;
            extern const char *port_shader_path;
            port_window = 0;
            port_skip_movies = 1;
            port_widescreen = 0, port_ws_auto = 0, port_zoom_top = port_zoom_bot = 0;
            port_renderer = 0, port_hfr_fps = 0;   /* (software: the GL options do not apply) */
            port_shader_path = 0;
            port_panel_on = port_panel_window = 0;
            {   /* the plain digital pad: with --dualshock the scenes' D-pad moves become the stick at its end, a run
                   (Tomba ran out of the Dwarf Elder's Hut and the picture was the NOW LOADING screen; 2026-12-18) */
                extern int port_dualshock;
                port_dualshock = 0;
            }
            port_ach_off = 1;   /* (the scenes set event flags: nothing may be unlocked from them) */
            port_max_frames = 0;   /* (it ends by itself; a scene it cannot reach is skipped) */
            if (!strcmp(argv[argc - 1], "--ach-scenes-make")) {   /* started by a game (the flag added at the end):
                                                                     not into that game's frame dumps */
                extern const char *port_dump_dir, *port_dump_window_dir;
                port_dump_dir = port_dump_window_dir = 0;
            }
        } else {   /* the achievements on (here or by the Steam bridge): their scene pictures, once */
            extern int port_ach_off;
            extern void port_ach_scenes_spawn(int, char **);
            const char *st = getenv("TOMBI_STEAM_ACH");
            if (!port_ach_off || (st && *st)) port_ach_scenes_spawn(argc, argv);
        }
    }
#if !PORT_VERSION_PAL
    /* another version (gen/version/port_version.h): the PAL-only features (the language overlays, the text patches,
       the PAL->NTSC picture, the cut-content and Civilization rebuilds) read PAL addresses and the PAL disc's files:
       off, said once.  The second-screen panel reads the version's own addresses (runtime/panel_addrs.h) and files */
    /* (a USA text patch is made for that disc, tools/usa_text.py tpatch: its banks are in the area containers) */
    /* the USA build has the cut-content hooks of its own code (port/fixes.txt reaches its twins); the event titles
       (32) read PAL's title index table: off there */
    if (PORT_VERSION_USA && (port_cut_content & 32)) port_cut_content &= ~32;
    /* PAL Rev 0 (docs/REV0.md) has every PAL feature: the language overlays (its MAIN1..8 are aligned with its MAIN0
       as Rev 1's are), text patches compiled against its own files (NAME_rev0.tpatch), the PAL picture, the cut
       content (the hooks of port/fixes.txt reach its code) and the rebuilt towns (built from its own data/) */
    if (!PORT_VERSION_REV0 &&
        (port_lang || (port_text_patch_n && PORT_VERSION_JP) || picture > 0 || (port_cut_content && !PORT_VERSION_USA) || port_civ_test)) {
        extern int port_panel_on;
        port_printf("[port2] %s build: --lang,%s --picture ntsc, --cut-content and --civ-test are PAL-only "
                    "(ignored)\n",
                    PORT_VERSION_SERIAL, PORT_VERSION_JP ? " --text-patch," : "");
        port_lang = 0;
        if (PORT_VERSION_JP) port_text_patch_n = 0;
        picture = 0;
        if (!PORT_VERSION_USA) port_cut_content = 0;
        port_civ_test = 0;
        (void)port_panel_on;
    }
#if PORT_VERSION_JP
    {   /* the panel's address table (runtime/panel_addrs.h) has no JP column yet (docs/PORT_VERSIONS_PLAN.md J1) */
        extern int port_panel_on, port_panel_window;
        extern const char *port_panel_dump_dir;
        if (port_panel_on)
            port_printf("[port2] %s build: --second-screen / --dump-panel are not available yet (ignored)\n",
                        PORT_VERSION_SERIAL);
        port_panel_on = port_panel_window = 0;
        port_panel_dump_dir = 0;
    }
#endif
    /* the back-to-launcher entries draw their words with the PAL or USA disc's pause / title glyphs
       (runtime/launcher_exit.c) */
    if (PORT_VERSION_JP) {
        extern int port_launcher_exit;
        if (port_launcher_exit) {
            port_printf("[port2] %s build: --launcher-exit is not available yet (off)\n", PORT_VERSION_SERIAL);
            port_launcher_exit = 0;
        }
    }
    if (!PORT_VERSION_REV0) port_no_translation_file = 1;
#endif
    port_ntsc = picture > 0;     /* opt-in (--picture ntsc): the PAL picture is the default at 50 and 60 Hz */
    if (port_ntsc)
        port_printf("[port2] NTSC picture: the US build's 320x224 screen (--picture pal for the PAL 320x256 one)\n");
    if (port_ws_auto) {
        extern int port_widescreen, port_ws_fill43;
        port_widescreen = port_ws_resolve();
        port_ws_fill43 = !port_widescreen && !port_ws_224();   /* (the 224-line picture has no bars) */
    } else if (port_pixels_square) {     /* the named aspects' pads are the TV-shaped ones */
        extern int port_widescreen;
        if (port_widescreen == 53) port_widescreen = port_ws_pad_for(16, 9);
        else if (port_widescreen == 120) port_widescreen = port_ws_pad_for(21, 9);
        else if (port_widescreen == 267) port_widescreen = port_ws_pad_for(32, 9);
    }
    {   /* how runtime/sdl.c shows the wide frame (5:3 is the 3DS's top screen, 400 columns of its own square pixels) */
        extern int port_widescreen, port_window_px_lines;
        /* (--aspect square keeps its pixels when --zoom-out makes its frame a wide one, and --pixels is the wide shapes'
           only: 4:3 is always a TV's) */
        if (port_window_square || (port_pixels_square && (port_widescreen || port_ws_auto))
            || (port_ws_224() && port_widescreen == 40)) port_window_px_lines = port_ws_224() ? 224 : 256;
        if (port_pixels_square && port_ws_auto && !port_widescreen) port_window_square = 1;   /* (a 4:3 display) */
    }
    {   /* --zoom-out: the frame as many times wider as it is taller (the same screen shape), at least a column a side
           (the rows above and below live in the wide plane); not with the 3DS renderer (its wide target is 1024) */
        extern int port_widescreen, port_renderer, port_zoom_top, port_zoom_bot;
        int rows = port_ws_224() ? 224 : 256, z = port_zoom_top + port_zoom_bot;
        if (port_renderer == 2) port_zoom_top = port_zoom_bot = z = 0;
        if (z) {
            extern int port_zoom_base_pad;
            int pad = (int)(((320.0 + 2 * port_widescreen) * (rows + z) / rows - 320.0) / 2.0 + 0.5);
            port_zoom_base_pad = port_widescreen;   /* (the menus and movies: gpu.c zoom_room) */
            port_widescreen = pad < 1 ? 1 : pad > 267 ? 267 : pad;
            extern int port_zoom_on;
            port_zoom_on = 1;
            port_printf("[port2] zoom out: %d rows above, %d below -> %dx%d frame (pad %d)\n", port_zoom_top,
                        port_zoom_bot, 320 + 2 * port_widescreen, rows + z, port_widescreen);
        } else {
            extern int port_zoom_user_off;
            port_zoom_user_off = 0;   /* (--zoom-start off without a zoom out: nothing to turn on) */
        }
    }
    {
        extern int port_widescreen, port_renderer, port_ws_cull;
        port_ws_cull = port_widescreen;
        {
            extern int port_ws_xtra;
            const char *e = getenv("PORT_WSXTRA");
            if (e && port_widescreen) port_ws_xtra = atoi(e);
            extern void port_primlog_init(void);
            port_primlog_init();
        }
        (void)port_renderer;
    }
#ifdef __3DS__
    /* (port_printf: written out once a second) */
    {
        static char logbuf[16384];
        setvbuf(stderr, logbuf, _IOFBF, sizeof logbuf);
    }
#else
    setvbuf(stderr, NULL, _IONBF, 0);     /* the launcher reads a pipe: every line must leave the process at once */
#endif
    {
        extern const char port_build_id[], port_build_date[];
        port_printf("[port2] build %s %s\n", port_build_id, port_build_date);
    }
    port_printf("[port2] native pointers, %d-bit: data image %p..%p, scratch %p, layout %s\n",
                (int)(sizeof(void *) * 8), (void *)port_main0_image, (void *)port_x000_bss, (void *)port_scratch,
                port_check_layout() ? "ok (below 16 MB)" : "NOT below 16 MB: OT links would truncate");
    if (!port_check_layout()) return 2;
    {
        extern void port_lowmem_install(void);
        port_lowmem_install();
    }
    if (test_null) {     /* --test-null: the fault handlers (null-page emulation, division by zero) on this host */
        volatile unsigned char *p = (volatile unsigned char *)0x1234;
        volatile int zero = 0, q;
        *p = 0x5A;
        q = 100 / zero;
        port_printf("[port2] test-null: wrote 0x5A through 0x1234, port_ram[0x1234] = 0x%02X; 100/0 = %d (R3000: -1)\n",
                    ((unsigned char *)port_ram)[0x1234], q);
        /* the same from a coroutine stack (the game's tasks fault there, OpenTh/ChangeTh): read, write, division */
        extern int port_test_null_coroutine(void);
        int co = port_test_null_coroutine();
        {
            char low[256];
            port_low_second(low, sizeof low);
            port_printf("[port2] test-null: the fps line's field would read \"%s\"\n", low + 1);
        }
        port_low_report();
        return ((unsigned char *)port_ram)[0x1234] == 0x5A && q == -1 && co == 0 ? 0 : 3;
    }
    if (port_window) {
        port_window_start();
        port_realtime = 1;
    }
    port_gpu_start();
    open_game_data(argv[0]);
    open_text_patches(argv[0]);
    { extern void port_rev0_text_fixes(void); port_rev0_text_fixes(); }   /* runtime/rev0_text.c (Rev 0 only) */
    /* --lang 1-8: the graphic redraws in the language's words (NOW LOADING, LOAD / SAVE, TRY AGAIN; Spanish: CARGANDO,
       CARGAR / GUARDAR, VUELVE A INTENTARLO) built from the disc data (shims/gfx_es.c, the twin of tools/gfx_es) and
       loaded as --patch-tex rects; --no-gfx-es keeps the English sprites */
    if (port_lang == 5) port_gfx_loc = 1;
    if (port_lang >= 1 && port_lang <= 8 && port_gfx_es && (port_lang == 5 || !port_gfx_recipe)) {
        if (port_gfx_es_load(port_lang)) port_gfx_redraw = 1;
    } else if (port_gfx_recipe) port_gfx_recipe_load(port_gfx_recipe);
    if (port_gfx_loc) port_gfx_redraw = 1;
#if PORT_VERSION_PAL
    /* what the boot executable (SCES_013.31) leaves in the scratchpad before LoadExec (notes/cdfiles.md) */
    SPAD16(0x3D8) = 1;
    SPAD16(0x3DA) = 7;
    port_lang_init();          /* --lang: MAINn's file table and data over MAIN0's (runtime/lang.c) */
    /* --second-screen: names and map graph from the disc */
    {
        extern int port_panel_on;
        extern void port_panel_init(void);
        if (port_panel_on) port_panel_init();
    }
    port_watchdog_start();     /* after SDL_Init: a slow driver start must not count as a hang */
    game_main();
#else
#if PORT_VERSION_REV0
    /* what the boot executable (SCES_013.30) leaves in the scratchpad before LoadExec, as on Rev 1 */
    SPAD16(0x3D8) = 1;
    SPAD16(0x3DA) = 7;
    port_lang_init();          /* --lang: MAINn's file table and data over MAIN0's (runtime/lang.c) */
#endif
    /* --second-screen: names and map graph from the disc */
    {
        extern int port_panel_on;
        extern void port_panel_init(void);
        if (port_panel_on) port_panel_init();
    }
    port_watchdog_start();
    {   /* the version's own main() (src/main_<serial>.c, matched C), renamed port_game_main by the generator; its
           frame wait calls port_vblank (port/fixes.txt) */
        extern void port_game_main(void);
        port_printf("[port2] %s: entering the game's main()\n", PORT_VERSION_SERIAL);
        port_game_main();
    }
#endif
    return 0;
}

/* Item 64 (Pipe / "Valvula") inventory icon, port only (port/fixes.txt subScreenDrawItemIcon): a custom 16-colour CLUT,
   NOT an original palette.  The sub-screen block (288,480) has no row that colours this wheel as tarnished brass:
   row 1 (ITEM_ICON_CLUTS[64], retail) is all grey.  This is row 0 with the wheel's indices (13, 7, 12, 5, 14, light to
   shadow) replaced by a rusted ochre ramp (RGB 190,110,50 / 155,80,35 / 135,70,40 / 85,40,25 / 32,16,10, rounded to
   15 bits as c * 31 / 255); index 15, the icon's outer frame, stays white like every other item's.
   The frame corners (13) and the inner bevel (12, 5 next to the frame) share indices with the wheel, so those pixels of
   the cell are re-indexed to the unused 1 / 2 / 3, which hold the grey 172 / 115 / 74 of row 0 (Platanos' frame).  It
   is uploaded to (304,511), the row below the block (unused while the sub-screen is up), on every draw, so a later area
   load cannot leave a stale row there. */
int port_valve_clut(void) {
    static const unsigned short pal[16] = {0x0000, 0x56B5, 0x39CE, 0x2529, 0x6B5A, 0x0CAA, 0x052D, 0x1153,
                                           0x0A37, 0x0A9A, 0x0F1F, 0x43FF, 0x1530, 0x19B7, 0x0C63, 0x7FFF};
    /* the icon's cell (u 72, v 72 of the 4 bpp page at (192,0)) with its frame corners / bevel re-indexed to 1 / 2 /
       3 */
    static const unsigned short cell[64] = {
        0xFF10, 0xFFFF, 0xFFFF, 0x01FF, 0x32F1, 0xEEEE, 0xEEEE, 0x1FEE,
        0xE32F, 0xDCEE, 0xECDD, 0xFEEE, 0xEE2F, 0x7DDE, 0xDD7D, 0xFEEE,
        0xEE2F, 0xEECD, 0xCEED, 0xFEED, 0xCE2F, 0xEEED, 0xEEED, 0xFECD,
        0xDE2F, 0xEEE7, 0xEEED, 0xFED7, 0xDE2F, 0x7EE7, 0xEE77, 0xFED7,
        0xDE2F, 0xDEE7, 0xEED7, 0xFED7, 0xCE2F, 0xEDED, 0xEDEE, 0xFECD,
        0xEE2F, 0xEEDD, 0xDEEE, 0xFEED, 0xEE2F, 0x7DDE, 0xDD77, 0xFEEE,
        0xEE2F, 0xDCEE, 0xECDD, 0xFEEE, 0xE32F, 0xEEEE, 0xEEEE, 0xFEEE,
        0x32F1, 0xEEEE, 0xEEEE, 0x1FEE, 0xFF10, 0xFFFF, 0xFFFF, 0x01FF};
    struct {
        short x, y, w, h;
    } r = { 304, 511, 16, 1 }, c = { 192 + 72 / 4, 72, 4, 16 };
    extern int LoadImage(void *, unsigned *);
    LoadImage(&r, (unsigned *)pal);
    LoadImage(&c, (unsigned *)cell);
    return (511 << 6) | (304 >> 4);
}
