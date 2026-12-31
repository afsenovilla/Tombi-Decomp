// FUNC 80021478 588 MAIN0
// MATCHING 80021478 588
// Ported from psx_tomba (drawutil.c, drawNowLoadingSprite); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
extern u_char D_800A1FF8[];
extern u_char D_800A2008[];
typedef struct {
    u_short u;
    u_short v;
    u_short w;
    u_short h;
    short clutX;
    short clutY;
} UiSpriteDef;

extern UiSpriteDef UI_SPRITE_DEFS[];

void drawUiSprite(short x, short y, short sprt_id);
void drawNowLoadingSprite(int x, int y, short sprt_id, short tpage, short arg4);




//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/render/drawutil", drawUiSprite);

/* Draws one sprite of the loading picture, growing and shrinking with a sine. */
void drawNowLoadingSprite(int x, int y, short sprt_id, short tpage, short arg4)
{
    int pad;
    int w;
    int h;
    POLY_FT4* poly;

    if (sprt_id == 0) {
        int scale = NEG_SIN_TABLE[arg4];
        pad = (u_int)scale >> 11;
    } else {
        int scale = NEG_SIN_TABLE[arg4];
        pad = ((scale << 6) >> 16) + 4;
    }

    poly = DEBUG_NEXT_PRIM;
    setlen(poly, 9);
    setcode(poly, 0x2C);
    setRGB0(poly, 128, 128, 128);
    poly->code = (u_char) (poly->code & 0xFD);
    poly->x0 = x - pad;
    poly->y0 = y - pad;
    w = UI_SPRITE_DEFS[sprt_id].w;
    poly->x1 = pad + (x + w);
    poly->y1 = y - pad;
    poly->x2 = x - pad;
    h = UI_SPRITE_DEFS[sprt_id].h;
    poly->y2 = pad + (y + h);
    w = UI_SPRITE_DEFS[sprt_id].w;
    poly->x3 = pad + (x + w);
    h = UI_SPRITE_DEFS[sprt_id].h;
    poly->y3 = pad + (y + h);
    poly->u0 = UI_SPRITE_DEFS[sprt_id].u;
    poly->v0 = UI_SPRITE_DEFS[sprt_id].v;
    poly->u1 = poly->u0 + UI_SPRITE_DEFS[sprt_id].w - 1;
    poly->v1 = poly->v0;
    poly->u2 = poly->u0;
    poly->v2 = poly->v0 + UI_SPRITE_DEFS[sprt_id].h - 1;
    poly->u3 = poly->u1;
    poly->v3 = poly->v2;
    setClut(poly, UI_SPRITE_DEFS[sprt_id].clutX, UI_SPRITE_DEFS[sprt_id].clutY);
    poly->tpage = tpage;
    addPrim(CURRENT_OT, poly);
    DEBUG_NEXT_PRIM += sizeof(POLY_FT4);
}
