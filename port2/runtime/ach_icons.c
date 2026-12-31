/*
 * ach_icons.c - the achievements' own pictures, made like Steam's (port only)
 *
 * Why: the user wants every achievement to have its own picture and to look like the icons of the Steam edition
 * (2026-12-17, "recreado pixel a pixel o lo más parecido"); the event icons of the pause menu were shared and small.
 *
 * What: a 128 x 128 picture per achievement (port_ach_art), made the first time it is needed from the player's disc:
 *   - Steam's twenty sprite icons: the same game sprite (an Evil Pig, the pants, the vitality ring, Tomba laughing,
 *     an event icon, the Math Bead, the exp gauge's ball and "10"...) with a one-pixel black edge, scaled and placed
 *     as in Steam's icon (the scale and place were measured on Steam's icons: ICON[] below), over a pink background
 *     drawn here: the base pink, rows of "TOMBA!" in Luckiest Guy (light pink, a dark pink edge, a pale halo,
 *     tilted) and small hearts;
 *   - the platinum "Ore! Tomba!" (the port's own, Steam has none): Tomba cheering on a silver version of the pattern
 *     in a gold ring;
 *   - the eleven of Steam that are scenes of the game: not made yet (the event icon on the pattern meanwhile).
 * The sprites' place on the disc comes from tools/ach_icon_table.py (ach_icon_parts.inc: names and offsets only).
 * A file the disc lacks leaves that picture out (port_ach_art returns 0) and the callers draw the event icon.
 *
 * Tests: --ach-icons-dump DIR writes every picture (art_NN.rgba, 128 x 128 RGBA) and every sprite before scaling
 * (spr_NN.rgba: u16 w, u16 h, then RGBA) and quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_assets.h"

#define S 128   /* the picture's side */

typedef struct {
    unsigned char res;
    unsigned short stride;
    unsigned off;
    unsigned char sh, w, h;
    short x, y;
    unsigned char cres;
    unsigned short coff;
} AipPart;
typedef struct {
    unsigned char w, h, first, n;
} AipFrame;
#include "ach_icon_parts.inc"
enum { F_PANTS, F_VITALITY, F_TOMBA, F_PIG_FIRE, F_PIG_GHOST, F_PIG_MOUSE, F_PIG_STORM, F_PIG_WATER, F_PIG_FOREST,
       F_PIG_JUNGLE, F_PIG_REAL, F_RACE0, F_RACE_MIN = F_RACE0 + 10, F_RACE_SEC, F_PIGFLY, F_DWARF, F_END };
typedef char aip_frames_match[(int)(sizeof AIP_FRAMES / sizeof AIP_FRAMES[0]) == F_END ? 1 : -1];

/* where the sprite comes from */
enum { SRC_NONE, SRC_SPR, SRC_WPP, SRC_EVENT, SRC_ITEM, SRC_EXP, SRC_FRUIT, SRC_PLAT, SRC_CLUB, SRC_SPEED,
       SRC_BACON, SRC_TOUCH, SRC_PIGFLY, SRC_BEADS, SRC_OVERFLOW, SRC_BELLS, SRC_ITEMCELL, SRC_STARTED, SRC_LIVES, SRC_DWARVES, SRC_FRIENDS };
#define NART 55   /* Steam's 31, the platinum, Tomba Club, the three speedruns, the user's six ideas (Ten-Second Bacon: one
                     per Evil Pig), Leftovers, For Whom the Bell Tolls, Signs? What Signs?,
                     Just As I Started, Get a Life, Proof of Friendship */
typedef struct {
    unsigned char src;
    short n;          /* SPR: AIP_FRAMES index; WPP: Tomba's frame; EVENT / ITEM: its number; EXP: the colour */
    short k;          /* the scale: pixels of Steam's 256 px icon per sprite pixel, in 1/100 */
    short x, y;       /* the sprite's top left in Steam's 256 px icon */
    signed char sx, sy;   /* Steam's black shadow: the sprite's shape drawn this far right / down under it (0, 0: none),
                             256 px units */
    unsigned char flip;   /* 1: mirrored (Steam's laugh) */
} Icon;
/* in the order of achievements.c list[] (= the order of Steam's page); scale, place and shadow measured on Steam's
   icons (256 px): the sprite's colours against Steam's, the best of a search over scale and place */
static const Icon ICON[NART] = {
    {SRC_NONE}, {SRC_NONE}, {SRC_NONE}, {SRC_NONE},               /* fog .. dwarf language: scenes */
    {SRC_DWARVES},                                                 /* seven dwarves: the seven rescued dwarves */
    {SRC_WPP, 190, 1020, -61, 10, 0, 0, 1},                        /* laugh (mirrored) */
    {SRC_WPP, 233, 1030, -22, -32, 0, 0},                          /* pout */
    {SRC_NONE}, {SRC_NONE}, {SRC_NONE},                            /* civilized world, ready set go, phoenix */
    {SRC_EVENT, 28, 768, 35, 66, 0, 0},                               /* animal dash */
    {SRC_EVENT, 8, 768, 35, 66, 0, 0},                                /* be like water */
    {SRC_EVENT, 153, 768, 35, 66, 0, 0},                              /* deep blue */
    {SRC_NONE}, {SRC_NONE},                                        /* gold medal, golden items */
    {SRC_SPR, F_PANTS, 767, 43, 62, 0, 0},                            /* shred threads */
    {SRC_ITEM, 76, 1350, 47, 47, 0, 0},   /* (Steam's bead is drawn anew, rounder: ours as big) */                                /* math lessons */
    {SRC_NONE},                                                    /* green thumb */
    {SRC_EXP, 0, 764, 51, 63, 0, 0},                                  /* fire fighter */
    {SRC_EXP, 1, 762, 51, 63, 0, 0},                                  /* wind walker */
    {SRC_EXP, 2, 768, 51, 62, 0, 0},                                  /* water dancer */
    {SRC_FRUIT, 0, 508, 15, 16, 0, 0},                         /* cat's nine lives */
    {SRC_SPR, F_TOMBA, 707, 42, 43, 0, 0},                            /* eventful evening */
    {SRC_SPR, F_PIG_FIRE, 324, 12, 8, 10, 0},
    {SRC_SPR, F_PIG_GHOST, 328, 6, 47, 10, 0},
    {SRC_SPR, F_PIG_MOUSE, 330, 47, 40, 10, 0},
    {SRC_SPR, F_PIG_STORM, 328, 50, 53, 10, 0},
    {SRC_SPR, F_PIG_WATER, 334, 44, 12, 10, 0},
    {SRC_SPR, F_PIG_FOREST, 334, 44, 22, 10, 0},
    {SRC_SPR, F_PIG_JUNGLE, 333, 51, 48, 10, 0},
    {SRC_SPR, F_PIG_REAL, 322, 31, 0, 10, 0},
    {SRC_PLAT, 0, 0, 0, 0, 1},                                     /* Ore! Tomba! */
    {SRC_CLUB},                                                    /* Tomba Club (secret, the port's own) */
    {SRC_SPEED, 0}, {SRC_SPEED, 1}, {SRC_SPEED, 2},                /* speedruns: under 3 h, 2 h, 1 h 15 (secret) */
    {SRC_NONE},                                                    /* Running on Fumes: a scene (the race's finish,
                                                                      the game's HUD with its nearly empty gauge) */
    {SRC_BACON, F_PIG_FIRE}, {SRC_BACON, F_PIG_GHOST}, {SRC_BACON, F_PIG_MOUSE}, {SRC_BACON, F_PIG_STORM},
    {SRC_BACON, F_PIG_WATER}, {SRC_BACON, F_PIG_FOREST}, {SRC_BACON, F_PIG_JUNGLE}, {SRC_BACON, F_PIG_REAL},
    {SRC_TOUCH},                                                   /* Can't Touch This */
    {SRC_PIGFLY},                                                  /* When Pigs Fly */
    {SRC_BEADS},                                                   /* By the Numbers */
    {SRC_OVERFLOW},                                                /* Overflowing */
    {SRC_NONE},                                                    /* Leftovers (secret): a scene, the "2" plaque up close */
    {SRC_BELLS},                                                   /* For Whom the Bell Tolls */
    {SRC_NONE},                                                    /* Signs? What Signs?: a scene, a save signpost */
    {SRC_STARTED},                                                 /* Just As I Started */
    {SRC_LIVES, 0, 600, 28, 56, 10, 0},                            /* Get a Life: the HUD's lives with 50 in it */
    {SRC_FRIENDS},                                                 /* Proof of Friendship: its four events' icons */
};

/* ---- disc files (the USA disc names three of them otherwise) */
static const char *disc_name(const char *n) {
#if PORT_VERSION_USA
    if (!strcmp(n, "SYSTEM/A10003.GAM")) return "SYSTEM/A00003.GAM";
    if (!strcmp(n, "AREA00/A004.000")) return "AREA00/A005.000";
    if (!strcmp(n, "SYSTEM/A02600.000")) return "SYSTEM/A00077.000";   /* (the Lava Caves' winged fork pig) */
#endif
    return n;
}
static unsigned char *files[sizeof AIP_FILES / sizeof AIP_FILES[0]];
static unsigned file_n[sizeof AIP_FILES / sizeof AIP_FILES[0]];
/* Reads one of the disc's graphics files, once. */
static const unsigned char *aip_file(int i, unsigned *n) {
    if (!files[i]) files[i] = pa_read(disc_name(AIP_FILES[i]), &file_n[i]);
    *n = file_n[i];
    return files[i];
}

static unsigned c16(unsigned w) {   /* a PS1 colour as 0xAABBGGRR (5 -> 8 bits as the extractor: x8 + x / 4) */
    unsigned r = w & 31, g = w >> 5 & 31, b = w >> 10 & 31;
    r = r << 3 | r >> 2, g = g << 3 | g >> 2, b = b << 3 | b >> 2;
    return 0xFF000000u | b << 16 | g << 8 | r;
}
/* Reads a 16-bit value from a file. */
static unsigned rd16(const unsigned char *d, unsigned word) { return d[word * 2] | d[word * 2 + 1] << 8; }

/* ---- the sprite of one picture, before scaling: RGBA (0xAABBGGRR) at sp, spw x sph */
#define SPMAX 96
static unsigned sp[SPMAX * SPMAX];
static int spw, sph;

static int spr_x0;   /* the first column taken (a frame wider than SPMAX is taken in pieces: the race's gauge) */
static int spr_frame(int f) {
    const AipFrame *fr = &AIP_FRAMES[f];
    memset(sp, 0, sizeof sp);
    spw = fr->w - spr_x0, sph = fr->h;
    if (spw > SPMAX) spw = SPMAX;
    if (spw <= 0 || sph > SPMAX) return 0;
    for (int k = 0; k < fr->n; k++) {
        const AipPart *p = &AIP_PARTS[fr->first + k];
        unsigned n, cn;
        const unsigned char *d = aip_file(p->res, &n), *c = aip_file(p->cres, &cn);
        if (!d || !c || (p->coff + 16u) * 2 > cn) return 0;
        for (int j = 0; j < p->h; j++)
            for (int i = 0; i < p->w; i++) {
                unsigned t = p->sh + i, a = p->off + j * p->stride + t / 4, x = p->x + i - spr_x0, y = p->y + j;
                if ((a + 1) * 2 > n) return 0;
                unsigned ix = rd16(d, a) >> 4 * (t & 3) & 15;
                if (ix && x < (unsigned)spw && y < (unsigned)sph) sp[y * SPMAX + x] = c16(rd16(c, p->coff + ix));
            }
    }
    return 1;
}

/* Tomba Club's Tomba dabbing: the fan picture the user sent (2026-12-17, "replicate this"), read back at its own pixel
   size, as indices into Tomba's palette (. = clear, 1-9 A-F = colours 1..15 of AREA00/CLUT01 row 0, G-K = the pants'
   colours 9..13 of row 1); the colours come from the disc */
static const char *const DAB[] = {
    ".........9.............................",
    "........9B.............................",
    ".......9BB.............................",
    ".......9CA.............................",
    "......9DB9......AA9....................",
    ".....9DCB9...9CDDC9....78..............",
    "....9DDBA9.9BDDCB9...38888.............",
    "....BDCBA9ACDDCA9...888888.............",
    "...9DDCBAADDCCAA99998888887............",
    "...9DCBBABCCBA9BDDD888855..............",
    "..9BCCBAABCBA9DDDC788772...............",
    "..ACCBAABCBABDDCC7787648......33466753.",
    "..ACBAAACCAACCCB76777773..3357777776653",
    "..9BAAACCBACCC8887774333256776678877654",
    "..9ABBBCBBCC677887643356677777678877764",
    "9BCCCCCCBBB888776437277767777766777532.",
    "..9ACCCBBB78887453577777667776545......",
    ".9BCCCBB277787742116777766644..........",
    ".9BBAA92887777429115766544.............",
    ".9A9992888775442A94554322..............",
    ".....937887643292458753................",
    ".....267777332884587743................",
    ".....157763688888887553................",
    "......36754788848876664................",
    "......245353333777657753...............",
    "........63348876665877649..............",
    ".........2467763358777643..............",
    "..........244564678777753..............",
    "..........2467776777IIIIIH.............",
    "...........3567736HKJJJIIH.............",
    "..........J445677IJJJJJKJIG............",
    "........GIJJIIIIIJJJJJJJJKIG...........",
    ".......GHJJJIIIIKKJJIIIJJJJJI..........",
    ".......JJKJIIIIIIIIHHHIJKJ874..........",
    ".......7IJIIIII111111GHII78875.........",
    ".......78IIIIHH11....11HI478886........",
    ".......877HHG11........1H3678886.......",
    "........567765............3578888......",
    "........2567773............4567888.....",
    "........88887783............356777763..",
    ".....68888777778...........9677678873..",
};
/* Builds the frame of the player doing the "dab", from the drawing above and the game's colours. */
static int dab_frame(void) {
    unsigned cn;
    const unsigned char *c = 0;
    for (int i = 0; i < (int)(sizeof AIP_FILES / sizeof AIP_FILES[0]); i++)
        if (!strcmp(AIP_FILES[i], "AREA00/CLUT01.GAM")) c = aip_file(i, &cn);
    if (!c || cn < 512 + 32) return 0;
    sph = (int)(sizeof DAB / sizeof DAB[0]), spw = (int)strlen(DAB[0]);
    for (int y = 0; y < sph; y++)
        for (int x = 0; x < spw && DAB[y][x]; x++) {
            char k = DAB[y][x];
            int ix = k >= '1' && k <= '9' ? k - '0' : k >= 'A' && k <= 'F' ? k - 'A' + 10 : k >= 'G' && k <= 'K' ? 256 + 9 + k - 'G' : 0;
            if (ix) sp[y * SPMAX + x] = c16(rd16(c, ix));
        }
    return 1;
}

/* Tomba's big frames (WPP: a table of flag-byte RLE items, each u16 W words, u16 H, then 4 bpp rows; tools/wpp.py),
   with his palette: AREA00/CLUT01 row 0 */
static int wpp_frame(int f) {
    unsigned n, cn, o0, o1;
    const unsigned char *d, *c;
    static unsigned char out[4 + 64 * 2 * SPMAX];
    unsigned on = 0;
    int fi = -1;
    for (int i = 0; i < (int)(sizeof AIP_FILES / sizeof AIP_FILES[0]); i++)
        if (!strcmp(AIP_FILES[i], "AREA00/CLUT01.GAM")) fi = i;
    d = pa_read(disc_name("AREA00/A004.000"), &n);
    c = fi >= 0 ? aip_file(fi, &cn) : 0;
    if (!d || !c || n < 8 || cn < 32) return free((void *)d), 0;
    unsigned cnt = d[0] | d[1] << 8 | d[2] << 16 | (unsigned)d[3] << 24;
    if ((unsigned)f + 1 >= cnt || 4 + 4 * (unsigned)f + 8 > n) return free((void *)d), 0;
    memcpy(&o0, d + 4 + 4 * f, 4);
    memcpy(&o1, d + 8 + 4 * f, 4);
    if (o0 >= o1 || o1 > n) return free((void *)d), 0;
    for (unsigned p = o0; p < o1 && on < sizeof out;) {   /* the RLE */
        unsigned fl = d[p++];
        for (int b = 0; b < 8 && p < o1 && on < sizeof out; b++)
            if (fl >> b & 1) {
                if (p + 1 >= o1) break;
                for (unsigned k = 0; k < d[p] && on < sizeof out; k++) out[on++] = d[p + 1];
                p += 2;
            } else out[on++] = d[p++];
    }
    free((void *)d);
    if (on < 4) return 0;
    int w = (out[0] | out[1] << 8) * 4, h = out[2] | out[3] << 8;
    if (w > SPMAX || h > SPMAX || 4 + (unsigned)(w / 2) * h > on) return 0;
    spw = w, sph = h;
    /* hair and pants share colours 9..13; the game gives the pants their own palette (CLUT row 1): from the row where
       three or more of them come back under the hair, after a row without any */
    int pants = h, gap = 0, seen = 0, armed = 0;
    for (int y = 0; y < h && pants == h; y++) {
        int k = 0;
        for (int x = 0; x < w; x++) {
            unsigned ix = out[4 + y * (w / 2) + x / 2] >> 4 * (x & 1) & 15;
            k += ix >= 9 && ix <= 13;
        }
        if (k) {
            if (seen && gap >= 1) armed = 1;
            if (armed && k >= 3) pants = y;
            seen = 1, gap = 0;
        } else gap++;
    }
    if (f == 339) pants = h;   /* (the shock frame: a skeleton, no pants) */
    /* the shock frame is never shown (its animation, 80, is set only for a hurt reason nothing gives), so it has no
       palette of its own: drawn as a white skeleton (the user, 2026-12-17) with a grey row of the disc's,
       AREA02/CLUT01 words 32..47 (1 black, 10..13 greys 160..208) */
    unsigned bn = 0;
    const unsigned char *bones = f == 339 ? pa_read(disc_name("AREA02/CLUT01.GAM"), &bn) : 0;
    if (bones && bn < 2 * 48) free((void *)bones), bones = 0;
    static unsigned char ixs[SPMAX * SPMAX];   /* the palette indices, + 16 = the pants' palette */
    memset(ixs, 0, sizeof ixs);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            unsigned ix = out[4 + y * (w / 2) + x / 2] >> 4 * (x & 1) & 15;
            ixs[y * SPMAX + x] = ix && y >= pants && ix >= 9 && ix <= 13 ? ix + 16 : ix;
        }
    spw = w, sph = h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            unsigned ix = ixs[y * SPMAX + x];
            if (ix) sp[y * SPMAX + x] = c16(bones ? rd16(bones, 32 + (ix & 15)) : rd16(c, (ix & 16 ? 256 : 0) + (ix & 15)));
        }
    free((void *)bones);
    return 1;
}

/* the panel's pieces (event / item icons, the exp gauge) drawn into sp through panel_assets */
static int pa_frame(const Icon *ic) {
    unsigned *saved_cv = pa_cv;
    int saved[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 }, ok = 1;
    pa_init();
    if (!pa_ok) return 0;
    pa_cv = sp, pa_cw = pa_ch = SPMAX, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = pa_clip_y1 = SPMAX;
    spw = sph = 0;
    if (ic->src == SRC_EVENT) {
        ok = pa_event_icon(0, 0, ic->n, 0);
        spw = pa_event_icon_w(ic->n), sph = pa_event_icon_h(ic->n);
    } else if (ic->src == SRC_ITEM) {
        /* an item icon sits in the inventory's box (a light frame round a dark cell): the 12 x 12 inside, without
           the cell's dark colours where they touch the edge (a flood from the border) */
        static short st[16 * 16];
        int n = 0;
        pa_item_icon(-2, -2, ic->n, 0);
        for (int y = 0; y < SPMAX; y++)
            for (int x = 0; x < SPMAX; x++)
                if (x >= 12 || y >= 12) sp[y * SPMAX + x] = 0;
#define DARK(c) (((c) >> 24) && ((c) & 255) + ((c) >> 8 & 255) + ((c) >> 16 & 255) < 300)
        for (int k = 0; k < 12; k++) {
            int e[4] = { k, 11 * SPMAX + k, k * SPMAX, k * SPMAX + 11 };
            for (int j = 0; j < 4; j++)
                if (DARK(sp[e[j]]) && n < 256) st[n++] = (short)e[j], sp[e[j]] = 0;
        }
        while (n > 0) {
            int q = st[--n], x = q % SPMAX, y = q / SPMAX, nb[4] = { q - 1, q + 1, q - SPMAX, q + SPMAX };
            int okn[4] = { x > 0, x < 11, y > 0, y < 11 };
            for (int j = 0; j < 4; j++)
                if (okn[j] && DARK(sp[nb[j]]) && n < 256) sp[nb[j]] = 0, st[n++] = (short)nb[j];
        }
#undef DARK
        spw = sph = 12;
    } else if (ic->src == SRC_ITEMCELL) {
        /* an item icon that fills its box (the bells): the box's frame is the cell's two left columns, the last two
           and the top and bottom rows (rows 1 and 14 are frame and fill only); its dark fill is one colour, read at
           (4, 1): rows 2..13, columns 3..13 without that colour.  The bells' own dark outlines are other colours */
        /* (ic->x 2: from column 2, for icons that reach it (the Blackjack's handle, the pants' outline): the box's
           corner pixels at (2, 2) and (2, 13) left out) */
        static unsigned t[16 * 16];
        int x0 = ic->x ? ic->x : 3, w = 14 - x0;
        pa_item_icon(0, 0, ic->n, 0);
        unsigned fill = sp[1 * SPMAX + 4];
        for (int y = 0; y < 12; y++)
            for (int x = 0; x < w; x++) {
                unsigned c = sp[(y + 2) * SPMAX + x + x0];
                t[y * 16 + x] = c == fill || (x + x0 == 2 && (y == 0 || y == 11)) ? 0 : c;
            }
        memset(sp, 0, sizeof sp);
        for (int y = 0; y < 12; y++)
            for (int x = 0; x < w; x++) sp[y * SPMAX + x] = t[y * 16 + x];
        spw = w, sph = 12;
    } else if (ic->src == SRC_EXP) {
        /* the gauge's ball (the left end of the exp bar of that colour) under the status screen's "10" */
        pa_spr(0, 10, 256, 256, 8, 48, 20, 8, 336, 484 + 4 * ic->n, 0);
        pa_spr(0, 0, 256, 256, 96, 56, 16, 16, 352, 481, 0);
        spw = 20, sph = 18;
    } else if (ic->src == SRC_FRUIT) {
        /* the HUD's vitality fruit full at 16 (panel.c fruit(): its 8 segments, the middle, the 16) */
        static const unsigned char seg[4][4] = { {16, 152, 22, 33}, {32, 152, 14, 26}, {48, 152, 14, 13}, {64, 152, 22, 6} };
        for (int k = 0; k < 8; k++) {
            int j = k & 3, right = k >= 4, sx = right ? 72 - seg[j][2] - 16 : seg[j][2];
            pa_spr(sx - 14, seg[j][3] - 6, 320, 256, seg[j][0], seg[j][1], 16, 16, 368, 500, right ? PA_FLIPX : 0);
        }
        pa_spr(24 - 14, 16 - 6, 320, 256, 144, 200, 24, 24, 368, 483, 0);
        pa_spr(28 - 14, 19 - 6, 320, 256, 112, 144, 16, 16, 368, 489, 0);
        spw = 44, sph = 44;
    } else if (ic->src == SRC_LIVES) {
        /* the HUD's lives (panel.c lives(), drawHudLives) showing 50, the HUD's own digits */
        pa_spr(0, 0, 320, 256, 128, 56, 32, 24, 368, 481, 0);
        pa_spr(7, 12, 320, 256, 8 * 5, 64, 8, 8, 368, 481, 0);
        pa_spr(17, 12, 320, 256, 0, 64, 8, 8, 368, 481, 0);
        spw = 32, sph = 24;
    }
    pa_cv = saved_cv, pa_cw = saved[0], pa_ch = saved[1], pa_clip_x0 = saved[2], pa_clip_y0 = saved[3],
    pa_clip_x1 = saved[4], pa_clip_y1 = saved[5];
    return ok && spw > 0;
}

/* ---- the background: Steam's pink with rows of the game's logo (the title screen's, from the player's disc: TOMBI!
   on the European disc, TOMBA! on the American one; the user's choice, 2026-12-17, over Steam's own lettering) in
   pinks, and small hearts */
#define WW 132
#define WH 72
static unsigned char word_a[WH * WW], word_e[WH * WW], word_h[WH * WW];   /* letters, dark edge, halo coverage */
static int word_ok;
#define LW 320
#define LH 160
/* the logo as the title screen draws it: the overlay's sprite list with the logo's CLUT (128, 510) (16-byte records
   x, y, u, v, w, h, tpage, clut x, clut y; tools/game_library.py logo_sprites) over the 8 bpp page; *n classes per
   pixel: 0 none, 1 the white rim, 2 dark lines, 3 colour.  0 when the files are not there */
static int logo_classes(unsigned char *cls, int *w, int *h) {
#if PORT_VERSION_USA
    const char *pg = "SYSTEM/A00012.000", *pl = "SYSTEM/A00013.000", *ov = "SYSTEM/OPTSUB00.BIN";
#else
    const char *pg = "SYSTEM/A00202.000", *pl = "SYSTEM/A00203.000", *ov = "SYSTEM/O0PTSUB0.BIN";
#endif
    unsigned np = 0, nc = 0, no = 0;
    unsigned char *page = pa_read(pg, &np), *clut = pa_read(pl, &nc), *ovl = pa_read(ov, &no);
    int ok = 0, x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    if (page && clut && ovl && np >= 256 * 256 && nc >= 512) {
        for (unsigned o = 0; o + 48 <= no && !ok; o += 2) {
            unsigned q = o;
            int cnt = 0;
            for (;;) {
                const unsigned char *r = ovl + q;
                int w = (short)(r[6] | r[7] << 8), hh = (short)(r[8] | r[9] << 8), cx = (short)(r[12] | r[13] << 8),
                    cy = (short)(r[14] | r[15] << 8);
                if (q + 16 > no || cx != 128 || cy != 510 || w <= 0 || w > 256 || hh <= 0 || hh > 256 ||
                    r[4] + w > 256 || r[5] + hh > 256)
                    break;
                cnt++;
                q += 16;
            }
            if (!cnt || q + 2 > no || (short)(ovl[q] | ovl[q + 1] << 8) != -1) continue;
            memset(cls, 0, LW * LH);
            ok = 1;
            for (unsigned e = o; e < q; e += 16) {
                const unsigned char *r = ovl + e;
                int x = (short)(r[0] | r[1] << 8), y = (short)(r[2] | r[3] << 8), u = r[4], v = r[5],
                    sw = (short)(r[6] | r[7] << 8), sh = (short)(r[8] | r[9] << 8);
                for (int yy = 0; yy < sh; yy++)
                    for (int xx = 0; xx < sw; xx++) {
                        int k = page[(v + yy) * 256 + u + xx];
                        unsigned c = clut[2 * k] | clut[2 * k + 1] << 8;
                        if (!c) continue;
                        int X = x + xx, Y = y + yy;
                        if (X < 0 || Y < 0 || X >= LW || Y >= LH) continue;
                        int R = (c & 31) << 3, G = (c >> 5 & 31) << 3, B = (c >> 10 & 31) << 3,
                            lo = R < G ? (R < B ? R : B) : (G < B ? G : B);
                        cls[Y * LW + X] = R + G + B < 150 ? 2 : lo > 200 ? 1 : 3;
                        if (X < x0) x0 = X;
                        if (Y < y0) y0 = Y;
                        if (X > x1) x1 = X;
                        if (Y > y1) y1 = Y;
                    }
            }
        }
    }
    free(page), free(clut), free(ovl);
    if (!ok || x1 < 0) return 0;
    /* without the small pieces (the TM): parts of fewer than 300 pixels */
    {
        static int stack[LW * LH], mark[LW * LH];
        static int comp[LW * LH];
        memset(mark, 0, sizeof mark);
        x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
        for (int i = 0; i < LW * LH; i++) {
            int n = 0, sp = 0;
            if (!cls[i] || mark[i]) continue;
            stack[sp++] = i, mark[i] = 1;
            while (sp) {
                int j = stack[--sp], jx = j % LW, jy = j / LW;
                comp[n++] = j;
                for (int k = 0; k < 4; k++) {
                    int X = jx + (k == 0) - (k == 1), Y = jy + (k == 2) - (k == 3), q = Y * LW + X;
                    if (X < 0 || Y < 0 || X >= LW || Y >= LH || !cls[q] || mark[q]) continue;
                    mark[q] = 1, stack[sp++] = q;
                }
            }
            for (int k = 0; k < n; k++) {
                int X = comp[k] % LW, Y = comp[k] / LW;
                if (n < 300) {
                    cls[comp[k]] = 0;
                    continue;
                }
                if (X < x0) x0 = X;
                if (Y < y0) y0 = Y;
                if (X > x1) x1 = X;
                if (Y > y1) y1 = Y;
            }
        }
        if (x1 < 0) return 0;
    }
    /* moved to the top left */
    *w = x1 - x0 + 1, *h = y1 - y0 + 1;
    for (int y = 0; y < *h; y++) memmove(cls + y * LW, cls + (y + y0) * LW + x0, (size_t)*w);
    return 1;
}
/* Draws the game's logo at the size of the icon, with its halo and its dark lines. */
static void make_word(void) {
    static unsigned char cls[LW * LH];
    static unsigned char flat[3][WH * WW];   /* rim + all (the halo), dark lines, colour */
    int lw, lh;
    memset(flat, 0, sizeof flat);
    if (logo_classes(cls, &lw, &lh)) {
        /* the logo 100 pixels wide (Steam's words: about 40 of its 256 px high), each pixel the share of each class under it */
        float f = lw / 100.0f;
        int ow = 100, oh = (int)(lh / f + 0.5f), ox = (WW - ow) / 2, oy = (WH - oh) / 2;
        for (int y = 0; y < oh; y++)
            for (int x = 0; x < ow; x++) {
                int sx0 = (int)(x * f), sx1 = (int)((x + 1) * f), sy0 = (int)(y * f), sy1 = (int)((y + 1) * f), n = 0,
                    c[4] = { 0, 0, 0, 0 };
                if (sx1 <= sx0) sx1 = sx0 + 1;
                if (sy1 <= sy0) sy1 = sy0 + 1;
                for (int yy = sy0; yy < sy1 && yy < lh; yy++)
                    for (int xx = sx0; xx < sx1 && xx < lw; xx++) c[cls[yy * LW + xx]]++, n++;
                if (!n) continue;
                flat[0][(oy + y) * WW + ox + x] = (unsigned char)(255 * (c[1] + c[2] + c[3]) / n);
                flat[1][(oy + y) * WW + ox + x] = (unsigned char)(255 * c[2] / n);
                flat[2][(oy + y) * WW + ox + x] = (unsigned char)(255 * c[3] / n);
            }
    }
    /* turned by 10 degrees (no libm: the sine and cosine written out) */
    const float co = 0.98481f, si = 0.17365f, cx = WW / 2.0f, cy = WH / 2.0f;
    for (int y = 0; y < WH; y++)
        for (int x = 0; x < WW; x++) {
            /* rising to the right: the source point is the picture point turned back */
            float dx = x - cx, dy = y - cy, sx = co * dx - si * dy + cx, sy = si * dx + co * dy + cy;
            int x0 = (int)(sx + 1) - 1, y0 = (int)(sy + 1) - 1;
            float fx = sx - x0, fy = sy - y0;
            int v[3] = { 0, 0, 0 };
            for (int k = 0; k < 3; k++) {
                float a = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        int X = x0 + i, Y = y0 + j;
                        if (X < 0 || Y < 0 || X >= WW || Y >= WH) continue;
                        a += flat[k][Y * WW + X] * (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
                    }
                v[k] = (int)(a + 0.5f);
            }
            word_h[y * WW + x] = (unsigned char)v[0], word_e[y * WW + x] = (unsigned char)v[1],
            word_a[y * WW + x] = (unsigned char)v[2];
        }
    word_ok = 1;
}
static unsigned char *art_px;   /* the picture being made, RGBA */
static void mix(int x, int y, const unsigned char *c, int a) {
    if (x < 0 || y < 0 || x >= S || y >= S || a <= 0) return;
    unsigned char *p = art_px + ((size_t)y * S + x) * 4;
    if (a > 255) a = 255;
    for (int k = 0; k < 3; k++) p[k] = (unsigned char)(p[k] + (c[k] - p[k]) * a / 255);
}
/* palette: base, hearts, halo, edge, letters (Steam's colours, measured) */
static const unsigned char PINK[5][3] = { {248, 90, 138}, {251, 150, 184}, {252, 168, 198}, {226, 66, 116},
                                          {247, 128, 170} };
static const unsigned char SILVER[5][3] = { {150, 156, 178}, {190, 194, 210}, {196, 200, 216}, {110, 116, 140},
                                            {182, 186, 204} };
/* Paints the background of an icon. */
static void background(int seed, const unsigned char (*pal)[3]) {
    for (int i = 0; i < S * S; i++)
        art_px[i * 4] = pal[0][0], art_px[i * 4 + 1] = pal[0][1], art_px[i * 4 + 2] = pal[0][2], art_px[i * 4 + 3] = 255;
    /* the hearts: a 7 x 6 outline every 17 pixels, every other row shifted */
    static const char heart[6][8] = { ".##.##.", "#..#..#", "#.....#", ".#...#.", "..#.#..", "...#..." };
    int ox = (seed * 7) % 17, oy = (seed * 5) % 17;
    for (int gy = -1; gy < S / 17 + 2; gy++)
        for (int gx = -1; gx < S / 17 + 2; gx++) {
            int hx = ox + gx * 17 + (gy & 1) * 8, hy = oy + gy * 17;
            for (int y = 0; y < 6; y++)
                for (int x = 0; x < 7; x++)
                    if (heart[y][x] == '#') mix(hx + x, hy + y, pal[1], 120);
        }
    /* the words: a row every 34 pixels, one word every 240 in a row, every other row shifted by half of that */
    if (!word_ok) make_word();
    int bx = -(seed * 37) % 240, by = -(seed * 11) % 34;
    for (int r = -2; r < S / 34 + 3; r++)
        for (int c = -1; c < S / 240 + 2; c++) {
            int wx = bx + c * 240 + (r & 1) * 120 - WW / 2, wy = by + r * 34 - WH / 2 + 17;
            for (int y = 0; y < WH; y++)
                for (int x = 0; x < WW; x++) {
                    int X = wx + x, Y = wy + y;
                    if (X < 0 || Y < 0 || X >= S || Y >= S) continue;
                    mix(X, Y, pal[2], word_h[y * WW + x]);
                    mix(X, Y, pal[3], word_e[y * WW + x]);
                    mix(X, Y, pal[4], word_a[y * WW + x]);
                }
        }
}

/* the sprite at Steam's place: k / 100 pixels of a 256 px icon per sprite pixel, its top left at (x0, y0) of that
   icon (nearest, sampled at the centres of our pixels); first its shape in black (sx, sy) further on, Steam's
   shadow */
static void put_sprite(int k, int x0, int y0, int sx, int sy, int flip) {
    for (int pass = (sx || sy) ? 0 : 1; pass < 2; pass++) {
        int ox = x0 + (pass ? 0 : sx), oy = y0 + (pass ? 0 : sy);
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                int dx = 2 * x + 1 - ox, dy = 2 * y + 1 - oy;
                if (dx < 0 || dy < 0) continue;
                int u = dx * 100 / k, v = dy * 100 / k;
                if (u >= spw || v >= sph) continue;
                unsigned c = sp[v * SPMAX + (flip ? spw - 1 - u : u)];
                if (!(c >> 24)) continue;
                if (!pass) c = 0xFF000000u;
                unsigned char *p = art_px + ((size_t)y * S + x) * 4;
                p[0] = (unsigned char)c, p[1] = (unsigned char)(c >> 8), p[2] = (unsigned char)(c >> 16), p[3] = 255;
            }
    }
}

/* Loads the sprite of an icon from the disc's files. */
static int load_sprite(const Icon *ic) {
    memset(sp, 0, sizeof sp);
    spw = sph = 0;
    switch (ic->src) {
    case SRC_SPR: return spr_frame(ic->n);
    case SRC_WPP: return wpp_frame(ic->n);
    case SRC_EVENT: case SRC_ITEM: case SRC_ITEMCELL: case SRC_EXP: case SRC_FRUIT: case SRC_LIVES: return pa_frame(ic);
    default: return 0;
    }
}

static unsigned char *art[NART];
static signed char art_state[NART];   /* 0 not tried, 1 made, -1 not possible */
static unsigned char *volatile steam_art[NART];

/* Steam's own picture (steam_win32.c, its thread: GetAchievementIcon, 64 x 64 as Steam hands them out): used instead
   of ours, at S x S (nearest when smaller, the area's average when larger) */
void port_ach_art_steam(const char *id, const unsigned char *rgba, unsigned w, unsigned h) {
    extern int port_ach_index(const char *id);
    int i = port_ach_index(id);
    unsigned char *p;
    if (i < 0 || i >= 32 || !rgba || !w || !h || !(p = malloc(S * S * 4))) return;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            unsigned x0 = x * w / S, x1 = (x + 1) * w / S, y0 = y * h / S, y1 = (y + 1) * h / S, n = 0, c[4] = { 0 };
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            for (unsigned v = y0; v < y1; v++)
                for (unsigned u = x0; u < x1; u++, n++)
                    for (int k = 0; k < 4; k++) c[k] += rgba[((size_t)v * w + u) * 4 + k];
            for (int k = 0; k < 4; k++) p[((size_t)y * S + x) * 4 + k] = (unsigned char)(k == 3 ? 255 : c[k] / n);
        }
    steam_art[i] = p;   /* (an older one is left: the game's thread may be drawing it) */
}

/* ---- the port's own pictures: Tomba Club and the speedruns (no libm in the port: own square root and angles) */
static int isqrt(int v) {
    int r = 0;
    for (int b = 1 << 14; b; b >>= 1)
        if ((r + b) * (r + b) <= v) r += b;
    return r;
}
/* the angle of (x, y) in 1/1024 of a turn, 0 = up, clockwise (atan by a polynomial, octants) */
static int turn1024(int x, int y) {
    int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a;
    if (!ax && !ay) return 0;
    if (ax <= ay) {   /* angle from the vertical: atan(ax / ay) */
        int z = ax * 1024 / ay;   /* 0..1024 */
        a = z * (1000 - 190 * z / 1024 * z / 1024) / 1000 * 128 / 804;   /* (0.785 rad = 128) */
    } else {
        int z = ay * 1024 / ax;
        a = 256 - z * (1000 - 190 * z / 1024 * z / 1024) / 1000 * 128 / 804;
    }
    /* quadrants: x right, y down; up = 0 */
    if (x >= 0 && y < 0) return a;
    if (x >= 0) return 512 - a;
    if (y >= 0) return 512 + a;
    return (1024 - a) & 1023;
}
/* a metal at brightness t (0..255): dark, mid, light, highlight */
static void metal(int kind, int t, unsigned char *c) {
    static const unsigned char M[3][4][3] = {
        { {74, 40, 16}, {176, 104, 48}, {226, 160, 96}, {255, 226, 186} },     /* bronze */
        { {70, 74, 92}, {160, 166, 184}, {214, 218, 232}, {255, 255, 255} },   /* silver */
        { {96, 56, 0}, {226, 160, 16}, {255, 214, 64}, {255, 250, 200} } };   /* gold */
    int k = t * 3 / 256, f = t * 3 % 256;
    if (k > 2) k = 2, f = 255;
    for (int j = 0; j < 3; j++) c[j] = (unsigned char)(M[kind][k][j] + (M[kind][k + 1][j] - M[kind][k][j]) * f / 255);
}
/* a ring between radii r0 and r1 (1/4 px) around (cx, cy) (1/4 px), the metal lit from the top left */
static void metal_ring(int cx, int cy, int r0, int r1, int kind) {
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int in = 0, lit = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    int dx = x * 4 + sx - cx, dy = y * 4 + sy - cy, d2 = dx * dx + dy * dy;
                    if (d2 >= r0 * r0 && d2 < r1 * r1) in++, lit += (-dx - dy);
                }
            if (!in) continue;
            int r = (r0 + r1) / 2, t = 128 + lit / in * 127 / (r + 1);   /* (light from the top left) */
            unsigned char c[3];
            metal(kind, t < 0 ? 0 : t > 255 ? 255 : t, c);
            mix(x, y, c, in * 255 / 16);
        }
}
static void disc(int cx, int cy, int r, const unsigned char *c, int alpha) {   /* (1/4 px) */
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int in = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    int dx = x * 4 + sx - cx, dy = y * 4 + sy - cy;
                    in += dx * dx + dy * dy < r * r;
                }
            if (in) mix(x, y, c, in * alpha / 16);
        }
}
/* a thick line from (x0, y0) to (x1, y1), half width w (all 1/4 px), round ends */
static void line(int x0, int y0, int x1, int y1, int w, const unsigned char *c) {
    int vx = x1 - x0, vy = y1 - y0, l2 = vx * vx + vy * vy;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int in = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    int px = x * 4 + sx - x0, py = y * 4 + sy - y0;
                    long t = l2 ? ((long)px * vx + (long)py * vy) * 1024 / l2 : 0;
                    if (t < 0) t = 0;
                    if (t > 1024) t = 1024;
                    int dx = px - (int)(vx * t / 1024), dy = py - (int)(vy * t / 1024);
                    in += dx * dx + dy * dy < w * w;
                }
            if (in) mix(x, y, c, in * 255 / 16);
        }
}
/* a four-pointed sparkle at (x, y) (px), arms r px */
static void sparkle(int x, int y, int r, const unsigned char *c) {
    for (int k = -r; k <= r; k++) {
        int a = 255 - (k < 0 ? -k : k) * 200 / r;
        mix(x + k, y, c, a), mix(x, y + k, c, a);
        if ((k < 0 ? -k : k) <= r / 3) mix(x + k, y + k, c, a / 2), mix(x + k, y - k, c, a / 2);
    }
    static const unsigned char white[3] = { 255, 255, 255 };
    mix(x, y, white, 255);
}
/* the sprite's shape at Steam's place (as put_sprite) into a mask of S x S */
static void sprite_mask(unsigned char *m, int k, int x0, int y0) {
    memset(m, 0, S * S);
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int dx = 2 * x + 1 - x0, dy = 2 * y + 1 - y0;
            if (dx < 0 || dy < 0) continue;
            int u = dx * 100 / k, v = dy * 100 / k;
            if (u < spw && v < sph && sp[v * SPMAX + u] >> 24) m[y * S + x] = 1;
        }
}
/* a glow around the mask: up to R px out, strongest at the edge */
static void glow(const unsigned char *m, int R, const unsigned char *c, int amax) {
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            if (m[y * S + x]) continue;
            int best = R * R + 1;
            for (int v = -R; v <= R; v++)
                for (int u = -R; u <= R; u++) {
                    int X = x + u, Y = y + v;
                    if (X >= 0 && Y >= 0 && X < S && Y < S && m[Y * S + X] && u * u + v * v < best) best = u * u + v * v;
                }
            if (best > R * R) continue;
            int d = isqrt(best * 16) ;   /* 1/4 px */
            int a = amax * (R * 4 - d) / (R * 4);
            mix(x, y, c, a * (R * 4 - d) / (R * 4) + (d <= 6 ? 255 - a : 0));
        }
}
/* rays from (cx, cy) (px): n light wedges */
static void rays(int cx, int cy, int n, const unsigned char *c, int amax) {
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int t = turn1024(x - cx, y - cy) * n % 1024, d = isqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            int w = t < 512 ? t : 1024 - t;   /* 0 at a ray's middle .. 512 between */
            if (w > 200) continue;
            int a = amax * (200 - w) / 200 * (d < 90 ? 90 - d / 2 : 45) / 90;
            mix(x, y, c, a);
        }
}
static const unsigned char BLACK_GOLD[5][3] = {   /* (the logo kept dark: Tomba's skin must stand out on it) */
    {14, 11, 8}, {110, 82, 22}, {28, 20, 6}, {54, 38, 6}, {92, 68, 18} };
static void gold_frame(void) {   /* the double gold frame, lit from the top left */
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int d = x < y ? x : y;
            if (S - 1 - x < d) d = S - 1 - x;
            if (S - 1 - y < d) d = S - 1 - y;
            unsigned char c[3];
            int t = 255 - (x + y) * 160 / (2 * S);
            if (d < 5) metal(2, d == 0 || d == 4 ? t / 3 : d == 2 ? t : t * 3 / 4, c), mix(x, y, c, 255);
            else if (d == 7 || d == 8) metal(2, d == 7 ? t : t / 2, c), mix(x, y, c, 255);
        }
}
/* Draws the icon of the Tomba Club. */
static void club_art(int i) {
    static unsigned char m[S * S];
    static const unsigned char gold[3] = { 255, 206, 60 }, pale[3] = { 255, 244, 190 };
    background(i, BLACK_GOLD);
    rays(64, 66, 12, gold, 120);
    memset(sp, 0, sizeof sp);
    if (dab_frame()) {
        int k = 100 * 196 / (spw > sph ? spw : sph), x0 = (256 - spw * k / 100) / 2, y0 = (256 - sph * k / 100) / 2 + 4;
        sprite_mask(m, k, x0, y0);
        glow(m, 9, gold, 170);
        put_sprite(k, x0, y0, 0, 0, 0);
    }
    gold_frame();
    sparkle(22, 26, 7, pale), sparkle(104, 20, 5, pale), sparkle(108, 92, 6, pale), sparkle(18, 98, 4, pale);
}
/* ---- the port's own pictures after the club: only the game's own sprites, read from the disc (the user, 2026-12-17:
   drawings made here do not look like the game) */
/* the loaded sprite fitted in a box (Steam's 256 px units), centred */
static void fit_sprite(int bx, int by, int bw, int bh, int sx, int sy, int flip) {
    int k = 100 * bw / spw;
    if (100 * bh / sph < k) k = 100 * bh / sph;
    put_sprite(k, bx + (bw - spw * k / 100) / 2, by + (bh - sph * k / 100) / 2, sx, sy, flip);
}
/* an SPR frame of ach_icon_parts.inc; tint: 0 as it is, else its light pixels take that colour (0xAABBGGRR) */
static int spr_tinted(int f, unsigned tint) {
    if (!spr_frame(f)) return 0;
    if (tint)
        for (int y = 0; y < sph; y++)
            for (int x = 0; x < spw; x++) {
                unsigned c = sp[y * SPMAX + x];
                int r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255;
                if (c >> 24 && r + g + b > 450) {   /* (the letters' white, shaded as the colour) */
                    int l = (r + g + b) / 3;
                    sp[y * SPMAX + x] = 0xFF000000u | (unsigned)((tint >> 16 & 255) * l / 255) << 16 |
                                        (unsigned)((tint >> 8 & 255) * l / 255) << 8 | (unsigned)((tint & 255) * l / 255);
                }
            }
    return 1;
}
/* text in the race's timer digits (0-9, ' and "), k / 100 icon pixels per sprite pixel, right-aligned at x1 */
static void race_text(const char *t, int x1, int y, int k, unsigned tint, int shadow) {
    int w = 0;
    for (const char *c = t; *c; c++) {
        int f = *c == '\'' ? F_RACE_MIN : *c == '"' ? F_RACE_SEC : F_RACE0 + (*c - '0');
        if (spr_tinted(f, tint)) w += spw * k / 100;
    }
    int x = x1 - w;
    for (const char *c = t; *c; c++) {
        int f = *c == '\'' ? F_RACE_MIN : *c == '"' ? F_RACE_SEC : F_RACE0 + (*c - '0');
        if (!spr_tinted(f, tint)) continue;
        put_sprite(k, x, y, shadow, 0, 0);
        x += spw * k / 100;
    }
}
#define BRONZE 0xFF4C96E6u   /* (0xAABBGGRR) */
#define GOLD 0xFF3CCEFFu
/* the speedruns: the time (hours'minutes) in the race's timer digits, in the tier's metal; Tomba dashing under it */
static void speed_art(int i, int tier) {
    static const char *const T[3] = { "3'00", "2'00", "1'15" };
    static const unsigned TINT[3] = { BRONZE, 0, GOLD };
    static const unsigned char pale[3] = { 255, 244, 190 };
    if (tier == 2) {   /* the secret one: the black and gold of the club */
        static const unsigned char gold[3] = { 255, 206, 60 };
        background(i, BLACK_GOLD);
        rays(64, 64, 12, gold, 120);
    } else
        background(i, PINK);
    race_text(T[tier], 238, 22, 250, TINT[tier], 8);
    static const Icon dash = { SRC_EVENT, 28, 0, 0, 0, 0, 0 };
    if (load_sprite(&dash)) {
        int k = 100 * 140 / (spw > sph ? spw : sph);
        if (tier == 2) {   /* (on black: a gold edge to stand out, as the club's Tomba) */
            static unsigned char m[S * S];
            static const unsigned char gold[3] = { 255, 206, 60 };
            sprite_mask(m, k, 16, 256 - sph * k / 100 - 14);
            glow(m, 5, gold, 150);
        }
        put_sprite(k, 16, 256 - sph * k / 100 - 14, 8, 0, 0);
    }
    if (tier == 2) gold_frame(), sparkle(22, 108, 6, pale), sparkle(116, 104, 5, pale);
}
/* Ten-Second Bacon: the pig (its place on Steam's icon, a little smaller) and 10" in the race's timer digits */
static void bacon_art(int i, int pig) {
    background(i, PINK);
    for (int k = 23; k <= 30; k++)
        if (ICON[k].src == SRC_SPR && ICON[k].n == pig) {
            const Icon *ic = &ICON[k];
            int z = pig == F_PIG_REAL ? 66 : 80;   /* (the Real Evil Pig's bell would reach the time) */
            if (load_sprite(ic)) put_sprite(ic->k * z / 100, ic->x * z / 100 + 4, ic->y * z / 100 + 256 - 256 * z / 100 - 2, 8, 0, 0);
        }
    race_text("10\"", 244, 14, 200, 0, 8);
}
/* Can't Touch This: Tomba being shocked, his skeleton showing (the frame the game flashes on an electric hit) */
static void touch_art(int i) {
    /* Tomba's electric-shock frame: his skeleton showing (WPP 339; the user's pick, 2026-12-17) */
    static const Icon shock = { SRC_WPP, 339, 0, 0, 0, 0, 0 };
    background(i, PINK);
    if (load_sprite(&shock)) fit_sprite(14, 14, 228, 228, 10, 0, 0);
}
/* When Pigs Fly: three of the Lava Caves' winged fork pigs in a rising line, the way Tomba hops from one to the next
   (they face left: the line climbs to the left) */
static void pigfly_art(int i) {
    static const short P[3][2] = { {148, 166}, {80, 94}, {12, 22} };
    background(i, PINK);
    for (int k = 0; k < 3; k++)
        if (spr_frame(F_PIGFLY)) put_sprite(205, P[k][0], P[k][1], 8, 0, 0);
}
/* By the Numbers: the ten Math Beads round a circle, 1 at the top, in order clockwise (the user, 2026-12-17: no number in the middle) */
static void beads_art(int i) {
    static const short C10[10][2] = { {0, 1000}, {588, 809}, {951, 309}, {951, -309}, {588, -809}, {0, -1000},
                                      {-588, -809}, {-951, -309}, {-951, 309}, {-588, 809} };
    background(i, PINK);
    for (int k = 0; k < 10; k++) {
        Icon b = { SRC_ITEM, (short)(67 + k), 0, 0, 0, 0, 0 };
        int x = 128 + C10[k][0] * 92 / 1000, y = 128 - C10[k][1] * 92 / 1000;
        if (load_sprite(&b)) put_sprite(400, x - 24, y - 24, 6, 0, 0);
    }
}
/* Overflowing: the three exp gauges' balls at 10, drops running off them */
static void overflow_art(int i) {
    /* the three exp gauges' balls with their "10" (the user, 2026-12-17: only those, nothing drawn) */
    /* (spaced: the user, 2026-12-17, they were too close to each other and to the edge) */
    static const short P[3][2] = { {14, 112}, {94, 52}, {174, 112} };
    background(i, PINK);
    for (int k = 0; k < 3; k++) {
        Icon e = { SRC_EXP, (short)k, 0, 0, 0, 0, 0 };
        if (load_sprite(&e)) fit_sprite(P[k][0], P[k][1], 68, 68, 8, 0, 0);
    }
}

/* For Whom the Bell Tolls: the four old men's bells (items 5, 0x7C, 0x97, 0x98: 100, 1000, 10000 and a million years),
   their item icons two by two */
static void bells_art(int i) {
    static const short B[4] = { 5, 0x7C, 0x97, 0x98 };
    background(i, PINK);
    for (int k = 0; k < 4; k++) {
        Icon b = { SRC_ITEMCELL, B[k], 0, 0, 0, 0, 0 };
        if (load_sprite(&b)) fit_sprite(22 + k % 2 * 116, 22 + k / 2 * 116, 96, 96, 8, 0, 0);
    }
}

/* Seven Missing Dwarves: the seven rescued dwarves of the Dwarf Village (red scarves, facing front), three behind
   and four in front (the user, 2026-12-18: the scene of them was not to be had; "metes 7 iconos de enanos") */
static void dwarves_art(int i) {
    static const short P[7][2] = { {25, 59}, {85, 59}, {145, 59}, {-5, 123}, {55, 123}, {115, 123}, {175, 123} };
    background(i, PINK);
    for (int k = 0; k < 7; k++)
        if (spr_frame(F_DWARF)) put_sprite(200, P[k][0], P[k][1], 8, 0, 0);
}

/* Proof of Friendship: the pause menu's icons of the four events Tomba! 2 reads from a Tomba! 1 save (1 The 100 Year
   Old Wise Man, 7 Hide and Go Seek, 14 A Lost Child, 103 The Cute Witch), two by two */
static void friends_art(int i) {
    static const short E[4] = { 1, 7, 14, 103 };
    background(i, PINK);
    for (int k = 0; k < 4; k++) {
        Icon e = { SRC_EVENT, E[k], 0, 0, 0, 0, 0 };
        if (load_sprite(&e)) fit_sprite(22 + k % 2 * 116, 22 + k / 2 * 116, 96, 96, 8, 0, 0);
    }
}

/* Just As I Started: what a game starts with, the Normal Pants (0x20) and the Blackjack (0x1B), their item icons */
static void started_art(int i) {
    static const short B[2] = { 0x20, 0x1B };
    background(i, PINK);
    for (int k = 0; k < 2; k++) {
        Icon b = { SRC_ITEMCELL, B[k], 0, 2, 0, 0, 0 };
        if (load_sprite(&b)) fit_sprite(20 + k * 120, 80, 96, 96, 8, 0, 0);
    }
}

/* The picture of an achievement: Steam's own if there is one, or the one drawn here. */
const unsigned char *port_ach_art(int i) {
    if (i < 0 || i >= NART) return 0;
    if (steam_art[i]) return steam_art[i];
    if (art_state[i]) return art_state[i] > 0 ? art[i] : 0;
    art_state[i] = -1;
    const Icon *ic = &ICON[i];
    if (ic->src == SRC_NONE) {   /* a scene: the picture the game made of it (ach_scenes.c, --ach-scenes-make) */
        extern const char *port_ach_scenes_dir(void);
        static int tried[NART];
        char p[1200];
        unsigned char hd[4];
        FILE *f;
        /* (not made yet, or being made in the background: looked for again every 5 seconds or so) */
        art_state[i] = 0;
        if (tried[i] && port_frame - tried[i] < 250 && port_frame >= tried[i]) return 0;
        tried[i] = port_frame ? port_frame : 1;
        snprintf(p, sizeof p, "%s/scene_%02d.rgba", port_ach_scenes_dir(), i + 2);   /* (the achievement's number) */
        if (!(f = fopen(p, "rb"))) return 0;
        if (fread(hd, 1, 4, f) == 4 && hd[0] == S && !hd[1] && hd[2] == S && !hd[3] && (art_px = malloc(S * S * 4)) &&
            fread(art_px, 1, S * S * 4, f) == S * S * 4) {
            art[i] = art_px;
            art_state[i] = 1;
        } else
            free(art_px);
        art_px = 0;
        fclose(f);
        return art[i];
    }
    if (!(art_px = malloc(S * S * 4))) return 0;
    if (ic->src == SRC_CLUB)
        club_art(i);
    else if (ic->src == SRC_SPEED)
        speed_art(i, ic->n);
    else if (ic->src == SRC_BACON)
        bacon_art(i, ic->n);
    else if (ic->src == SRC_TOUCH)
        touch_art(i);
    else if (ic->src == SRC_PIGFLY)
        pigfly_art(i);
    else if (ic->src == SRC_BEADS)
        beads_art(i);
    else if (ic->src == SRC_OVERFLOW)
        overflow_art(i);
    else if (ic->src == SRC_STARTED)
        started_art(i);
    else if (ic->src == SRC_BELLS)
        bells_art(i);
    else if (ic->src == SRC_DWARVES)
        dwarves_art(i);
    else if (ic->src == SRC_FRIENDS)
        friends_art(i);
    else if (ic->src == SRC_PLAT) {
        static const Icon cheer = { SRC_WPP, 188, 0, 0, 0, 0, 0 };   /* Tomba showing his muscles */
        if (!load_sprite(&cheer)) return free(art_px), art_px = 0, (const unsigned char *)0;
        int k = 100 * 208 / (spw > sph ? spw : sph);
        background(i, SILVER);
        put_sprite(k, (256 - spw * k / 100) / 2 - 4, (256 - sph * k / 100) / 2 + 6, 10, 0, 0);
        /* the gold ring */
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                int d = x < y ? x : y;
                if (S - 1 - x < d) d = S - 1 - x;
                if (S - 1 - y < d) d = S - 1 - y;
                static const unsigned char gold[4][3] = { {60, 40, 10}, {250, 214, 90}, {214, 160, 40}, {120, 80, 20} };
                if (d < 4) mix(x, y, gold[d], 255);
            }
    } else {
        if (!load_sprite(ic)) return free(art_px), art_px = 0, (const unsigned char *)0;
        background(i, PINK);
        put_sprite(ic->k, ic->x, ic->y, ic->sx, ic->sy, ic->flip);
    }
    art[i] = art_px;
    art_px = 0;
    art_state[i] = 1;
    return art[i];
}

/* ---- --ach-icons-dump DIR */
static char dump_dir[512];
/* Sets the folder where the icons are saved (tests). */
int port_ach_icons_dump_set(const char *dir) {
    snprintf(dump_dir, sizeof dump_dir, "%s", dir);
    return 1;
}
/* Saves the icons after some frames, when a folder was given (tests). */
void port_ach_icons_tick(void) {
    static int frames;
    if (!dump_dir[0] || ++frames < 30) return;
    for (int i = 0; i < NART; i++) {
        char p[600];
        FILE *f;
        const Icon *ic = ICON[i].src >= SRC_PLAT ? 0 : &ICON[i];
        if (ic && load_sprite(ic)) {
            snprintf(p, sizeof p, "%s/spr_%02d.rgba", dump_dir, i + 1);
            if ((f = fopen(p, "wb"))) {
                unsigned char hd[4] = { (unsigned char)spw, 0, (unsigned char)sph, 0 };
                fwrite(hd, 1, 4, f);
                for (int y = 0; y < sph; y++)
                    for (int x = 0; x < spw; x++) {
                        unsigned c = sp[y * SPMAX + x];
                        unsigned char px[4] = { (unsigned char)c, (unsigned char)(c >> 8), (unsigned char)(c >> 16),
                                                (unsigned char)(c >> 24) };
                        fwrite(px, 1, 4, f);
                    }
                fclose(f);
            }
        }
        const unsigned char *a = port_ach_art(i);
        snprintf(p, sizeof p, "%s/art_%02d.rgba", dump_dir, i + 1);
        if (a && (f = fopen(p, "wb"))) {
            fwrite(a, 1, S * S * 4, f);
            fclose(f);
        }
    }
    port_printf("[ach] icons written to %s\n", dump_dir);
    exit(0);
}

/* draws achievement i's picture into the panel canvas (panel_assets) as a side x side square at (x, y), each pixel the
   average of the picture's area under it; grey: in greys and a little darker (not earned yet, as Steam shows them).
   Returns 0 when there is no picture (the caller draws the event icon) */
int port_ach_art_draw(int i, int x, int y, int side, int grey) {
    const unsigned char *a = port_ach_art(i);
    if (!a || side <= 0) return 0;
    for (int Y = 0; Y < side; Y++)
        for (int X = 0; X < side; X++) {
            int x0 = X * S / side, x1 = (X + 1) * S / side, y0 = Y * S / side, y1 = (Y + 1) * S / side;
            unsigned r = 0, g = 0, b = 0, n = 0;
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            for (int v = y0; v < y1; v++)
                for (int u = x0; u < x1; u++) {
                    const unsigned char *p = a + ((size_t)v * S + u) * 4;
                    r += p[0], g += p[1], b += p[2], n++;
                }
            r /= n, g /= n, b /= n;
            if (grey) {
                unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
                r = g = b = l * 3 / 4;
            }
            pa_put(x + X, y + Y, 0xFF000000u | b << 16 | g << 8 | r);
        }
    return 1;
}
