/* Port entry: sets up the PS1 address space from the user's MAIN0.EXE, then runs the game's main().
 *
 * main() (0x800163F4, 1396 bytes) is the one game function the matching decomp keeps as Psy-Q-classified asm, so
 * the port carries this C translation of it (from build/full/asm/main0/nonmatchings/main0/main.s).  The only
 * changes: the vblank busy-wait calls port_vblank() (there is no interrupt to advance the counter), and the
 * frame limit / exit is handled by the runtime. */
#include "port_runtime.h"

typedef unsigned char u8; typedef unsigned short u16; typedef short s16; typedef unsigned int u32;

#define SPAD8(a) (*(volatile u8 *)(0x1F800000u + (a)))
#define SPAD16(a) (*(volatile u16 *)(0x1F800000u + (a)))
#define SPAD32(a) (*(volatile u32 *)(0x1F800000u + (a)))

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
extern void port_setup_memory(void);
extern int port_realtime;

/* The game's own main function: sets up the console and starts the first task. */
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
    port_printf("[port] game main: init done, entering the main loop\n");
    { extern int port_in_main_loop; port_in_main_loop = 1; }      /* save states: taken / restored in this loop */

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
            if (m == 3) { SPAD8(0x1CC) = 2; flip = SPAD16(0x1F0) <= 0x4000; }
            else if (m >= 0 && m < 2) flip = SPAD16(0x1F0) <= 0x4000;
            if (flip) { FlipFrame(); tickTaskTimers(); }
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

/* Checks if two texts are the same. */
static int streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
/* Reads a decimal number. */
static int atoi_(const char *s) { int v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + *s++ - '0'; return v; }

/* Loads the game's program into memory. */
static void load_exe(const char *path) {
    int fd = port_open(path);
    if (fd < 0) port_fatal("cannot open %s (your own copy of EXE/MAIN0.EXE; see docs/PORT.md)", path);
    u8 hdr[0x800];
    if (port_read(fd, hdr, 0x800) != 0x800 || hdr[0] != 'P' || hdr[1] != 'S') port_fatal("%s is not a PS-X EXE", path);
    u32 pc = *(u32 *)(hdr + 0x10), t_addr = *(u32 *)(hdr + 0x18), t_size = *(u32 *)(hdr + 0x1C);
    if (t_addr < PSX_RAM_BASE || t_addr + t_size > PSX_RAM_BASE + PSX_RAM_SIZE) port_fatal("bad EXE layout");
    if (port_read(fd, (void *)t_addr, t_size) != (int)t_size) port_fatal("short read on %s", path);
    port_close(fd);
    port_printf("[port] %s: %u bytes at %08x (entry %08x)\n", path, t_size, t_addr, pc);
}

int port_argc; char **port_argv;
static const char *exe = "game/MAIN0.EXE", *disc = "game/disc/Tombi.bin";
const char *port_disc_path = "game/disc/Tombi.bin";    /* shims/card.c: the memory cards live next to the disc */
/* Parses the command line.  Also run again after a save state is restored (runtime/state.c): the restored
   image carries the saving run's options, so the lists are cleared and this run's values applied. */
static int parse_options(int argc, char **argv) {
    { extern void port_pad_script_reset(void), port_poke_reset(void), port_save_reset(void);
      port_pad_script_reset(); port_poke_reset(); port_save_reset(); }
    port_max_frames = 0; port_dump_dir = 0; port_dump_vram = 0; port_verbose = 0;
    { extern int port_viewer_args_count; port_viewer_args_count = 0; }
    { extern int port_dump_packets; port_dump_packets = 0; }
    { extern const char *port_load_path; port_load_path = 0; }
    for (int i = 1; i < argc; i++) {
        if (streq(argv[i], "--exe") && i + 1 < argc) exe = argv[++i];
        else if (streq(argv[i], "--disc") && i + 1 < argc) disc = port_disc_path = argv[++i];
        else if (streq(argv[i], "--save-dir") && i + 1 < argc) { extern const char *port_save_dir; port_save_dir = argv[++i]; }
        else if (streq(argv[i], "--frames") && i + 1 < argc) port_max_frames = atoi_(argv[++i]);
        else if (streq(argv[i], "--save") && i + 1 < argc) { extern void port_save_add(const char *); port_save_add(argv[++i]); }
        else if (streq(argv[i], "--load") && i + 1 < argc) { extern const char *port_load_path; port_load_path = argv[++i]; }
        else if (streq(argv[i], "--realtime")) port_realtime = 1;
        else if (streq(argv[i], "--show-fps")) { extern int port_show_fps; port_show_fps = 1; if (i + 1 < argc && argv[i + 1][0] == '2' && !argv[i + 1][1]) { port_show_fps = 2; i++; } }
        else if (streq(argv[i], "--stall") && i + 1 < argc) {      /* test hook: a slow frame */
            extern int port_stall_frame, port_stall_ms; const char *s = argv[++i];
            port_stall_frame = atoi_(s);
            while (*s && *s != ':') s++;
            if (*s) port_stall_ms = atoi_(s + 1);
        }
        else if (streq(argv[i], "--hz") && i + 1 < argc) {
            extern int port_hz; int hz = atoi_(argv[++i]);
            if (hz != 50 && hz != 60) { port_printf("--hz takes 50 (PAL) or 60\n"); return 2; }
            port_hz = hz;
        }
        else if (streq(argv[i], "--autostart") && i + 1 < argc) { extern int port_autostart; port_autostart = atoi_(argv[++i]); }
        else if (streq(argv[i], "--pad-script") && i + 1 < argc) { extern void port_pad_script(const char *); port_pad_script(argv[++i]); }
        else if (streq(argv[i], "--dump-frames") && i + 1 < argc) port_dump_dir = argv[++i];
        else if (streq(argv[i], "--dump-every") && i + 1 < argc) port_dump_every = atoi_(argv[++i]);
        else if (streq(argv[i], "--dump-vram")) port_dump_vram = 1;
        else if (streq(argv[i], "--dump-ram") && i + 1 < argc) { extern void port_dump_ram_add(const char *); port_dump_ram_add(argv[++i]); }
        else if (streq(argv[i], "--dump-packets") && i + 1 < argc) { extern int port_dump_packets; port_dump_packets = atoi_(argv[++i]); }
        else if (streq(argv[i], "--play-movies")) { extern int port_play_movies; port_play_movies = 1; }
        else if (streq(argv[i], "--no-interp")) port_interp = 0;
        else if (streq(argv[i], "--interp") && i + 1 < argc) {
            extern u32 port_force_interp[8]; const char *h = argv[++i]; u32 v = 0;
            if (h[0] == '0' && h[1] == 'x') h += 2;
            for (; *h; h++) v = v * 16 + (*h <= '9' ? *h - '0' : (*h | 32) - 'a' + 10);
            for (int k = 0; k < 8; k++) if (!port_force_interp[k]) { port_force_interp[k] = v; break; }
        }
        else if (streq(argv[i], "--pipe-frames") && i + 1 < argc) { extern const char *port_pipe_path; port_pipe_path = argv[++i]; }
        else if (streq(argv[i], "--trace-interp")) { extern int port_mips_trace; port_mips_trace = 1; }
        else if (streq(argv[i], "--check") && i + 1 < argc) {
            extern u32 port_check_addr; const char *h = argv[++i]; u32 v = 0;
            if (h[0] == '0' && h[1] == 'x') h += 2;
            for (; *h; h++) v = v * 16 + (*h <= '9' ? *h - '0' : (*h | 32) - 'a' + 10);
            port_check_addr = v;
        }
        else if (streq(argv[i], "--pipe-audio") && i + 1 < argc) { extern const char *port_audio_pipe; port_audio_pipe = argv[++i]; }
        else if (streq(argv[i], "--dump-audio") && i + 1 < argc) { extern const char *port_audio_path; port_audio_path = argv[++i]; }
        else if (streq(argv[i], "--poke") && i + 1 < argc) { extern void port_poke_add(const char *); port_poke_add(argv[++i]); }
        else if (streq(argv[i], "--poke-every") && i + 1 < argc) { extern void port_poke_add_every(const char *, int); port_poke_add_every(argv[++i], 1); }
        else if (streq(argv[i], "--menu") && i + 1 < argc) { extern void port_menu_add(const char *); port_menu_add(argv[++i]); }
        else if (streq(argv[i], "--window")) { extern int port_window; port_window = 1; }
        else if (streq(argv[i], "--patch-tex") && i + 1 < argc) { extern const char *port_patch_tex_path; port_patch_tex_path = argv[++i]; }
        else if (streq(argv[i], "--viewer") && i + 1 < argc) { extern const char *port_window_viewer; port_window_viewer = argv[++i]; }
        else if (streq(argv[i], "--viewer-arg") && i + 1 < argc) {
            extern const char *port_viewer_args[16]; extern int port_viewer_args_count;
            if (port_viewer_args_count < 16) port_viewer_args[port_viewer_args_count++] = argv[++i]; else i++;
        }
        else if (streq(argv[i], "-v")) port_verbose++;
        else if (streq(argv[i], "--trace-cd")) { extern int port_trace_cd; port_trace_cd = 1; }
        else if (streq(argv[i], "--kuseg-strict")) port_kuseg_strict = 1;
        else if (streq(argv[i], "--no-kuseg")) port_kuseg_strict = 2;
        else if (streq(argv[i], "--fake-kuseg")) port_kuseg_strict = 3;
        else if (streq(argv[i], "--kuseg-mirror")) port_kuseg_strict = 4;
        else {
            port_printf("usage: %s [--exe MAIN0.EXE] [--disc Tombi.bin|.cue|.iso] [--frames N] [--realtime] [--hz 50|60] [--show-fps]\n"
                        "       [--dump-frames DIR [--dump-every N] [--dump-vram]] [--play-movies] [-v]\n"
                        "       [--pad-script FRAME:BUTTONS[:LEN[xCOUNT/PERIOD]],...]   e.g. 1000:start,1300:cross:3x45/30\n"
                        "       [--pipe-frames FIFO] [--no-interp] [--interp ADDR] [--trace-interp] [--trace-cd]\n"
                        "       [--kuseg-mirror]   (Windows) map the KUSEG mirror 0x10000-0x1FFFFF where the host left room (default: every\n"
                        "                          access there faults, is served from KSEG0 and counted)  [--kuseg-strict] stop unless mapped whole\n"
                        "       [--no-kuseg | --fake-kuseg]   diagnostics: log every emulated access | (Windows) private memory instead\n"
                        "       [--poke FRAME:ADDR:VALUE[:SIZE[xCOUNT]]]   write RAM at a vblank (hex ADDR/VALUE, SIZE 1/2/4, COUNT consecutive)\n"
                        "       [--poke-every INTERVAL:ADDR:VALUE[:SIZE]]   the same every INTERVAL vblanks\n"
                        "       [--menu FRAME:N]   open menu screen N at a vblank during gameplay (4 = save, 5 = load)\n"
                        "       [--patch-tex FILE]   VRAM rects (TBTX, tools/prompt_glyphs.py) re-applied after each overlapping LoadImage\n"
                        "       [--dump-ram FRAME:PATH] [--dump-packets FRAME]   RAM+scratchpad image / GP0 packets of a vblank\n"
                        "       [--pipe-audio FIFO]   raw s16le stereo 44100 Hz (ffplay -f s16le -ar 44100 -ac 2 FIFO)\n"
                        "       [--window [--viewer PATH] [--viewer-arg ARG]...]   SDL2 window + keyboard/controller (tombi-view process), paced\n"
                        "           viewer args: --scale 1|2|3  --fullscreen  --keys up=Up,cross=X,... (SDL key names)\n"
                        "       [--save FRAME:PATH] [--load PATH]   save state at a vblank / continue from one (same binary)\n"
                        "       [--save-dir DIR]   memory cards tombi_mc0.mcd / tombi_mc1.mcd (128 KB raw; default: next to the disc)\n", argv[0]);
            return 2;
        }
    }
    return 0;
}
/* Reads the command line again, after a saved state is loaded. */
void port_reparse_options(void) {
    parse_options(port_argc, port_argv);
    { extern const char *port_load_path; port_load_path = 0; }   /* restored once */
}

/* Start of the port: reads the options, sets up memory and runs the game. */
int port_main(int argc, char **argv) {
    port_argc = argc; port_argv = argv;
    { extern const char port_build_id[], port_build_date[]; port_printf("[port] build %s %s\n", port_build_id, port_build_date); }
    if (parse_options(argc, argv)) return 2;
    port_setup_memory();
    { extern int port_window; extern void port_window_start(const char *); if (port_window) port_window_start(argv[0]); }
    { extern int port_low_mem; if (port_verbose) port_printf("[port] BIOS kernel area mapped from %x (-1: not mapped)\n", port_low_mem); }
    load_exe(exe);
    if (port_cd_open(disc) < 0) port_printf("[port] warning: no disc image at %s: CD reads will fail\n", disc);
    /* what the boot executable (SCES_013.31) leaves in the scratchpad before LoadExec (notes/cdfiles.md) */
    SPAD16(0x3D8) = 1;
    SPAD16(0x3DA) = 7;
    game_main();
    return 0;
}
