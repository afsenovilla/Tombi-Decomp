/* Proportional spacing for the place names of the memory card save list (on by default, --memcard-mono turns it off,
 * --memcard-prop GAP,SPACE tunes it; port/fixes.txt hooks in memCardDrawFileLocation and memCardDrawString).
 *
 * The retail memCardDrawString advances every glyph of MEMCARD_FONT by its cell width (8 px), so a place name is
 * monospaced and the longest Spanish ones do not fit the row (230 px from x 64 to the frame's inner edge at x 293).
 * In the 8 x 8 cells a wide letter fills columns 1-7 (ink, then its shadow), a narrow one sits in the middle ('i' in
 * columns 3-4, 'l' in 2-4).  With the option on (the default), a glyph of a place name is drawn from its first opaque
 * column and advances by its opaque width (first to last opaque texel column of the glyph as it is in VRAM: ink plus
 * shadow, read from the user's own font upload at run time, so no glyph data in the port) plus port_mc_prop_gap; a
 * glyph with no opaque texel (the space) advances port_mc_prop_space.  Only memCardDrawFileLocation turns it on, so the
 * messages, the footer and the empty-slot label keep the retail spacing. */

#include "port_runtime.h"

extern const unsigned short *port_gpu_vram(int x, int y, int w, int h);

int port_mc_prop = 1;           /* on by default; --memcard-mono: off (retail 8-px cells) */
int port_mc_prop_gap = 1;       /* px after a glyph's shadow */
int port_mc_prop_space = 4;     /* advance of an empty glyph (the space) */
int port_mc_prop_on;            /* set around memCardDrawFileLocation's memCardDrawString call */
int port_mc_last_x;             /* start of the last advancing glyph's cell (a flag glyph is placed from it) */
int port_str_fit;               /* subScreenDrawString spreads a longer line over this many px (fixes.txt: popups) */
int port_mc_box_dx;             /* the memory card message box moved right by this (fixes.txt: a wide title word) */
int port_mc_left;               /* first opaque column of the glyph port_mc_advance measured (drawn that much left) */
int port_mc_grow;               /* the save list's slot boxes are this much taller (fixes.txt: tall letters) */

/* the last span measured per character code (key: where and how it was drawn) */
static struct {
    unsigned key;
    signed char l, r;
} cache[256];

/* first opaque column (*l) and last + 1 (return value; 0 = empty) of the w x h glyph at (u, v) of texture page
   tpage (4 / 8 bpp), CLUT clut */
static int ink_span(int tpage, int clut, int u, int v, int w, int h, int *l) {
    int tx = (tpage & 15) * 64,
        ty = ((tpage >> 4) & 1) * 256,
        depth = (tpage >> 7) & 3;
    int cx = (clut & 0x3F) * 16,
        cy = (clut >> 6) & 0x1FF;
    *l = 0;
    if (depth > 1 || w <= 0 || h <= 0) return w;
    int texel_shift = depth == 0 ? 2 : 1,
        span_words = ((u + w - 1) >> texel_shift) - (u >> texel_shift) + 1;
    const unsigned short *vram = port_gpu_vram(tx + (u >> texel_shift), ty + v, span_words, h);
    port_gpu_vram(cx, cy, depth == 0 ? 16 : 256, 1);
    const unsigned short *pal = vram + cy * 1024 + cx;
    int left = w, right = 0;
    for (int j = 0; j < h; j++) {
        const unsigned short *row = vram + ((ty + v + j) & 511) * 1024;
        for (int i = 0; i < w; i++) {
            int uu = u + i, idx;
            unsigned short word = row[(tx + (uu >> texel_shift)) & 1023];
            idx = depth == 0 ? (word >> ((uu & 3) * 4)) & 15 : (word >> ((uu & 1) * 8)) & 255;
            if (pal[idx]) {
                if (i < left) left = i;
                if (i + 1 > right) right = i + 1;
            }
        }
    }
    *l = right ? left : 0;
    return right;
}

/* the advance of glyph c (cell w x h at u, v) under the option; port_mc_left = how far left to draw it */
int port_mc_advance(int tpage, int clut, int u, int v, int w, int h, int c) {
    unsigned key = ((unsigned)tpage << 22) ^ ((unsigned)clut << 6) ^ ((unsigned)u << 14) ^ ((unsigned)v << 4) ^
                   (unsigned)w ^ ((unsigned)h << 24) ^ 1u;
    int l, r;
    c &= 255;
    port_mc_left = 0;
    if (w > 8) return w;                    /* the 12 x 12 button icons keep their cell */
    if (cache[c].key == key) {
        l = cache[c].l;
        r = cache[c].r;
    } else {
        r = ink_span(tpage, clut, u, v, w, h, &l);
        /* an empty read is never cached */
        if (r) {
            cache[c].key = key;
            cache[c].l = (signed char)l;
            cache[c].r = (signed char)r;
        }
    }
    if (r <= 0) return port_mc_prop_space;
    port_mc_left = l;
    return r - l + port_mc_prop_gap;
}

/* A place name still wider than the row (Russian, up to 35 letters): port_mc_fit measures it before it is drawn and
 * port_mc_trim gives, letter by letter, the pixels to take off so that the whole name ends inside the frame. */
#define MC_ROW 230
int port_mc_mono_over;          /* the name is wider than the row at the retail cell width (USA keeps that when it fits) */
static int fit_over, fit_n, fit_k;

/* Measures a line of the memory card screen, to see if it fits. */
void port_mc_fit(const unsigned short *str, const unsigned char *font, int tpage, int clut) {
    int w = 0, cells = 0;
    fit_n = fit_k = 0;
    for (; (short)*str >= 0 || (short)*str == -3; str++) {
        const unsigned char *g = font + *str * 5;
        unsigned char own[5];
        if (*str >= 0x800) {        /* USA: a letter the port adds (fixes.txt, subScreenDrawString_scus94236) */
            int k = *str & 0x3FF, h = *str >= 0xC00 ? 16 : 8;
            own[0] = 128 + (k & 15) * 8;
            own[1] = (k >> 4) * h;
            own[2] = 8;
            own[3] = h;
            own[4] = 0;
            g = own;
        }
        if ((short)*str == -3 || g[4]) continue;
        w += port_mc_advance(tpage, clut, g[0], g[1], g[2], g[3], *str);
        cells += g[2];
        fit_n++;
    }
    port_mc_mono_over = cells > MC_ROW;
    fit_over = w > MC_ROW ? w - MC_ROW : 0;
}

/* How many pixels to take off the next letter so that the line fits. */
int port_mc_trim(void) {
    if (!fit_over || fit_k >= fit_n) return 0;
    fit_k++;
    return fit_k * fit_over / fit_n - (fit_k - 1) * fit_over / fit_n;
}

/* The Yes / No highlight of the memory card messages 7, 12 and 16 (memCardDrawMessage, port/fixes.txt).  The retail
 * tile rects (MEMCARD_YESNO_TILE_RECTS*) are fixed for the disc's own words: a text patch that writes other words on
 * the choice line ("Tak   Nie") left the tile over part of a word.  The words are the two runs of glyphs of the
 * message's last line that has any (the messages are monospaced: 8 px a glyph, the text starts 8 px into the box at
 * boxx); when the chosen word is not inside the retail tile, the tile is put on it: as wide as the wider word (at
 * least the retail width), centred on the word.  The disc's own texts keep their tiles. */
void port_mc_yesno(const unsigned short *str, const unsigned char *font, int cursor, int boxx, short *x0, short *w) {
    int col = 0, n = 0, a[4], b[4], la[4], lb[4], ln = 0, in = 0;
    if (!str || !font || cursor < 0 || cursor > 1) return;
    for (int guard = 0; guard < 400; guard++) {
        short c = (short)*str++;
        if (c == -1 || c == -3) {
            if (in) b[n++] = col;
            if (n) {
                ln = n;
                for (int i = 0; i < n; i++) la[i] = a[i], lb[i] = b[i];
            }
            if (c == -1) break;
            col = n = in = 0;
            continue;
        }
        if (c == -7 || c == -5) continue;
        if (c == -6) {
            str += 3;
            continue;
        }
        if (c < 0 || (c < 0x800 && !font[c * 5 + 2])) continue; /* (w 0: draws nothing, does not advance; from 0x800: a
                                                                 * text patch's own glyph on the USA disc, 8 px) */
        if (c == (PORT_VERSION_USA ? 106 : 0)) {        /* the space (the USA small font: ASCII + 74) */
            if (in && n < 4) b[n++] = col;
            in = 0;
        } else if (!in && n < 4) {
            a[n] = col;
            in = 1;
        }
        col++;
        if (n >= 4) in = 0;
    }
    if (ln != 2) return;
    int wx0 = boxx + 8 + 8 * la[cursor], wx1 = boxx + 8 + 8 * lb[cursor];
    if (wx0 >= *x0 && wx1 <= *x0 + *w) return;
    int W = *w;
    for (int i = 0; i < 2; i++) if (8 * (lb[i] - la[i]) > W) W = 8 * (lb[i] - la[i]);
    *x0 = (short)(wx0 - (W - (wx1 - wx0)) / 2);
    *w = (short)W;
}

/* The green box of the controls screen's layout name (buttonConfigDrawCursor, port/fixes.txt): 64 px in the code, which
 * is "Default" (7 glyphs from x 0x20, the box from 0x1C).  A longer name of a text patch ("Standard", 8 glyphs) ran out
 * of it: the box is as wide as the name plus 4 px each side, never narrower than the retail one.  str: the options
 * screen's string (s16 glyph ids, -1 ends; titleDrawString's control codes), font: its 5-byte glyph records. */
int port_opt_name_box(const short *str, const unsigned char *font, int retail) {
    int w = 0;
    if (!str || !font) return retail;
    for (int guard = 0; guard < 64; guard++) {
        short c = *str++;
        if (c == -1 || c == -3) break;
        if (c == -7 || c == -5) continue;
        if (c == -6) {
            str += 3;
            continue;
        }
        if (c >= 0) w += font[c * 5 + 2];
    }
    return w + 8 > retail ? w + 8 : retail;
}
