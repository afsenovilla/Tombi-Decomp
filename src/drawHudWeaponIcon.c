// FUNC 80058f98 552 MAIN0
// MATCHING 80058f98 552
#include "anim.h"
typedef struct SPRT { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0; unsigned char u0, v0; unsigned short clut; short w, h; } SPRT;
extern unsigned char GAME_EQUIPPED_WEAPON;
extern SPRT *NEXT_PRIM;
extern int CURRENT_OT;
extern unsigned short *PTR_DAT_800121b8, *PTR_DAT_800121cc, *PTR_DAT_800121d0, *PTR_DAT_800121d4, *PTR_DAT_800121b0, *PTR_DAT_800121b4;
extern void drawSpriteFrameParts(int, short, short, unsigned short);
extern void FUN_80059464(int, int); /* AddDrawMode */
extern void SetSprt(SPRT *);
extern void SetSemiTrans(SPRT *, int);
extern void AddPrim(void *, void *);

/* Draws the icon of the equipped weapon. */
void drawHudWeaponIcon(int o, short x, short y)
{
    SPRT *p;
    SprFrag *f;
    int m;
    void *ot;
    unsigned char c;
    switch (GAME_EQUIPPED_WEAPON) {
    case 0:
        drawSpriteFrameParts(o, x, y, *PTR_DAT_800121b8);
        FUN_80059464(0x14, 1);
        break;
    case 5:
        drawSpriteFrameParts(o, x, y, *PTR_DAT_800121cc);
        FUN_80059464(0x15, 1);
        break;
    case 6:
        drawSpriteFrameParts(o, x, y, *PTR_DAT_800121d0);
        FUN_80059464(0x15, 1);
        break;
    case 7:
        drawSpriteFrameParts(o, x, y, *PTR_DAT_800121d4);
        FUN_80059464(0x15, 1);
        break;
    case 8:
        drawSpriteFrameParts(o, x, y, *PTR_DAT_800121b0);
        FUN_80059464(0x14, 1);
        break;
    case 9:
        p = NEXT_PRIM;
        f = (SprFrag *)(*(volatile int *)(o + 0x18) + *(short *)(*(volatile int *)(o + 0x18) + (*PTR_DAT_800121b4 << 2) + 2));
        SetSprt(p);
        p->code |= 1;
        SetSemiTrans(p, 0);
        p->x0 = x + f->dx;
        p->y0 = y + f->dy;
        p->u0 = f->u;
        p->v0 = f->v;
        ot = (void *)(CURRENT_OT + 4);
        p->w = f->w;
        c = f->h;
        p->clut = 0x7e14;
        p->h = c;
        AddPrim(ot, p);
        NEXT_PRIM++;
        FUN_80059464(0x14, 1);
        break;
    }
}
