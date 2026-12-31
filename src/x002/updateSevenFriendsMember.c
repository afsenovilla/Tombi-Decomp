// FUNC 80119330 380 X002
// MATCHING 80119330 380
#include "gcd.h"
#include "TOBJ.H"

extern int DAT_1f8002d0[];
extern char D_8011FC40[];
extern char D_8011FC48[];
extern char D_8011FC50[];
extern char D_8011FC58[];
extern char D_8011FC60[];
extern char D_8011FC68[];
extern char D_8011FC70[];
static void *D_8011FB7C[7] = {
    D_8011FC40, D_8011FC48, D_8011FC50, D_8011FC58,
    D_8011FC60, D_8011FC68, D_8011FC70,
};
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void stepSevenFriendsMember(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of one of the seven friends in the gate room. */
void updateSevenFriendsMember(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (GCD.bce41 != 0) {
            o->b04 = 2;
            break;
        }
        o->w1e = 7;
        o->b0d = 0;
        o->d3c = DAT_1f8002d0[0];
        o->anim = D_8011FB7C[o->subtype];
        FUN_8001fe6c(o);
        if (o->subtype >= 4)
            o->animFrame = 1;
        switch (o->subtype) {
        case 0:
            o->timer = 120;
            break;
        case 1:
            o->timer = 180;
            break;
        case 2:
            o->timer = 60;
            break;
        case 3:
            o->timer = 240;
            break;
        case 4:
            o->timer = 30;
            break;
        case 5:
            o->timer = 0;
            break;
        case 6:
            o->timer = 150;
            break;
        }
        o->b04++;
        break;
    case 1:
        FUN_800202b4(o);
        stepSevenFriendsMember(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
