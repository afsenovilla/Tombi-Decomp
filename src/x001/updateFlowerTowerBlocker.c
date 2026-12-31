// FUNC 8011c158 284 X001
// MATCHING 8011c158 284
// VERSION SLPS_01144 x01 8011B0E4 284
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x001 8011C158 (x001/updateFlowerTowerBlocker.c): 146 -> 92.
#include "gcd.h"
#include "TOBJ.H"

extern unsigned short FLOWER_TOWER_BLOCKER_BOX[], D_8013C486[], D_8013C488[], D_8013C48A[];
extern void cullObjectToDrawList(TObj *, int);
extern void ObjFreeDup(TObj *);

/* Handler of the object that blocks the flower tower until the tower grows. */
void updateFlowerTowerBlocker(TObj *o)
{

    switch (o->b04) {
    case 0:
        o->box0 = -FLOWER_TOWER_BLOCKER_BOX[0];
        o->box1 = o->box0 + D_8013C486[0];
        o->box2 = -D_8013C488[0];
        o->box3 = o->box2 + D_8013C48A[0];
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        if (((unsigned char*)&GCD.bce48)[0] != 0) {
            o->b04 = 3;
        } else {
            o->b04 = 1;
        }
        break;
    case 1:
        if (GCD.bd081 >= 4) {
            o->b04 = 3;
        } else {
            cullObjectToDrawList(o, 0x5c);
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
#include "gcd.h"
#include "TOBJ.H"

extern unsigned short FLOWER_TOWER_BLOCKER_BOX[], D_8013C486[], D_8013C488[], D_8013C48A[];
extern void cullObjectToDrawList(TObj *, int);
extern void ObjFreeDup(TObj *);

/* Handler of the object that blocks the flower tower until the tower grows. */
void updateFlowerTowerBlocker(TObj *o)
{

    switch (o->b04) {
    case 0:
        o->box0 = -FLOWER_TOWER_BLOCKER_BOX[0];
        o->box1 = o->box0 + D_8013C486[0];
        o->box2 = -D_8013C488[0];
        o->box3 = o->box2 + D_8013C48A[0];
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        if (((unsigned char*)&GCD.bce48)[0] != 0) {
            o->b04 = 3;
        } else {
            o->b04 = 1;
        }
        break;
    case 1:
        if (GCD.bd081 >= 4) {
            o->b04 = 3;
        } else {
            cullObjectToDrawList(o, 0x92);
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
