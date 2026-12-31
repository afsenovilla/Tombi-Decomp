/* The Switch menu: the options of the Android launcher in its look (green, cream rows, pink choice), drawn by the CPU
 * into a surface.  See menu.h.  Texts: nx_strings.h, generated from the Android launcher's strings (gen_strings.py);
 * fonts: Lilita One and Nunito (SIL Open Font License, tools/save_editor_assets/fonts). */
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <SDL2/SDL_ttf.h>
#include "menu.h"
#include "nx_strings.h"

int nx_opt[O_COUNT] = {
#define NX_OPT_DEF(name, def) def,
    NX_OPTS(NX_OPT_DEF)
};
static const char *const opt_name[O_COUNT] = {
#define NX_OPT_NAME(name, def) #name,
    NX_OPTS(NX_OPT_NAME)
};
char nx_disc[1024];
const char *const nx_ver_key[NX_VERS] = {"pal", "usa", "jp", "rev0"};
int nx_ver = NX_NONE;
static const char *const ver_title[NX_VERS] = {"Tombi!", "Tomba! (USA)", "Tomba! (Japan)", "Tombi! (Rev 0)"};
const int nx_lang_n[NX_LANGS] = {0, 5, 6, 7, 8, 1, 2, 3, 4, -1, -2};
static const char *const lang_name[NX_LANGS] = {"English", "Español", "Português", "Svenska", "Dansk", "Français",
                                                "Deutsch", "Italiano", "Nederlands", "Polski", "Armenian"};
const int nx_rumble[8] = {0, 25, 50, 75, 100, 125, 150, 200}, nx_zoom[5] = {0, 16, 32, 48, 64};
static const char *const uilang_name[NX_UILANGS] = {"English", "Español", "Français", "Deutsch", "Italiano",
                                                    "Nederlands", "Português", "Svenska", "Dansk", "Polski"};

/* ---- the options' rows */
enum { K_PLAY = -1, K_DISC = -2, K_QUIT = -3 };
typedef struct {
    int opt;      /* O_..., or K_... */
    int label;    /* S_... */
    int n;        /* how many values */
    int chips;    /* 1: a chip for each value; 2: a switch; 0: < value > */
} Row;
static const Row play_rows[] = {{K_PLAY, S_play, 0, 0},
                                {K_DISC, S_rail_disc, 0, 0},
                                {O_lang, S_opt_lang, NX_LANGS, 0},
                                {O_lang_usa, S_opt_lang, 3, 0},
                                {O_textpatch, S_opt_textpatch, 2, 2},
                                {O_aspect, S_opt_aspect, 2, 1},
                                {O_skipintro, S_opt_skipintro, 2, 2},
                                {O_subtitles, S_opt_subtitles, 2, 2},
                                {O_achievements, S_opt_achievements, 2, 2}};
static const Row image_rows[] = {{O_aspect, S_opt_aspect, 2, 1},   {O_ires, S_opt_ires, 4, 0},
                                 {O_crt, S_opt_crt, 4, 0},         {O_aa, S_opt_aa, 3, 0},
                                 {O_tf, S_opt_tf, 3, 0},           {O_hz60, S_opt_hz60, 2, 2},
                                 {O_zoom, S_opt_zoom, 5, 0},       {O_showfps, S_opt_showfps, 2, 2}};
static const Row pad_rows[] = {{O_dualshock, S_opt_dualshock, 2, 2},
                               {O_rumble, S_opt_rumble, 8, 0},
                               {O_prompts, S_opt_prompts, 3, 0}};
static const Row extra_rows[] = {{O_cut, S_opt_cut, 2, 2},           {O_fastload, S_opt_fastload, 2, 2},
                                 {O_inflives, S_opt_inflives, 2, 2}, {O_infhealth, S_opt_infhealth, 2, 2},
                                 {O_nosaveheal, S_opt_nosaveheal, 2, 2}, {O_debugmenu, S_opt_debug, 2, 2},
                                 {O_showcoll, S_opt_showcoll, 2, 2}, {O_uilang, S_opt_uilang, NX_UILANGS + 1, 0},
                                 {K_QUIT, S_quit, 0, 0}};
#define N(a) ((int)(sizeof(a) / sizeof(a)[0]))
static const struct {
    const Row *rows;
    int n, title, rail;
} pages[4] = {{play_rows, N(play_rows), 0, S_rail_play},
              {image_rows, N(image_rows), S_cat_image, S_rail_image},
              {pad_rows, N(pad_rows), S_cat_pad, S_rail_pad},
              {extra_rows, N(extra_rows), S_page_extras, S_rail_extras}};

static int page, sel, picking;      /* picking: the list of files is up */
static float scroll;                /* pixels of 1280 x 720 */
static int low_mem, sys_lang;
static char sd_root[256], err_text[256];

/* Language of the menu. */
static int ui(void) { return nx_opt[O_uilang] > 0 ? nx_opt[O_uilang] - 1 : sys_lang; }
/* A text of the menu, in its language. */
const char *nx_menu_str(int s) { return nx_str[ui()][s]; }
#define T nx_menu_str

/* the rows of the disc's release only, as in the Android launcher: PAL has everything, the USA game its own language list
   and always 60 Hz, the Japanese one no achievements, button pictures, cut content or cheats either */
static int row_shown(const Row *r) {
    const int pal = nx_pal_family(nx_ver);
    switch (r->opt) {
    case O_lang: case O_hz60: return pal;
    case O_lang_usa: return nx_ver == NX_USA;
    case O_textpatch: return pal && nx_lang_n[nx_opt[O_lang]] == 5;     /* (the improved translation is Spanish) */
    case O_achievements: case O_prompts: case O_cut: case O_inflives: case O_infhealth: case O_nosaveheal:
        return nx_ver != NX_JP;
    }
    return 1;
}
/* Lists the rows of a page that are shown now. */
static int rows_of(int p, const Row **out) {
    int n = 0;
    for (int i = 0; i < pages[p].n; i++) if (row_shown(&pages[p].rows[i])) out[n++] = &pages[p].rows[i];
    return n;
}

/* ---- settings.txt */
void nx_opts_load(const char *path) {
    FILE *f = fopen(path, "r");
    char line[1200];
    static const int max[O_COUNT] = {[O_lang] = NX_LANGS, [O_ires] = 4, [O_crt] = 4, [O_aa] = 3, [O_tf] = 3,
                                     [O_zoom] = 5, [O_rumble] = 8, [O_prompts] = 3, [O_uilang] = NX_UILANGS + 1,
                                     [O_lang_usa] = 3};
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *v = strchr(line, ' ');
        if (!v) continue;
        *v++ = 0;
        if (!strcmp(line, "disc")) snprintf(nx_disc, sizeof nx_disc, "%s", v);
        for (int i = 0; i < O_COUNT; i++)
            if (!strcmp(line, opt_name[i])) {
                int x = atoi(v), m = max[i] ? max[i] : 2;
                if (x >= 0 && x < m) nx_opt[i] = x;
            }
    }
    fclose(f);
}
/* Saves the options. */
void nx_opts_save(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    for (int i = 0; i < O_COUNT; i++) fprintf(f, "%s %d\n", opt_name[i], nx_opt[i]);
    if (nx_disc[0]) fprintf(f, "disc %s\n", nx_disc);
    fclose(f);
}

/* ---- the files */
typedef struct {
    char name[256];
    int dir;
} Ent;
static Ent *ent;
static int nent;
static char cur[1024] = "/";
/* Checks if a file is a disc image by its name. */
static int is_image(const char *n) {
    const char *e = strrchr(n, '.');
    return e && (!strcasecmp(e, ".bin") || !strcasecmp(e, ".iso") || !strcasecmp(e, ".chd") || !strcasecmp(e, ".img"));
}
/* Sorts the files: folders first, then by name. */
static int ent_cmp(const void *a, const void *b) {
    const Ent *x = a, *y = b;
    return x->dir != y->dir ? y->dir - x->dir : strcasecmp(x->name, y->name);
}
#define NX_FOLDER "/switch/tombi/"   /* the port's own folder */
static void list_dir(void) {
    char p[1400];
    snprintf(p, sizeof p, "%s%s", sd_root, cur);
    nent = 0;
    sel = 0;
    scroll = 0;
    DIR *d = opendir(p);
    if (!d) return;
    for (struct dirent *e; (e = readdir(d));) {
        if (e->d_name[0] == '.' || strlen(e->d_name) >= sizeof ent[0].name) continue;
        int dir = e->d_type == DT_DIR;
        if (dir ? !strcmp(cur, NX_FOLDER) && (!strncmp(e->d_name, "saves", 5) || !strcmp(e->d_name, "games")) : !is_image(e->d_name)) continue;
        if (nent % 64 == 0) {
            Ent *n = realloc(ent, (size_t)(nent + 64) * sizeof *ent);
            if (!n) break;
            ent = n;
        }
        strcpy(ent[nent].name, e->d_name);
        ent[nent++].dir = dir;
    }
    closedir(d);
    if (nent) qsort(ent, (size_t)nent, sizeof *ent, ent_cmp);
}
/* which release the chosen image is, for the rows; an image it is not is said when it is played */
static void disc_changed(void) {
    char why[200];
    nx_ver = nx_disc[0] ? nx_disc_version(nx_disc, why, sizeof why) : NX_NONE;
}
/* the image chosen before if it is still there, else the first one in the port's folder */
static void find_disc(void) {
    char p[1400];
    struct stat st;
    if (nx_disc[0]) {
        snprintf(p, sizeof p, "%s%s", sd_root, nx_disc);
        if (stat(p, &st) == 0) return;
        nx_disc[0] = 0;
    }
    strcpy(cur, NX_FOLDER);
    list_dir();
    static const char *const order[] = {".chd", ".bin", ".iso", ".img"};
    for (int k = 0; k < 4 && !nx_disc[0]; k++)
        for (int i = 0; i < nent && !nx_disc[0]; i++) {
            const char *e = strrchr(ent[i].name, '.');
            if (!ent[i].dir && e && !strcasecmp(e, order[k])) snprintf(nx_disc, sizeof nx_disc, "%s%s", cur, ent[i].name);
        }
}

/* ---- drawing */
static SDL_Surface *S;
static float Z;                      /* pixels of the surface per unit of 1280 x 720 */
static float clip_y0, clip_y1;       /* units */
static TTF_Font *fonts[3];           /* big (Lilita), text, small */
static int font_px[3];
static char font_dir[256];
#define COL(rgb) (Uint32)(0xFF000000u | (rgb))
/* Mixes a colour with a pixel. */
static void blend(int x, int y, Uint32 c, float a) {
    if (a <= 0 || x < 0 || y < 0 || x >= S->w || y >= S->h) return;
    Uint8 *d = (Uint8 *)S->pixels + y * S->pitch + x * 4;
    if (a > 1) a = 1;
    int k = (int)(a * 256 + 0.5f);
    const int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    d[0] += (r - d[0]) * k >> 8;     /* (bytes R G B A) */
    d[1] += (g - d[1]) * k >> 8;
    d[2] += (b - d[2]) * k >> 8;
    d[3] = 255;
}
/* a rounded rectangle, its edge anti-aliased */
static void rrect(float x, float y, float w, float h, float r, Uint32 c, float alpha) {
    x *= Z, y *= Z, w *= Z, h *= Z, r *= Z;
    if (r > h / 2) r = h / 2;
    if (r > w / 2) r = w / 2;
    int y0 = (int)floorf(y), y1 = (int)ceilf(y + h), x0 = (int)floorf(x), x1 = (int)ceilf(x + w);
    if (y0 < (int)(clip_y0 * Z)) y0 = (int)(clip_y0 * Z);
    if (y1 > (int)(clip_y1 * Z)) y1 = (int)(clip_y1 * Z);
    const float cx = x + w / 2, cy = y + h / 2, hx = w / 2 - r, hy = h / 2 - r;
    for (int j = y0; j < y1; j++) {
        const float dy = fabsf(j + 0.5f - cy) - hy;
        for (int i = x0; i < x1; i++) {
            const float dx = fabsf(i + 0.5f - cx) - hx;
            float d;
            if (dx > 0 && dy > 0) d = sqrtf(dx * dx + dy * dy) - r;
            else d = (dx > dy ? dx : dy) - r;
            blend(i, j, c, (d <= -0.5f ? 1 : d >= 0.5f ? 0 : 0.5f - d) * alpha);
        }
    }
}
/* a triangle pointing left (dir -1) or right (1) */
static void tri(float cx, float cy, float s, int dir, Uint32 c) {
    for (int j = (int)((cy - s) * Z); j <= (int)((cy + s) * Z); j++) {
        if (j < clip_y0 * Z || j >= clip_y1 * Z) continue;
        const float v = fabsf((j + 0.5f) / Z - cy) / s;
        if (v >= 1) continue;
        const float a = cx - dir * s * 0.75f, b = a + dir * s * 1.5f * (1 - v);
        const float l = (a < b ? a : b) * Z, r = (a < b ? b : a) * Z;
        for (int i = (int)l; i <= (int)r; i++) {
            float cov = 1;
            if (i < l) cov -= l - i;
            if (i + 1 > r) cov -= i + 1 - r;
            blend(i, j, c, cov);
        }
    }
}
/* Loads one of the menu's fonts the first time it is needed. */
static TTF_Font *font(int k) {
    static const char *const file[3] = {"LilitaOne-Regular.ttf", "Nunito-ExtraBold.ttf", "Nunito-ExtraBold.ttf"};
    static const float size[3] = {46, 24, 17};
    const int px = (int)(size[k] * Z + 0.5f);
    if (fonts[k] && font_px[k] != px) {
        TTF_CloseFont(fonts[k]);
        fonts[k] = NULL;
    }
    if (!fonts[k]) {
        char p[400];
        snprintf(p, sizeof p, "%s/%s", font_dir, file[k]);
        fonts[k] = TTF_OpenFont(p, px);
        font_px[k] = px;
        if (!fonts[k]) fprintf(stderr, "[nx] menu font %s: %s\n", p, TTF_GetError());
    }
    return fonts[k];
}
/* Width of a text. */
static float text_w(int k, const char *t) {
    int w = 0;
    if (font(k)) TTF_SizeUTF8(font(k), t, &w, NULL);
    return w / Z;
}
/* align: 0 left, 1 centred, 2 right; y = the middle of the line.  max > 0: made narrower to fit */
static void text(int k, const char *t, float x, float y, int align, Uint32 c, float max) {
    if (!font(k) || !*t) return;
    SDL_Color col = {(Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c, 255};
    SDL_Surface *a = TTF_RenderUTF8_Blended(font(k), t, col);
    if (!a) return;
    float sx = max > 0 && a->w > max * Z ? a->w / (max * Z) : 1;     /* source columns per column */
    const int w = (int)(a->w / sx);
    const int px = (int)(x * Z) - (align == 1 ? w / 2 : align == 2 ? w : 0), py = (int)(y * Z) - a->h / 2;
    for (int j = 0; j < a->h; j++) {
        if (py + j < clip_y0 * Z || py + j >= clip_y1 * Z) continue;
        const Uint32 *row = (const Uint32 *)((const Uint8 *)a->pixels + j * a->pitch);
        for (int i = 0; i < w; i++) {
            float al = 0;
            int i0 = (int)(i * sx), i1 = (int)((i + 1) * sx);
            if (i1 <= i0) i1 = i0 + 1;
            for (int q = i0; q < i1 && q < a->w; q++) al += row[q] >> 24;
            blend(px + i, py + j, c, al / (255.0f * (i1 - i0)));
        }
    }
    SDL_FreeSurface(a);
}
/* a long text on several lines, broken at the spaces (never cut); returns the height */
static float text_wrap(int k, const char *t, float x, float y, float w, float lh, Uint32 c, int draw) {
    char line[1000] = "", word[300];
    float y0 = y;
    while (*t) {
        size_t n = strcspn(t, " ");
        if (n > sizeof word - 1) n = sizeof word - 1;
        memcpy(word, t, n);
        word[n] = 0;
        t += n;
        while (*t == ' ') t++;
        char tryl[1000];
        snprintf(tryl, sizeof tryl, "%s%s%s", line, line[0] ? " " : "", word);
        if (line[0] && text_w(k, tryl) > w) {
            if (draw) text(k, line, x, y + lh / 2, 0, c, 0);
            y += lh;
            strcpy(line, word);
        } else
            snprintf(line, sizeof line, "%s", tryl);
    }
    if (line[0]) {
        if (draw) text(k, line, x, y + lh / 2, 0, c, 0);
        y += lh;
    }
    return y - y0;
}

enum {
    C_BG = 0x2F6B3A, C_BG_LIGHT = 0x3A7C45, C_BG_DARK = 0x275A31, C_RAIL = 0x1F4A28, C_PINK = 0xFF6AA8, C_PINK_SH = 0x7A2E00,
    C_DARK = 0x4A1530, C_PINK_CHIP = 0xFF90BE, C_CREAM = 0xFFF8E6, C_CREAM_SH = 0x1D4424, C_GREEN = 0x2F6B3A,
    C_CHIP = 0xE7E1D0, C_OFF = 0xCFC8B8, C_HINT = 0xFFE8A8
};
#define RAIL_W 124.0f
#define X0 164.0f
#define X1 1240.0f
#define ROW_H 58.0f
#define ROW_GAP 10.0f
#define LIST_Y1 664.0f

/* Top of the list. */
static float list_y0(void) {
    if (!picking) return 96;
    return 104 + text_wrap(2, T(S_copy_here), X0 + 8, 0, X1 - X0 - 16, 24, 0, 0);
}
/* How many rows the list has. */
static int list_n(void) {
    const Row *r[16];
    return picking ? nent : rows_of(page, r);
}
/* How far the list can scroll. */
static float max_scroll(void) {
    const float h = list_n() * (ROW_H + ROW_GAP) + 8, v = LIST_Y1 - list_y0();
    return h > v ? h - v : 0;
}
/* Keeps the scroll inside its limits. */
static void clamp_scroll(void) {
    const float m = max_scroll();
    if (scroll > m) scroll = m;
    if (scroll < 0) scroll = 0;
}
/* Scrolls the list so that the chosen row is seen. */
static void show_sel(void) {
    const float y = sel * (ROW_H + ROW_GAP), v = LIST_Y1 - list_y0();
    if (y - scroll < 0) scroll = y;
    if (y + ROW_H + 16 - scroll > v) scroll = y + ROW_H + 16 - v;
    clamp_scroll();
}

/* the value of an option as a text */
static const char *value(const Row *r, int v, char *b, size_t cap) {
    static const int crt[4] = {S_fx_off, S_crt_scanlines, S_crt_aperture, S_crt_tv}, tf[3] = {S_fx_off, S_tf_bilinear, S_tf_3d};
    switch (r->opt) {
    case O_lang:
        if (nx_lang_n[v] >= 0) return lang_name[v];
        snprintf(b, cap, T(S_lang_testing), lang_name[v]);
        return b;
    case O_lang_usa:
        if (!v) return lang_name[0];
        snprintf(b, cap, T(S_lang_testing), lang_name[NX_LANGS - 3 + v]);
        return b;
    case O_aspect: return v ? "4:3" : "16:9";
    case O_ires:
        if (!v) return T(S_ires_orig);
        snprintf(b, cap, "%dx", v + 1);
        return b;
    case O_crt: return T(crt[v]);
    case O_aa: return v == 0 ? T(S_fx_off) : v == 1 ? "FXAA" : "SSAA";
    case O_tf: return T(tf[v]);
    case O_zoom: case O_rumble: {
        const int x = r->opt == O_zoom ? nx_zoom[v] : nx_rumble[v];
        if (!x) return T(r->opt == O_zoom ? S_fx_off : S_rumble_off);
        snprintf(b, cap, r->opt == O_zoom ? "%d" : "%d %%", x);
        return b;
    }
    case O_prompts: return v == 0 ? "Nintendo Switch" : v == 1 ? "PlayStation" : "Xbox";
    case O_uilang: return v ? uilang_name[v - 1] : T(S_uilang_auto);
    }
    return v ? T(S_on) : T(S_off);
}
/* Draws the icon of a page in the side bar. */
static void rail_icon(int p, float cx, float cy, Uint32 c, Uint32 hole) {
    switch (p) {
    case 0: tri(cx + 2, cy, 17, 1, c); break;
    case 1:
        rrect(cx - 20, cy - 16, 40, 27, 5, c, 1);
        rrect(cx - 15.5f, cy - 11.5f, 31, 18, 2, hole, 1);
        rrect(cx - 9, cy + 13, 18, 4, 1, c, 1);
        break;
    case 2:
        rrect(cx - 21, cy - 11, 42, 20, 10, c, 1);
        rrect(cx - 21, cy - 2, 14, 14, 7, c, 1);
        rrect(cx + 7, cy - 2, 14, 14, 7, c, 1);
        rrect(cx - 15, cy - 3, 9, 3, 0, hole, 1);
        rrect(cx - 12, cy - 6, 3, 9, 0, hole, 1);
        rrect(cx + 7, cy - 4, 4.5f, 4.5f, 3, hole, 1);
        rrect(cx + 12.5f, cy - 7, 4.5f, 4.5f, 3, hole, 1);
        break;
    default:   /* a star */
        for (int j = (int)((cy - 20) * Z); j < (int)((cy + 20) * Z); j++)
            for (int i = (int)((cx - 20) * Z); i < (int)((cx + 20) * Z); i++) {
                int in = 0;
                for (int q = 0; q < 4; q++) {
                    const float x = (i + (q & 1 ? 0.75f : 0.25f)) / Z - cx, y = (j + (q & 2 ? 0.75f : 0.25f)) / Z - cy;
                    float a = atan2f(x, -y), r = sqrtf(x * x + y * y);
                    const float st = 6.2831853f / 5;
                    a = fabsf(a - st * floorf(a / st + 0.5f));
                    /* the edge from the point (18, 0) to the notch (7.6, st / 2) */
                    const float px = r * cosf(a), py = r * sinf(a), nx = 7.6f * cosf(st / 2), ny = 7.6f * sinf(st / 2);
                    in += (nx - 18) * py - ny * (px - 18) >= 0;
                }
                blend(i, j, c, in / 4.0f);
            }
    }
}
/* Place of a button of the side bar. */
static float rail_y(int p) { return 72 + p * 118.0f; }

/* Draws a row of the list. */
static void draw_row(float y, int on, const char *label, const Row *r) {
    const int pinkrow = on || (r && r->opt == K_PLAY);
    if (on) {
        rrect(X0 - 8, y - 7, X1 - X0 + 16, ROW_H + 16, 37, 0xFFFFFF, 1);
        rrect(X0 - 4, y - 3, X1 - X0 + 8, ROW_H + 8, 33, C_BG, 1);
    }
    rrect(X0, y + 4, X1 - X0, ROW_H, 29, pinkrow ? C_PINK_SH : C_CREAM_SH, 1);
    rrect(X0, y, X1 - X0, ROW_H, 29, pinkrow ? C_PINK : C_CREAM, 1);
    const Uint32 ink = pinkrow ? C_DARK : C_GREEN;
    const float my = y + ROW_H / 2;
    char b[300];
    if (!r) {
        text(1, label, X0 + 28, my, 0, ink, X1 - X0 - 56);
        return;
    }
    if (r->opt == K_PLAY) {
        text(1, label, (X0 + X1) / 2, my, 1, ink, 0);
        return;
    }
    text(1, label, X0 + 28, my, 0, ink, 560);
    if (r->opt == K_DISC) {
        const char *n = strrchr(nx_disc, '/');
        text(1, n ? n + 1 : T(S_disc_pick), X1 - 28, my, 2, ink, X1 - X0 - 56 - text_w(1, label) - 40);
    } else if (r->opt == K_QUIT)
        ;
    else if (r->chips == 2) {
        const int v = nx_opt[r->opt];
        rrect(X1 - 28 - 56, my - 14, 56, 28, 14, v ? (pinkrow ? C_DARK : C_PINK) : (pinkrow ? C_PINK_CHIP : C_OFF), 1);
        rrect(v ? X1 - 28 - 25 : X1 - 28 - 53, my - 11, 22, 22, 11, 0xFFFFFF, 1);
    } else if (r->chips == 1) {
        float x = X1 - 28;
        for (int v = r->n - 1; v >= 0; v--) {
            const char *t = value(r, v, b, sizeof b);
            const float w = text_w(1, t) + 32;
            const int c = nx_opt[r->opt] == v;
            x -= w;
            rrect(x, my - 19, w, 38, 19, c ? (pinkrow ? C_DARK : C_PINK) : (pinkrow ? C_PINK_CHIP : C_CHIP), 1);
            text(1, t, x + w / 2, my, 1, c ? (pinkrow ? C_PINK : 0xFFFFFF) : ink, 0);
            x -= 10;
        }
    } else {
        tri(X1 - 340, my, 9, -1, ink);
        tri(X1 - 34, my, 9, 1, ink);
        text(1, value(r, nx_opt[r->opt], b, sizeof b), X1 - 187, my, 1, ink, 270);
    }
}
/* Draws the background of the menu. */
static void background(void) {
    clip_y0 = 0, clip_y1 = 720;
    rrect(-4, -4, 1288, 728, 0, C_BG, 1);
    rrect(850, -420, 860, 700, 350, C_BG_LIGHT, 1);
    rrect(-300, 390, 800, 760, 380, C_BG_DARK, 1);
}
/* Draws the menu. */
void nx_menu_draw(SDL_Surface *s) {
    S = s;
    Z = s->h / 720.0f;
    background();
    rrect(-4, -4, RAIL_W + 4, 728, 0, C_RAIL, 1);
    for (int p = 0; p < 4; p++) {
        const float y = rail_y(p), cx = RAIL_W / 2;
        if (p == page) {
            rrect(cx - 30, y - 28, 60, 60, 15, C_PINK_SH, 1);
            rrect(cx - 30, y - 32, 60, 60, 15, C_PINK, 1);
        }
        rail_icon(p, cx, y - 2, p == page ? C_DARK : C_CREAM, p == page ? C_PINK : C_RAIL);
        text(2, T(pages[p].rail), cx, y + 48, 1, C_CREAM, RAIL_W - 8);
    }
    text(2, "L / R", RAIL_W / 2, 690, 1, C_HINT, 0);
    const char *title = picking ? T(S_rail_disc) : pages[page].title ? T(pages[page].title) : ver_title[nx_ver < 0 ? 0 : nx_ver];
    text(0, title, X0 + 6, 52, 0, C_PINK_SH, X1 - X0);
    text(0, title, X0 + 6, 48, 0, C_PINK, X1 - X0);
    if (picking) text_wrap(2, T(S_copy_here), X0 + 8, 86, X1 - X0 - 16, 24, C_CREAM, 1);

    const float y0 = list_y0();
    clip_y0 = y0 - 10, clip_y1 = LIST_Y1;
    clamp_scroll();
    if (picking) {
        for (int i = 0; i < nent; i++) {
            const float y = y0 + i * (ROW_H + ROW_GAP) - scroll;
            char b[300];
            if (y > LIST_Y1 || y + ROW_H < y0 - 20) continue;
            snprintf(b, sizeof b, "%s%s", ent[i].name, ent[i].dir ? "/" : "");
            draw_row(y, i == sel, b, NULL);
        }
        if (!nent) text(1, T(S_empty), X0 + 8, y0 + 40, 0, C_CREAM, X1 - X0);
    } else {
        const Row *r[16];
        const int n = rows_of(page, r);
        for (int i = 0; i < n; i++) if (i != sel) draw_row(y0 + i * (ROW_H + ROW_GAP) - scroll, 0, T(r[i]->label), r[i]);
        if (sel < n) draw_row(y0 + sel * (ROW_H + ROW_GAP) - scroll, 1, T(r[sel]->label), r[sel]);
    }
    clip_y0 = 0, clip_y1 = 720;
    const float m = max_scroll();
    if (m > 0) {
        const float v = LIST_Y1 - y0;
        rrect(X1 + 14, y0 + v * scroll / (v + m), 6, v * v / (v + m), 3, 0xFFFFFF, 0.4f);
    }
    if (err_text[0]) text(2, err_text, X0 + 8, 692, 0, 0xFFFFFF, X1 - X0);
    else if (low_mem && page == 0 && !picking) text(2, T(S_applet), X0 + 8, 692, 0, C_HINT, X1 - X0);
    else text(2, T(picking ? S_hint_files : S_hint), X0 + 8, 692, 0, C_HINT, X1 - X0);
}
/* Draws a screen with only one message. */
void nx_menu_notice(SDL_Surface *s, int string) {
    S = s;
    Z = s->h / 720.0f;
    background();
    text(1, T(string), 640, 360, 1, C_CREAM, 1200);
}
/* Sets the error that the menu shows. */
void nx_menu_error(const char *t) { snprintf(err_text, sizeof err_text, "%s", t); }

/* ---- input */
static void open_picker(void) {
    picking = 1;
    if (nx_disc[0]) {
        snprintf(cur, sizeof cur, "%s", nx_disc);
        strrchr(cur, '/')[1] = 0;
    } else
        strcpy(cur, NX_FOLDER);
    list_dir();
    if (!nent) {     /* (nothing there yet: the whole card) */
        strcpy(cur, "/");
        list_dir();
    }
}
/* Closes the list of files. */
static void close_picker(void) {
    picking = 0;
    page = 0;
    sel = nx_disc[0] ? 0 : 1;
    scroll = 0;
}
/* Starts the game, or asks for the disc image first. */
static int play(void) {
    if (nx_disc[0]) return NM_PLAY;
    open_picker();
    return NM_REDRAW;
}
static int activate(int dir) {   /* dir 0: A */
    if (picking) {
        if (dir || sel >= nent) return NM_NONE;
        if (ent[sel].dir) {
            if (strlen(cur) + strlen(ent[sel].name) + 2 < sizeof cur) {
                strcat(cur, ent[sel].name);
                strcat(cur, "/");
                list_dir();
            }
        } else {
            snprintf(nx_disc, sizeof nx_disc, "%.700s%.300s", cur, ent[sel].name);
            disc_changed();
            close_picker();
        }
        return NM_REDRAW;
    }
    const Row *r[16];
    const int n = rows_of(page, r);
    if (sel >= n) return NM_NONE;
    const Row *k = r[sel];
    if (k->opt < 0) {
        if (dir) return NM_NONE;
        if (k->opt == K_PLAY) return play();
        if (k->opt == K_QUIT) return NM_QUIT;
        open_picker();
        return NM_REDRAW;
    }
    nx_opt[k->opt] = (nx_opt[k->opt] + (dir ? dir : 1) + k->n) % k->n;
    return NM_REDRAW;
}
/* Handles a button of the controller. */
int nx_menu_key(int k) {
    const int n = list_n();
    err_text[0] = 0;
    switch (k) {
    case NK_UP: case NK_DOWN:
        if (n) sel = (sel + (k == NK_UP ? n - 1 : 1)) % n;
        show_sel();
        return NM_REDRAW;
    case NK_L: case NK_R:
        if (picking) {
            sel += k == NK_L ? -8 : 8;
            if (sel >= n) sel = n - 1;
            if (sel < 0) sel = 0;
            show_sel();
        } else {
            page = (page + (k == NK_L ? 3 : 1)) % 4;
            sel = 0;
            scroll = 0;
        }
        return NM_REDRAW;
    case NK_LEFT: return activate(-1);
    case NK_RIGHT: return activate(1);
    case NK_A: return activate(0);
    case NK_B:
        if (picking) {
            if (strlen(cur) > 1) {       /* up a folder; from the card's root, back to the options */
                cur[strlen(cur) - 1] = 0;
                strrchr(cur, '/')[1] = 0;
                list_dir();
            } else
                close_picker();
        } else {
            page = 0;
            sel = 0;
            scroll = 0;
        }
        return NM_REDRAW;
    case NK_PLUS: return picking ? NM_NONE : play();
    }
    return NM_NONE;
}
/* Handles the touch screen. */
int nx_menu_touch(int phase, float x, float y) {
    static float sx, sy, s0;
    static int dragging;
    if (phase == 0) {
        sx = x, sy = y, s0 = scroll;
        dragging = 0;
        return NM_NONE;
    }
    if (phase == 1) {
        if (!dragging && fabsf(y - sy) > 14 && sx > RAIL_W) dragging = 1;
        if (!dragging) return NM_NONE;
        const float was = scroll;
        scroll = s0 + sy - y;
        clamp_scroll();
        return scroll != was ? NM_REDRAW : NM_NONE;
    }
    if (dragging) return NM_NONE;
    err_text[0] = 0;
    if (x < RAIL_W) {
        for (int p = 0; p < 4; p++)
            if (fabsf(y - rail_y(p) - 10) < 56) {
                picking = 0;
                page = p;
                sel = 0;
                scroll = 0;
                return NM_REDRAW;
            }
        return NM_NONE;
    }
    const float y0 = list_y0();
    if (y < y0 - 6 || y > LIST_Y1 || x < X0 || x > X1) return NM_NONE;
    const int i = (int)((y - y0 + scroll) / (ROW_H + ROW_GAP));
    if (i < 0 || i >= list_n()) return NM_NONE;
    sel = i;
    if (!picking) {
        const Row *r[16];
        rows_of(page, r);
        if (r[i]->opt >= 0 && r[i]->n > 2 && x > X1 - 370 && x < X1 - 187) return activate(-1);
    }
    return activate(0);
}

/* Sets up the menu: folders, language and options. */
int nx_menu_open(const char *sd, const char *fdir, const char *lang, int low_memory) {
    snprintf(sd_root, sizeof sd_root, "%s", sd);
    snprintf(font_dir, sizeof font_dir, "%s", fdir);
    low_mem = low_memory;
    for (int i = 0; i < NX_UILANGS; i++) if (!strncmp(lang, nx_uilang[i], 2)) sys_lang = i;
    if (TTF_Init() < 0) return -1;
    find_disc();
    disc_changed();
    close_picker();
    return 0;
}
/* Frees the menu's fonts and lists. */
void nx_menu_close(void) {
    for (int k = 0; k < 3; k++) {
        if (fonts[k]) TTF_CloseFont(fonts[k]);
        fonts[k] = NULL;
    }
    free(ent);
    ent = NULL;
    nent = 0;
    TTF_Quit();
}
