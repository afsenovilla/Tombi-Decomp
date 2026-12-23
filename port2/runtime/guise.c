/* The player drawn as somebody else (--player-art FILE): each of Tomba's side-view pictures has another one in its
 * place, with its own palette.  The file is made by tools/player_art.py; its pictures reach the VRAM only while they are
 * drawn (vram_block.h), so the game's own frames and palettes stay as they are.
 *
 * File: "PART", u16 frames, u16 pictures, 16 x u16 palette, frames x u16 picture (0xFFFF: Tomba's own), then the
 * pictures, 60 x 64 at 4 bpp, facing right, the player's place at (30, 35). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_addrs.h"
#include "vram_block.h"

typedef unsigned char u8;
typedef unsigned short u16;
enum { W = 60, H = 64, BYTES = W * H / 2, HEAD = 8 + 32 };

static u8 *art;
static int frames, pictures;

int port_guise_load(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    art = n >= HEAD ? malloc(n) : 0;
    if (!art || fread(art, 1, n, f) != (size_t)n || memcmp(art, "PART", 4)) goto bad;
    frames = *(u16 *)(art + 4), pictures = *(u16 *)(art + 6);
    if (n < HEAD + frames * 2L + pictures * (long)BYTES) goto bad;
    fclose(f);
    return 1;
bad:
    free(art);
    art = 0;
    fclose(f);
    return 0;
}

/* `o` (the player, or a copy of them) drawn with `draw` as the other one; 0: not this frame.  `b` lives until the
   ordering table has been drawn. */
int port_guise_draw(void *o, void (*draw)(void *), Block *b) {
    extern u8 *PLAYER_EXT;
    /* one part: u0 v0 clut, u1 v1 tpage, u2 v2 w h, u3 v3 x y (drawPlayerSpriteDefault reads u0 v0 w h x y).
       A mirrored or turned quad also samples the texel at its far edge, so the last column and row are left out. */
    static u8 parts[4 + 16] __attribute__((aligned(4))) = { 1, 0, 4, 0, 0, 0, 0, 0, W - 1, 0, 0, 0, 0, H - 1, W - 1, H - 1, W - 1, H - 1, (u8)-30, (u8)-35 };
    static u8 obj[0x100] __attribute__((aligned(4)));
    static u16 anim[4];
    const u16 *now = *(const u16 **)((u8 *)o + 0x24);
    int slot = *(u16 *)PORT_SPAD(0x1F4), pic;
    u16 *resident = (u16 *)(PLAYER_EXT + 0x28) + slot, was = *resident;
    char *first = NEXT_PRIM;
    if (!art || ((u8 *)o)[2] || !port_is_ram_ptr(now) || *now >= frames) return 0;
    pic = ((const u16 *)(art + HEAD))[*now];
    if (pic >= pictures) return 0;
    memset(b->px, 0, sizeof b->px);
    memcpy(b->px[0], art + 8, 32);
    for (int y = 0; y < H; y++)
        memcpy(&b->px[4 + y][1], art + HEAD + frames * 2 + pic * BYTES + y * (W / 2), W / 2);
    b->op.x = slot * BW, b->op.y = 0, b->op.w = BW, b->op.h = H + 4, b->op.data = &b->px[0][0];
    memcpy(obj, o, sizeof obj);
    *(void **)(obj + 0x24) = anim;
    *(void **)(obj + 0x3C) = parts;
    *(u16 *)(obj + 0x08) = *(u16 *)(obj + 0xC4) = (u16)slot;
    *resident = anim[0] = 0;
    draw(obj);
    *resident = was;
    port_vram_wrap(first, &b->op);
    return 1;
}
