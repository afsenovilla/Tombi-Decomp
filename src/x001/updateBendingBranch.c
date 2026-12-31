// FUNC 8011c354 544 X001
// MATCHING 8011c354 544
// VERSION SLPS_01144 x01 8011B2E0 540
#if defined(VERSION_SLPS_01144)
#include "player.h"
#include "TOBJ.H"

extern Fix16 *PLAYER_D[];
extern int cullObjectToDrawListMargin(TObj *, int);
extern void playSFX(int);
extern short MulCosDup(int, int);
extern short MulNegSin(int, int);
extern void ObjFreeDup(TObj *);

/* Handler of a branch that bends when the player hangs from it. */
void func_8011B2E0(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 10;
        o->box2 = 10;
        o->box1 = 0x14;
        o->box3 = 0x14;
        break;
    case 1:
        switch (o->step) {
        case 0:
            o->step++;
            o->wb4 = 0;
            o->d8c = 0;
            o->b69 = 0;
        case 1:
            if (cullObjectToDrawListMargin(o, 0x60)) {
                if (o->b69) {
                    if ((unsigned short)o->wb4 == 0) playSFX(0x4b);
                    if (o->d8c >= -0x6f) {
                        o->d8c -= (unsigned short)o->wb4 >> 8;
                        o->wb4 += 0x10;
                    }
                }
                { int t = MulCosDup(((o->d8c >> 4) + 0x40) & 0xff, 0x19a); o->d30 = o->h->p.whole + t; }
                o->d34 = o->y.p.whole + MulNegSin(((o->d8c >> 4) + 0x40) & 0xff, 0x19a);
                o->d38 = PLAYER_D[0]->p.whole;
            }
            if ((*(Fix16 **)&PLAYER.obj.h)->p.whole < 0x53c) o->step++;
            break;
        case 2:
            if (cullObjectToDrawListMargin(o, 0x24)) o->step = 0;
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
#else
#include "player.h"
#include "TOBJ.H"

extern Fix16 *PLAYER_D[];
extern int cullObjectToDrawListMargin(TObj *, int);
extern void playSFX(int);
extern short MulCosDup(int, int);
extern short MulNegSin(int, int);
extern void ObjFreeDup(TObj *);

/* Handler of a branch that bends when the player hangs from it. */
void updateBendingBranch(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 10;
        o->box2 = 10;
        o->box1 = 0x14;
        o->box3 = 0x14;
        break;
    case 1:
        switch (o->step) {
        case 0:
            o->step++;
            o->wb4 = 0;
            o->d8c = 0;
            o->b69 = 0;
        case 1:
            if (cullObjectToDrawListMargin(o, 0x60)) {
                if (o->b69) {
                    if ((unsigned short)o->wb4 == 0) playSFX(0x4b);
                    if (o->d8c >= -0x6f) {
                        o->d8c -= (unsigned short)o->wb4 >> 8;
                        o->wb4 += 0x10;
                    }
                }
                { int t = MulCosDup(((o->d8c >> 4) + 0x40) & 0xff, 0x19a) + 0x10; o->d30 = o->h->p.whole + t; }
                o->d34 = o->y.p.whole + MulNegSin(((o->d8c >> 4) + 0x40) & 0xff, 0x19a);
                o->d38 = PLAYER_D[0]->p.whole;
            }
            if ((*(Fix16 **)&PLAYER.obj.h)->p.whole < 0x53c) o->step++;
            break;
        case 2:
            if (cullObjectToDrawListMargin(o, 0x24)) o->step = 0;
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
#endif
