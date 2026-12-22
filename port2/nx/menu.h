/* The Switch menu (menu.c): the options, drawn into a surface; no console calls in it, so port2/nx/build.py --menu-preview can
 * show it on a PC.  main_nx.c shows it, feeds it buttons and touches, and builds the port's command line from it. */
#ifndef PORT_NX_MENU_H
#define PORT_NX_MENU_H
#include <SDL2/SDL.h>

/* the options, kept in settings.txt as "name value" */
#define NX_OPTS(X)                                                                                                  \
    X(lang, 0) X(textpatch, 1) X(aspect, 0) X(skipintro, 0) X(subtitles, 0) X(achievements, 1)                       \
    X(ires, 3) X(crt, 0) X(aa, 0) X(tf, 0) X(hz60, 1) X(zoom, 0) X(showfps, 0)                                       \
    X(dualshock, 0) X(rumble, 4) X(prompts, 0)                                                                      \
    X(cut, 0) X(fastload, 0) X(debugmenu, 0) X(showcoll, 0) X(inflives, 0) X(infhealth, 0) X(nosaveheal, 0) X(uilang, 0) \
    X(lang_usa, 0)
enum {
#define NX_OPT_ENUM(name, def) O_##name,
    NX_OPTS(NX_OPT_ENUM)
    O_COUNT
};
extern int nx_opt[O_COUNT];
extern char nx_disc[1024];          /* the disc image, a path of the SD card without the device: "/switch/tombi/x.bin" */
/* the releases the port runs, by the disc's game executable (port2/android Library.java VERSIONS): nx_ver is nx_disc's */
enum { NX_NONE = -1, NX_PAL, NX_USA, NX_JP, NX_REV0, NX_VERS };
extern const char *const nx_ver_key[NX_VERS];   /* "pal", "usa", "jp", "rev0" (port/tools/portver.py) */
extern int nx_ver;
/* the release of an image (a path of the SD card without the device), or NX_NONE with the reason in why; main_nx.c */
int nx_disc_version(const char *path, char *why, size_t cap);
#define nx_pal_family(v) ((v) != NX_USA && (v) != NX_JP)
#define NX_LANGS 11
extern const int nx_lang_n[NX_LANGS];   /* --lang N, or -1 / -2: Polish / Armenian (testing languages) */
extern const int nx_rumble[8], nx_zoom[5];

void nx_opts_load(const char *path);
void nx_opts_save(const char *path);

/* sd: what "/" is ("sdmc:"; a folder on a PC).  fonts: the folder of the three .ttf.  lang: the system's language ("es") */
int nx_menu_open(const char *sd, const char *fonts, const char *lang, int low_memory);
void nx_menu_close(void);
void nx_menu_draw(SDL_Surface *s);  /* 32-bit, any 16:9 size */
void nx_menu_notice(SDL_Surface *s, int string);   /* one line in the middle of the screen */
void nx_menu_error(const char *text);              /* shown in the hint's place until the next button */
const char *nx_menu_str(int string);
enum { NK_UP = 1, NK_DOWN, NK_LEFT, NK_RIGHT, NK_A, NK_B, NK_L, NK_R, NK_PLUS };
enum { NM_NONE, NM_REDRAW, NM_PLAY, NM_QUIT };
int nx_menu_key(int k);
int nx_menu_touch(int phase, float x, float y);    /* phase 0 down, 1 move, 2 up; x, y in 1280 x 720 */
#endif
