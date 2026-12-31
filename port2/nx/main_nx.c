/* Nintendo Switch entry point (docs/PORT.md "Nintendo Switch"): the menu (menu.c), then the port's own main
 * (port_main, port2/wasm/host.c) with the flags a PC launcher would pass.
 *   sdmc:/switch/tombi/               the folder (made if missing; the module's current directory)
 *   sdmc:/switch/tombi/games/         tombi_usa.nro, tombi_jp.nro, tombi_rev0.nro: this same program around another release's
 *                                     game (PORT_NX_VER); tombi.nro (PAL Rev 1) has the menu and starts the one of the disc
 *   sdmc:/switch/tombi/<image>        the player's disc image (.chd / .bin / .iso; any other place: chosen in the menu)
 *   sdmc:/switch/tombi/settings.txt   the menu's options
 *   sdmc:/switch/tombi/saves/         the memory cards, achievements and the widescreen cache (saves_usa, saves_jp, saves_rev0)
 *   sdmc:/switch/tombi/args.txt       optional extra flags, separated by spaces or lines
 *   sdmc:/switch/tombi/log.txt        the log of this start (log_prev.txt: of the one before)
 *   romfs:/                           in the .nro: the translations' patches and the menu's fonts
 * Arguments of the .nro: --nx-home FILE, the .nro of the menu, to go back to (games/ only); --nx-play starts the game with the
 * saved options, no menu (always so in games/); what follows goes to the port. */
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
#ifndef PORT_NX_VER
#define PORT_NX_VER NX_PAL              /* the release of the game in this program (build.py --version) */
#endif
#define SCENES_DONE "ach_scenes/done_7" /* in the saves folder (runtime/ach_scenes.c) */
#define SCENES_TRIED "ach_scenes_tried"

int port_main(int argc, char **argv);
const char *port_disc_identify(const char *path, char *res, int rlen);   /* android/disccheck.c */
extern unsigned port_nx_heap_mb;                                          /* nx_mem.c */

static char self_path[512];      /* this .nro */
static char home_path[512];      /* the one with the menu */

/* a program to start after this one ends */
static int next_program(const char *path, const char *args) {
    char a[1700];
    if (!path[0] || !envHasNextLoad()) return 0;
    snprintf(a, sizeof a, "\"%s\" %s", path, args);
    return R_SUCCEEDED(envSetNextLoad(path, a));
}
/* (the pause menu's "back to the launcher") */
void port_nx_restart(void) { next_program(home_path, ""); }

/* Path of a file in the folder of the saves. */
static const char *saves_file(const char *name) {
    static char p[200];
    snprintf(p, sizeof p, DIR_SD "/saves%s%s/%s", PORT_NX_VER == NX_PAL ? "" : "_", PORT_NX_VER == NX_PAL ? "" : nx_ver_key[PORT_NX_VER], name);
    return p;
}
/* (over the album there is no memory for a 1920x1080 picture) */
int port_nx_docked(void) { return appletGetOperationMode() == AppletOperationMode_Console && port_nx_heap_mb >= 1024; }

/* a crash: where, into the log, for aarch64-none-elf-addr2line -e tombi.elf (addresses less the program's base) */
alignas(16) u8 __nx_exception_stack[0x8000];
u64 __nx_exception_stack_size = sizeof __nx_exception_stack;
extern const u8 __start__;
/* Writes a crash to the log. */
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
/* Opens the screen for the menu, in the console's current size. */
static void screen_open(void) {
    const int docked = port_nx_docked();
    fb_w = docked ? 1920 : 1280;
    fb_h = docked ? 1080 : 720;
    framebufferCreate(&fb, nwindowGetDefault(), (u32)fb_w, (u32)fb_h, PIXEL_FORMAT_RGBA_8888, 2);
    framebufferMakeLinear(&fb);
    canvas = SDL_CreateRGBSurfaceWithFormat(0, fb_w, fb_h, 32, SDL_PIXELFORMAT_RGBA32);
}
/* Closes the screen of the menu. */
static void screen_close(void) {
    framebufferClose(&fb);
    SDL_FreeSurface(canvas);
    canvas = NULL;
}
/* Shows the menu's picture on the screen. */
static void screen_show(void) {
    u32 stride;
    u8 *d = framebufferBegin(&fb, &stride);
    if (d) for (int y = 0; y < fb_h; y++) memcpy(d + y * stride, (u8 *)canvas->pixels + y * canvas->pitch, (size_t)fb_w * 4);
    framebufferEnd(&fb);
}

/* the game executable of each release (SHA-1), the table of port2/android's Library.java */
int nx_disc_version(const char *path, char *why, size_t cap) {
    static const char *const sha[NX_VERS] = {
        "bec8dc5f4116f5e497f2337eef8c523ff6dee8fc", "81cbc79f0230aeb4252e058039f47ac95a777f5a",
        "07d577698ad31ec1a69b9d7b80a7c3f90b650888", "118459cef9b3747f57b13a498c475ffb8ab512ec"};
    char p[1100], res[400];
    snprintf(p, sizeof p, "sdmc:%s", path);
    port_disc_identify(p, res, sizeof res);
    fprintf(stderr, "[nx] disc %s: %s\n", path, res);
    const char *h = strncmp(res, "id:", 3) ? NULL : strstr(res, ";sha1=");
    for (int v = 0; h && v < NX_VERS; v++) if (!strncmp(h + 6, sha[v], 40)) return v;
    if (h) {   /* (another disc: its serial and executable) */
        const int n = (int)strcspn(res + 3, ";");
        snprintf(why, cap, "%.*s, sha1 %.40s", n > 7 ? n - 7 : 1, n > 7 ? res + 10 : "?", h + 6);
    } else
        snprintf(why, cap, "%s", strncmp(res, "err:", 4) ? res : res + 4);
    return NX_NONE;
}
static char game_nro[600];       /* games/tombi_<release>.nro, for a disc that is not this program's */
static int disc_ok(void) {       /* 1: there is a game for the disc: this program's, or game_nro */
    char why[300], msg[700];
    struct stat st;
    nx_ver = nx_disc_version(nx_disc, why, sizeof why);
    game_nro[0] = 0;
    if (nx_ver == PORT_NX_VER) return 1;
    if (nx_ver == NX_NONE) snprintf(msg, sizeof msg, nx_menu_str(S_not_game), why);
    else {
        const char *e = strrchr(self_path, '/');
        snprintf(game_nro, sizeof game_nro, "%.*s/games/tombi_%s.nro", e ? (int)(e - self_path) : (int)strlen(DIR_SD),
                 e ? self_path : DIR_SD, nx_ver_key[nx_ver]);
        const int there = !stat(game_nro, &st);
        if (there && envHasNextLoad()) return 1;
        fprintf(stderr, "[nx] %s: %s\n", game_nro, there ? "this loader starts no other program" : "missing");
        snprintf(msg, sizeof msg, nx_menu_str(there ? S_open_nro : S_missing_nro), strstr(game_nro, "games/"));
        if (there) nx_opts_save(DIR_SD "/settings.txt");     /* (opened by hand, it plays the disc chosen here) */
        game_nro[0] = 0;
    }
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
/* Adds an argument to the game's command line. */
static void arg(const char *a) { if (nargs < 94) args[nargs++] = strdup(a); }
/* Adds an option and its value to the game's command line. */
static void arg2(const char *a, const char *b) { arg(a); arg(b); }
/* Adds an option with a number to the game's command line. */
static void argn(const char *a, int n) {
    char b[16];
    snprintf(b, sizeof b, "%d", n);
    arg2(a, b);
}
static void game_args(int low) {   /* as the Android launcher's buildArgs / gfxArgs */
    /* the USA game: English, or a testing language made for it; the Japanese one has no other text */
    const int v = PORT_NX_VER, pal = nx_pal_family(v), lang = pal ? nx_lang_n[nx_opt[O_lang]] : v == NX_USA ? -nx_opt[O_lang_usa] : 0;
    const char *const us = v == NX_USA ? "_usa" : "";
    char saves[60];
    arg("tombi");
    arg2("--disc", nx_disc);
    snprintf(saves, sizeof saves, DIR_ "/saves%s%s", v == NX_PAL ? "" : "_", v == NX_PAL ? "" : nx_ver_key[v]);
    arg2("--save-dir", saves);
    if (lang < 0) {   /* a testing language: the English game with the language's text and graphics */
        static const char *const key[2] = {"pl", "hy"};
        const char *k = key[-lang - 1];
        char p[100];
        snprintf(p, sizeof p, "/romfs/patches/%s_test%s.tpatch", k, us);
        arg2("--text-patch", p);
        snprintf(p, sizeof p, "/romfs/patches/%s_test%s.tbtr", k, us);
        arg2("--gfx-recipe", p);
        arg("--gfx-loc");
        snprintf(p, sizeof p, "%s=/romfs/patches/%s_intro.wav", pal ? "100_B" : "100US", k);
        arg2("--movie-audio", p);
    }
    if (pal && lang == 5 && nx_opt[O_textpatch]) arg2("--text-patch", "/romfs/patches/es_mejorada.tpatch");
    if (pal) argn("--lang", lang < 0 ? 0 : lang);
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
    if (pal && nx_opt[O_hz60]) argn("--hz", 60);
    if (nx_opt[O_dualshock]) arg("--dualshock");
    argn("--rumble", nx_rumble[nx_opt[O_rumble]]);
    if (v != NX_JP) arg2("--prompts", pr[nx_opt[O_prompts]]);
    if (nx_opt[O_skipintro]) arg("--skip-intro");
    if (nx_opt[O_subtitles]) arg("--subtitles");
    if (v != NX_JP && nx_opt[O_achievements]) {
        arg("--achievements");
        if (lang < 0) arg2("--ach-lang", lang == -1 ? "pl" : "hy");
    }
    if (v != NX_JP && nx_opt[O_cut]) {
        arg(pal ? "--cut-content" : "--cut-content=boatman,letter,board,berries,bubble,funga");   /* (titles: PAL's table) */
        arg2("--patch-dir", "/romfs/patches");
    }
    if (nx_opt[O_showfps]) arg("--show-fps");
    if (nx_opt[O_fastload]) arg("--fast-load");
    if (nx_opt[O_debugmenu]) arg("--debug-menu");
    if (nx_opt[O_showcoll]) arg("--show-collision");
    if (v != NX_JP && nx_opt[O_inflives]) arg2("--poke-every", "50:GAME+20:63:1");
    if (v != NX_JP && nx_opt[O_infhealth]) arg2("--poke-every", "1:GAME+10:4:1");
    if (v != NX_JP && nx_opt[O_nosaveheal]) arg("--no-save-heal");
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

/* Start of the Switch version: shows the menu and then runs the game. */
int main(int argc, char **argv) {
    mkdir("sdmc:/switch", 0777);
    mkdir(DIR_SD, 0777);
    {
        char d[200];
        snprintf(d, sizeof d, "%s", saves_file(""));
        d[strlen(d) - 1] = 0;
        mkdir(d, 0777);
    }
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

    int direct = PORT_NX_VER != NX_PAL, scenes = 0, first = 1;
    snprintf(home_path, sizeof home_path, "%s", PORT_NX_VER == NX_PAL ? self_path : DIR_SD "/tombi.nro");
    if (argc > first + 1 && !strcmp(argv[first], "--nx-home")) {
        snprintf(home_path, sizeof home_path, "%s", argv[first + 1]);
        first += 2;
    }
    if (argc > first && !strcmp(argv[first], "--nx-play")) direct = 1, first++;
    if (nx_menu_open("sdmc:", "romfs:/fonts", lang, low)) fprintf(stderr, "[nx] menu: %s\n", SDL_GetError());
    if (PORT_NX_VER != NX_PAL && nx_ver != PORT_NX_VER) {   /* (opened by hand, with another disc chosen: the menu) */
        fprintf(stderr, "[nx] not this game's disc (%s)\n", nx_disc);
        next_program(home_path, "");
        nx_menu_close();
        return 0;
    }
    if (!direct || !nx_disc[0]) {
        const int play = menu();
        nx_opts_save(DIR_SD "/settings.txt");
        if (play && game_nro[0]) {     /* another release's game: its own program, with the options just saved */
            char a[600];
            snprintf(a, sizeof a, "--nx-home \"%s\" --nx-play", home_path);
            fprintf(stderr, "[nx] next: %s (%s)\n", game_nro, next_program(game_nro, a) ? "ok" : "refused");
        }
        if (!play || game_nro[0]) {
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
    FILE *tried = NULL;       /* (tried once only: without the file it would start itself again for ever) */
    if (PORT_NX_VER != NX_JP && nx_opt[O_achievements] && envHasNextLoad() && stat(saves_file(SCENES_DONE), &st) &&
        stat(saves_file(SCENES_TRIED), &st)) tried = fopen(saves_file(SCENES_TRIED), "w");
    if (tried) {
        fclose(tried);
        if (!canvas) screen_open();
        nx_menu_notice(canvas, S_ach_scenes_make);
        screen_show();
        screen_show();
        appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad);   /* (no drawing on the GPU: the faster CPU clock) */
        arg("--headless");
        arg("--ach-scenes-make");
        char a[600];
        snprintf(a, sizeof a, "--nx-home \"%s\" --nx-play", home_path);
        next_program(self_path, a);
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
