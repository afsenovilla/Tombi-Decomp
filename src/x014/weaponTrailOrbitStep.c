// FUNC 800ebf68 1040 X014
// MATCHING 800ebf68 1040
#include "TOBJ.H"
typedef struct T12 { void **p; int a, b; } T12;
extern T12 WEAPON_TRAIL_DEFS_ANIMS[];
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_DRAW_DEPTH[];
#define PLAYER_DRAW_DEPTH PLAYER_DRAW_DEPTH[0]
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *o);
extern int MulCosDup(short, short);
extern int MulNegSin(short, short);
extern int MulNegSinScaled(short, short);
extern int MulCos(short, short);
extern unsigned Rand(void);
extern void spawnWeaponTrailSpark(TObj *o, int a, int b, int c);

/* Makes a trail object turn around the weapon. */
void weaponTrailOrbitStep(TObj *o)
{
    TObj *q;
    short d;
    int r;
    short c;
    int b;
    int v;
    int x;
    short a;

    switch (o->state) {
    case 0:
        o->anim = *WEAPON_TRAIL_DEFS_ANIMS[o->subtype].p;
        AnimLoadDuration(o);
        o->visible = PLAYER_VISIBLE;
        o->b0f = PLAYER_DRAW_DEPTH - 1;
        {
            short t = 8;
            if (o->b0c & 2) t = 4;
            q = (TObj *)o->d90;
            o->velX = t;
        }
        o->velY = 0;
        switch (q->animFrame) {
        case 0:
        case 2:
            o->w74 = 0;
            break;
        case 1:
        case 3:
            o->w74 = 0x7f;
            break;
        case 4:
            o->w74 = 0x20;
            break;
        case 5:
            o->w74 = 0x60;
            break;
        case 6:
        case 7:
            o->w74 = 0x40;
            break;
        }
        o->state++;
    case 1:
        AnimAdvance(o);
        q = (TObj *)o->d90;
        switch (q->state) {
        case 0:
            o->b04 = 2;
        case 1:
            o->visible = 0;
            break;
        case 2:
        case 3:
        case 4:
            o->visible = 0;
            o->b0f = PLAYER_DRAW_DEPTH - 1;
            a = q->waa - o->w74;
            if (a != 0) {
                if ((unsigned short)a < 0x80)
                    o->w74 = (o->w74 + 0x10) & 0xff;
                else
                    o->w74 = (o->w74 - 0x10) & 0xff;
            }
            r = 8;
            a = (o->w74 + 0x80) & 0xff;
            if (o->b0c & 2) r = 4;
            o->velH = MulCosDup(a, r);
            o->velV = MulNegSin(a, r);
            a = (o->b0c & 1 ? o->w74 + 0x40 : o->w74 + 0xc0) & 0xff;
            r = MulNegSinScaled(o->velY, o->velX);
            o->velY = (o->velY + 0x10) & 0xff;
            x = MulCosDup(a, r);
            v = MulNegSin(a, r);
            o->h->p.whole = x + (q->h->p.whole + o->velH);
            o->y.p.whole = v + (q->y.p.whole + o->velV);
            o->d->p.whole = q->d->p.whole;
            o->animTimer = 6;
            spawnWeaponTrailSpark(o, 0, 0, 0);
            if (q->wa8 < 0x600) {
                o->animTimer = 6;
                if (Rand() & 1)
                    spawnWeaponTrailSpark(o, 4, 4, 0);
                else
                    spawnWeaponTrailSpark(o, -4, -4, 0);
            }
            break;
        case 7:
        case 8:
            c = (o->w76 + 0x10) & 0xff;
            o->visible = PLAYER_VISIBLE;
            o->b0f = PLAYER_DRAW_DEPTH - 1;
            o->w76 = c;
            if (o->b0c & 1) {
                v = MulCos(c, 8);
                o->h->p.whole = q->h->p.whole + v;
                v = MulNegSinScaled(c, 0x10);
                o->y.p.whole = q->y.p.whole + v;
                v = MulNegSinScaled(c, 8);
                o->d->p.whole = q->d->p.whole + v;
            } else {
                v = MulCos(c, 8);
                o->h->p.whole = q->h->p.whole + v;
                v = MulNegSinScaled((c + 0x80) & 0xff, 0x10);
                o->y.p.whole = q->y.p.whole + v;
                v = MulNegSinScaled(c, 8);
                o->d->p.whole = q->d->p.whole + v;
            }
            break;
        }
        switch (q->step) {
        case 0 ... 6:
            break;
        default:
            o->b04 = 2;
        }
        if (q->b04 != 1)
            o->b04 = 2;
        break;
    }
}
