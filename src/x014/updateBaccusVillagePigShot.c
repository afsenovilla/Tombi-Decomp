// FUNC 801215b0 444 X014
// MATCHING 801215b0 444
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"

extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void baccusVillagePigShotFall(TObj *);
extern void baccusVillagePigShotPieceStep(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the shots of the Evil Pig of Baccus Village and their pieces. */
void updateBaccusVillagePigShot(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (o->subtype == 0) {
            int *pp = &SPAD.i334;
            int *q = (int *)*pp;
            q += 1;
            if (GAME.selectedSection == 7) o->da0 = *pp + q[2];
            else o->da0 = *pp + q[1];
            o->ba4 = 1;
            o->box0 = 0x1c;
            o->box1 = 0x38;
            o->box2 = 0x1c;
            o->box3 = 0x38;
        } else {
            int *pp = &SPAD.i334;
            int *q = (int *)*pp;
            q += 1;
            if (GAME.selectedSection == 7) o->da0 = *pp + q[1];
            else o->da0 = *pp + q[0];
            o->ba4 = 1;
            o->box0 = 6;
            o->box1 = 0xc;
            o->box2 = 6;
            o->box3 = 0xc;
        }
        o->b0a = 0x11;
        o->b0f = 0;
        o->b0c = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->b04++;
        break;
    case 1:
        if (GVARS.b42 == 1) {
            FUN_800202b4(o);
        } else if (o->subtype == 0) {
            FUN_800202b4(o);
            baccusVillagePigShotFall(o);
        } else {
            baccusVillagePigShotPieceStep(o);
        }
        break;
    case 2:
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
