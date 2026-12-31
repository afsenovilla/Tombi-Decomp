// FUNC 8011b6e0 272 X000
// MATCHING 8011b6e0 272
#include "TOBJ.H"
extern unsigned char DAT_8009d005;
extern unsigned char DAT_8009c93f;
extern unsigned char DAT_8009c93e;
extern short PLAYER_H_WHOLE, SCREEN_ORIGIN_X, PLAYER_Y_WHOLE, DAT_1f80017a;
extern TObj *showMessageBox(int a, int b, int c, int d);
extern void FUN_800187e4(TObj *o); /* ObjFree */
extern void a00TutorialHintJumpMessage(TObj *o);

/* Handler of the hints that explain the controls in area 0. */
void updateA00TutorialHint(TObj *o)
{
    if (DAT_8009d005 == 1) {
        switch (o->step) {
        case 0:
            o->step++;
            if (PLAYER_H_WHOLE <= SCREEN_ORIGIN_X + 0xa0) o->a.p.whole = 0xf0;
            else o->a.p.whole = 0x50;
            if (PLAYER_Y_WHOLE <= DAT_1f80017a - 0x78) o->y.p.whole = 0xd8;
            else o->y.p.whole = 0x78;
            o->d90 = (int)showMessageBox(9, 0, o->a.p.whole, o->y.p.whole);
            break;
        case 1:
            if (((TObj *)o->d90)->b04 == 2) {
                ((TObj *)o->d90)->b04 = 3;
                DAT_8009c93f = 0;
                DAT_8009c93e = 0;
                FUN_800187e4(o);
            }
        }
    } else {
        a00TutorialHintJumpMessage(o);
    }
}
