/* The player drawn as somebody else: each of Tomba's side-view pictures has another one in its place, with its own
 * palette.  --character 1 is the 100 Year Old Man: his pictures are put together from his own sprites on the player's
 * disc and the drawings' recipe (guise_old.inc, made by tools/player_art.py).  --player-art FILE takes pictures being
 * drawn (the same tool's .part file).  They reach the VRAM only while they are drawn (vram_block.h), so the game's own
 * frames and palettes stay as they are.
 *
 * The pictures in memory and in a .part file: "PART", u16 frames, u16 pictures, 16 x u16 palette, frames x u16 picture
 * (0xFFFF: Tomba's own), then the pictures, 60 x 64 at 4 bpp, facing right, the player's place at (30, 35).
 * Frames from SIDE on are those of the views from above (their own list in the game), the place at (30, 50). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_addrs.h"
#include "vram_block.h"
#include "panel_assets.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
enum { W = 60, H = 64, BYTES = W * H / 2, HEAD = 8 + 32, CELL = 64 * 64, SIDE = 358 };
#include "guise_old.inc"
#include "guise_icon.inc"

int port_guise;                 /* this player's character: 0 Tomba, 1 the 100 Year Old Man */
static u8 *art;
static int frames, pictures, tried;

static int art_ok(long n) {
    if (n < HEAD || memcmp(art, "PART", 4)) return 0;
    frames = *(u16 *)(art + 4), pictures = *(u16 *)(art + 6);
    return n >= HEAD + frames * 2L + pictures * (long)BYTES;
}
int port_guise_load(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    art = n >= HEAD ? malloc(n) : 0;
    tried = 1;
    if (!art || fread(art, 1, n, f) != (size_t)n || !art_ok(n)) {
        free(art);
        art = 0;
    }
    fclose(f);
    port_guise = art != 0;
    return port_guise;
}

/* his sprites off the disc into cells of 64 x 64 palette numbers, then the pictures (player_art.py: pack) */
static int cells(u8 *px) {
    unsigned n;
    u8 *d = pa_read(GA_FILE, &n);
    int ok = d != 0;
    for (unsigned i = 0; ok && i < sizeof GA_PARTS / sizeof GA_PARTS[0]; i++) {
        const u16 *p = GA_PARTS[i];
        for (int y = 0; ok && y < p[3]; y++) for (int x = 0; x < p[2]; x++) {
            unsigned t = p[1] + x, at = (p[0] + y * GA_STRIDE + t / 4) * 2;
            int X = p[4] - x, Y = p[5] + y, k;
            if (at + 2 > n) { ok = 0; break; }
            k = d[at + (t >> 1 & 1)] >> 4 * (t & 1) & 15;
            if (k && X >= 0 && X < 64 && Y < 64) px[p[6] * CELL + Y * 64 + X] = (u8)k;
        }
    }
    free(d);
    return ok;
}
static void build(void) {
    enum { FROM = GA_CELLS * CELL, END = FROM + GA_PICTURES * CELL };
    u8 *px = calloc(END, 1), *clut = 0, *out;
    const u8 *s = GA_DATA;
    unsigned back[2] = {1, 64}, n;
    int at = FROM;
    tried = 1;
    if (!px || !cells(px) || !(clut = pa_read(GA_CLUT_FILE, &n)) || n < (GA_CLUT + 16) * 2) goto end;
    while (at < END) {
        int op = *s >> 6, c = (*s++ & 63) + 1;
        if (!op) {
            for (int i = 0; i < c; i++) px[at++] = s[i / 2] >> 4 * (i & 1) & 15;
            s += (c + 1) / 2;
            continue;
        }
        if (op > 1) {
            unsigned was = back[0];
            back[0] = op == 2 ? back[1] : s[0] | s[1] << 8 | (u32)s[2] << 16;
            back[1] = was;
            if (op == 3) s += 3;
        }
        for (; c; c--, at++) px[at] = px[at - back[0]];
    }
    frames = GA_FRAMES, pictures = GA_PICTURES;
    art = out = malloc(HEAD + frames * 2 + pictures * BYTES);
    if (!art) goto end;
    memcpy(out, "PART", 4);
    *(u16 *)(out + 4) = GA_FRAMES, *(u16 *)(out + 6) = GA_PICTURES;
    memcpy(out + 8, clut + GA_CLUT * 2, 32);
    *(u16 *)(out + 8) = 0;
    out += HEAD;
    for (int i = 0; i < frames; i++, out += 2) *(u16 *)out = GA_FRAME[i];
    for (int p = 0; p < pictures; p++) for (int y = 0; y < H; y++) for (int x = 0; x < W; x += 2) {
        const u8 *q = px + FROM + p * CELL + y * 64 + 2 + x;
        *out++ = q[0] | q[1] << 4;
    }
    {
        const char *f = getenv("PORT_GUISE_DUMP");       /* (tests: the same bytes as player_art.py's .part) */
        FILE *o = f ? fopen(f, "wb") : 0;
        if (o) fwrite(art, 1, out - art, o), fclose(o);
    }
end:
    if (!art) port_printf("[port] --character: this disc's files are others\n");
    free(px);
    free(clut);
}

/* his pictures on the HUD and the map, in the place of Tomba's (link.c).  `u`, `v`, `tpage`: the texture of the primitive
   they go on; they stand on the last row of `b`, with their palette below.  0: not here; else the CLUT word. */
static int glyph(Block *b, int u, int v, int tpage, int w, int h, const u8 *d) {
    int x = (tpage & 15) * 64 + u / 4;
    b->op.x = x & ~15, b->op.y = (tpage >> 4 & 1) * 256 + v, b->op.w = BW, b->op.h = h + 1, b->op.data = &b->px[0][0];
    if ((x & 15) + w / 4 > BW) return 0;
    memset(b->px, 0, sizeof b->px);
    for (int y = 0; y < h; y++) for (int i = 0; i < w; i++)
        b->px[y][(x & 15) + i / 4] |= (d[(y * w + i) / 2] >> 4 * (i & 1) & 15) << 4 * (i & 3);
    memcpy(b->px[h], art + 8, 32);
    return (b->op.y + h) << 6 | x >> 4;
}
static int ready(int who) {
    if (who && !tried) build();
    return who && art;
}
/* the lives icon, 32 x 24: the outline of his head */
int port_guise_icon(int who, Block *b, int u, int v, int tpage) {
    return ready(who) ? glyph(b, u, v, tpage, 32, 24, GI_ICON) : 0;
}
/* the same as RGB555 (the notices); 0: not here */
int port_guise_icon_at(int who, int x, int y, u16 *c) {
    if (!ready(who)) return 0;
    *c = ((const u16 *)(art + 8))[GI_ICON[(y * 32 + x) / 2] >> 4 * (x & 1) & 15];
    return 1;
}
/* the map's marker, 32 x 40 */
int port_guise_marker(int who, Block *b, int u, int v, int tpage) {
    return ready(who) ? glyph(b, u, v, tpage, 32, 40, GI_MARKER) : 0;
}

/* `o` (the player, or a copy with another's pose) on Tomba's frame `frame`, drawn with `draw` as the character `who`;
   0: not this one, or not here.  `b` lives until the ordering table has been drawn. */
int port_guise_draw(int who, void *o, int frame, void (*draw)(void *), Block *b) {
    extern u8 *PLAYER_EXT;
    /* one part: u0 v0 clut, u1 v1 tpage, u2 v2 w h, u3 v3 x y (drawPlayerSpriteDefault reads u0 v0 w h x y).
       A mirrored or turned quad also samples the texel at its far edge, so the last column and row are left out. */
    static u8 parts[4 + 16] __attribute__((aligned(4))) = { 1, 0, 4, 0, 0, 0, 0, 0, W - 1, 0, 0, 0, 0, H - 1, W - 1, H - 1, W - 1, H - 1, (u8)-30, (u8)-35 };
    static u8 obj[0x100] __attribute__((aligned(4)));
    static u16 anim[4];
    int cell = *(u16 *)PORT_SPAD(0x1F4), pic;
    u16 *resident = (u16 *)(PLAYER_EXT + 0x28) + cell, was = *resident;
    char *first = NEXT_PRIM;
    int above = ((u8 *)o)[2] != 0;
    if (!who) return 0;
    parts[19] = (u8)(above ? -50 : -35);
    if (above && frame >= 0) frame += SIDE;
    if (!tried) build();
    if (!art || frame < 0 || frame >= frames) return 0;
    if (frame == 71 && port_frame / 5 & 1) frame = 70;   /* falling: the toga flutters */
    pic = ((const u16 *)(art + HEAD))[frame];
    if (pic >= pictures) return 0;
    memset(b->px, 0, sizeof b->px);
    memcpy(b->px[0], art + 8, 32);
    for (int y = 0; y < H; y++)
        memcpy(&b->px[4 + y][1], art + HEAD + frames * 2 + pic * BYTES + y * (W / 2), W / 2);
    b->op.x = cell * BW, b->op.y = 0, b->op.w = BW, b->op.h = H + 4, b->op.data = &b->px[0][0];
    memcpy(obj, o, sizeof obj);
    *(void **)(obj + 0x24) = anim;
    *(void **)(obj + 0x3C) = parts;
    *(u16 *)(obj + 0x08) = *(u16 *)(obj + 0xC4) = (u16)cell;
    if (frame >= 68 && frame <= 85) obj[0x8C] = 0;       /* he jumps upright: no somersaults at his age */
    *resident = anim[0] = 0;
    draw(obj);
    *resident = was;
    port_vram_wrap(first, &b->op);
    return 1;
}
