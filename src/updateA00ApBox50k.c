// FUNC 80121870 492 X000
// MATCHING 80121870 492
#include "TOBJ.H"
extern unsigned int GAME_PLAYER_AP;
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void a00ApBox50kShowRequiredAp(TObj *);
extern void setEventStarted(int, int, int);
extern int setEventComplete(int, int);
extern void a00ApBox50kHideDigits(TObj *);
extern void a00ApBox50kSparkle(TObj *);
extern void a00ApBox50kReward(TObj *);
extern void FUN_80018838(TObj *); /* ObjFreeDup */

/* Handler of the 50,000 AP box of area 0: shows the points needed, opens and gives its prizes. */
void updateA00ApBox50k(TObj *o)
{
    unsigned char s = o->b04;
    switch (s) {
    case 0:
        o->b04 = s + 1;
        o->b0a = 0x13;
        *(int *)((char *)o + 0x84) = 0;
        *(int *)((char *)o + 0x88) = 0;
        o->d8c = 0;
        o->timer = 0;
        o->w22 = 0;
        *(short *)((char *)o + 0x74) = 0xa00;
        *(short *)((char *)o + 0x76) = 0xa00;
        *(short *)((char *)o + 0x78) = 0xa00;
        o->b69 = 0;
        if (o->b0c == 0) {
            o->box0 = 12;
            o->box1 = 24;
            o->box2 = 12;
            o->box3 = 24;
        } else {
            o->active = 2;
        }
        break;
    case 1:
        FUN_800202b4(o);
        if (o->b0c == 0) {
            a00ApBox50kShowRequiredAp(o);
            switch (o->step) {
            case 0:
                if (o->b69 == 1)
                    o->step++;
                break;
            case 1:
                if (GAME_PLAYER_AP <= 0xc34f) {
                    setEventStarted(0x10, 0, 0);
                    o->step--;
                } else {
                    setEventComplete(0x10, 0);
                    o->b04 = 2;
                    o->step = 0;
                    if (o->b0c == 0)
                        a00ApBox50kHideDigits(o);
                }
                break;
            }
            o->b69 = 0;
        } else {
            a00ApBox50kSparkle(o);
            o->b04 = ((TObj *)o->d90)->b04;
        }
        break;
    case 2:
        FUN_800202b4(o);
        if (o->b0c != 0)
            a00ApBox50kSparkle(o);
        a00ApBox50kReward(o);
        break;
    case 3:
        FUN_80018838(o);
        break;
    }
}
