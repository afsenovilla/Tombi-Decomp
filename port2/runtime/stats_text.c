/* The stats screen after the ending (AP / Play Time / Events Found / Events Cleared) in the game's language.
 *
 * Every retail disc shows it in English: drawGameStats (X013) draws four lists of 8 x 16 glyph sprites, { x, y, u, v }
 * up to x = -1, the same lists in every X?13.  port/fixes.txt asks port_stats_row for the list of each row and adds
 * port_stats_dx() to the x of the numbers.  A translated label is a list of the same kind, made here: the font page the
 * screen uses (tpage 0xE, on PAL: the memory card screen's font) has the whole of Latin-1, whatever the language.  The
 * labels end where the English ones do (x 160); when one is too long to leave MARGIN px on its left, the whole block
 * (labels and numbers) moves right.
 *
 * The testing languages (--text-patch patches/pl_test, hy_test, ru_test; told by the patch's title, shims/tpatch.c):
 * Polish is written without letters the page lacks.  The Armenian and Russian letters are those of the memory card font
 * their graphics pack (--gfx-recipe) holds, drawn as flat TILE runs in the font's own CLUT: the pack puts them in VRAM
 * only while a menu shows them.  Without the pack the labels stay in English, as the rest of the menus' graphics. */
#include <string.h>
#include "port_runtime.h"

extern int port_lang;
extern const unsigned short *port_tex_patch_data(int x, int y, int w, int h);     /* shims/gpu.c */
extern const unsigned short *port_gpu_vram(int x, int y, int w, int h);
extern void port_lx_tile(int ot, int x, int y, int w, int h, unsigned short rgb15);   /* runtime/launcher_exit.c */

int port_text_testlang;   /* set by shims/tpatch.c: 0 none, 1 Polish, 2 Armenian, 3 Russian */

enum { ROWS = 4, END_X = 160, MARGIN = 16, MAXLEN = 24, CLUT_X = 288, CLUT_Y = 480, OT = 5 * 4 };

/* row 0 is "AP" in every language (as in the HUD); UTF-8; at most 23 letters */
static const char *const labels[9][ROWS - 1] = {
    { 0, 0, 0 },   /* English: the disc's own lists */
    { "Temps de jeu", "Évènements trouvés", "Évènements terminés" },
    { "Spielzeit", "Ereignisse gefunden", "Ereignisse erledigt" },
    { "Tempo di gioco", "Eventi trovati", "Eventi completati" },
    { "Speeltijd", "Gebeurtenissen gevonden", "Gebeurtenissen voltooid" },
    { "Tiempo de juego", "Eventos encontrados", "Eventos completados" },
    { "Tempo de jogo", "Eventos encontrados", "Eventos concluídos" },
    { "Speltid", "Hittade händelser", "Avklarade händelser" },
    { "Spilletid", "Fundne begivenheder", "Fuldførte begivenheder" },
};
static const char *const test_labels[3][ROWS - 1] = {
    { "Czas gry", "Zadania odkryte", "Zadania wykonane" },
    { "Խաղի ժամանակ", "Գտնված դեպքեր", "Ավարտված դեպքեր" },
    { "Время игры", "Событий найдено", "Событий завершено" },
};

/* the letters of a pack's memory card font, in the order of its 8 x 16 cells (32 a row); '_' = a cell not used here */
typedef struct {
    int x, y, w, h;   /* the pack's rect (VRAM words, rows) */
    const char *order;
} PackFont;
#if PORT_VERSION_USA
static const PackFont pack_hy = { 128, 56, 64, 48,
    "ԱԲԳԴԵԶԷԸԹԺԻԼԽԾԿՀՁՂՃՄՅՆՇՈՉՊՋՌՍՎՏՑ" "ՐՒՓՔՕՖաբգդեզէըթժիլխծկհձղճմյնշոչպ" "ջռսվտրցւփքօֆ" };
static const PackFont pack_ru = { 128, 56, 64, 48,
    "АВСЕНКМОРТХасеорхуБГДЁЖЗИЙЛПУФЦЧ" "ШЩЪЫЬЭЮЯ__бвгдёжзийклмнптфцчшщъы" "ьэюя" };
#else
static const PackFont pack_hy = { 128, 80, 64, 48,
    "ԱԲԳԴԵԶԷԸԹԺԻԼԽԾԿՀՁՂՃՄՅՆՇՈՉՊՋՌՍՎՏՐ" "ՑՒՓՔՕՖաբգդեզէըթժիլխծկհձղճմյնշոչպ" "ջռսվտրցւփքօֆ" };
static const PackFont pack_ru = { 128, 96, 64, 32,
    "БГДЁЖЗИЙЛПУФЦЧШЩЪЫЬЭЮЯ__________" "бвгдёжзийклмнптфцчшщъыьэюя" };
#endif

/* Reads the next letter of a UTF-8 text. */
static unsigned utf8(const char **s) {
    unsigned c = (unsigned char)*(*s)++;
    if (c >= 0xC0) c = (c & 31) << 6 | ((unsigned char)*(*s)++ & 63);   /* (two bytes: all of the above) */
    return c;
}
/* How many letters a text has. */
static int length(const char *s) {
    int n = 0;
    for (; *s; n++) utf8(&s);
    return n;
}
/* Place of a letter in a font. */
static int pack_cell(const PackFont *f, unsigned c) {
    const char *s = f->order;
    for (int i = 0; *s; i++) if (utf8(&s) == c) return i;
    return -1;
}
/* the Latin letter of the disc's font with the shape of a Cyrillic one the pack does not redraw */
static unsigned latin_twin(unsigned c) {
    static const char cyr[] = "АВСЕНКМОРТХасеорху", lat[] = "ABCEHKMOPTXaceopxy";
    const char *s = cyr;
    for (int i = 0; *s; i++) if (utf8(&s) == c) return (unsigned char)lat[i];
    return c;
}

/* The font for a language that the game does not have. */
static const PackFont *pack(void) { return port_text_testlang == 2 ? &pack_hy : port_text_testlang == 3 ? &pack_ru : 0; }
/* the three labels, 0 = the disc's */
static const char *const *table(void) {
#if !PORT_VERSION_USA
    if (port_lang > 0 && port_lang < 9) return labels[port_lang];
#endif
    if (port_text_testlang < 1 || port_text_testlang > 3) return 0;
    const PackFont *f = pack();
    if (f && !port_tex_patch_data(f->x, f->y, f->w, f->h)) return 0;
    return test_labels[port_text_testlang - 1];
}
/* How far to move the texts of the final screen to the side. */
int port_stats_dx(void) {
    const char *const *t = table();
    int x0 = MARGIN;
    if (!t) return 0;
    for (int i = 0; i < ROWS - 1; i++) {
        int x = END_X - 8 * length(t[i]);
        if (x < x0) x0 = x;
    }
    return MARGIN - x0;
}

/* a letter of the pack at (x, y) */
static void draw_cell(const PackFont *f, int cell, int x, int y) {
    const unsigned short *px = port_tex_patch_data(f->x, f->y, f->w, f->h);
    const unsigned short *clut = port_gpu_vram(CLUT_X, CLUT_Y, 16, 1) + CLUT_Y * 1024 + CLUT_X;
    int cu = cell % 32 * 8, cv = cell / 32 * 16;
    if (!px || cu / 4 + 2 > f->w || cv + 16 > f->h) return;
    for (int r = 0; r < 16; r++) {
        const unsigned short *p = px + (cv + r) * f->w + cu / 4;
        unsigned t = p[0] | (unsigned)p[1] << 16;
        for (int i = 0; i < 8;) {
            int c = t >> (4 * i) & 15, j = i + 1;
            while (j < 8 && (int)(t >> (4 * j) & 15) == c) j++;
            if (clut[c]) port_lx_tile(OT, x + i, y + r, j - i, 1, clut[c]);
            i = j;
        }
    }
}

typedef struct {
    short x, y;
    unsigned char u, v;
} Glyph;
/* drawGameStats: the glyph list of a row (0..3) to draw in place of the disc's */
void *port_stats_row(int row, void *disc) {
    static Glyph out[MAXLEN + 1];
    const Glyph *d = disc;
    const char *const *t = table();
    int dx, n = 0;
    if (!t) return disc;
    dx = port_stats_dx();
    if (row == 0) {
        for (; d->x != -1 && n < MAXLEN; d++, n++) {
            out[n] = *d;
            out[n].x = (short)(d->x + dx);
        }
    } else {
        const char *s = t[row - 1];
        const PackFont *f = pack();
        int x = END_X - 8 * length(s) + dx;
        for (; *s && n < MAXLEN; x += 8) {
            unsigned c = utf8(&s);
            int cell = f ? pack_cell(f, c) : -1;
            if (c == ' ') continue;
            if (cell >= 0) {
                draw_cell(f, cell, x, d->y);
                continue;
            }
            c = latin_twin(c);
            out[n].x = (short)x;
            out[n].y = d->y;
#if PORT_VERSION_USA   /* (capitals at v 168; the small letters one cell further right than in ASCII, v 184) */
            out[n].u = (unsigned char)((c & 31) * 8 + (c >= 0x60 ? 8 : 0));
            out[n].v = c >= 0x60 ? 184 : 168;
#else                  /* (ASCII from v 48, the accented letters from v 96, 32 a row; the page has the a with
                          a tilde and the a with a diaeresis the other way round) */
            if ((c & ~0x20u) == 0xC3) c++;
            else if ((c & ~0x20u) == 0xC4) c--;
            c = c >= 0xC0 ? c - 0x60 : c - 0x20;
            out[n].u = (unsigned char)((c & 31) * 8);
            out[n].v = (unsigned char)(48 + (c >> 5) * 16);
#endif
            n++;
        }
    }
    out[n].x = -1;
    return out;
}
