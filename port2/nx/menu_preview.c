/* The Switch menu on a PC, as pictures (port2/nx/build.py --menu-preview OUT_DIR): no Switch in it. */
#include <stdio.h>
#include <string.h>
#include "menu.h"
/* (the preview's images are empty files: the release by the name) */
int nx_disc_version(const char *p, char *why, size_t cap) {
    snprintf(why, cap, "-");
    return strstr(p, "USA") ? NX_USA : strstr(p, "Japan") ? NX_JP : strstr(p, "Rev 0") ? NX_REV0 : NX_PAL;
}
int main(int argc, char **argv) {     /* SD_FOLDER FONT_DIR LANG HEIGHT OUT.bmp KEYS (u d l r a b L R +) */
    if (argc < 7) return 2;
    int h = 0;
    sscanf(argv[4], "%d", &h);
    if (nx_menu_open(argv[1], argv[2], argv[3], 0)) return 1;
    static const char *const k = "udlrabLR+";
    for (const char *p = argv[6]; *p; p++) if (strchr(k, *p)) nx_menu_key(NK_UP + (int)(strchr(k, *p) - k));
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, h * 16 / 9, h, 32, SDL_PIXELFORMAT_RGBA32);
    nx_menu_draw(s);
    SDL_SaveBMP(s, argv[5]);
    nx_menu_close();
    return 0;
}
