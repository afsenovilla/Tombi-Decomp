// FUNC 8011f608 404 X000
// MATCHING 8011f608 404
#include "TOBJ.H"
extern void cullObjectToDrawList(TObj *, int);
extern void FUN_80018838(TObj *); /* ObjFreeDup */
extern unsigned char PLAYER_SUBSTATE;
extern unsigned char PLAYER_DRAW_DEPTH[];
extern short *PLAYER_D[];

/* Handler of the model shown in the scene of a00Variant0EventScene. */
void updateA00L4Type17(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (o->subtype == 0) {
            o->box0 = 0x58;
            o->box1 = 0x60;
            o->box2 = 4;
            o->box3 = 8;
            o->b0a = 0x11;
            o->b0f = PLAYER_DRAW_DEPTH[0] + 1;
            o->d84 = 0;
            o->d88 = 0;
            o->d8c = 0;
            o->d->p.whole = PLAYER_D[0][1];
            o->b04++;
        }
        break;
    case 1:
        cullObjectToDrawList(o, 0x5a);
        switch (o->step) {
        case 0:
            if (PLAYER_SUBSTATE == 5) {
                o->timer = 0x80;
                o->step++;
            }
            break;
        case 1:
            o->d8c += 0x20;
            o->y.p.whole += 2;
            if (--o->timer == 0) {
                o->b04 = 2;
                o->step = 0;
            }
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        FUN_80018838(o);
        break;
    }
}
