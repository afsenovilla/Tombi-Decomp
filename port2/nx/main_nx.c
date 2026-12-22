/* Nintendo Switch entry point (docs/PORT.md "Nintendo Switch"): the menu (menu.c), then the port's own main
 * (port_main, port2/wasm/host.c) with the flags a PC launcher would pass.
 *   sdmc:/switch/tombi/               the folder (made if missing; the module's current directory)
 *   sdmc:/switch/tombi/<image>        the player's disc image (.chd / .bin / .iso; any other place: chosen in the menu)
 *   sdmc:/switch/tombi/settings.txt   the menu's options
 *   sdmc:/switch/tombi/saves/         the memory cards, achievements and the widescreen cache
 *   sdmc:/switch/tombi/args.txt       optional extra flags, separated by spaces or lines
 *   sdmc:/switch/tombi/log.txt        the log of this start (log_prev.txt: of the one before)
 *   romfs:/                           in the .nro: the translations' patches and the menu's fonts
 * Arguments of the .nro: --nx-play starts the game with the saved options, no menu; what follows goes to the port. */
#include <switch.h>
#include <errno.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "menu.h"
#include "nx_audio.h"
#include "nx_strings.h"

#define DIR_SD "sdmc:/switch/tombi"
#define DIR_ "/switch/tombi"            /* the same folder as the module names it (nx_posix.h) */
#define SCENES_DONE DIR_SD "/saves/ach_scenes/done_7"   /* runtime/ach_scenes.c */
#define SCENES_TRIED DIR_SD "/saves/ach_scenes_tried"

int port_main(int argc, char **argv);
const char *port_disc_main0_sha1(const char *path, char *res, int rlen);   /* android/disccheck.c */
extern unsigned port_nx_heap_mb;                                          /* nx_mem.c */

static char self_path[1024];     /* this .nro */

/* the program again after this one ends (the pause menu's "back to the launcher") */
static void restart(const char *args) {
    char a[1200];
    if (!self_path[0] || !envHasNextLoad()) return;
    snprintf(a, sizeof a, "\"%s\" %s", self_path, args);
    envSetNextLoad(self_path, a);
}
void port_nx_restart(void) { restart(""); }
/* (over the album there is no memory for a 1920x1080 picture) */
int port_nx_docked(void) { return appletGetOperationMode() == AppletOperationMode_Console && port_nx_heap_mb >= 1024; }

/* a crash: where, into the log, for aarch64-none-elf-addr2line -e tombi.elf (addresses less the program's base) */
alignas(16) u8 __nx_exception_stack[0x8000];
u64 __nx_exception_stack_size = sizeof __nx_exception_stack;
extern const u8 __start__;
void __libnx_exception_handler(ThreadExceptionDump *c) {
    const u64 base = (u64)&__start__;
    fprintf(stderr, "[nx] CRASH 0x%x: pc 0x%llx lr 0x%llx far 0x%llx sp 0x%llx\n", (unsigned)c->error_desc,
            (unsigned long long)(c->pc.x - base), (unsigned long long)(c->lr.x - base), (unsigned long long)c->far.x,
            (unsigned long long)c->sp.x);
    u64 fp = c->fp.x;
    for (int i = 0; i < 16 && fp && !(fp & 7); i++) {      /* the callers, by the frame pointers */
        MemoryInfo mi;
        u32 pi;
        if (R_FAILED(svcQueryMemory(&mi, &pi, fp)) || !(mi.perm & Perm_R)) break;
        const u64 *f = (const u64 *)fp;
        fprintf(stderr, "[nx]   from 0x%llx\n", (unsigned long long)(f[1] - base));
        if (f[0] <= fp) break;
        fp = f[0];
    }
    fflush(stderr);
    fsync(fileno(stderr));
}

/* ---- the menu on the screen: libnx's framebuffer (no OpenGL: the game's context is the first one) */
static Framebuffer fb;
static int fb_w, fb_h;
static SDL_Surface *canvas;
static void screen_open(void) {
    const int docked = port_nx_docked();
    fb_w = docked ? 1920 : 1280;
    fb_h = docked ? 1080 : 720;
    framebufferCreate(&fb, nwindowGetDefault(), (u32)fb_w, (u32)fb_h, PIXEL_FORMAT_RGBA_8888, 2);
    framebufferMakeLinear(&fb);
    canvas = SDL_CreateRGBSurfaceWithFormat(0, fb_w, fb_h, 32, SDL_PIXELFORMAT_RGBA32);
}
static void screen_close(void) {
    framebufferClose(&fb);
    SDL_FreeSurface(canvas);
    canvas = NULL;
}
static void screen_show(void) {
    u32 stride;
    u8 *d = framebufferBegin(&fb, &stride);
    if (d) for (int y = 0; y < fb_h; y++) memcpy(d + y * stride, (u8 *)canvas->pixels + y * canvas->pitch, (size_t)fb_w * 4);
    framebufferEnd(&fb);
}

static int disc_ok(void) {   /* 1: MAIN0.EXE is the one the port was made from (PAL Rev 1) */
    char p[1100], res[400], msg[700];
    snprintf(p, sizeof p, "sdmc:%s", nx_disc);
    port_disc_main0_sha1(p, res, sizeof res);
    fprintf(stderr, "[nx] disc %s: %s\n", nx_disc, res);
    if (!strcmp(res, "sha1:bec8dc5f4116f5e497f2337eef8c523ff6dee8fc")) return 1;
    snprintf(msg, sizeof msg, nx_menu_str(S_disc_badsha), strncmp(res, "sha1:", 5) ? res + 4 : res + 5);
    nx_menu_error(msg);
    return 0;
}
/* 1: play */
static int menu(void) {
    PadState pad;
    HidTouchScreenState ts = {0};
    int play = 0, redraw = 1, touching = 0, mode = appletGetOperationMode();
    float tx = 0, ty = 0;
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&pad);
    hidInitializeTouchScreen();
    screen_open();
    padUpdate(&pad);         /* (a button held since the homebrew menu is no press) */
    PadRepeater rep;
    padRepeaterInitialize(&rep, 20, 5);
    while (appletMainLoop()) {
        padUpdate(&pad);
        padRepeaterUpdate(&rep, padGetButtons(&pad) & (HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft |
                                                       HidNpadButton_AnyRight));
        const u64 dn = padGetButtonsDown(&pad), k = dn | padRepeaterGetButtons(&rep);
        int r = NM_NONE;
        static const struct {
            u64 b;
            int k;
        } map[] = {{HidNpadButton_AnyUp, NK_UP},     {HidNpadButton_AnyDown, NK_DOWN}, {HidNpadButton_AnyLeft, NK_LEFT},
                   {HidNpadButton_AnyRight, NK_RIGHT}, {HidNpadButton_A, NK_A},        {HidNpadButton_B, NK_B},
                   {HidNpadButton_L, NK_L},          {HidNpadButton_R, NK_R},          {HidNpadButton_Plus, NK_PLUS}};
        for (unsigned i = 0; i < sizeof map / sizeof map[0] && r < NM_PLAY; i++)
            if (k & map[i].b) {
                const int q = nx_menu_key(map[i].k);
                if (q > r) r = q;
            }
        if (hidGetTouchScreenStates(&ts, 1) && r < NM_PLAY) {   /* (the touch screen is 1280 x 720 always) */
            int q = NM_NONE;
            if (ts.count > 0) {
                tx = ts.touches[0].x, ty = ts.touches[0].y;
                q = nx_menu_touch(touching ? 1 : 0, tx, ty);
                touching = 1;
            } else if (touching) {
                q = nx_menu_touch(2, tx, ty);
                touching = 0;
            }
            if (q > r) r = q;
        }
        if (r == NM_QUIT) break;
        if (r == NM_PLAY) {
            if (disc_ok()) {
                play = 1;
                break;
            }
            r = NM_REDRAW;
        }
        if (appletGetOperationMode() != mode) {
            mode = appletGetOperationMode();
            screen_close();
            screen_open();
            redraw = 1;
        }
        if (r == NM_REDRAW || redraw) nx_menu_draw(canvas);
        redraw = 0;
        screen_show();     /* (waits for the display) */
    }
    return play;
}

/* ---- the port's command line */
static char *args[96];
static int nargs;
static void arg(const char *a) { if (nargs < 94) args[nargs++] = strdup(a); }
static void arg2(const char *a, const char *b) { arg(a); arg(b); }
static void argn(const char *a, int n) {
    char b[16];
    snprintf(b, sizeof b, "%d", n);
    arg2(a, b);
}
static void game_args(int low) {   /* as the Android launcher's buildArgs / gfxArgs */
    const int lang = nx_lang_n[nx_opt[O_lang]];
    arg("tombi");
    arg2("--disc", nx_disc);
    arg2("--save-dir", DIR_ "/saves");
    if (lang < 0) {   /* a testing language: the English game with the language's text and graphics */
        static const char *const key[2] = {"pl", "hy"};
        const char *k = key[-lang - 1];
        char p[100];
        snprintf(p, sizeof p, "/romfs/patches/%s_test.tpatch", k);
        arg2("--text-patch", p);
        snprintf(p, sizeof p, "/romfs/patches/%s_test.tbtr", k);
        arg2("--gfx-recipe", p);
        arg("--gfx-loc");
        snprintf(p, sizeof p, "100_B=/romfs/patches/%s_intro.wav", k);
        arg2("--movie-audio", p);
    }
    if (lang == 5 && nx_opt[O_textpatch]) arg2("--text-patch", "/romfs/patches/es_mejorada.tpatch");
    argn("--lang", lang < 0 ? 0 : lang);
    arg2("--aspect", nx_opt[O_aspect] ? "4:3" : "16:9");
    arg2("--renderer", "gl");
    arg("--fit");
    int ires = nx_opt[O_ires] + 1;
    if (low) ires = 1;
    if (ires > 1) argn("--internal-res", ires);
    if (nx_opt[O_zoom]) argn("--zoom-out", nx_zoom[nx_opt[O_zoom]]);
    else {            /* (ready for the zoom button, ZL) */
        argn("--zoom-out", 64);
        arg2("--zoom-start", "off");
    }
    argn("--rewind-mb", 0);   /* (no button is bound to it) */
    static const char *const crt[4] = {"off", "scanlines", "aperture", "tv"}, *const aa[3] = {"off", "fxaa", "ssaa"},
                      *const tf[3] = {"off", "bilinear", "3d"}, *const pr[3] = {"auto", "playstation", "xbox"};
    if (nx_opt[O_crt]) arg2("--crt", crt[nx_opt[O_crt]]);
    if (nx_opt[O_aa]) arg2("--aa", aa[nx_opt[O_aa]]);
    if (nx_opt[O_tf]) arg2("--texture-filter", tf[nx_opt[O_tf]]);
    if (nx_opt[O_hz60]) argn("--hz", 60);
    if (nx_opt[O_dualshock]) arg("--dualshock");
    argn("--rumble", nx_rumble[nx_opt[O_rumble]]);
    arg2("--prompts", pr[nx_opt[O_prompts]]);
    if (nx_opt[O_skipintro]) arg("--skip-intro");
    if (nx_opt[O_subtitles]) arg("--subtitles");
    if (nx_opt[O_achievements]) {
        arg("--achievements");
        if (lang < 0) arg2("--ach-lang", lang == -1 ? "pl" : "hy");
    }
    if (nx_opt[O_cut]) {
        arg("--cut-content");
        arg2("--patch-dir", "/romfs/patches");
    }
    if (nx_opt[O_showfps]) arg("--show-fps");
    if (nx_opt[O_fastload]) arg("--fast-load");
    if (nx_opt[O_debugmenu]) arg("--debug-menu");
    if (nx_opt[O_showcoll]) arg("--show-collision");
    if (nx_opt[O_inflives]) arg2("--poke-every", "50:GAME+20:63:1");
    if (nx_opt[O_infhealth]) arg2("--poke-every", "1:GAME+10:4:1");
    if (nx_opt[O_nosaveheal]) arg("--no-save-heal");
    arg("--launcher-exit");
    arg("--log-fps");
    FILE *f = fopen(DIR_SD "/args.txt", "r");
    if (f) {
        static char extra[2048];
        extra[fread(extra, 1, sizeof extra - 1, f)] = 0;
        fclose(f);
        for (char *p = strtok(extra, " \t\r\n"); p; p = strtok(NULL, " \t\r\n")) arg(p);
    }
}

int main(int argc, char **argv) {
    mkdir("sdmc:/switch", 0777);
    mkdir(DIR_SD, 0777);
    mkdir(DIR_SD "/saves", 0777);
    unlink(DIR_SD "/log_prev.txt");
    rename(DIR_SD "/log.txt", DIR_SD "/log_prev.txt");
    if (freopen(DIR_SD "/log.txt", "w", stderr)) setvbuf(stderr, NULL, _IONBF, 0);
    if (argc > 0 && argv[0]) snprintf(self_path, sizeof self_path, "%s", argv[0]);
    if (R_FAILED(romfsInit())) fprintf(stderr, "[nx] romfsInit failed\n");
    /* the memory: a program started over a game has about 3 GB, one over the album applet some 400 MB */
    const int low = port_nx_heap_mb < 1024;
    fprintf(stderr, "[nx] Tombi! port " PORT_NX_VERSION ", %s, heap %u MB (%s), %s\n", self_path, port_nx_heap_mb,
            low ? "applet" : "application",
            appletGetOperationMode() == AppletOperationMode_Console ? "docked" : "handheld");

    char lang[9] = "en";
    if (R_SUCCEEDED(setInitialize())) {
        u64 code = 0;
        if (R_SUCCEEDED(setGetSystemLanguage(&code))) memcpy(lang, &code, 8);
        setExit();
    }
    static const char *const sys[NX_LANGS] = {"en", "es", "pt", "sv", "da", "fr", "de", "it", "nl", "pl", "hy"};
    for (int i = 0; i < 9; i++) if (!strncmp(lang, sys[i], 2)) nx_opt[O_lang] = i;   /* (until settings.txt says) */
    nx_opts_load(DIR_SD "/settings.txt");

    int direct = 0, scenes = 0, first = 1;
    if (argc > 1 && !strcmp(argv[1], "--nx-play")) direct = 1, first = 2;
    if (nx_menu_open("sdmc:", "romfs:/fonts", lang, low)) fprintf(stderr, "[nx] menu: %s\n", SDL_GetError());
    if (!direct || !nx_disc[0]) {
        const int play = menu();
        nx_opts_save(DIR_SD "/settings.txt");
        if (!play) {
            screen_close();
            nx_menu_close();
            return 0;
        }
    }
    game_args(low);
    for (int i = first; i < argc; i++) arg(argv[i]);
    /* the achievements that show a scene of the game: their pictures, made once by the game itself without a screen;
       then this program again, straight into the game */
    struct stat st;
    if (nx_opt[O_achievements] && !direct && envHasNextLoad() && stat(SCENES_DONE, &st) && stat(SCENES_TRIED, &st)) {
        FILE *f = fopen(SCENES_TRIED, "w");
        if (f) fclose(f);
        nx_menu_notice(canvas, S_ach_scenes_make);
        screen_show();
        screen_show();
        appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad);   /* (no drawing on the GPU: the faster CPU clock) */
        arg("--headless");
        arg("--ach-scenes-make");
        restart("--nx-play");
        scenes = 1;
    }
    if (canvas && !scenes) screen_close();
    nx_menu_close();
    args[nargs] = NULL;
    fprintf(stderr, "[nx] port_main:");
    for (int i = 1; i < nargs; i++) fprintf(stderr, " %s", args[i]);
    fprintf(stderr, "\n");
    return port_main(nargs, args);
}
