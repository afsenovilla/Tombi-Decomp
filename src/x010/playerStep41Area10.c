// FUNC 8011b7d4 716 X010
// MATCHING 8011b7d4 716
// VERSION SLPS_01144 x10 8011A304 716
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x010 8011B7D4 (x010/playerStep41Area10.c): 228 -> 212.
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"

typedef struct { unsigned char b0; char p1[6]; unsigned char b7, b8; char p9[0x20 - 9]; short w20; } G;

extern G *PLAYER_EXT;
extern int BITTEN_OBJECT;
extern void SfxPlay2(int, int);
extern int AnimAdvance(TObj *o);
extern void playerUpdateSpeedFromPad(TObj *o);
extern short TileCollideAt(TObj *o, short x, short y);
extern int ObjCheckHeadCollision(TObj *o);
extern void PlayerSetAnimIfChanged(TObj *o, int);

/* Player step of area 10: jumps while attacking. */
void playerStep41Area10(TObj *o)
{
    G *g;
    int v;

    switch (o->state) {
    case 0:
        o->b9e = 0;
        o->b69 = 0;
        o->b9c = 1;
        (*(unsigned char*)&o->da0) = 0;
        U8(o, 0xc8) = 0;
        U8(o, 0xc3) = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->d8c = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        PLAYER_EXT->w20 = 0;
        SfxPlay2(2, 4);
        o->state++;
    case 1:
        o->state++;
    case 2:
        o->h->raw += GVARS.driftH << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        playerUpdateSpeedFromPad(o);
        if ((*(unsigned char*)&o->wac) == 2) {
            BITTEN_OBJECT = S32(o, 0xd4);
            PLAYER_EXT->b8 = 0;
            o->ba5 = 0;
            o->step = 0xe;
            o->state = 0;
            break;
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10);
        if (ObjCheckHeadCollision(o)) {
            PLAYER_EXT->b7 = o->animFrame;
            (*(unsigned char*)&o->wac) = 1;
            o->b9c = 2;
            o->timer = 10;
            o->step = 4;
            o->velY = 0;
            o->state = 3;
        }
        if (o->velY > 0) {
            PLAYER_EXT->b7 = o->animFrame;
            o->b9c = 2;
            (*(unsigned char*)&o->wac) = 1;
            o->timer = 10;
            o->step = 4;
            o->state = 3;
            break;
        }
        g = PLAYER_EXT;
        if (g->b0 == 0) {
            if (U8(o, 0xc6)) break;
            o->animFrame = (signed char)g->b7;
            PlayerSetAnimIfChanged(o, 4);
            o->b9d = 0;
            o->timer = 0;
            o->d84 = 0;
            v = 0x10;
            if (o->animFrame & 1) v = 0xf0;
            o->d88 = v;
            o->d8c = 0;
            o->step = 2;
        } else if (U8(o, 0xc8)) {
            g->b8 = 0;
            (*(unsigned char*)&o->wac) = 0;
            o->ba7 = 0;
            o->b9c = 0;
            o->step = 0x32;
            o->state = 0;
        }
        break;
    }
}
#else
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"

typedef struct { unsigned char b0; char p1[6]; unsigned char b7, b8; char p9[0x20 - 9]; short w20; } G;

extern G *PLAYER_EXT;
extern int BITTEN_OBJECT;
extern void SfxPlay2(int, int);
extern int AnimAdvance(TObj *o);
extern void playerUpdateSpeedFromPad(TObj *o);
extern short TileCollideAt(TObj *o, short x, short y);
extern int ObjCheckHeadCollision(TObj *o);
extern void PlayerSetAnimIfChanged(TObj *o, int);

/* Player step of area 10: jumps while attacking. */
void playerStep41Area10(TObj *o)
{
    G *g;
    int v;

    switch (o->state) {
    case 0:
        o->b9e = 0;
        o->b69 = 0;
        o->b9c = 1;
        (*(unsigned char*)&o->da0) = 0;
        U8(o, 0xc8) = 0;
        U8(o, 0xc3) = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->d8c = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        PLAYER_EXT->w20 = 0;
        SfxPlay2(2, 4);
        o->state++;
    case 1:
        o->state++;
    case 2:
        o->h->raw += GVARS.driftH << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        playerUpdateSpeedFromPad(o);
        if ((*(unsigned char*)&o->wac) == 2) {
            BITTEN_OBJECT = S32(o, 0xe4);
            PLAYER_EXT->b8 = 0;
            o->ba5 = 0;
            o->step = 0xe;
            o->state = 0;
            break;
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10);
        if (ObjCheckHeadCollision(o)) {
            PLAYER_EXT->b7 = o->animFrame;
            (*(unsigned char*)&o->wac) = 1;
            o->b9c = 2;
            o->timer = 10;
            o->step = 4;
            o->velY = 0;
            o->state = 3;
        }
        if (o->velY > 0) {
            PLAYER_EXT->b7 = o->animFrame;
            o->b9c = 2;
            (*(unsigned char*)&o->wac) = 1;
            o->timer = 10;
            o->step = 4;
            o->state = 3;
            break;
        }
        g = PLAYER_EXT;
        if (g->b0 == 0) {
            if (U8(o, 0xc6)) break;
            o->animFrame = (signed char)g->b7;
            PlayerSetAnimIfChanged(o, 4);
            o->b9d = 0;
            o->timer = 0;
            o->d84 = 0;
            v = 0x10;
            if (o->animFrame & 1) v = 0xf0;
            o->d88 = v;
            o->d8c = 0;
            o->step = 2;
        } else if (U8(o, 0xc8)) {
            g->b8 = 0;
            (*(unsigned char*)&o->wac) = 0;
            o->ba7 = 0;
            o->b9c = 0;
            o->step = 0x32;
            o->state = 0;
        }
        break;
    }
}
#endif
