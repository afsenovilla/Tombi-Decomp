// FUNC 80120890 828 X000
// MATCHING 80120890 828
// VERSION SLPS_01144 x00 8011F904 856
// VERSION BETA_980203 x00 80124114 820
#if defined(VERSION_SLPS_01144)
#include "gvars.h"
#include "TOBJ.H"
extern TObj PLAYER;
extern short D_1F80016A_S;
extern short COS_TABLE[];
extern void playerSetAnim(TObj *, int, int);
extern int AnimAdvance(TObj *);

/* Walks the player to the centre of the platform of l4Type1BArea0Update and moves them with it. */
void func_8011F904(TObj *o)
{
    TObj *g;
    short d;
    short *sp;
    int d2;
    if (o->b0c == 0) {
        g = &PLAYER;
        switch (o->state) {
        case 0:
            sp = &D_1F80016A_S;
            if (o->h->p.whole < *sp) {
                playerSetAnim(g, 1, 0);
                g->active = 6;
                g->b04 = 5;
                g->step = 0x65;
                g->state = 0;
                g->animFrame = 1;
                o->timer = 0x20;
                d2 = *sp + 0x20;
                o->velH = ((o->h->p.whole - d2) << 8) / 32;
                o->state++;
            } else {
                o->state = 2;
            }
            break;
        case 1:
            g->h->raw += o->velH << 8;
            if (--o->timer == -1)
                o->state++;
            break;
        case 2:
            o->state++;
            playerSetAnim(g, 4, 0);
            g->active = 6;
            g->b04 = 5;
            g->step = 0x65;
            g->state = 0;
            *(signed char *)&g->b0f = -16;
            g->animFrame = 0;
            o->timer = 0x30;
            o->velV = 0x280;
            o->velH = ((o->h->p.whole - *(short *)0x1F80016A) << 8) / 64;
            o->velX = 0;
            o->velY = 0;
            o->d88 = 0;
            break;
        case 3:
            g->d8c--;
            g->h->raw += o->velH << 8;
            g->y.raw -= (COS_TABLE[*(unsigned char *)&o->d88] * o->velV) >> 4;
            o->d88 += 2;
            if (--o->timer == -1)
                o->state++;
            break;
        case 4:
            o->state++;
            playerSetAnim(g, 0xd, 0);
            g->h->p.whole = o->h->p.whole;
            g->y.p.whole = o->y.p.whole - 8;
            g->d->p.whole = o->d->p.whole;
            g->d8c = 0;
            o->timer = 0x20;
            break;
        case 5:
            if (--o->timer == -1) {
                o->state = 0;
                o->substep = 0;
                o->step++;
                GVARS.b3f = 0;
                GVARS.b42 = 0;
                GVARS.b3e = 0;
            }
            break;
        }
    } else {
        o->step = ((TObj *)o->d90)->step;
        o->state = ((TObj *)o->d90)->state;
        o->substep = ((TObj *)o->d90)->substep;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80120890 (l4Type1BCarryPlayer.c): SCUS_94236 C of src/l4Type1BCarryPlayer.c (l4Type1BCarryPlayer, twin score 0.994), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "gvars.h"
#include "TOBJ.H"
extern TObj PLAYER;
extern short COS_TABLE[];
extern void playerSetAnim(TObj *, int, int);
extern int AnimAdvance(TObj *);

/* Walks the player to the centre of the platform of l4Type1BArea0Update and moves them with it. */
void l4Type1BCarryPlayer(TObj *o)
{
    TObj *g;
    short d;
    if (o->b0c == 0) {
        g = &PLAYER;
        switch (o->state) {
        case 0:
            d = o->h->p.whole - (*(unsigned short *)0x1F80016A + 0x20);
            if (d == 0) {
                o->state = 2;
                break;
            }
            if (d < 0)
                g->animFrame = 1;
            else
                g->animFrame = 0;
            playerSetAnim(g, 1, 0);
            g->active = 6;
            g->b04 = 5;
            g->step = 0x65;
            g->state = 0;
            o->timer = 0x20;
            o->velH = (d << 8) / 32;
            o->state++;
            break;
        case 1:
            g->h->raw += o->velH << 8;
            if (--o->timer == -1)
                o->state++;
            break;
            AnimAdvance(g);
        case 2:
            o->state++;
            playerSetAnim(g, 4, 0);
            g->active = 6;
            g->b04 = 5;
            g->step = 0x65;
            *(signed char *)&g->b0f = -16;
            g->state = 0;
            g->animFrame = 0;
            o->timer = 0x30;
            o->velV = 0x280;
            o->velH = 0xaa;
            o->velX = 0;
            o->velY = 0;
            o->d88 = 0;
            break;
        case 3:
            g->d8c--;
            g->h->raw += o->velH << 8;
            g->y.raw -= (COS_TABLE[*(unsigned char *)&o->d88] * o->velV) >> 4;
            o->d88 += 2;
            if (--o->timer == -1)
                o->state++;
            break;
        case 4:
            o->state++;
            playerSetAnim(g, 0xd, 0);
            g->h->p.whole = o->h->p.whole;
            g->y.p.whole = o->y.p.whole - 8;
            g->d->p.whole = o->d->p.whole;
            g->d8c = 0;
            o->timer = 0x20;
            break;
        case 5:
            if (--o->timer == -1) {
                o->state = 0;
                o->substep = 0;
                o->step++;
                GVARS.b3f = 0;
                GVARS.b42 = 0;
                GVARS.b3e = 0;
            }
            break;
        }
    } else {
        o->step = ((TObj *)o->d90)->step;
        o->state = ((TObj *)o->d90)->state;
        o->substep = ((TObj *)o->d90)->substep;
    }
}
#else
#include "gvars.h"
#include "TOBJ.H"
extern TObj PLAYER;
extern short COS_TABLE[];
extern void playerSetAnim(TObj *, int, int);
extern int AnimAdvance(TObj *);

/* Walks the player to the centre of the platform of l4Type1BArea0Update and moves them with it. */
void l4Type1BCarryPlayer(TObj *o)
{
    TObj *g;
    short d;
    if (o->b0c == 0) {
        g = &PLAYER;
        switch (o->state) {
        case 0:
            d = o->h->p.whole - (*(unsigned short *)0x1F80016A + 0x20);
            if (d == 0) {
                o->state = 2;
                break;
            }
            if (d < 0)
                g->animFrame = 1;
            else
                g->animFrame = 0;
            playerSetAnim(g, 1, 0);
            g->active = 6;
            g->b04 = 5;
            g->step = 0x65;
            g->state = 0;
            o->timer = 0x20;
            o->velH = (d << 8) / 32;
            o->state++;
            break;
        case 1:
            g->h->raw += o->velH << 8;
            AnimAdvance(g);
            if (--o->timer == -1)
                o->state++;
            break;
        case 2:
            o->state++;
            playerSetAnim(g, 4, 0);
            g->active = 6;
            g->b04 = 5;
            g->step = 0x65;
            *(signed char *)&g->b0f = -16;
            g->state = 0;
            g->animFrame = 0;
            o->timer = 0x30;
            o->velV = 0x280;
            o->velH = 0xaa;
            o->velX = 0;
            o->velY = 0;
            o->d88 = 0;
            break;
        case 3:
            g->d8c--;
            g->h->raw += o->velH << 8;
            g->y.raw -= (COS_TABLE[*(unsigned char *)&o->d88] * o->velV) >> 4;
            o->d88 += 2;
            if (--o->timer == -1)
                o->state++;
            break;
        case 4:
            o->state++;
            playerSetAnim(g, 0xd, 0);
            g->h->p.whole = o->h->p.whole;
            g->y.p.whole = o->y.p.whole - 8;
            g->d->p.whole = o->d->p.whole;
            g->d8c = 0;
            o->timer = 0x20;
            break;
        case 5:
            if (--o->timer == -1) {
                o->state = 0;
                o->substep = 0;
                o->step++;
                GVARS.b3f = 0;
                GVARS.b42 = 0;
                GVARS.b3e = 0;
            }
            break;
        }
    } else {
        o->step = ((TObj *)o->d90)->step;
        o->state = ((TObj *)o->d90)->state;
        o->substep = ((TObj *)o->d90)->substep;
    }
}
#endif
