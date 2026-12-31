// FUNC 8011b5dc 260 X000
// MATCHING 8011b5dc 260
#include "TOBJ.H"
extern short PLAYER_H_WHOLE, SCREEN_ORIGIN_X, PLAYER_Y_WHOLE, DAT_1f80017a;
extern short A00_TUTORIAL_JUMP_MESSAGE_IDS[];
extern short BUTTON_CONFIG_INDEX;
extern char DAT_8009c93f, DAT_8009c93e;
extern int showMessageBox(int, int, int, int);
extern void FUN_800187e4(TObj *); /* ObjFree */

/* Shows the hint that explains the jump button, by the current button settings. */
void a00TutorialHintJumpMessage(TObj *o)
{
    unsigned char t = o->step;
    switch (t) {
    case 0:
        o->step = t + 1;
        if (SCREEN_ORIGIN_X + 0xa0 >= PLAYER_H_WHOLE)
            o->a.p.whole = 0xf0;
        else
            o->a.p.whole = 0x50;
        if (DAT_1f80017a - 0x78 >= PLAYER_Y_WHOLE)
            o->y.p.whole = 0xd8;
        else
            o->y.p.whole = 0x78;
        o->d90 = showMessageBox(9, A00_TUTORIAL_JUMP_MESSAGE_IDS[BUTTON_CONFIG_INDEX], o->a.p.whole, o->y.p.whole);
        break;
    case 1:
        if (((char *)o->d90)[4] == 2) {
            ((char *)o->d90)[4] = 3;
            DAT_8009c93f = 0;
            DAT_8009c93e = 0;
            FUN_800187e4(o);
        }
        break;
    }
}
