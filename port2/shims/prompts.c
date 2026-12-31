/* Controller-specific button prompts (docs/PORT.md "Button prompts"): the PS1 face-button glyphs the game draws in its
 * message boxes (tutorial signs, hints, the save prompt "Yes ✕ No ○", ...) replaced by glyphs of the controller in use.
 *
 * The message boxes draw every character through loadMessageGlyph (src/loadMessageGlyph.c, PORT2 block), which copies
 * a 4 bpp bitmap out of the area's WFM3 font bank into the glyph cache.  The four button glyphs are the same 12 x 16
 * bitmaps in all 369 WFM3 banks of the disc (every language), so they are recognised by the FNV-1a hash of their
 * pixels and swapped for one drawn here, by code, in the same size and with the same palette indices (the font CLUT:
 * 0 transparent, 6 the dark disc, 11..15 the ring's anti-aliased rim, 7 / 8 / 9 / 10 the PlayStation blue / green /
 * pink / red).  No game pixels are shipped: only the four hashes.
 *
 * What is drawn is the PHYSICAL button that produces that PS1 button with the current mapping:
 *   port_prompt_src[ps] (PROMPT_SRC_*: south / east / west / north face button, shoulders, triggers) is set by the host
 *   (runtime/sdl.c from its controller bindings on the PC; --prompt-map from TombiActivity's PadMap on Android), and
 *   port_prompt_style (PROMPT_*) picks the look: PlayStation shapes, Xbox coloured letters, Nintendo letters (cream on
 *   the dark disc, like the Switch Pro), Thor (the same letters, white on the SNES-coloured discs of the AYN Thor /
 *   Retroid), or a generic diamond that marks the button's position.  The letters are the controller's own button names
 *   as SDL / Android report them (SDL's A = the button labelled A on Xbox and, with SDL's default label mapping, on
 *   Nintendo pads; Android's KEYCODE_BUTTON_A = the button the AYN / Retroid handhelds label A).
 * Every style draws its own glyph (PlayStation too, so all sit at the same height): the disc on rows 3..14 of the
 * 16-row glyph, 1 px lower than the game's (rows 2..13), which centred it on the capitals; lowered, it sits on the text
 * line around it.
 *
 * Colours: the PlayStation and generic glyphs use the font CLUT.  The Xbox and Thor ones need colours it lacks
 * (yellow, deep blue, dark green, white), so the cache slots holding them are drawn with a port-only 16-colour CLUT
 * (port_prompt_clut below): the message box sprites of those slots get the CLUT id PORT_CLUT_ID (drawMessageBox.c,
 * drawMessageGlyphs.c PORT2 blocks), which the port GPU (gpu.c texel fetch, gpu_gl.c fragment shader) reads from this
 * table instead of VRAM.  No game VRAM is used: 0xFFFF is not a value GetClut can return (bit 15 set). */
#include <string.h>
#include <stdlib.h>
#include "port_runtime.h"   /* PORT_VERSION_USA: the menu icons' cells */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

enum {
    PROMPT_AUTO = -1, PROMPT_PS = 0, PROMPT_XBOX = 1, PROMPT_NINTENDO = 2, PROMPT_GENERIC = 3, PROMPT_THOR = 4,
    PROMPT_THOR_BLACK = 5, PROMPT_THOR_WHITE = 6, PROMPT_CUSTOM = 7, PROMPT_KEYBOARD = 8
};
/* Thor positions and labels: the AYN Thor's three button variants: SNES-coloured ("rainbow"), black, white */
#define THORISH(st) ((st) == PROMPT_THOR || (st) == PROMPT_THOR_BLACK || (st) == PROMPT_THOR_WHITE)
#define THOR_ROW_OF(st, src) ((st) == PROMPT_THOR_BLACK ? ROW_THOR_BLACK \
                              : (st) == PROMPT_THOR_WHITE ? ROW_THOR_WHITE : ROW_THOR + (src))
enum { PS_CROSS, PS_CIRCLE, PS_SQUARE, PS_TRIANGLE };
enum { SRC_SOUTH, SRC_EAST, SRC_WEST, SRC_NORTH, SRC_L1, SRC_R1, SRC_L2, SRC_R2, SRC_NONE };

/* --prompts auto|playstation|xbox|nintendo|generic|thor|thor-black|thor-white|custom|keyboard */
int port_prompt_option = PROMPT_AUTO;
int port_prompt_style = PROMPT_PS;      /* the style in use (auto: runtime/sdl.c sets it from the controller type) */
/* the physical source of each PS1 face button; the default mapping (SDL / Android A = Cross, B = Circle, ...) */
int port_prompt_src[4] = { SRC_SOUTH, SRC_EAST, SRC_WEST, SRC_NORTH };
int port_prompt_map_fixed;              /* --prompt-map given: the host does not recompute port_prompt_src */

/* ✕ ○ □ △ (FNV-1a of 96 bytes) */
static const u32 ps_hash[4] = { 0xa50e3103u, 0x953416a3u, 0xbaeb4027u, 0x0557bd80u };

/* Reads the button symbol style from its option. */
int port_prompt_parse_style(const char *s) {
    if (!strcmp(s, "auto")) return PROMPT_AUTO;
    if (!strcmp(s, "playstation") || !strcmp(s, "ps")) return PROMPT_PS;
    if (!strcmp(s, "xbox")) return PROMPT_XBOX;
    if (!strcmp(s, "nintendo") || !strcmp(s, "switch")) return PROMPT_NINTENDO;
    if (!strcmp(s, "generic")) return PROMPT_GENERIC;
    if (!strcmp(s, "thor") || !strcmp(s, "retroid") || !strcmp(s, "thor-rainbow") || !strcmp(s, "thor_rainbow"))
        return PROMPT_THOR;
    if (!strcmp(s, "thor-white") || !strcmp(s, "thor_white")) return PROMPT_THOR_WHITE;
    if (!strcmp(s, "custom")) return PROMPT_CUSTOM;
    if (!strcmp(s, "thor-black") || !strcmp(s, "thor_black")) return PROMPT_THOR_BLACK;
    if (!strcmp(s, "keyboard") || !strcmp(s, "keys")) return PROMPT_KEYBOARD;
    return -2;
}
/* Reads the name of a physical button. */
static int src_parse(const char *s, int n) {
    static const char *src_names[] = { "a", "b", "x", "y", "l1", "r1", "l2", "r2" };
    for (int i = 0; i < 8; i++) if ((int)strlen(src_names[i]) == n && !strncmp(s, src_names[i], n)) return i;
    return -1;
}
/* --prompt-map cross=a,circle=b,square=x,triangle=y (sources: a b x y l1 r1 l2 r2 none) */
void port_prompt_map(const char *s) {
    static const char *ps[] = { "cross", "circle", "square", "triangle" };
    while (*s) {
        const char *eq = strchr(s, '='),
                   *end = strchr(s, ',');
        if (!end) end = s + strlen(s);
        if (eq && eq < end)
            for (int i = 0; i < 4; i++)
                if ((int)strlen(ps[i]) == eq - s && !strncmp(s, ps[i], eq - s)) {
                    int src_idx = src_parse(eq + 1, (int)(end - eq - 1));
                    port_prompt_src[i] = src_idx < 0 ? SRC_NONE : src_idx;
                }
        s = *end ? end + 1 : end;
    }
    port_prompt_map_fixed = 1;
}

/* --prompts custom: --prompt-colors a=RRGGBB:RRGGBB,b=...,x=...,y=...,sym=xbox|nintendo|ps.  a b x y are the face
   buttons by POSITION as in --prompt-map (a south, b east, x west, y north), each disc:letter colour; sym the symbols
   drawn (Xbox letters A B X Y, Nintendo / Thor letters B A Y X, PlayStation shapes ✕ ○ □ △, by position).  The shadow
   (the disc 30 % toward black) and the soft edge (the disc 35 % toward the letter) are computed here. */
enum { SYM_XBOX, SYM_NINTENDO, SYM_PS };
static int custom_sym = SYM_NINTENDO;
extern u16 port_prompt_clut[];
/* Turns an RGB colour into the console's 15-bit format. */
static u16 bgr_of(u32 rgb) { return (u16)((rgb >> 19 & 31) | (rgb >> 11 & 31) << 5 | (rgb >> 3 & 31) << 10); }
/* Blends two RGB colours. */
static u32 mix_rgb(u32 a, u32 b, int t) {
    u32 mixed = 0;
    for (int k = 0; k < 24; k += 8) {
        int x = a >> k & 255,
            y = b >> k & 255;
        mixed |= (u32)(x + (y - x) * t / 100) << k;
    }
    return mixed;
}
/* Writes the palette row of one coloured button. */
static void custom_row(int pos, u32 disc, u32 letter) {
    u16 *row_ptr = port_prompt_clut + (9 + pos) * 16;   /* ROW_CUSTOM + pos */
    for (int i = 0; i < 16; i++) row_ptr[i] = port_prompt_clut[3 * 16 + i];   /* the shared entries of a Thor row */
    row_ptr[7] = bgr_of(disc);
    row_ptr[8] = bgr_of(mix_rgb(disc, 0, 30));
    row_ptr[9] = bgr_of(mix_rgb(disc, letter, 35));
    row_ptr[15] = bgr_of(letter);
    /* black, not transparent */
    if (!row_ptr[7]) row_ptr[7] = 0x8000;
    if (!row_ptr[8]) row_ptr[8] = 0x8000;
    if (!row_ptr[9]) row_ptr[9] = 0x8000;
    if (!row_ptr[15]) row_ptr[15] = 0x8000;
}
static void custom_defaults(void);
/* Reads the four button colours from the option. */
void port_prompt_colors(const char *s) {
    static const char *pos = "abxy";
    custom_defaults();   /* buttons not named keep the default */
    while (*s) {
        const char *end = strchr(s, ','),
                   *eq = strchr(s, '=');
        if (!end) end = s + strlen(s);
        if (eq && eq < end) {
            if (eq - s == 3 && !strncmp(s, "sym", 3)) {
                custom_sym = !strncmp(eq + 1, "xbox", 4) ? SYM_XBOX : !strncmp(eq + 1, "ps", 2) ? SYM_PS : SYM_NINTENDO;
            } else if (eq - s == 1 && strchr(pos, *s)) {
                unsigned disc_rgb = 0, letter_rgb = 0xFFFFFF;
                char buf[32];
                int n = (int)(end - eq - 1) < 31 ? (int)(end - eq - 1) : 31;
                memcpy(buf, eq + 1, n);
                buf[n] = 0;
                char *colon = strchr(buf, ':');
                disc_rgb = (unsigned)strtoul(buf, 0, 16);
                if (colon) letter_rgb = (unsigned)strtoul(colon + 1, 0, 16);
                custom_row((int)(strchr(pos, *s) - pos), disc_rgb, letter_rgb);
            }
        }
        s = *end ? end + 1 : end;
    }
}
static void custom_defaults(void) {   /* before any --prompt-colors: black discs, white letters */
    static int done;
    if (done) return;
    done = 1;
    for (int i = 0; i < 4; i++) custom_row(i, 0x181818, 0xFFFFFF);
}

/* ---- drawing: a 12 x 16 index image ---- */
#define GW 12
#define GH 16
static u8 img[GH][GW];
/* palette indices of the font CLUT (measured: every index drawn in a box): 0 transparent, 1 the black ink, 2..5 its
   grey anti-aliasing (156 / 74 / 107 / 132), 6 dark grey (41), 7 blue (107,148,255), 8 green (0,255,0), 9 pink
   (255,132,132), 10 red (255,90,82), 11..13 the rim's khaki tones (206,198,165 / 165,156,140 / 140,132,115), 14 and 15
   the box's cream (255,239,222).  There is no yellow, dark blue / green or pure white: the Xbox and Thor glyphs use
   the port CLUT below. */
enum { C_T = 0, C_GREY = 3, C_DISC = 6, C_BLUE = 7, C_GREEN = 8, C_PINK = 9, C_RED = 10, C_KHAKI = 11, C_CREAM = 14 };
/* the port CLUT (Xbox / Thor glyphs): the font CLUT's entries 0, 3, 6, 11..14 kept (transparent, grey, dark disc, rim,
   cream), the others replaced: 1 / 2 / 4 / 5 the Xbox green / red / blue / yellow, 7 / 8 / 9 / 10 the SNES-coloured
   blue / green / yellow / red of the Nintendo-layout pads (AYN Thor, Retroid), 15 white.  BGR555. */
enum {
    P_XGREEN = 1, P_XRED = 2, P_XBLUE = 4, P_XYELLOW = 5, P_NBLUE = 7, P_NGREEN = 8, P_NYELLOW = 9, P_NRED = 10,
    P_WHITE = 15
};
#define BGR(r, g, b) (u16)(((r) >> 3) | ((g) >> 3) << 5 | ((b) >> 3) << 10)
/* The lettered glyphs (Xbox, Nintendo, Thor) get a 1 px drop shadow down-right (the fill 30 % toward black) and a soft
   edge (the disc pixels 4-adjacent to the letter: the fill 35 % toward the letter's colour: white on Thor), so each
   needs a few more colours: the port CLUT has PORT_CLUT_ROWS rows (gpu_backend.h; CLUT id 0xFFFF - row), all sharing
   entries 0, 3, 6, 11..14 (transparent, grey, dark disc, rim, cream):
     row 0: the table above (generic, the PlayStation shapes drawn where the game's icon is missing);
     row 1: Xbox: 1 / 2 / 4 / 5 the letters, 7 the shadow (disc * 0.7), 8 / 9 / 10 / 15 the soft edge per letter;
     row 2: Nintendo (and the shoulder labels of every lettered style): 14 the cream letters, 7 shadow, 8 soft edge;
     rows 3..6: Thor, one per button (south B yellow, east A red, west Y green, north X blue): 7 the disc, 8 its shadow,
     9 its soft edge, 15 the white letter;
     row 7: Thor with black buttons (thor-black): the same layout, a near-black disc;
     row 8: Thor with white buttons (thor-white): an off-white disc, 15 = the mid-grey letter, soft edge toward it;
     rows 9..12: custom (--prompts custom), one per position (south, east, west, north), the Thor layout built at run
     time from --prompt-colors. */
#define PORT_CLUT_ROWS 13   /* = gpu_backend.h */
#define MX(a, b, t) ((a) + ((b) - (a)) * (t) / 100)
#define MIX(r, g, b, r2, g2, b2, t) BGR(MX(r, r2, t), MX(g, g2, t), MX(b, b2, t))
#define RGB_(...) BGR(__VA_ARGS__)   /* the colour macros below hold commas: expand them first */
#define MIX_(...) MIX(__VA_ARGS__)
#define DISC 41, 41, 41
#define BASE0 0
#define CREAM RGB_(255, 239, 222)
#define KHAKI RGB_(206, 198, 165), RGB_(165, 156, 140), RGB_(140, 132, 115)
#define XG 0x3C, 0xB0, 0x43
#define XR 0xE0, 0x3C, 0x31
#define XB 0x2F, 0x6F, 0xD6
#define XY 0xF5, 0xC5, 0x18
#define THOR_ROWL(r, g, b, lr, lg, lb) \
    0, 0, 0, RGB_(107, 107, 107), 0, 0, RGB_(DISC), RGB_(r, g, b), MIX_(r, g, b, 0, 0, 0, 30), \
    MIX_(r, g, b, lr, lg, lb, 35), 0, KHAKI, CREAM, RGB_(lr, lg, lb)
#define THOR_ROW(r, g, b) THOR_ROWL(r, g, b, 255, 255, 255)
u16 port_prompt_clut[PORT_CLUT_ROWS * 16] = {   /* rows 9..12 (custom) are filled by --prompt-colors */
    0, RGB_(XG), RGB_(XR), RGB_(107, 107, 107), RGB_(XB), RGB_(XY),
    RGB_(DISC), RGB_(0x1E, 0x3F, 0xB0), RGB_(0x2E, 0x8B, 0x4E), RGB_(0xF2, 0xC2, 0x30), RGB_(0xC8, 0x28, 0x1E),
    KHAKI, CREAM, RGB_(255, 255, 255),
    /* 1 Xbox */
    0, RGB_(XG), RGB_(XR), RGB_(107, 107, 107), RGB_(XB), RGB_(XY), RGB_(DISC), MIX_(DISC, 0, 0, 0, 30),
    MIX_(DISC, XG, 35), MIX_(DISC, XR, 35), MIX_(DISC, XB, 35), KHAKI, CREAM, MIX_(DISC, XY, 35),
    /* 2 Nintendo */
    0, 0, 0, RGB_(107, 107, 107), 0, 0, RGB_(DISC), MIX_(DISC, 0, 0, 0, 30), MIX_(DISC, 255, 239, 222, 35), 0, 0,
    KHAKI, CREAM, RGB_(255, 255, 255),
    /* 3..6 Thor: B, A, Y, X */
    THOR_ROW(0xF2, 0xC2, 0x30), THOR_ROW(0xC8, 0x28, 0x1E), THOR_ROW(0x2E, 0x8B, 0x4E), THOR_ROW(0x1E, 0x3F, 0xB0),
    /* 7 Thor with black buttons: one near-black disc for all four */
    THOR_ROW(24, 24, 24),
    /* 8 Thor with white buttons: an off-white disc, mid-grey letters (index 15 holds the letter colour) */
    THOR_ROWL(236, 236, 232, 130, 130, 130),
};
enum {
    ROW_XBOX = 1, ROW_NINTENDO = 2, ROW_THOR = 3, ROW_THOR_BLACK = 7, ROW_THOR_WHITE = 8, ROW_CUSTOM = 9
};
#define PORT_CLUT_ID 0xFFFF
/* the letter effects: letter pixels carry 0x80 | colour; the shadow, then the soft edge (pixels still == fill), then
   the letters (soft_of[colour] = the soft edge index next to a letter of that colour) */
static void letter_fx(u8 *p, int stride, int w, int h, int fill, int shadow, const u8 *soft_of) {
    #define L(x, y) ((x) >= 0 && (x) < w && (y) >= 0 && (y) < h && (p[(y) * stride + (x)] & 0x80))
    for (int y = h - 2; y >= 0; y--) for (int x = w - 2; x >= 0; x--)
        if (L(x, y) && !L(x + 1, y + 1) && p[(y + 1) * stride + x + 1] == fill)
            p[(y + 1) * stride + x + 1] = (u8)shadow;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        if (p[y * stride + x] != fill) continue;
        int c = L(x - 1, y) ? p[y * stride + x - 1] : L(x + 1, y) ? p[y * stride + x + 1] :
                L(x, y - 1) ? p[(y - 1) * stride + x] : L(x, y + 1) ? p[(y + 1) * stride + x] : 0;
        if (c) p[y * stride + x] = soft_of[c & 15];
    }
    for (int i = 0; i < h; i++) for (int x = 0; x < w; x++) p[i * stride + x] &= 15;
    #undef L
}
static const u8 soft_xbox[16] = { [P_XGREEN] = 8, [P_XRED] = 9, [P_XBLUE] = 10, [P_XYELLOW] = 15 };
static const u8 soft_cream[16] = { [C_CREAM] = 8 };
static const u8 soft_white[16] = { [P_WHITE] = 9 };
#define NSLOTS 0x3c
static unsigned char slot_port_clut[NSLOTS];   /* glyph cache slot -> 1 + the port CLUT row it is drawn with, 0 none */
/* drawMessageBox / drawMessageGlyphs PORT2 hook: the CLUT id for a sprite of glyph cache slot `slot` */
unsigned short port_prompt_sprite_clut(int slot, unsigned short clut) {
    return slot >= 0 && slot < NSLOTS && slot_port_clut[slot] ? PORT_CLUT_ID - (slot_port_clut[slot] - 1) : clut;
}

/* the disc the PlayStation glyphs sit on (rows 2..13): an anti-aliased ring, the same shape as the game's */
static const char *disc_rows[12] = {
    "...BCDDCB...", ".EC666666CE.", ".C66666666C.", "B6666666666B", "C6666666666C", "D6666666666D",
    "D6666666666D", "C6666666666C", "B6666666666B", ".C66666666C.", ".EC666666CE.", "...BCDDCB...",
};
/* a disc_rows letter: its CLUT index */
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c - 'A' + 10; }
/* Draws an empty button disc with a given fill. */
static void draw_disc_col(int fill) {
    memset(img, 0, sizeof img);
    for (int y = 0; y < 12; y++) for (int x = 0; x < GW; x++) {
        char c = disc_rows[y][x];
        img[y + 2][x] = c == '.' ? C_T : c == '6' ? (u8)fill : (u8)hexv(c);
    }
}
/* Draws an empty button disc. */
static void draw_disc(void) { draw_disc_col(C_DISC); }
/* Writes a pixel of the symbol being drawn. */
static void put(int x, int y, int c) { if (x >= 0 && x < GW && y >= 0 && y < GH) img[y][x] = (u8)c; }
/* 6 x 8 letters: even size, so they sit exactly in the middle of the 12 x 12 disc (x 3..8, rows 4..11) */
static const struct {
    char ch;
    u8 rows[8];
} font6[] = {
    { 'A', { 0x0C, 0x12, 0x21, 0x21, 0x3F, 0x21, 0x21, 0x21 } },
    { 'B', { 0x3E, 0x21, 0x21, 0x3E, 0x21, 0x21, 0x21, 0x3E } },
    { 'X', { 0x21, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x33, 0x21 } },
    { 'Y', { 0x21, 0x33, 0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C } },
    { 'L', { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x3F } },
    { 'R', { 0x3E, 0x21, 0x21, 0x3E, 0x28, 0x24, 0x22, 0x21 } },
};
/* 3 x 5 letters for two-character labels (LB, ZR, L1...) */
static const struct {
    char ch;
    u8 rows[5];
} font3[] = {
    { 'L', { 4, 4, 4, 4, 7 } }, { 'R', { 6, 5, 6, 5, 5 } }, { 'B', { 6, 5, 6, 5, 6 } }, { 'T', { 7, 2, 2, 2, 2 } },
    { 'Z', { 7, 1, 2, 4, 7 } }, { '1', { 2, 6, 2, 2, 7 } }, { '2', { 6, 1, 2, 4, 7 } },
};
/* --prompt-big (the 3DS's default: its screen shows the game's 320 columns one to one, and a 6 x 8 letter on a
   disc could not be told from another): the letter alone, bold, 8 x 10, coloured and outlined (big_letter) */
int port_prompt_big;
static const struct {
    char ch;
    u8 rows[10];
} font8[] = {
    { 'A', { 0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xFF, 0xFF, 0xC3, 0xC3, 0xC3 } },
    { 'B', { 0xFE, 0xFF, 0xC3, 0xC3, 0xFE, 0xFF, 0xC3, 0xC3, 0xFF, 0xFE } },
    { 'X', { 0xC3, 0xC3, 0x66, 0x3C, 0x18, 0x18, 0x3C, 0x66, 0xC3, 0xC3 } },
    { 'Y', { 0xC3, 0xC3, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18 } },
    { 'L', { 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xFF, 0xFF } },
    { 'R', { 0xFE, 0xFF, 0xC3, 0xC3, 0xFF, 0xFE, 0xCC, 0xC6, 0xC3, 0xC3 } },
};
/* the letter alone, 8 x 10, in its button's colour with a black outline, centred on (cx2 / 2, cy2 / 2), into an index
   image of w x h (stride given): index 15 the letter, 7 the outline (the rows of custom_row); 1 + the port CLUT row */
static int big_letter(u8 *p, int stride, int w, int h, int cx2, int cy2, int src) {
    /* B yellow, A red, Y green, X blue: the SNES's, the New 3DS's */
    static const u32 colour[4] = { 0xFFD800, 0xF03040, 0x40C850, 0x4088FF };
    static int rows_set;
    if (!rows_set) {
        rows_set = 1;
        for (int i = 0; i < 4; i++) custom_row(i, 0x000000, colour[i]);
    }
    const char ch = "BAYX"[src];
    int x0 = cx2 / 2 - 4,
        y0 = cy2 / 2 - 5;
    if (x0 < 1) x0 = 1;
    if (y0 < 1) y0 = 1;
    if (y0 + 11 > h) y0 = h - 11;
    if (y0 < 0) y0 = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p[y * stride + x] = 0;
    for (unsigned i = 0; i < sizeof font8 / sizeof font8[0]; i++) if (font8[i].ch == ch)
        for (int y = 0; y < 10; y++) for (int x = 0; x < 8; x++)
            if ((font8[i].rows[y] >> (7 - x) & 1) && x0 + x < w && y0 + y < h) p[(y0 + y) * stride + x0 + x] = 15;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        if (p[y * stride + x]) continue;
        int near = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int xx = x + dx,
                yy = y + dy;
            if (xx >= 0 && xx < w && yy >= 0 && yy < h && p[yy * stride + xx] == 15) near = 1;
        }
        if (near) p[y * stride + x] = 7;
    }
    return 1 + ROW_CUSTOM + src;
}
/* --prompt-big 2 / 3: a black disc and the letter in white, its strokes two pixels wide (7 x 8); 3: the disc two
   rows taller and the letter 7 x 10.  Index 7 the disc, 15 the letter, 9 the soft edge (custom_row) */
static int bold_disc(u8 *p, int stride, int w, int h, int cx2, int cy2, int src, int tall) {
    static int rows_set;
    if (!rows_set) {
        rows_set = 1;
        for (int i = 0; i < 4; i++) custom_row(i, 0x000000, 0xFFFFFF);
    }
    const char ch = "BAYX"[src];
    const int dh = tall ? 14 : 12,
              lh = tall ? 10 : 8;
    int dx0 = cx2 / 2 - 6,
        dy0 = cy2 / 2 - dh / 2;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p[y * stride + x] = 0;
    for (int y = 0; y < dh; y++) {
        const char *row = disc_rows[tall ? (y < 6 ? y : y < 8 ? 5 : y - 2) : y];
        for (int x = 0; x < 12; x++) {
            int xx = dx0 + x,
                yy = dy0 + y;
            char c = row[x];
            if (xx < 0 || xx >= w || yy < 0 || yy >= h || c == '.') continue;
            p[yy * stride + xx] = c == '6' ? 7 : (u8)hexv(c);
        }
    }
    for (unsigned i = 0; i < sizeof font6 / sizeof font6[0]; i++) if (font6[i].ch == ch)
        for (int y = 0; y < lh; y++) {
            int sy = tall ? (y < 3 ? y : y < 7 ? y - 1 : y - 2) : y;   /* (rows 2 and 5 twice) */
            unsigned r = font6[i].rows[sy];
            r = r << 1 | r;
            for (int x = 0; x < 7; x++) {
                int xx = cx2 / 2 - 4 + x + 1,
                    yy = cy2 / 2 - lh / 2 + y;
                if ((r >> (6 - x) & 1) && xx >= 0 && xx < w && yy >= 0 && yy < h) p[yy * stride + xx] = 15 | 0x80;
            }
        }
    static const u8 soft_c[16] = { [15] = 9 };
    letter_fx(p, stride, w, h, 7, 7, soft_c);
    return 1 + ROW_CUSTOM + src;
}
/* --prompt-big 4 (the 3DS's default): a round button, black to its edge (the usual disc has a lighter rim a pixel
   wide: this one is the same circle with that pixel black too, and two pixels wider where the cell has the room),
   and the same white letter (7 x 8) in its middle.  The circle is the one inscribed in the box (bx0, by0, bw x bh) */
static int black_box(u8 *p, int stride, int w, int h, int bx0, int by0, int bw, int bh, int src) {
    static int rows_set;
    if (!rows_set) {
        rows_set = 1;
        for (int i = 0; i < 4; i++) {   /* (10 / 11 / 12: the rim's greys, light to dark) */
            custom_row(i, 0x000000, 0xFFFFFF);
            u16 *r = port_prompt_clut + (9 + i) * 16;
            r[10] = bgr_of(0xA8A8A8);
            r[11] = bgr_of(0x686868);
            r[12] = bgr_of(0x383838);
        }
    }
    const char ch = "BAYXLR"[src];   /* (SRC_L1, SRC_R1 follow the four face buttons) */
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p[y * stride + x] = 0;
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        /* in half pixels, from the middle */
        int dx = 2 * x + 1 - bw,
            dy = 2 * y + 1 - bh,
            d = bw < bh ? bw : bh;
        int xx = bx0 + x,
            yy = by0 + y;
        if (xx < 0 || xx >= w || yy < 0 || yy >= h) continue;
        if (src >= SRC_L1) {   /* L, R: a shoulder button, wider than tall, its corners rounded */
            int ex = x < bw - 1 - x ? x : bw - 1 - x,
                ey = y < bh - 1 - y ? y : bh - 1 - y;
            if (ex + ey < 2) continue;
        } else if (dx * dx + dy * dy > d * d + d / 2) continue;
        p[yy * stride + xx] = 7;
    }
    if (port_prompt_big >= 5) {   /* the rim: 5 a grey ring, 6 lit from the upper left (light there, dark opposite) */
        static u8 rim[16][16];
        memset(rim, 0, sizeof rim);
        for (int y = 0; y < h && y < 16; y++) for (int x = 0; x < w && x < 16; x++) {
            if (p[y * stride + x] != 7) continue;
            /* on the button's edge: the cell's border or a transparent neighbour */
            int out = x == 0 || y == 0 || x == w - 1 || y == h - 1 || !p[y * stride + x - 1] || !p[y * stride + x + 1]
                      || !p[(y - 1) * stride + x] || !p[(y + 1) * stride + x];
            if (!out) continue;
            int dx = 2 * (x - bx0) + 1 - bw,
                dy = 2 * (y - by0) + 1 - bh;
            rim[y][x] = port_prompt_big == 5 ? 11 : dx + dy < -bw / 2 ? 10 : dx + dy > bw / 2 ? 12 : 11;
        }
        for (int y = 0; y < h && y < 16; y++) for (int x = 0; x < w && x < 16; x++) if (rim[y][x])
            p[y * stride + x] = rim[y][x];
    }
    /* the letter: 6 x 8 with strokes two pixels wide, an even width so it sits exactly in the middle of the button */
    static const struct {
        char ch;
        u8 rows[8];
    } bold6[] = {
        { 'A', { 0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33 } },
        { 'B', { 0x3E, 0x33, 0x33, 0x3E, 0x33, 0x33, 0x33, 0x3E } },
        { 'X', { 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x33, 0x33 } },
        { 'Y', { 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C } },
        /* (L, R: six rows, black above and below them in the shoulder button) */
        { 'L', { 0x30, 0x30, 0x30, 0x30, 0x3F, 0x3F, 0, 0 } },
        { 'R', { 0x3E, 0x33, 0x3E, 0x3C, 0x36, 0x33, 0, 0 } },
    };
    const int lh = src >= SRC_L1 ? 6 : 8;
    int lx = bx0 + (bw - 6) / 2,
        ly = by0 + (bh - lh) / 2;
    for (unsigned i = 0; i < sizeof bold6 / sizeof bold6[0]; i++) if (bold6[i].ch == ch)
        for (int y = 0; y < lh; y++)
            for (int x = 0; x < 6; x++) {
                int xx = lx + x,
                    yy = ly + y;
                if ((bold6[i].rows[y] >> (5 - x) & 1) && xx >= 0 && xx < w && yy >= 0 && yy < h)
                    p[yy * stride + xx] = 15 | 0x80;
            }
    static const u8 soft_c[16] = { [15] = 9 };
    letter_fx(p, stride, w, h, 7, 7, soft_c);
    return 1 + ROW_CUSTOM + (src & 3);   /* (the four rows are the same here) */
}
/* Draws a letter of the 6-pixel font. */
static void letter6(char ch, int x0, int y0, int c) {
    for (unsigned i = 0; i < sizeof font6 / sizeof font6[0]; i++) if (font6[i].ch == ch)
        for (int y = 0; y < 8; y++) for (int x = 0; x < 6; x++) if (font6[i].rows[y] >> (5 - x) & 1)
            put(x0 + x, y0 + y, c);
}
/* Draws a letter of the 3-pixel font. */
static void letter3(char ch, int x0, int y0, int c) {
    for (unsigned i = 0; i < sizeof font3 / sizeof font3[0]; i++) if (font3[i].ch == ch)
        for (int y = 0; y < 5; y++) for (int x = 0; x < 3; x++) if (font3[i].rows[y] >> (2 - x) & 1)
            put(x0 + x, y0 + y, c);
}
/* Writes the one or two letters of a button. */
static void label(const char *s, int c) {
    if (!s[1]) letter6(s[0], 3, 4, c);          /* one letter: 6 x 8, centred on the disc */
    else {
        letter3(s[0], 2, 6, c);
        letter3(s[1], 7, 6, c);
    }
}
/* the PlayStation shapes, one design for the message boxes and every menu icon: (ox, oy) = the top-left of the 12 x 12
   disc they sit on; small (a disc under 12 px, e.g. the save screens' 12 x 12 slots): the same shapes in a 6 x 6 box,
   hollow like the big ones */
static void ps_shape(u8 *buf, int stride, int w, int h, int ox, int oy, int which, int col, int small) {
    /* one pixel of the shape, clipped to the w x h image */
    #define SP(x, y) do { \
        int X_ = ox + (x), Y_ = oy + (y); \
        if (X_ >= 0 && X_ < w && Y_ >= 0 && Y_ < h) buf[Y_ * stride + X_] = (u8)col; \
    } while (0)
    static const u8 big[4][8] = { { 0 }, { 0x3C, 0x42, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C }, { 0 }, { 0 } };
    static const u8 sm[4][6] = { { 0x21, 0x12, 0x0C, 0x0C, 0x12, 0x21 }, { 0x1E, 0x21, 0x21, 0x21, 0x21, 0x1E },
                                 { 0x3F, 0x21, 0x21, 0x21, 0x21, 0x3F }, { 0x0C, 0x12, 0x12, 0x21, 0x21, 0x3F } };
    if (small) {   /* centred: the disc is (12 - 2 * shrink) wide, the caller passes its centre - 6 */
        for (int y = 0; y < 6; y++) for (int x = 0; x < 6; x++) if (sm[which][y] >> (5 - x) & 1) SP(3 + x, 3 + y);
    } else switch (which) {
    case PS_CROSS:
        for (int i = 0; i < 6; i++) {
            SP(3 + i, 3 + i);
            SP(8 - i, 3 + i);
        }
        break;
    case PS_CIRCLE:
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if (big[1][y] >> (7 - x) & 1) SP(2 + x, 2 + y);
        break;
    case PS_SQUARE:
        for (int i = 0; i < 6; i++) {
            SP(3 + i, 3);
            SP(3 + i, 8);
            SP(3, 3 + i);
            SP(8, 3 + i);
        }
        break;
    default:
        for (int y = 0; y <= 6; y++) {
            SP(5 - y / 2, 2 + y);
            SP(6 + y / 2, 2 + y);
        }
        for (int x = 2; x <= 9; x++) SP(x, 8);
    }
    #undef SP
}
/* the PlayStation symbols, in the game's colours */
static void ps_symbol_c(int which, int col);
/* Draws a PlayStation symbol. */
static void ps_symbol(int which) { ps_symbol_c(which, -1); }
/* col >= 0: every shape in that colour (the custom style) */
static void ps_symbol_c(int which, int col) {
    /* the circle: fallback only (the game's own is used once met) */
    static const int pcol[4] = { C_BLUE, C_RED, C_PINK, C_GREEN };
    if (which == PS_SQUARE && col < 0) {   /* as large as the game's: 8 x 8 without its corners (ps_shape's is 6 x 6) */
        for (int i = 3; i <= 8; i++) {
            put(i, 4, C_PINK);
            put(i, 11, C_PINK);
            put(2, i + 2, C_PINK);
            put(9, i + 2, C_PINK);
        }
        return;
    }
    if (which == PS_TRIANGLE && col < 0) {   /* the game's: a row taller than ps_shape's, its steps smoothed (13) */
        for (int i = 0; i < 7; i++) {
            put(5 - i / 2, 3 + i, C_GREEN);
            put(6 + i / 2, 3 + i, C_GREEN);
            if (i && !(i & 1)) {
                put(6 - i / 2, 3 + i, 13);
                put(5 + i / 2, 3 + i, 13);
            }
        }
        for (int x = 2; x <= 9; x++) put(x, 10, C_GREEN);
        return;
    }
    ps_shape(&img[0][0], GW, GW, GH, 0, 2, which, col >= 0 ? col : pcol[which], 0);
}
/* generic: four dots in a diamond, the button's position lit */
static void diamond(int pos) {
    /* south, east, west, north (2 x 2 dots) */
    static const int px[4] = { 5, 8, 2, 5 },
                     py[4] = { 9, 6, 6, 3 };
    for (int i = 0; i < 4; i++) {
        int c = i == pos ? C_CREAM : C_GREY;
        put(px[i], py[i], c);
        put(px[i] + 1, py[i], c);
        put(px[i], py[i] + 1, c);
        put(px[i] + 1, py[i] + 1, c);
    }
}

/* ---- the keyboard style (--prompts keyboard; auto on the PC when the keyboard was the last thing pressed) ----
 * Each icon is a key cap drawn like the discs of the lettered styles (dark inside, khaki rim, cream label with its
 * shadow and soft edge), square with rounded corners, with the label of the key that gives that PS1 button.  port_prompt_key[ps] (cross, circle, square, triangle) names the key: 1..255 a Latin-1
 * character (the layout's own letter, upper case: runtime/sdl.c asks SDL_GetKeyFromScancode, so an AZERTY Z is drawn as
 * the W it is printed as), 0x100 + an SDL scancode for a key without one (arrows, Return, Shift, F1...), 0 none (an
 * empty key).  The defaults are the port's default keys: X, D, Z, S. */
int port_prompt_key[9] = { 'X', 'D', 'Z', 'S', 0x100 + 40,       /* (+ start: Return) */
                           0x100 + 82, 0x100 + 81, 0x100 + 80, 0x100 + 79 };   /* (+ up, down, left, right) */
/* 5 x 7 key letters (Latin-1 code, rows: bit 4 = left); D, M, N, V, W, 7, the slashes and * redrawn 2026-12-13 (the D's
   cut corners tell it from the O; the slashes are 45 degree lines) */
static const struct { unsigned char ch, rows[7]; } key5[] = {
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
    { 'C', { 0x0F, 0x10, 0x10, 0x10, 0x10, 0x10, 0x0F } }, { 'D', { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } }, { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0F, 0x10, 0x10, 0x13, 0x11, 0x11, 0x0F } }, { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'I', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1F } }, { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
    { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } }, { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x11, 0x11, 0x11, 0x11 } }, { 'N', { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }, { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } }, { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } }, { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }, { 'V', { 0x11, 0x11, 0x11, 0x11, 0x0A, 0x0A, 0x04 } },
    { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A } }, { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } }, { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },
    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } }, { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } }, { '3', { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } }, { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E } }, { '7', { 0x1F, 0x01, 0x02, 0x04, 0x04, 0x04, 0x04 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } }, { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } }, { '=', { 0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00 } },
    { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } }, { '*', { 0x00, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x00 } },
    { '/', { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00 } }, { '\\', { 0x00, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00 } },
    { '[', { 0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E } }, { ']', { 0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E } },
    { ';', { 0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x08 } }, { '\'', { 0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 } },
    { ',', { 0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08 } }, { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } },
    { '`', { 0x08, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00 } }, { '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
    { '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } }, { 0xD1, { 0x0D, 0x12, 0x00, 0x19, 0x15, 0x13, 0x11 } },
    { 0xC7, { 0x0F, 0x10, 0x10, 0x10, 0x0F, 0x02, 0x04 } }, { 0xBA, { 0x0E, 0x0A, 0x0E, 0x00, 0x1F, 0x00, 0x00 } },
    { 0xB4, { 0x02, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00 } }, { 0xA1, { 0x04, 0x00, 0x04, 0x04, 0x04, 0x04, 0x04 } },
};
/* 3 x 5 letters and digits for two-character key names (bit 2 = left) */
static const struct { char ch; unsigned char rows[5]; } key3[] = {
    { 'A', { 7, 5, 7, 5, 5 } }, { 'B', { 6, 5, 6, 5, 6 } }, { 'C', { 7, 4, 4, 4, 7 } }, { 'D', { 6, 5, 5, 5, 6 } },
    { 'E', { 7, 4, 6, 4, 7 } }, { 'F', { 7, 4, 6, 4, 4 } }, { 'G', { 7, 4, 5, 5, 7 } }, { 'H', { 5, 5, 7, 5, 5 } },
    { 'I', { 7, 2, 2, 2, 7 } }, { 'J', { 1, 1, 1, 5, 7 } }, { 'K', { 5, 5, 6, 5, 5 } }, { 'L', { 4, 4, 4, 4, 7 } },
    { 'M', { 5, 7, 7, 5, 5 } }, { 'N', { 6, 5, 5, 5, 5 } }, { 'O', { 7, 5, 5, 5, 7 } }, { 'P', { 7, 5, 7, 4, 4 } },
    { 'Q', { 7, 5, 5, 7, 1 } }, { 'R', { 6, 5, 6, 5, 5 } }, { 'S', { 7, 4, 7, 1, 7 } }, { 'T', { 7, 2, 2, 2, 2 } },
    { 'U', { 5, 5, 5, 5, 7 } }, { 'V', { 5, 5, 5, 5, 2 } }, { 'W', { 5, 5, 7, 7, 5 } }, { 'X', { 5, 5, 2, 5, 5 } },
    { 'Y', { 5, 5, 2, 2, 2 } }, { 'Z', { 7, 1, 2, 4, 7 } }, { '0', { 7, 5, 5, 5, 7 } }, { '1', { 2, 6, 2, 2, 7 } },
    { '2', { 6, 1, 2, 4, 7 } }, { '3', { 6, 1, 2, 1, 6 } }, { '4', { 5, 5, 7, 1, 1 } }, { '5', { 7, 4, 6, 1, 6 } },
    { '6', { 7, 4, 7, 5, 7 } }, { '7', { 7, 1, 2, 2, 2 } }, { '8', { 7, 5, 7, 5, 7 } }, { '9', { 7, 5, 7, 1, 7 } },
};
/* 7 x 7 symbols (bit 6 = left) */
enum { KS_UP, KS_DOWN, KS_LEFT, KS_RIGHT, KS_ENTER, KS_BKSP, KS_TAB, KS_SHIFT, KS_SPACE };
static const unsigned char key_sym[][7] = {
    { 0x08, 0x1C, 0x3E, 0x7F, 0x1C, 0x1C, 0x1C },   /* up */
    { 0x1C, 0x1C, 0x1C, 0x7F, 0x3E, 0x1C, 0x08 },   /* down */
    { 0x08, 0x18, 0x3F, 0x7F, 0x3F, 0x18, 0x08 },   /* left */
    { 0x08, 0x0C, 0x7E, 0x7F, 0x7E, 0x0C, 0x08 },   /* right */
    { 0x01, 0x01, 0x11, 0x31, 0x7F, 0x30, 0x10 },   /* enter */
    { 0x00, 0x10, 0x20, 0x7F, 0x20, 0x10, 0x00 },   /* bksp */
    { 0x40, 0x44, 0x42, 0x7F, 0x42, 0x44, 0x40 },   /* tab */
    { 0x08, 0x14, 0x22, 0x63, 0x22, 0x22, 0x3E },   /* shift */
    { 0x00, 0x00, 0x00, 0x41, 0x41, 0x7F, 0x00 },   /* space */
};
/* 7 x 9 letters for the big (15 x 15) keys, drawn by hand (bit 6 = left): the 5 x 7 scaled up broke every curve and
 diagonal (the user, 2026-12-13) */
static const struct { unsigned char ch, rows[9]; } key7[] = {
    { 'A', { 0x1C, 0x22, 0x41, 0x41, 0x7F, 0x41, 0x41, 0x41, 0x41 } },
    { 'B', { 0x7E, 0x41, 0x41, 0x41, 0x7E, 0x41, 0x41, 0x41, 0x7E } },
    { 'C', { 0x3F, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x3F } },
    { 'D', { 0x7C, 0x42, 0x41, 0x41, 0x41, 0x41, 0x41, 0x42, 0x7C } },
    { 'E', { 0x7F, 0x40, 0x40, 0x40, 0x7E, 0x40, 0x40, 0x40, 0x7F } },
    { 'F', { 0x7F, 0x40, 0x40, 0x40, 0x7E, 0x40, 0x40, 0x40, 0x40 } },
    { 'G', { 0x3F, 0x40, 0x40, 0x40, 0x47, 0x41, 0x41, 0x41, 0x3F } },
    { 'H', { 0x41, 0x41, 0x41, 0x41, 0x7F, 0x41, 0x41, 0x41, 0x41 } },
    { 'I', { 0x7F, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x7F } },
    { 'J', { 0x0F, 0x02, 0x02, 0x02, 0x02, 0x02, 0x42, 0x42, 0x3C } },
    { 'K', { 0x41, 0x42, 0x44, 0x48, 0x70, 0x48, 0x44, 0x42, 0x41 } },
    { 'L', { 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x7F } },
    { 'M', { 0x41, 0x63, 0x55, 0x49, 0x41, 0x41, 0x41, 0x41, 0x41 } },
    { 'N', { 0x41, 0x41, 0x61, 0x51, 0x49, 0x45, 0x43, 0x41, 0x41 } },
    { 'O', { 0x3E, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x3E } },
    { 'P', { 0x7E, 0x41, 0x41, 0x41, 0x7E, 0x40, 0x40, 0x40, 0x40 } },
    { 'Q', { 0x3E, 0x41, 0x41, 0x41, 0x41, 0x41, 0x45, 0x42, 0x3D } },
    { 'R', { 0x7E, 0x41, 0x41, 0x41, 0x7E, 0x48, 0x44, 0x42, 0x41 } },
    { 'S', { 0x3F, 0x40, 0x40, 0x40, 0x3E, 0x01, 0x01, 0x01, 0x7E } },
    { 'T', { 0x7F, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08 } },
    { 'U', { 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x3E } },
    { 'V', { 0x41, 0x41, 0x41, 0x41, 0x41, 0x22, 0x22, 0x14, 0x08 } },
    { 'W', { 0x41, 0x41, 0x41, 0x41, 0x49, 0x49, 0x55, 0x63, 0x41 } },
    { 'Y', { 0x41, 0x41, 0x22, 0x14, 0x08, 0x08, 0x08, 0x08, 0x08 } },
    { 'Z', { 0x7F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x7F } },
    { '0', { 0x3E, 0x41, 0x43, 0x45, 0x49, 0x51, 0x61, 0x41, 0x3E } },
    { '1', { 0x08, 0x18, 0x28, 0x08, 0x08, 0x08, 0x08, 0x08, 0x3E } },
    { '2', { 0x3E, 0x41, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x7F } },
    { '3', { 0x7E, 0x01, 0x01, 0x01, 0x3E, 0x01, 0x01, 0x01, 0x7E } },
    { '4', { 0x04, 0x0C, 0x14, 0x24, 0x44, 0x7F, 0x04, 0x04, 0x04 } },
    { '5', { 0x7F, 0x40, 0x40, 0x7E, 0x01, 0x01, 0x01, 0x41, 0x3E } },
    { '6', { 0x3E, 0x40, 0x40, 0x40, 0x7E, 0x41, 0x41, 0x41, 0x3E } },
    { '7', { 0x7F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08, 0x08, 0x08 } },
    { '8', { 0x3E, 0x41, 0x41, 0x41, 0x3E, 0x41, 0x41, 0x41, 0x3E } },
    { '9', { 0x3E, 0x41, 0x41, 0x41, 0x3F, 0x01, 0x01, 0x01, 0x3E } },
    { '-', { 0x00, 0x00, 0x00, 0x00, 0x3E, 0x00, 0x00, 0x00, 0x00 } },
    { '=', { 0x00, 0x00, 0x00, 0x3E, 0x00, 0x3E, 0x00, 0x00, 0x00 } },
    { '+', { 0x00, 0x08, 0x08, 0x08, 0x7F, 0x08, 0x08, 0x08, 0x00 } },
    { '*', { 0x00, 0x08, 0x49, 0x2A, 0x1C, 0x2A, 0x49, 0x08, 0x00 } },
    { '/', { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x00 } },
    { '\\', { 0x00, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00 } },
    { '[', { 0x1C, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1C } },
    { ']', { 0x1C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1C } },
    { ';', { 0x00, 0x00, 0x08, 0x08, 0x00, 0x00, 0x08, 0x08, 0x10 } },
    { '\'', { 0x08, 0x08, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { ',', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x08, 0x10 } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18 } },
    { '`', { 0x10, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '<', { 0x02, 0x04, 0x08, 0x10, 0x20, 0x10, 0x08, 0x04, 0x02 } },
    { '>', { 0x20, 0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10, 0x20 } },
    { 0xD1, { 0x32, 0x4C, 0x00, 0x41, 0x61, 0x51, 0x49, 0x45, 0x43 } },
    { 0xC7, { 0x3F, 0x40, 0x40, 0x40, 0x40, 0x40, 0x3F, 0x08, 0x10 } },
    { 0xBA, { 0x1C, 0x14, 0x1C, 0x00, 0x3E, 0x00, 0x00, 0x00, 0x00 } },
    { 0xB4, { 0x04, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { 0xA1, { 0x08, 0x00, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08 } },
};
/* 9 x 9 symbols for the big keys, in key_sym order (bit 8 = left) */
static const unsigned short key_sym9[][9] = {
    { 0x010, 0x038, 0x07C, 0x0FE, 0x1FF, 0x038, 0x038, 0x038, 0x038 },   /* up */
    { 0x038, 0x038, 0x038, 0x038, 0x1FF, 0x0FE, 0x07C, 0x038, 0x010 },   /* down */
    { 0x010, 0x030, 0x070, 0x0FF, 0x1FF, 0x0FF, 0x070, 0x030, 0x010 },   /* left */
    { 0x010, 0x018, 0x01C, 0x1FE, 0x1FF, 0x1FE, 0x01C, 0x018, 0x010 },   /* right */
    { 0x001, 0x001, 0x001, 0x041, 0x0C1, 0x1FF, 0x0C0, 0x040, 0x000 },   /* enter */
    { 0x000, 0x000, 0x040, 0x080, 0x1FF, 0x080, 0x040, 0x000, 0x000 },   /* bksp */
    { 0x000, 0x100, 0x104, 0x102, 0x1FF, 0x102, 0x104, 0x100, 0x000 },   /* tab */
    { 0x010, 0x028, 0x044, 0x082, 0x1C7, 0x044, 0x044, 0x044, 0x07C },   /* shift */
    { 0x000, 0x000, 0x000, 0x000, 0x101, 0x101, 0x101, 0x1FF, 0x000 },   /* space */
};
/* the label of key code `code`: a character of key5, a symbol of key_sym (*sym), or a two-character name (key3) */
static int key_label(int code, int *sym, char name[3]) {
    *sym = -1;
    name[0] = name[1] = name[2] = 0;
    if (code > 0 && code < 0x100) {
        int ch = (code >= 'a' && code <= 'z') || (code >= 0xE0 && code <= 0xFE && code != 0xF7) ? code - 32 : code;
        name[0] = (char)ch;
        return 1;
    }
    if (code < 0x100) return 0;
    int sc = code - 0x100;
    if (sc >= 4 && sc <= 29) name[0] = (char)('A' + sc - 4);            /* (a layout SDL gives no letter for) */
    else if (sc >= 30 && sc <= 38) name[0] = (char)('1' + sc - 30);
    else if (sc == 39 || sc == 98) name[0] = '0';
    else if (sc >= 89 && sc <= 97) name[0] = (char)('1' + sc - 89);    /* keypad 1..9 */
    else if (sc == 82) *sym = KS_UP;
    else if (sc == 81) *sym = KS_DOWN;
    else if (sc == 80) *sym = KS_LEFT;
    else if (sc == 79) *sym = KS_RIGHT;
    else if (sc == 40 || sc == 88) *sym = KS_ENTER;
    else if (sc == 42) *sym = KS_BKSP;
    else if (sc == 43) *sym = KS_TAB;
    else if (sc == 225 || sc == 229) *sym = KS_SHIFT;
    else if (sc == 44) *sym = KS_SPACE;
    else if (sc == 84) name[0] = '/';
    else if (sc == 85) name[0] = '*';
    else if (sc == 86) name[0] = '-';
    else if (sc == 87) name[0] = '+';
    else if (sc == 99) name[0] = '.';
    else if ((sc >= 45 && sc <= 56) || sc == 100) name[0] = "-=[]\\#;'`,./"[sc == 100 ? 4 : sc - 45];   /* (US names) */
    else if (sc >= 58 && sc <= 66) {                                    /* F1..F9 */
        name[0] = 'F';
        name[1] = (char)('1' + sc - 58);
    } else if (sc >= 67 && sc <= 69) {                                  /* F10..F12: the number */
        name[0] = '1';
        name[1] = (char)('0' + sc - 67);
    } else {
        static const struct { unsigned char sc; char n[3]; } names[] = {
            { 41, "ES" }, { 57, "CA" }, { 73, "IN" }, { 74, "HO" }, { 75, "PU" }, { 76, "DE" }, { 77, "EN" },
            { 78, "PD" }, { 224, "CT" }, { 228, "CT" }, { 226, "AL" }, { 230, "AG" }, { 227, "WI" }, { 231, "WI" },
            { 101, "ME" },
        };
        for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
            if (names[i].sc == sc) memcpy(name, names[i].n, 2);
    }
    return *sym >= 0 || name[0];
}
/* the key cap of key code `code` in the box (bx, by, bw x bh) of an index image (w x h, stride given), drawn like the
   discs of the lettered styles: the dark disc colour inside, the khaki anti-aliased rim (lighter next to the rounded
   corners, darkest along the sides), the label in cream with the 1 px drop shadow and soft edge (letter_fx).  Port
   CLUT row 2 (Nintendo, every lettered label); returns 1 + that row */
static int keycap(u8 *p, int stride, int w, int h, int bx, int by, int bw, int bh, int code) {
    #define KP(x, y, c) do { \
        int X_ = (x), Y_ = (y); \
        if (X_ >= 0 && X_ < w && Y_ >= 0 && Y_ < h) p[Y_ * stride + X_] = (u8)(c); \
    } while (0)
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        int ex = x == 0 || x == bw - 1, ey = y == 0 || y == bh - 1;
        int nx = x == 1 || x == bw - 2, ny = y == 1 || y == bh - 2;
        if (ex && ey) continue;                                 /* the rounded corners */
        int c = C_DISC;
        if ((ex && ny) || (ey && nx)) c = 12;                   /* next to a corner: the mid khaki, rounding it */
        else if (ex || ey || (nx && ny)) c = 13;                /* the sides and the inner corners: the dark khaki */
        KP(bx + x, by + y, c);
    }
    const int fx = bx + 1, fy = by + 1, fw = bw - 2, fh = bh - 2, ink = C_CREAM | 0x80;
    int sym;
    char name[3];
    /* a big key (the 15 x 15 of the title and the config pad): the label in the hand-drawn 7 x 9 / 9 x 9 sets (key7,
       key_sym9), so it fills the key as the 5 x 7 fills an 11 x 11 one; the two-character names (3 x 5 -> 4 x 7) and a
       character key7 lacks are still the small set scaled up (nearest, the doubled rows / columns spread evenly) */
    static int big_force = -2;   /* (trial: TOMBI_KB_BIG=0/1 forces the small / big label set) */
    if (big_force == -2) {
        const char *e = getenv("TOMBI_KB_BIG");
        big_force = e ? atoi(e) != 0 : -1;
    }
    const int big = big_force >= 0 && fw >= 9 ? big_force : fw >= 13;
    #define KBLIT(get, sw, sh, dw, dh, x0, y0) \
        for (int y_ = 0; y_ < (dh); y_++) for (int x_ = 0; x_ < (dw); x_++) { \
            int sx = (x_ * (sw) + (sw) / 2) / (dw), sy = (y_ * (sh) + (sh) / 2) / (dh); \
            if (get) KP((x0) + x_, (y0) + y_, ink); \
        }
    if (key_label(code, &sym, name)) {
        if (sym >= 0 && big) {
            KBLIT(key_sym9[sym][sy] >> (8 - sx) & 1, 9, 9, 9, 9, fx + (fw - 9) / 2, fy + (fh - 9) / 2)
        } else if (sym >= 0) {
            KBLIT(key_sym[sym][sy] >> (6 - sx) & 1, 7, 7, 7, 7, fx + (fw - 7) / 2, fy + (fh - 7) / 2)
        } else if (!name[1]) {
            unsigned k = 0, k7 = 0;
            while (k < sizeof key5 / sizeof key5[0] && key5[k].ch != (unsigned char)name[0]) k++;
            while (k7 < sizeof key7 / sizeof key7[0] && key7[k7].ch != (unsigned char)name[0]) k7++;
            const int dw = big ? 7 : 5, dh = big ? 9 : 7;
            if (name[0] == 'X') {   /* X: two straight lines that cross, 5 x 5 (7 x 7 in a big key); the 5 x 7 font's X
                                       is a stack of pixel pairs */
                const int xs = big ? 7 : 5, x0 = fx + (fw - xs) / 2, y0 = fy + (fh - xs) / 2;
                for (int i = 0; i < xs; i++) {
                    KP(x0 + i, y0 + i, ink);
                    KP(x0 + xs - 1 - i, y0 + i, ink);
                }
            } else if (big && k7 < sizeof key7 / sizeof key7[0])
                KBLIT(key7[k7].rows[sy] >> (6 - sx) & 1, 7, 9, 7, 9, fx + (fw - 7) / 2, fy + (fh - 9) / 2)
            else if (k < sizeof key5 / sizeof key5[0])
                KBLIT(key5[k].rows[sy] >> (4 - sx) & 1, 5, 7, dw, dh, fx + (fw - dw) / 2, fy + (fh - dh) / 2)
        } else {
            const int dw = big ? 4 : 3, dh = big ? 7 : 5, tw = 2 * dw + 1;
            for (int c = 0; c < 2; c++)
                for (unsigned k = 0; k < sizeof key3 / sizeof key3[0]; k++) if (key3[k].ch == name[c])
                    KBLIT(key3[k].rows[sy] >> (2 - sx) & 1, 3, 5, dw, dh, fx + (fw - tw) / 2 + c * (dw + 1),
                          fy + (fh - dh) / 2)
        }
    }
    #undef KBLIT
    letter_fx(p, stride, w, h, C_DISC, 7, soft_cream);
    return 1 + ROW_NINTENDO;
    #undef KP
}

/* ---- wide keys: the keys with a name (Ctrl, Alt, Esc, Enter...), the name in full in a key as wide as it ----
 * The user (2026-12-13): "Alt, Ctrl, Esc carry their whole name inside the key, not two letters".  Used by the title's
 * PRESS [START] key and, in the message boxes, by runtime/kb_text.c: a dialogue's button glyph whose key has a name is
 * written as 12 px wide pieces (glyph ids 0xF80 + key * 8 + piece, past any bank's glyphs) that loadMessageGlyph's
 * PORT2 hook takes from port_kb_piece. */
/* the name of key `code` when it is a wide one: *sym a key_sym symbol drawn before the name (or -1), name in Latin-1
   upper case (may be empty with a symbol); 0 = a square key */
extern int port_lang;
/* Finds the name to show for a key or button code. */
static int wide_name(int code, int *sym, char name[16]) {
    *sym = -1;
    name[0] = 0;
    if (code < 0x100) return 0;
    const int sc = code - 0x100;
    const char *n = 0;
    if (sc == 40 || sc == 88) {
        static const char *enter[9] = { "ENTER", "ENTR\xC9" "E", "ENTER", "INVIO", "ENTER", "INTRO", "ENTER", "ENTER",
                                        "ENTER" };
        *sym = KS_ENTER;
        n = enter[port_lang >= 0 && port_lang < 9 ? port_lang : 0];
    } else if (sc == 43) *sym = KS_TAB, n = "TAB";
    else if (sc >= 58 && sc <= 69) {
        name[0] = 'F';
        if (sc >= 67) name[1] = '1', name[2] = (char)('0' + sc - 67), name[3] = 0;
        else name[1] = (char)('1' + sc - 58), name[2] = 0;
        return 1;
    } else {
        /* the names the keyboards of each language print (the user, 2026-12-13: every language; no accents,
           "international keyboard", but French ENTR\xC9E); a column per language, "BFGIHSPWD" */
        static const struct { unsigned char sc; const char *n[9]; } names[] = {
            { 44, { "SPACE", "ESPACE", "LEERTASTE", "SPAZIO", "SPATIE", "ESPACIO", "ESPA\xC7O", "MELLANSLAG", "MELLEMRUM" } },
            { 225, { "SHIFT", "MAJ", "UMSCHALT", "MAIUSC", "SHIFT", "MAYUS", "SHIFT", "SHIFT", "SHIFT" } },
            { 229, { "SHIFT", "MAJ", "UMSCHALT", "MAIUSC", "SHIFT", "MAYUS", "SHIFT", "SHIFT", "SHIFT" } },
            { 41, { "ESC", "ESC", "ESC", "ESC", "ESC", "ESC", "ESC", "ESC", "ESC" } },
            { 73, { "INS", "INSER", "EINFG", "INS", "INS", "INS", "INS", "INS", "INS" } },
            { 74, { "HOME", "ORIGINE", "POS1", "HOME", "HOME", "INICIO", "HOME", "HOME", "HOME" } },
            { 75, { "PG UP", "PG UP", "BILD AUF", "PG UP", "PG UP", "RE PAG", "PG UP", "PG UP", "PG UP" } },
            { 76, { "DEL", "SUPPR", "ENTF", "CANC", "DEL", "SUPR", "DEL", "DEL", "DEL" } },
            { 77, { "END", "FIN", "ENDE", "FINE", "END", "FIN", "END", "END", "END" } },
            { 78, { "PG DN", "PG DN", "BILD AB", "PG DN", "PG DN", "AV PAG", "PG DN", "PG DN", "PG DN" } },
            { 224, { "CTRL", "CTRL", "STRG", "CTRL", "CTRL", "CTRL", "CTRL", "CTRL", "CTRL" } },
            { 228, { "CTRL", "CTRL", "STRG", "CTRL", "CTRL", "CTRL", "CTRL", "CTRL", "CTRL" } },
            { 226, { "ALT", "ALT", "ALT", "ALT", "ALT", "ALT", "ALT", "ALT", "ALT" } },
            { 230, { "ALT GR", "ALT GR", "ALT GR", "ALT GR", "ALT GR", "ALT GR", "ALT GR", "ALT GR", "ALT GR" } },
            { 227, { "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN" } },
            { 231, { "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN", "WIN" } },
            { 101, { "MENU", "MENU", "MENU", "MENU", "MENU", "MENU", "MENU", "MENU", "MENU" } },
        };
        const int l = port_lang >= 0 && port_lang < 9 ? port_lang : 0;
        for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
            if (names[i].sc == sc) {
                n = names[i].n[l];
                if (sc == 225 || sc == 229) *sym = KS_SHIFT;
            }
    }
    if (!n) return 0;
    strncpy(name, n, 15);
    name[15] = 0;
    return 1;
}
static unsigned char accent_base(unsigned char ch) {   /* an acute capital's letter, 0 none */
    switch (ch) {
    case 0xC1: return 'A';
    case 0xC9: return 'E';
    case 0xCD: return 'I';
    case 0xD3: return 'O';
    case 0xDA: return 'U';
    }
    return 0;
}
/* the label's width: the symbol, `gap` px, the name (5 x 7 letters 1 px apart, a space 3 px) */
static int wide_label_w(int sym, const char *name, int gap) {
    int w = sym >= 0 ? 7 : 0, len = (int)strlen(name);
    if (sym >= 0 && len) w += gap;
    for (int c = 0; c < len; c++) w += (name[c] == ' ' ? 3 : 5) + (c + 1 < len);
    return w;
}
/* the label at (x0, y0) (its 7 rows from y0): an acute capital is its letter under a 2 px accent, in the 2 rows above
   it when `room`, else over the letter one row shorter (its 2nd row, a copy of the 3rd in these letters, dropped) */
static void wide_label(u8 *p, int stride, int w, int h, int x0, int y0, int sym, const char *name, int gap, int room) {
    #define WP(x, y) do { int X_ = (x), Y_ = (y); if (X_ >= 0 && X_ < w && Y_ >= 0 && Y_ < h) p[Y_ * stride + X_] = C_CREAM | 0x80; } while (0)
    int x = x0;
    if (sym >= 0) {
        for (int yy = 0; yy < 7; yy++) for (int xx = 0; xx < 7; xx++)
            if (key_sym[sym][yy] >> (6 - xx) & 1) WP(x + xx, y0 + yy);
        x += 7 + (name[0] ? gap : 0);
    }
    for (const unsigned char *c = (const unsigned char *)name; *c; c++) {
        if (*c == ' ') {
            x += 4;
            continue;
        }
        unsigned char base = accent_base(*c), ch = base ? base : *c;
        for (unsigned k = 0; k < sizeof key5 / sizeof key5[0]; k++) if (key5[k].ch == ch) {
            for (int yy = 0, row = 0; yy < 7; yy++) {
                if (base && !room && yy == 1) continue;
                for (int xx = 0; xx < 5; xx++)
                    if (key5[k].rows[yy] >> (4 - xx) & 1) WP(x + xx, y0 + (base && !room ? row + 1 : row));
                row++;
            }
            break;
        }
        if (base) {
            WP(x + 3, y0 - (room ? 2 : 1));
            WP(x + 2, y0 - (room ? 1 : 0));
        }
        x += 6;
    }
    #undef WP
}
/* a wide key: the empty key cap (bw x bh at bx, by) and the label in its middle */
static int wide_key(u8 *p, int stride, int w, int h, int bx, int by, int bw, int bh, int sym, const char *name,
                    int gap) {
    int row = keycap(p, stride, w, h, bx, by, bw, bh, 0);
    int lw = wide_label_w(sym, name, gap);
    wide_label(p, stride, w, h, bx + (bw - lw) / 2, by + (bh - 7) / 2, sym, name, gap, bh >= 15);
    letter_fx(p, stride, w, h, C_DISC, 7, soft_cream);
    return row;
}

/* the message boxes' pieces: key k of port_prompt_key (0..8) */
enum { WK_GAP = 4, WK_PAD = 3, WK_MAXP = 8, WK_W = WK_MAXP * GW };
static u8 wkimg[GH][WK_W];
/* the keys' height in the message boxes and the menus: 13 (the user, 2026-12-13, after real captures at 11, 13, 14 and
   15: "D", 13 px with the 5 x 7 letters); every message key is then written as pieces (a square one 13 wide), and the
   menus' 12 px icons are drawn 13 x 13 (port_prompt_big_icon).  TOMBI_KB_KEYH=11..15 overrides it, for comparisons */
static int kb_keyh(void) {
    static int h;
    if (!h) {
        const char *e = getenv("TOMBI_KB_KEYH");
        h = e && atoi(e) >= 11 && atoi(e) <= 15 ? atoi(e) : 13;
    }
    return h;
}
/* rows the message keys sit above the cell's bottom (PAL: the keys looked low against the letters' baseline, the user,
   2026-12-13); TOMBI_KB_RAISE overrides it */
int port_text_armenian;   /* set by shims/tpatch.c when the Armenian testing language's text patch is loaded */
static int kb_raise(void) {
    static int r = -1;
    if (r < 0) {
        const char *e = getenv("TOMBI_KB_RAISE");
        r = e ? atoi(e) : PORT_VERSION_USA ? 0 : 1;   /* (PAL: 1, the user's pick of 0 / 1 / 2) */
        if (r < 0 || r > 3) r = 0;
    }
    return r + port_text_armenian;   /* (Armenian testing language: 1 px more, the user 2026-12-13) */
}
static int wk_bw(int k, int *sym, char name[16]) {   /* the key's width, 0 = not a wide one */
    if (port_prompt_style != PROMPT_KEYBOARD || k < 0 || k > 8) return 0;
    if (!wide_name(port_prompt_key[k], sym, name)) return kb_keyh() > 11 ? kb_keyh() : 0;
    int bw = wide_label_w(*sym, name, WK_GAP) + 2 * WK_PAD + 2;
    if (bw < kb_keyh()) bw = kb_keyh();
    return bw + 1 > WK_W ? WK_W - 1 : bw;
}
/* key k as message glyphs: the number of pieces (0 = drawn as the usual square key) */
int port_kb_wide_n(int k) {
    int sym;
    char name[16];
    int bw = wk_bw(k, &sym, name);
    return bw ? (bw + 1 + GW - 1) / GW : 0;
}
/* piece j's advance: 12, the last one up to the key's end + 1 px (as the square key's glyph); an arrow's square key
   (k 5..8, not a wide one) is one piece of 12 */
int port_kb_wide_adv(int k, int j) {
    int sym;
    char name[16];
    int bw = wk_bw(k, &sym, name), n = bw ? (bw + 1 + GW - 1) / GW : 0;
    if (!bw && k >= 5 && k <= 8 && j == 0 && port_prompt_style == PROMPT_KEYBOARD) return GW;
    if (j < 0 || j >= n) return 0;
    return j < n - 1 ? GW : bw + 1 - (n - 1) * GW;
}
/* loadMessageGlyph's PORT2 hook for glyph ids 0xF80..: the piece's 4 bpp pixels (3 words x 16 rows) and its advance;
   0 = not one of ours */
const u16 *port_kb_piece(int id, int slot, int *adv) {
    static u16 pout[GW / 4 * GH];
    if (id < 0xF80) return 0;
    const int k = (id - 0xF80) / WK_MAXP, j = (id - 0xF80) % WK_MAXP;
    int sym;
    char name[16];
    const int bw = wk_bw(k, &sym, name);
    int row;
    memset(wkimg, 0, sizeof wkimg);
    if (!bw && k >= 5 && k <= 8 && j == 0 && port_prompt_style == PROMPT_KEYBOARD)   /* an arrow key: square */
        row = keycap(&wkimg[0][0], WK_W, WK_W, GH, 0, 3, 11, 11, port_prompt_key[k]);
    else if (!bw || j >= (bw + 1 + GW - 1) / GW) return 0;
    else if (kb_keyh() > 11 && !wide_name(port_prompt_key[k], &sym, name))   /* (a square key, kb_keyh tall) */
        row = keycap(&wkimg[0][0], WK_W, WK_W, GH, 0, GH - kb_keyh() - kb_raise(), bw, kb_keyh(), port_prompt_key[k]);
    else row = wide_key(&wkimg[0][0], WK_W, WK_W, GH, 0, kb_keyh() > 11 ? GH - kb_keyh() - kb_raise() : 3, bw, kb_keyh(), sym, name, WK_GAP);   /* (rows 3..13, as the square
                                                                                           keys after lower1) */
    for (int y = 0; y < GH; y++) for (int w = 0; w < GW / 4; w++) {
        u16 v = 0;
        for (int q = 0; q < 4; q++) v |= (u16)(wkimg[y][j * GW + w * 4 + q] & 15) << (4 * q);
        pout[y * (GW / 4) + w] = v;
    }
    if (slot >= 0 && slot < NSLOTS) slot_port_clut[slot] = (unsigned char)row;
    *adv = port_kb_wide_adv(k, j);
    return pout;
}

/* ---- the title's "PRESS [START] or ..." with the keyboard style: a wide key in place of the [START] glyphs ----
 * titleDrawString's PORT2 hook (port/fixes.txt) hands every glyph of a TITLE_FONT string here first.  A run from '['
 * (title font code 59) to ']' (61) is drawn as one key as wide as the run, with the start key's label: for Return /
 * keypad Enter the return arrow and the language's name of the key (ENTER, INTRO, INVIO, ENTREE), else the key's own
 * label (keycap).  Drawn as flat TILE runs in the string's OT slot, in the colours of port CLUT row 2. */
extern char *NEXT_PRIM;
extern unsigned long *CURRENT_OT;
extern void AddPrim(void *, void *);
extern int port_lang;
extern char TITLE_FONT[];   /* 5-byte records { u v w h big } */
static void title_tile(int pri, int x, int y, int w, unsigned rgb) {
    unsigned char *t = (unsigned char *)NEXT_PRIM;
    t[3] = 3;
    t[4] = rgb & 255;
    t[5] = rgb >> 8 & 255;
    t[6] = rgb >> 16 & 255;
    t[7] = 0x60;
    ((short *)t)[4] = (short)x;
    ((short *)t)[5] = (short)y;
    ((short *)t)[6] = (short)w;
    ((short *)t)[7] = 1;
    AddPrim(CURRENT_OT + pri, t);
    NEXT_PRIM += 0x10;
}
#define TKW 128
#define TKH 16
static u8 tkimg[TKH][TKW];
#define TITLE_OFF (PORT_VERSION_USA ? 33 : 32)   /* the title font's code of a character: latin-1 - TITLE_OFF */
/* The title's and the options' words for a button said for the keyboard ("PRESS [START] or X BUTTON" -> "... X KEY",
   "EL BOTON" -> "LA TECLA", "Button:" -> "Key:"): titleDrawString draws port_title_text's copy of its string (port/
   fixes.txt).  Codes are the font's: latin-1 - 32, 0 a space.  A word whose letters the font lacks (a glyph of width
   0) is left as it is.  The title strings are centred by their x: the shorter line moves right by half the difference */
typedef struct {
    const char *from, *to;   /* latin-1 */
} TitleWord;
/* (English: also the testing languages' words, which run as the English game: Polish "Przycisk:" of the options) */
static const TitleWord TW_B[] = { { "BUTTON", "KEY" }, { "Button", "Key" }, { "Przycisk", "Klawisz" },
#if !PORT_VERSION_USA
    /* Armenian options (patches/hy_test optionsFont, code - 136): Կ 264 Ո 265 Ճ 266 Ա 267 -> Ստեղն with Տ 276 Ե 270
       Ղ 273 Ն 281; the font has no Ս: the Latin U, the same shape */
    { "\x80\x81\x82\x83\x80", "U\x8C\x86\x89\x91" },
#else
    /* Armenian options on the USA disc (tools/menu_text.py usa_plan's small-font records, code - 42): Կ 133 Ո 166 Ճ 136
       Ա 101 -> Ս 114 (USA_EXTRA_SMALL: drawn for this word) Տ 108 Ե 102 Ղ 135 Ն 165 */
    { "[|^;[", "HB<]{" },
#endif
    { 0, 0 } };
static const TitleWord TW_S[] = {
    /* the improved translation draws its accented letters with codes of its own: \x93 (code 115) the title's O acute,
       \xB3 (+ 136) the options' o acute */
    { "EL BOT\x93N", "LA TECLA" }, { "Bot\xB3n", "Tecla" },
    { "o  BOT\x93N", "o LA TECLA" }, { "BOT\x93N", "TECLA" },   /* (the disc's own title: "PULSA [START] o  BOT\x93N") */
    { "EL BOT\xD3N", "LA TECLA" }, { "EL BOT\xF3N", "LA TECLA" }, { "EL BOTON", "LA TECLA" },
    { "BOT\xD3N", "TECLA" }, { "BOT\xF3N", "TECLA" }, { "BOTON", "TECLA" },
    { "Bot\xF3n", "Tecla" }, { "bot\xF3n", "tecla" }, { 0, 0 } };
/* (Portuguese: the title font's A tilde is code 99, \x83; the options' a tilde \xA3 (+ 136)) */
/* the other languages (the user, 2026-12-13): French, German, Italian, Dutch and Danish already say key (touche,
   Taste, tasto, toets, tast) except where the disc left English or another word: the Italian title's "BUTTON", the
   Danish options' "Button:"; Portuguese botao -> tecla (feminine: o -> a), Swedish knapp -> tangent */
static const TitleWord TW_I[] = { { "BUTTON", "TASTO" }, { "Tasto", "Tasto" }, { 0, 0 } };
/* (the words the disc already says as a key: found only to put them before the key, key_after_word) */
static const TitleWord TW_F[] = { { "Touche", "Touche" }, { 0, 0 } };
static const TitleWord TW_H[] = { { "Toets", "Toets" }, { 0, 0 } };
static const TitleWord TW_G[] = { { 0, 0 } };   /* (German: no word to change; the title's space after the key) */
static const TitleWord TW_P[] = { { "o BOT\x83O", "a TECLA" }, { "BOT\x83O", "TECLA" }, { "Bot\xA3o", "Tecla" }, { "Bot\xE3o", "Tecla" }, { 0, 0 } };
static const TitleWord TW_W[] = { { "KNAPPEN", "TANGENTEN" }, { "Knappen", "Tangent" }, { 0, 0 } };
static const TitleWord TW_D[] = { { "Button", "Tast" }, { "Tast", "Tast" }, { 0, 0 } };
/* Words of the title screen's prompt in the current language. */
static const TitleWord *title_words(void) {
    switch (port_lang) {
    case 0: return TW_B;
    case 1: return TW_F;
    case 2: return TW_G;
    case 3: return TW_I;
    case 4: return TW_H;
    case 5: return TW_S;
    case 6: return TW_P;
    case 7: return TW_W;
    case 8: return TW_D;
    }
    return 0;
}
/* the memory card screen's footer ("{x}Button:Select  {o}Button:Cancel", memCardDrawString, port/fixes.txt): the same
   words in its codes (latin-1 - 32 below 0x80, 0xC0..0xFF -> 0x60..0x9F; 0xFFFF ends).  The USA disc draws it with
   subScreenDrawString in a font of its own: latin-1 + 74 (A..F also at + 35, which its strings use: "B" is 101), space
   106, the button icons 197..200 */
const unsigned char *port_mc_font;   /* (PAL: mc_icon below) */
#if PORT_VERSION_USA
/* Character code of a letter in the menu font (version with its own table). */
static int mc_code(unsigned char ch) { return ch + 74; }
/* Tells whether a menu character is a given letter. */
static int mc_is(unsigned c, unsigned char ch) { return c == (unsigned)ch + 74 || (ch >= 'A' && ch <= 'F' && c == (unsigned)ch + 35); }
/* Tells whether a menu character is a blank or a symbol. */
static int mc_sep(unsigned c) { return c == 106 || (c >= 197 && c <= 200); }
/* Tells whether a menu character is a letter. */
static int mc_letter(unsigned c) { return (c >= 139 && c <= 164) || (c >= 171 && c <= 196) || (c >= 99 && c <= 105); }
/* Tells whether a menu character is a button symbol. */
static int mc_icon(unsigned c) { return c >= 197 && c <= 200; }
#else
/* Character code of a letter in the menu font. */
static int mc_code(unsigned char ch) { return ch >= 0xC0 ? ch - 0x60 : ch - 32; }
/* Tells whether a menu character is a given letter. */
static int mc_is(unsigned c, unsigned char ch) { return c == (unsigned)mc_code(ch); }
/* Tells whether a menu character is a blank or a symbol. */
static int mc_sep(unsigned c) { return c == 0 || c >= 0xA0; }
/* Tells whether a menu character is a letter. */
static int mc_letter(unsigned c) { return (c >= 33 && c <= 58) || (c >= 65 && c <= 90) || (c >= 0x60 && c <= 0x9F); }
/* the button icons 0xA8..0xAB (12x12); 0xA0..0xA7 are 8x8 letters (0xA7 the Spanish '¿', which is not a key: "¿Quieres"
   kept its place, the user, 2026-12-16) and 0xAC.. the big font's */
/* memCardDrawString's font while it calls port_mc_text (port/fixes.txt): a text patch may move the icons ("font" of
   patches/es_mejorada: 0x5F the circle, 0xA8 an empty glyph that only starts the footer's second line), so there a
   key is a 12x12 glyph; "{0xA8}Botón" with an empty 0xA8 is not "[key] Botón" (it got a space and the swap, the
   second line's key 8 px right of the first's, the user, 2026-12-16) */
static int mc_icon(unsigned c) {
    if (port_mc_font && c < 0x100) return port_mc_font[c * 5 + 2] == 12 && port_mc_font[c * 5 + 3] == 12;
    return c >= 0xA8 && c <= 0xAB;
}
#endif
/* keyboard keys: the key cap is as wide as its cell and touches the word after it ("[X]Key:Select"), unlike the
   round button icons, so a space goes between them (the user, 2026-12-14) */
static int mc_gap(const unsigned short *s, int i, int keys) { return keys && i > 0 && mc_icon(s[i - 1]) && (mc_letter(s[i]) || s[i] >= 3072); }
/* the USA footer too wide for one line (subScreenDrawString, port/fixes.txt) breaks before each key cap but the
   first; where the word goes before the key ("Klawisz [X]:Wybierz", port_mc_text) it breaks before that word */
int port_mc_wrap(const unsigned short *p, const unsigned short *start) {
    if (p <= start) return 0;
    if (mc_icon(*p)) return mc_letter(p[1]);   /* "[X]Key:..." (a key after its word has ':' next) */
    if (!mc_letter(*p) || mc_letter(p[-1])) return 0;
    const unsigned short *q = p;
    while (mc_letter(*q)) q++;
    return *q == (unsigned short)mc_code(' ') && mc_icon(q[1]) && !mc_letter(q[2]);
}
int port_mc_nobrk;   /* the string port_mc_text gave carries its own line break (-2): 0xA8 does not break */
unsigned short *port_mc_text(unsigned short *s) {
    static unsigned short out[2][128];
    static int k;
    /* (English, and the testing languages: Polish Przycisk -> Klawisz; Armenian, PAL, in the codes of its card font
       (patches/hy_test cardChars; written as code + 32): Կոճակ 46 55 50 32 46 -> Ստեղն 60 62 36 49 53) */
    static const TitleWord MC_B[] = { { "Button", "Key" }, { "button", "key" }, { "Przycisk", "Klawisz" },
#if !PORT_VERSION_USA
                                      { "NWR@N", "\\^DQU" },
#endif
                                      { 0, 0 } };
    static const TitleWord MC_S[] = { { "Bot\xF3n", "Tecla" }, { "bot\xF3n", "tecla" }, { 0, 0 } };
    /* always (any icon style), the user, 2026-12-13: a game on the card is a save, not a block: the USA disc's "No block
       found for Tomba!" (PAL's says "No Tombi saves found"), and on both discs "Choose a block.", "New block.", "Is this
       block okay?".  "not enough free blocks" stays (the card's blocks) */
    static const TitleWord MC_FIX_B[] = { { "No block found", "No save found" }, { "Choose a block", "Choose a save" },
                                          { "New block", "New save" }, { "Is this block okay", "Is this save okay" },
                                          { 0, 0 } };
    const TitleWord *fix = port_lang == 0 ? MC_FIX_B : 0;
    static const TitleWord MC_H[] = { { "Knop", "Toets" }, { 0, 0 } };
    static const TitleWord MC_P[] = { { "Bot\xA3o", "Tecla" }, { "Bot\xE3o", "Tecla" }, { 0, 0 } };
    static const TitleWord MC_W[] = { { "Knapp", "Tangent" }, { 0, 0 } };
    static const TitleWord MC_D[] = { { "Knap", "Tast" }, { 0, 0 } };
    static const TitleWord *const MC_LANG[9] = { MC_B, 0, 0, 0, MC_H, MC_S, MC_P, MC_W, MC_D };
    const TitleWord *tw = port_prompt_style != PROMPT_KEYBOARD || port_lang < 0 || port_lang > 8 ? 0 : MC_LANG[port_lang];
    int keys = port_prompt_style == PROMPT_KEYBOARD && port_lang >= 0 && port_lang <= 8;
    port_mc_nobrk = 0;
    if ((!tw && !fix && !keys) || !s) return s;
    unsigned short *o = out[k];
    const TitleWord *tw_hit = 0;
    int n = 0, i = 0, changed = 0;
    while (s[i] != 0xFFFF) {
        int hit = -1;
        if (mc_gap(s, i, keys)) {           /* any word right after a key cap, replaced or not (Touche, Tasto) */
            if (n >= 126) return s;
            o[n++] = (unsigned short)mc_code(' ');
            changed = 1;
        }
        if (i == 0 || mc_sep(s[i - 1]))
            for (int pass = 0; pass < 2 && hit < 0; pass++) {
                const TitleWord *t = pass ? tw : fix;
                for (int r = 0; t && t[r].from && hit < 0; r++) {
                    const unsigned char *w = (const unsigned char *)t[r].from;
                    int j = 0;
                    while (w[j] && mc_is(s[i + j], w[j])) j++;
                    if (!w[j] && !mc_letter(s[i + j])) hit = r, tw_hit = t;
                }
            }
#if PORT_VERSION_USA
        /* the Armenian testing language's card font (patches/hy_test cardChars, + 3072 on the USA disc): Կոճակ -> Ստեղն */
        if (hit < 0 && tw && (i == 0 || mc_sep(s[i - 1]))) {
            static const unsigned short hy_from[5] = { 3086, 3095, 3090, 3072, 3086 }, hy_to[5] = { 3100, 3102, 3076, 3089, 3093 };
            int j = 0;
            while (j < 5 && s[i + j] == hy_from[j]) j++;
            if (j == 5 && !(s[i + 5] >= 3072 && s[i + 5] < 3072 + 40)) {
                if (n + 5 >= 126) return s;
                for (j = 0; j < 5; j++) o[n++] = hy_to[j];
                i += 5;
                changed = 1;
                continue;
            }
        }
#endif
        if (hit < 0) {
            if (n >= 126) return s;
            o[n++] = s[i++];
            continue;
        }
        for (const unsigned char *t = (const unsigned char *)tw_hit[hit].to; *t; t++) {
            if (n >= 126) return s;
            o[n++] = (unsigned short)mc_code(*t);
        }
        i += (int)strlen(tw_hit[hit].from);
        changed = 1;
    }
    if (!changed) return s;
    /* where the language names the key after the word (the user, 2026-12-14: "Tecla X", like the dialogues' "tecla Z",
       "tangent Z"): "[X] Tecla:Select" -> "Tecla [X]:Select"; English ("X key"), German (no word: "[X]: Auswählen")
       and Armenian stay as they are; Polish (over the English files) is found by its word */
    static const unsigned char kl[] = "Klawisz";
    for (int a = 0; keys && a + 2 < n; a++) {
        if (!mc_icon(o[a]) || o[a + 1] != (unsigned short)mc_code(' ') || !mc_letter(o[a + 2])) continue;
        int b = a + 2;
        while (b < n && mc_letter(o[b])) b++;
        int pl = b - (a + 2) == 7;
        for (int j = 0; pl && j < 7; j++) pl = mc_is(o[a + 2 + j], kl[j]);
        if ((port_lang == 0 && !pl) || port_lang == 2) continue;
        unsigned short icon = o[a];
        int brk = !PORT_VERSION_USA && icon == 0xA8;   /* PAL: the circle starts the second line (memCardDrawString
                                                           mode 2); the line now starts at the word: -2, a bare break */
        if (brk) {
            if (n + 1 >= 127) break;
            for (int j = n; j > a; j--) o[j] = o[j - 1];
            o[a++] = 0xFFFE;
            b++, n++;
            port_mc_nobrk = 1;
        }
        for (int j = a; j + 2 < b; j++) o[j] = o[j + 2];
        o[b - 2] = (unsigned short)mc_code(' ');
        o[b - 1] = icon;
        a = b - 1;
    }
    o[n] = 0xFFFF;
    k ^= 1;
    return o;
}
/* the USA title font has K and Y without the black outline of its other letters (no title text used them): drawn
   again in black around them (port/fixes.txt, titleDrawString) when port_title_text wrote them ("KEY") */
int port_title_outline(int c, const void *font) {
    return PORT_VERSION_USA && port_prompt_style == PROMPT_KEYBOARD && font == (const void *)TITLE_FONT
           && (c == 'K' - TITLE_OFF || c == 'Y' - TITLE_OFF);
}
static int title_letter(int c) {   /* a letter's code (latin-1 - 32); 176 is the X button icon */
    return (c >= 33 && c <= 58) || (c >= 65 && c <= 90) || (c >= 160 && c <= 222 && c != 176 && c != 183 && c != 215);
}
/* languages that say the key after the word ("tecla X", "touche X", "tasto X", "toets X", "tangent X", "tast X",
   Polish "klawisz X"); English and Armenian say it before, German has no word */
static int key_after_word(const unsigned char *word) {
    if (port_lang == 0) return !strcmp((const char *)word, "Klawisz");
    return port_lang >= 1 && port_lang <= 8 && port_lang != 2;
}
/* Replaces the title screen's "press start" text with the port's own. */
const short *port_title_text(const short *s, unsigned char **pal, unsigned short *x, const void *font) {
    static short out[4][96];
    static unsigned char out_pal[4][96];
    static int k;
    const TitleWord *tw = title_words();
    if (port_prompt_style != PROMPT_KEYBOARD || !tw || !s) return s;
    const unsigned char *f = font;
    short *o = out[k];
    unsigned char *op = out_pal[k];
    const unsigned char *ip = pal ? *pal : 0;
    int n = 0, i = 0, changed = 0, dw = 0, shift = 0;
    while (s[i] != -1) {
        int hit = -1, off = 0, hit_at = i;
        if (s[i] >= 0 && (i == 0 || s[i - 1] <= 0 || s[i - 1] == 176)) {   /* a word's start (also right after the X icon: Swedish "\xD7KNAPPEN") */
            /* the title font's codes are latin-1 - 32; the options' footer words use a second alphabet, + 136 (USA:
               its own font, + 42) */
            static const int offs[2] = { -TITLE_OFF, PORT_VERSION_USA ? 42 : 136 };
            for (int r = 0; tw[r].from && hit < 0; r++)
                for (int oi = 0; oi < 2 && hit < 0; oi++) {
                    const unsigned char *w = (const unsigned char *)tw[r].from;
                    int j = 0, d = offs[oi];
                    while (w[j] && s[i + j] == (w[j] == ' ' ? 0 : w[j] + d)) j++;
                    if (w[j] || (s[i + j] > 0 && title_letter(s[i + j] - d - 32))) continue;   /* (title_letter: latin-1 - 32) */
                    const unsigned char *t = (const unsigned char *)tw[r].to;
                    int ok = 1;
                    for (int q = 0; t[q]; q++) if (t[q] != ' ' && !f[(t[q] + d) * 5 + 2]) ok = 0;
                    if (ok) hit = r, off = d;
                }
        }
        if (hit < 0) {
            if (n >= 94) return s;
            if (ip && s[i] > 0) *op++ = *ip++;   /* (a per-glyph palette: one entry per drawn glyph) */
            o[n++] = s[i++];
            if (s[i - 1] == -6) {   /* (3 argument words) */
                for (int a = 0; a < 3; a++) o[n++] = s[i++];
            }
            continue;
        }
        const unsigned char *w = (const unsigned char *)tw[hit].from, *t = (const unsigned char *)tw[hit].to;
        unsigned char colour[4] = { 0, 0, 0, 0 };   /* each word's colour (its first letter's): word k of the new text
                                                        takes old word k's */
        int nwords = 0;
        for (int j = 0; w[j]; j++) {
            if (w[j] != ' ') {
                dw += f[(w[j] + off) * 5 + 2];
                if (ip) {
                    if ((j == 0 || w[j - 1] == ' ') && nwords < 4) colour[nwords++] = *ip;
                    ip++;
                }
            } else
                dw += f[2];
        }
        for (int q = 0, word = 0; t[q]; q++) {
            if (n >= 94) return s;
            o[n++] = (short)(t[q] == ' ' ? 0 : t[q] + off);
            if (t[q] != ' ') {
                dw -= f[(t[q] + off) * 5 + 2];
                if (ip) *op++ = colour[word < nwords ? word : nwords - 1];
            } else {
                dw -= f[2];
                word++;
            }
        }
        i += (int)strlen(tw[hit].from);
        changed = 1;
        /* the options' footer ("[X] Tecla:CAMBIAR OPCION", the icon a sprite of its own just left of the string):
           where the language names the key after the word ("tecla X", the user, 2026-12-14) the word moves left of
           the icon and spaces cover it, so the colon stays where it was */
        int lead = 0;
        while (lead < hit_at && s[lead] == 0) lead++;
        if (lead == hit_at && off == (PORT_VERSION_USA ? 42 : 136) && (s[i] == ':' + off || ((s[i] == 0 || s[i] == ' ' + off) && s[i + 1] == ':' + off)) && key_after_word(t)) {
            int tw_px = 0, sp = f[2] > 0 ? f[2] : 4, k2 = (16 + 3 + sp - 1) / sp;
            for (int q = 0; t[q]; q++) tw_px += t[q] == ' ' ? sp : f[(t[q] + off) * 5 + 2];
            for (int q = 0; q < k2 && n < 94; q++) o[n++] = 0;
            shift = -(tw_px + k2 * sp);
        } else if (lead == hit_at && off == (PORT_VERSION_USA ? 42 : 136) && s[i] == ' ' + off && s[i + 1] == ' ' + off
                   && s[i + 2] == ':' + off && key_after_word(t) && n < 94) {
            /* the improved Spanish translation's "Bot\xF3n  : ..." already holds the key between the word and the colon,
               in two spaces only: one space more and the line half a space left, the same gaps as the others' */
            o[n++] = 0;
            shift = -((f[2] > 0 ? f[2] : 4) / 2);
        }
    }
    /* the title's "o [X] TASTO" (Italian), "of [X] TOETS" (Dutch), "eller [X]TANGENTEN" (Swedish): the key goes after
       its word, "o TASTO [X]" ("tecla X" in every context, the user, 2026-12-14); a space between the two */
    /* (German keeps the key first, "oder [X] TASTE": only the space the disc's "\xD7TASTE" lacks) */
    if (font == (const void *)TITLE_FONT && port_lang == 2)
        for (int j = 0; j + 1 < n && n < 94; j++)
            if (o[j] == 176 && o[j + 1] > 0 && title_letter(o[j + 1] + TITLE_OFF - 32)) {
                memmove(&o[j + 2], &o[j + 1], (n - j - 1) * sizeof(short));
                o[j + 1] = 0;
                n++;
                dw -= f[2];
                changed = 1;
                break;
            }
    if (font == (const void *)TITLE_FONT && (port_lang == 3 || port_lang == 4 || port_lang == 7)) {
        static const char *const keyw[] = { "TASTO", "TOETS", "TANGENTEN", 0 };
        /* (o and out_pal already hold the whole string: the loop above copies it) */
        for (int j = 0; j < n; j++) {
            if (o[j] != 176) continue;
            int ws = j + 1 + (o[j + 1] == 0), r, len = 0;
            for (r = 0; keyw[r]; r++) {
                len = (int)strlen(keyw[r]);
                int q = 0;
                while (q < len && ws + q < n && o[ws + q] == keyw[r][q] - TITLE_OFF) q++;
                if (q == len && (ws + len >= n || o[ws + len] <= 0)) break;
            }
            if (!keyw[r] || n + 1 > 94) break;
            int glyph = 0;   /* (the icon's palette entry: one per drawn glyph before it) */
            for (int q = 0; q < j; q++) if (o[q] > 0) glyph++;
            short word[16];
            for (int q = 0; q < len; q++) word[q] = o[ws + q];
            int sp_was = ws - j - 1, tail = n - (ws + len);
            memmove(&o[j + len + 2], &o[ws + len], tail * sizeof(short));
            for (int q = 0; q < len; q++) o[j + q] = word[q];
            o[j + len] = 0;
            o[j + len + 1] = 176;
            n = j + len + 2 + tail;
            if (pal) {
                unsigned char *pb = out_pal[k], ic = pb[glyph];
                memmove(&pb[glyph], &pb[glyph + 1], len);
                pb[glyph + len] = ic;
            }
            if (!sp_was) dw -= f[2];   /* (one space more: the line stays centred) */
            changed = 1;
            break;
        }
    }
    if (!changed) return s;
    if (shift && x) *x = (unsigned short)(*x + shift);
    o[n] = -1;
    if (pal) *pal = out_pal[k];
    if (font == (const void *)TITLE_FONT && x) *x = (unsigned short)(*x + dw / 2);
    k = (k + 1) & 3;
    return o;
}

/* ---- the title's "PRESS [START]" with a controller: the Start button drawn in place of the word ----
 * Every controller style but PlayStation (whose pad says START itself) draws the run "[START]" / "(START)" / "[INÍCIO]"
 * as one key cap as wide as the run with START in it, the keyboard style's wide key (the user's pick of four,
 * 2026-12-16): 15 rows from row 1 of the line, port CLUT row 2. */
static int title_start_run(const short *cur, int *wsum);
/* Draws the start button inside the title screen's text. */
static int title_start_draw(const short *cur, unsigned short *x, int y, int pri) {
    int wsum, n = title_start_run(cur, &wsum);
    if (!n) return 0;
    int bw = wsum - 2;
    if (bw > TKW) bw = TKW;
    memset(tkimg, 0, sizeof tkimg);
    wide_key(&tkimg[0][0], TKW, TKW, TKH, 0, 0, bw, 15, -1, "START", 0);
    const u16 *row = port_prompt_clut + ROW_NINTENDO * 16;
    for (int yy = 0; yy < 15; yy++)
        for (int xx = 0; xx < bw;) {
            int c = tkimg[yy][xx] & 15, e = xx + 1;
            while (e < bw && (tkimg[yy][e] & 15) == c) e++;
            if (c && row[c]) {
                u16 v = row[c];
                title_tile(pri, *x + 1 + xx, y + 1 + yy, e - xx,
                           (unsigned)(v & 31) << 3 | (unsigned)(v >> 5 & 31) << 11 | (unsigned)(v >> 10 & 31) << 19);
            }
            xx = e;
        }
    *x = (unsigned short)(*x + wsum);
    return n;
}

/* cur: the glyph being drawn (cur[0]), *x its x (advanced past the run), pal: the string's palette pointer when it
   has one per glyph (advanced past the run's drawn glyphs); returns the run's length, 0 = not one (drawn as usual) */
int port_title_key(const short *cur, const void *font, unsigned short *x, int y, int pri, unsigned char **pal) {
    if (font == (const void *)TITLE_FONT && port_prompt_style != PROMPT_KEYBOARD && port_prompt_style != PROMPT_PS) {
        int n = title_start_draw(cur, x, y, pri);
        if (n && pal && *pal) *pal += n;   /* (every glyph of the run is a drawn one) */
        return n;
    }
    if (port_prompt_style != PROMPT_KEYBOARD || font != (const void *)TITLE_FONT) return 0;
#if PORT_VERSION_USA
    /* the USA title's X icon (code 108, a 16 x 16 glyph) holds the button in only 12 x 12: the key drawn here 2 px
       bigger than the 11 x 11 that fits there, 13 x 13, in the middle of the glyph's box, level with the wide key (the
       user, 2026-12-13: "a couple of pixels bigger", not three) */
    if (cur[0] == 108) {
        memset(tkimg, 0, sizeof tkimg);
        const int ks = kb_keyh() > 13 ? 15 : 13, ko = (ks - 13) / 2;   /* (15: a TOMBI_KB_KEYH trial) */
        keycap(&tkimg[0][0], TKW, TKW, TKH, 0, 0, ks, ks, port_prompt_key[0]);
        const u16 *row = port_prompt_clut + ROW_NINTENDO * 16;
        for (int yy = 0; yy < ks; yy++)
            for (int xx = 0; xx < ks;) {
                int c = tkimg[yy][xx] & 15, e = xx + 1;
                while (e < ks && (tkimg[yy][e] & 15) == c) e++;
                if (c && row[c]) {
                    u16 v = row[c];
                    title_tile(pri, *x + 1 - ko + xx, y + 2 - ko + yy, e - xx,
                               (unsigned)(v & 31) << 3 | (unsigned)(v >> 5 & 31) << 11 | (unsigned)(v >> 10 & 31) << 19);
                }
                xx = e;
            }
        *x = (unsigned short)(*x + (unsigned char)TITLE_FONT[108 * 5 + 2]);
        if (pal && *pal) *pal += 1;
        return 1;
    }
#endif
    int wsum, drawn = 0, n = title_start_run(cur, &wsum);
    if (!n) return 0;
    wsum = 0;
    for (int k = 0; k < n; k++) {
        wsum += (unsigned char)TITLE_FONT[cur[k] * 5 + 2];
        drawn += cur[k] != 0;
    }
    int bw = wsum - 2;
    if (bw > TKW) bw = TKW;
    if (bw < 15) bw = 15;
    memset(tkimg, 0, sizeof tkimg);
    const int code = port_prompt_key[4];
    int sym;
    char name[16];
    if (wide_name(code, &sym, name))   /* a key with a name: its symbol and name in full (5 px apart) */
        wide_key(&tkimg[0][0], TKW, TKW, TKH, 0, 0, bw, 15, sym, name, 5);
    else
        keycap(&tkimg[0][0], TKW, TKW, TKH, 0, 0, bw, 15, code);
    const u16 *row = port_prompt_clut + ROW_NINTENDO * 16;
    for (int yy = 0; yy < 15; yy++)
        for (int xx = 0; xx < bw;) {
            int c = tkimg[yy][xx] & 15, e = xx + 1;
            while (e < bw && (tkimg[yy][e] & 15) == c) e++;
            if (c && row[c]) {
                u16 v = row[c];
                title_tile(pri, *x + 1 + xx, y + 1 + yy,   /* (1 lower: level with the face-button key after it) */ e - xx,
                           (unsigned)(v & 31) << 3 | (unsigned)(v >> 5 & 31) << 11 | (unsigned)(v >> 10 & 31) << 19);
            }
            xx = e;
        }
    *x = (unsigned short)(*x + wsum);
    if (pal && *pal) *pal += drawn;
    return n;
}

/* the run at cur: "[START]" or "(START)" (the brackets and the word, in the font's codes: latin-1 - 32, - 33 on the USA
   disc) or the Portuguese title's "[INICIO]" (I acute); returns its length (0 = none), *wsum its width */
static int title_start_run(const short *cur, int *wsum) {
    static const short start[5] = { 'S' - TITLE_OFF, 'T' - TITLE_OFF, 'A' - TITLE_OFF, 'R' - TITLE_OFF, 'T' - TITLE_OFF };
    const int close = cur[0] == '[' - TITLE_OFF ? ']' - TITLE_OFF : cur[0] == '(' - TITLE_OFF ? ')' - TITLE_OFF : -1;
    if (close < 0) return 0;
    int n = 0;
    if (!memcmp(cur + 1, start, sizeof start) && cur[6] == close) n = 7;
    else {
        static const char inicio[] = "IN\x8D" "CIO";   /* (the title font's I acute: code 109) */
        int j = 0;
        while (inicio[j] && cur[1 + j] == (unsigned char)inicio[j] - TITLE_OFF) j++;
        if (!inicio[j] && cur[1 + j] == close) n = j + 2;
    }
    *wsum = 0;
    for (int k = 0; k < n; k++) *wsum += (unsigned char)TITLE_FONT[cur[k] * 5 + 2];
    return n;
}

static int draw(int ps, int src, int style) {   /* returns 1 + the port CLUT row, 0 = the font CLUT */
    static const char *ps_sh[] = { "L1", "R1", "L2", "R2" }, *xb_sh[] = { "LB", "RB", "LT", "RT" },
                      *nt_sh[] = { "L", "R", "ZL", "ZR" };
    static const char *letters = "ABXY";
    static const int xb_col[4] = { P_XGREEN, P_XRED, P_XBLUE, P_XYELLOW };   /* port CLUT */
    if (style == PROMPT_KEYBOARD) {   /* the key of PS button ps, whatever the controller mapping: square and of an odd
                                         size (11 x 11, rows 2..12; 3..13 once lowered: the user, 2026-12-13, had them 2 px lower,
                                         then 2 px higher again), the label exactly in its middle */
        memset(img, 0, sizeof img);
        return keycap(&img[0][0], GW, GW, GH, 0, 2, 11, 11, port_prompt_key[ps & 3]);
    }
    draw_disc();
    if (src == SRC_NONE) return 0;
    if (port_prompt_big >= 4 && style != PROMPT_PS && (src == SRC_L1 || src == SRC_R1))
        return black_box(&img[0][0], GW, GW, GH, 0, 3, 12, 10, src);
    if (src >= SRC_L1) {
        const char *label_str = style == PROMPT_XBOX ? xb_sh[src - SRC_L1]
                           : style == PROMPT_NINTENDO || THORISH(style) || style == PROMPT_CUSTOM ? nt_sh[src - SRC_L1]
                                                                                                  : ps_sh[src - SRC_L1];
        if (style == PROMPT_PS || style == PROMPT_GENERIC) {
            label(label_str, C_CREAM);
            return 0;
        }
        label(label_str, C_CREAM | 0x80);
        letter_fx(&img[0][0], GW, GW, GH, C_DISC, 7, soft_cream);
        return 1 + ROW_NINTENDO;
    }
    /* (the disc's centre: rows 2..13) */
    if (port_prompt_big == 1 && style != PROMPT_PS) return big_letter(&img[0][0], GW, GW, GH, 12, 16, src);
    if (port_prompt_big >= 4 && style != PROMPT_PS) return black_box(&img[0][0], GW, GW, GH, 0, 2, 12, 12, src);
    if (port_prompt_big >= 2 && style != PROMPT_PS)
        return bold_disc(&img[0][0], GW, GW, GH, 12, 16, src, port_prompt_big == 3);
    switch (style) {
    /* SRC_SOUTH..NORTH are in PS_CROSS..TRIANGLE order */
    case PROMPT_PS:
        ps_symbol(src);
        break;
    case PROMPT_XBOX: {
        char label_str[2] = { letters[src], 0 };
        label(label_str, xb_col[src] | 0x80);
        letter_fx(&img[0][0], GW, GW, GH, C_DISC, 7, soft_xbox);
        return 1 + ROW_XBOX; }
    case PROMPT_NINTENDO: case PROMPT_THOR: case PROMPT_THOR_BLACK: case PROMPT_THOR_WHITE: {
        /* by position, as printed on Nintendo pads and the AYN Thor / Retroid: south B, east A, west Y, north X.
           Nintendo: cream letters on the dark disc (Switch Pro); Thor: white letters on the SNES colours (port CLUT:
           B yellow, A red, Y green, X blue).  src is the positional (Xbox-named) button: SDL with button labels off,
           Android's KEYCODE_BUTTON_A = south. */
        static const char nl[4] = { 'B', 'A', 'Y', 'X' };
        char label_str[2] = { nl[src], 0 };
        if (THORISH(style)) {
            draw_disc_col(7);
            label(label_str, P_WHITE | 0x80);
            letter_fx(&img[0][0], GW, GW, GH, 7, 8, soft_white);
            return 1 + THOR_ROW_OF(style, src);
        }
        label(label_str, C_CREAM | 0x80);
        letter_fx(&img[0][0], GW, GW, GH, C_DISC, 7, soft_cream);
        return 1 + ROW_NINTENDO; }
    case PROMPT_CUSTOM: {   /* the user's colours (row ROW_CUSTOM + position), the chosen symbols */
        static const u8 soft_c[16] = { [P_WHITE] = 9 };
        custom_defaults();
        draw_disc_col(7);
        if (custom_sym == SYM_PS) ps_symbol_c(src, P_WHITE | 0x80);
        else {
            char label_str[2] = { (custom_sym == SYM_XBOX ? "ABXY" : "BAYX")[src], 0 };
            label(label_str, P_WHITE | 0x80);
        }
        letter_fx(&img[0][0], GW, GW, GH, 7, 8, soft_c);
        return 1 + ROW_CUSTOM + src; }
    default:
        diamond(src);
        break;
    }
    (void)ps;
    return 0;
}
/* 1 px lower: the disc from rows 2..13 to 3..14 (row 15 is empty before) */
static void lower1(void) {
    memmove(img[1], img[0], sizeof img[0] * (GH - 1));
    memset(img, 0, sizeof img[0]);
}

static u16 out[GW / 4 * GH];
static u8 orig[4][GH][GW], have_orig[4];   /* the game's PS glyphs, as met */
/* img as the 4 bpp words the glyph cache takes */
static void pack(void) {
    for (int y = 0; y < GH; y++) for (int w = 0; w < GW / 4; w++) {
        u16 v = 0;
        for (int k = 0; k < 4; k++) v |= (u16)(img[y][w * 4 + k] & 15) << (4 * k);
        out[y * (GW / 4) + w] = v;
    }
}

/* Limited Run's Steam images (docs/STEAM.md section 1) replace the four PS glyphs of the dialogue fonts, in place, with
   letters in a round frame: A B X Y, each in its own font colour (A 10, B 8, X 7, Y 9), the Xbox layout on the PAL
   (Rev 0) image, the Nintendo layout on the USA / JPN ones.  Without this they matched no ps_hash, so the dialogues
   kept Limited Run's letters whatever --prompts said (Steam forum, 2026-12-21).  Recognised by their frame (rows 0, 1,
   14, 15 empty, row 2 "....cddc....", only the disc 6, rim 12 / 13 and one letter colour); measured on the PAL Rev 0
   image (AREAnn/MFNT*F/G/I/P/S.WFM).  Returns the PS glyph (PS_CROSS..) or -1. */
static int steam_letter(const u16 *src) {
    static const signed char letter_of_colour[16] = { -1, -1, -1, -1, -1, -1, -1, 2, 1, 3, 0, -1, -1, -1, -1, -1 };
    static const signed char ps_pal[4] = { PS_CROSS, PS_CIRCLE, PS_SQUARE, PS_TRIANGLE },   /* A B X Y */
                             ps_usa[4] = { PS_CIRCLE, PS_CROSS, PS_TRIANGLE, PS_SQUARE };
    static const u8 row2[GW] = { 0, 0, 0, 0, 12, 13, 13, 12, 0, 0, 0, 0 };
    int colour = -1;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        int v = src[y * (GW / 4) + x / 4] >> (4 * (x & 3)) & 15;
        if (y < 2 || y >= GH - 2) { if (v) return -1; continue; }
        if (y == 2 && v != row2[x]) return -1;
        if (v == 0 || v == 6 || v == 12 || v == 13) continue;
        if (letter_of_colour[v] < 0 || (colour >= 0 && colour != v)) return -1;
        colour = v;
    }
    if (colour < 0) return -1;
    return (PORT_VERSION_USA ? ps_usa : ps_pal)[(int)letter_of_colour[colour]];
}

/* loadMessageGlyph's PORT2 hook: src = the glyph's pixels (after its 8-byte header), w in VRAM words, h rows; returns
   the pixels to load (ours for a button glyph, src otherwise); slot = the glyph cache slot it is loaded into */
const u16 *port_prompt_glyph(const u16 *src, int w, int h, int slot) {
    if (slot >= 0 && slot < NSLOTS) slot_port_clut[slot] = 0;
    if (w == 2 && h == 16) {   /* the 16 px comma, redrawn so it does not read as a full stop (panel_assets.c) */
        extern int port_comma16(unsigned char px[16][8]);
        static u16 comma[32];
        unsigned char px[16][8];
        for (int p = 0; p < 128; p++) px[p / 8][p % 8] = src[p / 4] >> (4 * (p & 3)) & 15;
        if (!port_comma16(px)) return src;
        memset(comma, 0, sizeof comma);
        for (int p = 0; p < 128; p++) comma[p / 4] |= (u16)(px[p / 8][p % 8] << (4 * (p & 3)));
        return comma;
    }
    if (w != GW / 4 || h != GH) return src;
    u32 fnv = 2166136261u;
    const u8 *pix_bytes = (const u8 *)src;
    for (int i = 0; i < GW * GH / 2; i++) fnv = (fnv ^ pix_bytes[i]) * 16777619u;
    int steam = -1;
    for (int ps = 0; ps < 4; ps++) if (fnv == ps_hash[ps]) steam = -2;
    if (steam == -1) steam = steam_letter(src);
    if (steam >= 0) {   /* Steam's letter in place of the PS glyph steam: drawn in the style in use (no original art) */
        int phys = port_prompt_src[steam];
        int clut_row = draw(steam, phys, port_prompt_style);
        lower1();
        pack();
        if (slot >= 0 && slot < NSLOTS)
            slot_port_clut[slot] = (unsigned char)clut_row;
        return out;
    }
    for (int ps = 0; ps < 4; ps++) if (fnv == ps_hash[ps]) {
        /* keep the game's own glyph: PlayStation style shows the original art (only lowered), read here at run time */
        for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++)
            orig[ps][y][x] = src[y * (GW / 4) + x / 4] >> (4 * (x & 3)) & 15;
        have_orig[ps] = 1;
        int phys = port_prompt_src[ps];
        int clut_row = 0;
        if (port_prompt_style == PROMPT_PS && phys < 4 && have_orig[phys]) memcpy(img, orig[phys], sizeof img);
        else clut_row = draw(ps, phys, port_prompt_style);
        lower1();
        pack();
        if (slot >= 0 && slot < NSLOTS)
            slot_port_clut[slot] = (unsigned char)clut_row;
        return out;
    }
    /* (the message arrows that mean a direction are written as the arrow keys by runtime/kb_text.c, port_kb_piece:
       the same glyph also points at a button, "Yes→✕", and stays an arrow there) */
    return src;
}

/* ---- the button icons of the menus (title, options, button config, save / load screens) ----
 * Outside the message boxes the game draws its button icons as sprites out of texture pages it uploads with LoadImage:
 * the title's "PRESS START or ✕ BUTTON" (page 384,0: a 16 x 16 ✕), the options screen's "✕ Button:CHANGE OPTION /
 * ○ Button:EXIT" and the button config pad (page 512,0: ○ □ △ ✕ in 16 x 16 at v 144, and in 12 x 16 next to them), the
 * save / load screens' "✕ Button:Select / ○ Button:Cancel" (page 256,0: ○ □ △ ✕ in 12 x 12 at v 232).  Each is a
 * fixed rect of its page, recognised by the FNV-1a of its texels when an upload covers it (gpu.c calls
 * port_prompt_vram_upload after every LoadImage / GP0 upload, with the host VRAM fresh), and overwritten in VRAM by the
 * glyph of the physical button, drawn here in the same rect (the disc in the original's bounding box).  The originals
 * are kept: PlayStation style copies the original icon of the source button (same page, same CLUT), so with the default
 * mapping nothing changes.  The other styles are drawn in the port CLUT: gpu.c gives any 4 bpp primitive whose texels
 * lie inside a patched rect the CLUT id PORT_CLUT_ID (port_prompt_tex_clut).  A change of style or mapping (a
 * controller plugged in) re-draws the patched rects at the next draw.  No game pixels are shipped: only the hashes. */
/* VRAM words; ps = PS_*; grp: icons of one row */
typedef struct {
    short x, y, w, h;
    u8 ps, grp;
    u32 hash;
} MenuIcon;
static const MenuIcon menu_icons[] = {
#if PORT_VERSION_USA
    /* the USA disc lays these pages out differently: the title's 12 x 12 X at (130,202) of page 384,0 (its word-aligned
       16 x 12 box), the options pages' icons among the words of page 512,0 (16 x 16 at v 48, 12 x 12 at v 17) */
    { 416, 202, 4, 12, PS_CROSS, 0, 0x9b052435 },
    { 538, 48, 4, 16, PS_CIRCLE, 1, 0x3195cb41 }, { 542, 48, 4, 16, PS_SQUARE, 1, 0xcc36ee81 },   /* (PAL's texels) */
    { 546, 48, 4, 16, PS_TRIANGLE, 1, 0x055e57e0 }, { 550, 48, 4, 16, PS_CROSS, 1, 0x721212d1 },
    { 536, 17, 3, 12, PS_CIRCLE, 2, 0x58baff2d }, { 539, 17, 3, 12, PS_SQUARE, 2, 0xbe19c761 },
    { 542, 17, 3, 12, PS_TRIANGLE, 2, 0x8abd892e }, { 545, 17, 3, 12, PS_CROSS, 2, 0xc2337551 },
    { 270, 232, 3, 12, PS_CIRCLE, 3, 0x03fef59d }, { 273, 232, 3, 12, PS_SQUARE, 3, 0xf4f0d4c5 },   /* as PAL */
    { 276, 232, 3, 12, PS_TRIANGLE, 3, 0xa28f628e }, { 279, 232, 3, 12, PS_CROSS, 3, 0xf26f9aa1 },
#else
    { 384, 128, 4, 16, PS_CROSS, 0, 0x9e815eb5 },   /* title (page 384,0 u0 v128) */
    { 512, 144, 4, 16, PS_CIRCLE, 1, 0x3195cb41 }, { 516, 144, 4, 16, PS_SQUARE, 1, 0xcc36ee81 },   /* page 512,0: 16 x 16 */
    { 520, 144, 4, 16, PS_TRIANGLE, 1, 0x055e57e0 }, { 524, 144, 4, 16, PS_CROSS, 1, 0x721212d1 },
    { 528, 144, 3, 16, PS_CIRCLE, 2, 0x0f32e06d }, { 531, 144, 3, 16, PS_SQUARE, 2, 0xe17028a1 },   /* page 512,0: 12 x 16 */
    { 534, 144, 3, 16, PS_TRIANGLE, 2, 0x695e1096 }, { 537, 144, 3, 16, PS_CROSS, 2, 0xa8c08971 },
    { 270, 232, 3, 12, PS_CIRCLE, 3, 0x03fef59d }, { 273, 232, 3, 12, PS_SQUARE, 3, 0xf4f0d4c5 },   /* page 256,0: 12 x 12 */
    { 276, 232, 3, 12, PS_TRIANGLE, 3, 0xa28f628e }, { 279, 232, 3, 12, PS_CROSS, 3, 0xf26f9aa1 },
#endif
};
#define NMI (int)(sizeof menu_icons / sizeof menu_icons[0])
static u16 mi_orig[NMI][16 * 4];
static u8 mi_have[NMI];        /* the original was met (mi_orig holds it) */
static u8 mi_on[NMI];          /* the rect holds our glyph now */
static u8 mi_pclut[NMI];       /* ... drawn with port CLUT row mi_pclut - 1 (0: its own CLUT) */
static int mi_gen[NMI];
int port_prompt_icons_on;      /* any mi_on: gpu.c's fast path */
static void (*mi_write)(int, int, int, int, const unsigned short *);
/* the settings the drawn icons depend on, as one number (a change re-draws them) */
static int prompt_gen(void) {
    int g = port_prompt_big * 65536 + port_prompt_style * 4096 + port_prompt_src[0] * 512 + port_prompt_src[1] * 64
            + port_prompt_src[2] * 8 + port_prompt_src[3];
    for (int k = 0; k < 9; k++) g = g * 31 + port_prompt_key[k];   /* (the keyboard style's keys) */
    return g;
}

#define MW 16
static u8 mimg[16][MW];
/* Writes a pixel of the menu symbol being drawn. */
static void mput(int x, int y, int c, int w, int h) { if (x >= 0 && x < w && y >= 0 && y < h) mimg[y][x] = (u8)c; }
/* the glyph of PS button `ps` for icon i (w x h texels), into mimg; returns 1 + its port CLUT row (0 = its own CLUT) */
static int mi_draw(int i, int w, int h) {
    int ps = menu_icons[i].ps,
        src = port_prompt_src[ps],
        st = port_prompt_style;
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        if (mi_orig[i][y * menu_icons[i].w + x / 4] >> (4 * (x & 3)) & 15) {
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
    if (x1 < 0) {
        x0 = 0;
        y0 = 0;
        x1 = w - 1;
        y1 = h - 1;
    }
    if (st == PROMPT_KEYBOARD) {   /* the key cap, square, the biggest odd size the slot allows (the label exactly in its
                                      middle): 15 x 15 in a 16 x 16 slot, 11 x 11 in the 12-wide ones */
        int d = (w < h ? w : h) > 15 ? 15 : (w < h ? w : h);
        if (!(d & 1)) d--;
        int bw = d, bh = d;
        int bx = (x0 + x1 + 1) / 2 - bw / 2, by = (y0 + y1 + 1) / 2 - bh / 2 + (y1 < h - 1 && h > 12);
        if (bx < 0) bx = 0;
        if (by < 0) by = 0;
        if (bx + bw > w) bx = w - bw;
        if (by + bh > h) by = h - bh;
        memset(mimg, 0, sizeof mimg);
        return keycap(&mimg[0][0], MW, w, h, bx, by, bw, bh, port_prompt_key[ps]);
    }
    if (st == PROMPT_PS && src < 4) {      /* the game's own icon of that button, from the same row (same size, CLUT) */
        for (int j = 0; j < NMI; j++)
            if (menu_icons[j].grp == menu_icons[i].grp && menu_icons[j].ps == src && mi_have[j]) {
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
                    mimg[y][x] = mi_orig[j][y * menu_icons[j].w + x / 4] >> (4 * (x & 3)) & 15;
                return 0;
            }
    }
    /* the disc in the original's bounding box (1 px lower when there is room, like the message glyphs) */
    if (y1 < h - 1 && h > 12) {
        y0++;
        y1++;
    }
    memset(mimg, 0, sizeof mimg);
    int diam = x1 - x0 + 1 < y1 - y0 + 1 ? x1 - x0 + 1 : y1 - y0 + 1;
    /* centre * 2 */
    int cx2 = x0 + x1 + 1,
        cy2 = y0 + y1 + 1;
    int fill = C_DISC;
    if ((THORISH(st) || st == PROMPT_CUSTOM) && src < 4) fill = 7;   /* THOR_ROW_OF / ROW_CUSTOM + src */
    if (st == PROMPT_CUSTOM) custom_defaults();
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        /* in half pixels */
        int dx = 2 * x + 1 - cx2,
            dy = 2 * y + 1 - cy2,
            r2 = dx * dx + dy * dy;
        if (r2 <= diam * diam - 2 * diam) mimg[y][x] = (u8)fill;
        else if (r2 <= diam * diam + diam / 2) mimg[y][x] = 12;                           /* the khaki rim */
    }
    /* a 6 x 8 letter centred */
    int lx = cx2 / 2 - 3,
        ly = cy2 / 2 - 4;
    const char *label_str = 0;
    int col = C_CREAM;
    char one[2] = { 0, 0 };
    static const int xb_col[4] = { P_XGREEN, P_XRED, P_XBLUE, P_XYELLOW };
    static const char *xb_sh[] = { "LB", "RB", "LT", "RT" },
                      *nt_sh[] = { "L", "R", "ZL", "ZR" },
                      *ps_sh[] = { "L1", "R1", "L2", "R2" };
    if (src == SRC_NONE) return 1;   /* the empty disc (row 0) */
    if (port_prompt_big == 1 && src < 4 && st != PROMPT_PS) return big_letter(&mimg[0][0], MW, w, h, cx2, cy2, src);
    /* (the icon's whole box, at most 14 x 14 round the original's middle) */
    if (port_prompt_big >= 4 && src <= SRC_R1 && st != PROMPT_PS) {
        /* (two pixels wider than the original's disc, inside the icon) */
        int bw = diam + 2 < w ? diam + 2 : w,
            bh,
            bx,
            by;
        if (bw > h) bw = h;
        bh = src >= SRC_L1 && bw > 10 ? 10 : bw;
        bx = cx2 / 2 - bw / 2;
        by = cy2 / 2 - bh / 2;
        if (bx < 0) bx = 0;
        if (by < 0) by = 0;
        if (bx + bw > w) bx = w - bw;
        if (by + bh > h) by = h - bh;
        return black_box(&mimg[0][0], MW, w, h, bx, by, bw, bh, src);
    }
    if (port_prompt_big >= 2 && src < 4 && st != PROMPT_PS)
        return bold_disc(&mimg[0][0], MW, w, h, cx2, cy2, src, port_prompt_big == 3 && y1 - y0 + 1 >= 14);
    if (src >= SRC_L1)
        label_str = st == PROMPT_XBOX ? xb_sh[src - SRC_L1]
                    : st == PROMPT_NINTENDO || THORISH(st) || st == PROMPT_CUSTOM ? nt_sh[src - SRC_L1]
                                                                                  : ps_sh[src - SRC_L1];
    else if (st == PROMPT_XBOX) {
        one[0] = "ABXY"[src];
        label_str = one;
        col = xb_col[src];
    } else if (st == PROMPT_CUSTOM && custom_sym != SYM_PS) {
        one[0] = (custom_sym == SYM_XBOX ? "ABXY" : "BAYX")[src];
        label_str = one;
        col = P_WHITE;
    } else if (st == PROMPT_NINTENDO || THORISH(st)) {
        one[0] = "BAYX"[src];
        label_str = one;
        col = THORISH(st) ? P_WHITE : C_CREAM;
    }
    if (label_str) {
        /* one letter: 6 x 8; two: 3 x 5 each */
        for (unsigned k = 0; k < sizeof font6 / sizeof font6[0] && !label_str[1]; k++) if (font6[k].ch == label_str[0])
            for (int y = 0; y < 8; y++) for (int x = 0; x < 6; x++) if (font6[k].rows[y] >> (5 - x) & 1)
                mput(lx + x, ly + y, col | 0x80, w, h);
        if (label_str[1])
            for (int c = 0; c < 2; c++)
                for (unsigned k = 0; k < sizeof font3 / sizeof font3[0]; k++) if (font3[k].ch == label_str[c])
                    for (int y = 0; y < 5; y++) for (int x = 0; x < 3; x++) if (font3[k].rows[y] >> (2 - x) & 1)
                        mput(lx + c * 4 + x, ly + 2 + y, C_CREAM | 0x80, w, h);
        if (label_str[1]) {
            letter_fx(&mimg[0][0], MW, w, h, C_DISC, 7, soft_cream);
            return 1 + ROW_NINTENDO;
        }
        if (st == PROMPT_XBOX) {
            letter_fx(&mimg[0][0], MW, w, h, C_DISC, 7, soft_xbox);
            return 1 + ROW_XBOX;
        }
        if (THORISH(st)) {
            letter_fx(&mimg[0][0], MW, w, h, 7, 8, soft_white);
            return 1 + THOR_ROW_OF(st, src);
        }
        if (st == PROMPT_CUSTOM) {
            letter_fx(&mimg[0][0], MW, w, h, 7, 8, soft_white);
            return 1 + ROW_CUSTOM + src;
        }
        letter_fx(&mimg[0][0], MW, w, h, C_DISC, 7, soft_cream);
        return 1 + ROW_NINTENDO;
    }
    /* PS shapes where the source icon is not on the page (port CLUT: the nearest colours); custom: in its letter
       colour */
    if (st == PROMPT_PS || st == PROMPT_CUSTOM) {
        int is_custom = st == PROMPT_CUSTOM;
        static const int near_col[4] = { 4, 2, 10, 1 };   /* port CLUT: the nearest blue / red / pink / green */
        ps_shape(&mimg[0][0], MW, w, h, cx2 / 2 - 6, cy2 / 2 - 6, src, is_custom ? P_WHITE | 0x80 : near_col[src],
                 diam < 12);
        if (is_custom) {
            letter_fx(&mimg[0][0], MW, w, h, 7, 8, soft_white);
            return 1 + ROW_CUSTOM + src;
        }
        return 1;
    }
    {   /* generic: the diamond, the button's position lit */
        static const int px[4] = { 0, 3, -3, 0 },
                         py[4] = { 3, 0, 0, -3 };
        for (int k = 0; k < 4; k++) {
            int c = k == src ? C_CREAM : C_GREY;
            mput(cx2 / 2 - 1 + px[k], cy2 / 2 - 1 + py[k], c, w, h);
            mput(cx2 / 2 + px[k], cy2 / 2 - 1 + py[k], c, w, h);
            mput(cx2 / 2 - 1 + px[k], cy2 / 2 + py[k], c, w, h);
            mput(cx2 / 2 + px[k], cy2 / 2 + py[k], c, w, h);
        }
    }
    return 1;
}
/* Draws one menu button symbol and puts it in VRAM. */
static void mi_apply(int i) {
    const MenuIcon *m = &menu_icons[i];
    static u16 packed[16 * 4];
    int w = m->w * 4,
        h = m->h;
    mi_gen[i] = prompt_gen();
    int same = port_prompt_style == PROMPT_PS && port_prompt_src[m->ps] == m->ps;
    if (same) {                      /* the original: put it back if ours is there */
        if (mi_on[i]) {
            mi_write(m->x, m->y, m->w, m->h, mi_orig[i]);
            mi_on[i] = 0;
        }
        mi_pclut[i] = 0;
    } else {
        memset(mimg, 0, sizeof mimg);
        mi_pclut[i] = (u8)mi_draw(i, w, h);
        for (int y = 0; y < h; y++) for (int q = 0; q < m->w; q++) {
            u16 v = 0;
            for (int k = 0; k < 4; k++) v |= (u16)(mimg[y][q * 4 + k] & 15) << (4 * k);
            packed[y * m->w + q] = v;
        }
        mi_on[i] = 1;
        mi_write(m->x, m->y, m->w, m->h, packed);
    }
    port_prompt_icons_on = 0;
    for (int j = 0; j < NMI; j++) port_prompt_icons_on |= mi_on[j] | mi_have[j];
}
/* FNV-1a of icon i's texels in VRAM */
static u32 mi_hash(const u16 *vram, int i) {
    const MenuIcon *m = &menu_icons[i];
    u32 h = 2166136261u;
    for (int y = 0; y < m->h; y++) for (int q = 0; q < m->w; q++) {
        u16 v = vram[(m->y + y) * 1024 + m->x + q];
        h = (h ^ (v & 255)) * 16777619u;
        h = (h ^ (v >> 8)) * 16777619u;
    }
    return h;
}
/* gpu.c: VRAM (x, y, w, h) was just written by the game; vram = the host copy (1024 x 512), fresh in that rect */
void port_prompt_vram_upload(const unsigned short *vram, int x, int y, int w, int h,
                             void (*write)(int, int, int, int, const unsigned short *)) {
    static int logged, log = -1;
    int any = 0;
    if (log < 0) {
        extern char *getenv(const char *);
        log = getenv("PORT_PROMPT_LOG") != 0;
    }
    mi_write = write;
    for (int i = 0; i < NMI; i++) {
        const MenuIcon *m = &menu_icons[i];
        if (x >= m->x + m->w || x + w <= m->x || y >= m->y + m->h || y + h <= m->y) continue;
        mi_on[i] = 0;
        mi_have[i] = 0;
        int part = m->x < x || m->x + m->w > x + w || m->y < y || m->y + m->h > y + h;   /* not all of it */
        u32 icon_hash = part ? 0 : mi_hash(vram, i);
        if (log && logged < 400) {
            extern void port_printf(const char *, ...);
            extern int port_frame;
            logged++;
            port_printf("[prompts] frame %d: upload %d,%d %dx%d: icon %d at %d,%d: hash 0x%08x\n", port_frame,
                        x, y, w, h, i, m->x, m->y, icon_hash);
        }
        if (part) continue;
        if (m->hash && icon_hash != m->hash) continue;
        for (int yy = 0; yy < m->h; yy++) for (int q = 0; q < m->w; q++)
            mi_orig[i][yy * m->w + q] = vram[(m->y + yy) * 1024 + m->x + q];
        mi_have[i] = 1;
        any = 1;
    }
    if (any) for (int i = 0; i < NMI; i++) if (mi_have[i] && !mi_on[i]) mi_apply(i);
    port_prompt_icons_on = 0;
    for (int j = 0; j < NMI; j++) port_prompt_icons_on |= mi_on[j] | mi_have[j];
}
/* gpu.c, for a 4 bpp primitive of page (tx, ty) with texels u0..u1, v0..v1: 1 + the port CLUT row to give it, or 0 */
/* a menu icon whose slot is smaller than 15 x 15 (the 12 x 12 / 12 x 16 ones) is drawn by gpu.c as a kb_keyh() key
   (13 x 13) centred on the slot (the footers' moved left, so the word after it keeps its gap), in flat runs, instead of
   the sprite.  Returns 1 + the port CLUT row (0 = draw the sprite as usual); *cx, *cy the slot's centre from the
   sprite's top left, *img the 15 x 15 image holding the key in its middle */
int port_prompt_big_icon(int tx, int ty, int u0, int v0, int u1, int v1, int *cx, int *cy, const unsigned char **img) {
    static unsigned char big[15][15];
    if (kb_keyh() <= 11 || port_prompt_style != PROMPT_KEYBOARD) return 0;
    for (int i = 0; i < NMI; i++) {
        if (!mi_have[i] || !mi_on[i]) continue;
        const MenuIcon *m = &menu_icons[i];
        int ix = (m->x - tx) * 4, iy = m->y - ty;
        const int slack = PORT_VERSION_USA ? 4 : 0;
        if (u0 < ix || u1 >= ix + m->w * 4 || v0 < iy - slack || v1 >= iy + m->h + slack) continue;
        const int n = kb_keyh(), o = (15 - n) / 2;
        if ((m->w * 4 < m->h ? m->w * 4 : m->h) >= 15 && !(n == 15 && m->grp == 0 && !PORT_VERSION_USA)) return 0;
        memset(big, 0, sizeof big);
        int row = keycap(&big[0][0], 15, 15, 15, o, o, n, n, port_prompt_key[m->ps]);   /* (n x n in the middle) */
        /* grows to the left: the label after the icon keeps its gap */
        *cx = ix + m->w * 2 - u0 - (m->grp ? (n - 11) / 2 : 0);
        *cy = iy + m->h / 2 - v0;
        *img = &big[0][0];
        return row;
    }
    return 0;
}
/* Tells whether a texture area holds button symbols, and which palette they use. */
int port_prompt_tex_clut(int tx, int ty, int u0, int v0, int u1, int v1) {
    int g = prompt_gen();
    for (int i = 0; i < NMI; i++) {
        if (!mi_have[i]) continue;
        const MenuIcon *m = &menu_icons[i];
        int ix = (m->x - tx) * 4,
            iy = m->y - ty;
        /* (the USA sprites are 16 rows over a 12-row icon: up to 4 blank rows above / below still take the port CLUT;
           without it the title's and the options footer's icons kept the game's colours next to coloured ones) */
        const int slack = PORT_VERSION_USA ? 4 : 0;
        if (u0 < ix || u1 >= ix + m->w * 4 || v0 < iy - slack || v1 >= iy + m->h + slack) continue;
        if (mi_gen[i] != g && mi_write) mi_apply(i);
        return mi_on[i] ? mi_pclut[i] : 0;
    }
    return 0;
}

/* A button glyph as colours, for screens the port draws itself (the 3DS start screen, runtime/launcher_game.c):
   src = the physical button by position (SRC_SOUTH .. SRC_NORTH), style = PROMPT_*; rgb gets 12 x 16 pixels 0xRRGGBB,
   a 0 / 1 (transparent / drawn).  The colours come from the port CLUT row the glyph uses, else the game font's
   (the indices measured above). */
void port_prompt_rgb(int src, int style, unsigned *rgb, unsigned char *a) {
    static const unsigned font_clut[16] = { 0, 0x000000, 0x9C9C9C, 0x4A4A4A, 0x6B6B6B, 0x848484, 0x292929, 0x6B94FF,
                                            0x00FF00, 0xFF8484, 0xFF5A52, 0xCEC6A5, 0xA59C8C, 0x8C8473, 0xFFEFDE,
                                            0xFFEFDE };
    const int big = port_prompt_big;
    port_prompt_big = 0;
    const int glyph_row = draw(src & 3, src, style);
    port_prompt_big = big;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        const int k = img[y][x] & 15;
        unsigned pix_rgb = 0;
        int on = k != 0;
        if (on && glyph_row) {
            const u16 v = port_prompt_clut[(glyph_row - 1) * 16 + k];
            on = v != 0;
            pix_rgb = (unsigned)(v & 31) << 19 | (unsigned)(v >> 5 & 31) << 11 | (unsigned)(v >> 10 & 31) << 3;
        } else if (on) pix_rgb = font_clut[k];
        rgb[y * GW + x] = pix_rgb;
        a[y * GW + x] = (unsigned char)on;
    }
}
