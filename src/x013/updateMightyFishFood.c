// FUNC 80116cdc 772 X013
// MATCHING 80116cdc 772
// VERSION SLPS_01144 x13 80115FD8 772
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern unsigned short GAME[];
extern void *D_8013B0D8;
extern void *D_80134D84;
extern void *D_80131CE0;
extern unsigned char D_800B146C[], D_800B1474[], D_800B1470[];
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void setEventComplete(int, int);
extern void freeObjectLayer5(TObj *);

/* Handler of the fish food after it is used: floats in the water and completes its event. */
void updateMightyFishFood(TObj *o)
{
    int v;
    int k;

    switch (o->b04) {
    case 0:
        switch (o->subtype) {
        case 0:
            if (((unsigned char*)&GVARS.useItemPending)[0] != 0) {
                if ((v = GVARS.useItemId) == 0x7e) {
                    ((unsigned char*)&GVARS.useItemPending)[0] = 0;
                    v = 8;
                    o->box0 = v;
                    o->box1 = 0x10;
                    o->box2 = v;
                    o->box3 = 0x10;
                    o->active = 1;
                    o->b69 = 0;
                    o->b0a = 0;
                    switch (GAME[0]) {
                    case 0:
                        o->b0d = 1;
                        o->w1e = 6;
                        o->w08 = 0x7c0f;
                        o->anim = D_8013B0D8;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    case 4:
                        o->b0d = 1;
                        o->w1e = 9;
                        o->w08 = 0x7a0e;
                        o->anim = D_80134D84;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    case 10:
                        o->b0d = 1;
                        o->w1e = 0xc;
                        o->w08 = 0x7acc;
                        o->anim = D_80131CE0;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    }
                    AnimLoadDuration(o);
                    o->b04++;
                }
            } else {
                o->active = 2;
            }
            break;
        case 1:
            v = 8;
            o->box0 = v;
            o->box2 = v;
            o->active = 1;
            o->b69 = 0;
            o->b0a = 0;
            o->box1 = 0x10;
            o->b0d = 1;
            o->box3 = 0x10;
            o->w1e = 6;
            o->w08 = 0x7c0f;
            o->anim = D_8013B0D8;
            o->d3c = ((int*)&SPAD.i2d4)[0];
            AnimLoadDuration(o);
            break;
        }
        break;
    case 1:
        if (ObjCullRegister(o))
            AnimAdvance(o);
        break;
    case 2:
        if (o->subtype == 0) {
            setEventComplete(0x77, 0);
            switch (GAME[0]) {
            case 0:
                k = 0;
                break;
            case 10:
                k = 2;
                break;
            case 4:
            case 12:
                k = 1;
                break;
            }
            ((unsigned char*)&GCD.bcd98)[k] = 9;
            ((unsigned char*)&GCD.bcd9c)[k] = 0x3c;
            D_800B1474[k] = 1;
            D_800B146C[k] = 0;
            D_800B1470[k] = 0x1e;
            o->b04++;
        }
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern unsigned short GAME[];
extern void *D_8013B0D8;
extern void *D_80134D84;
extern void *D_80131CE0;
extern unsigned char D_800B146C[], D_800B1474[], D_800B1470[];
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void setEventComplete(int, int);
extern void freeObjectLayer5(TObj *);

/* Handler of the fish food after it is used: floats in the water and completes its event. */
void updateMightyFishFood(TObj *o)
{
    int v;
    int k;

    switch (o->b04) {
    case 0:
        switch (o->subtype) {
        case 0:
            if (((unsigned char*)&GVARS.useItemPending)[0] != 0) {
                if ((v = GVARS.useItemId) == 0x7e) {
                    ((unsigned char*)&GVARS.useItemPending)[0] = 0;
                    v = 8;
                    o->box0 = v;
                    o->box1 = 0x10;
                    o->box2 = v;
                    o->box3 = 0x10;
                    o->active = 1;
                    o->b69 = 0;
                    o->b0a = 0;
                    switch (GAME[0]) {
                    case 0:
                        o->b0d = 1;
                        o->w1e = 6;
                        o->w08 = 0x7c0f;
                        o->anim = D_8013B0D8;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    case 4:
                        o->b0d = 1;
                        o->w1e = 9;
                        o->w08 = 0x7a0e;
                        o->anim = D_80134D84;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    case 10:
                        o->b0d = 1;
                        o->w1e = 0xc;
                        o->w08 = 0x7acc;
                        o->anim = D_80131CE0;
                        o->d3c = ((int*)&SPAD.i2d4)[0];
                        break;
                    }
                    AnimLoadDuration(o);
                    o->b04++;
                }
            } else {
                o->active = 2;
            }
            break;
        case 1:
            v = 8;
            o->box0 = v;
            o->box2 = v;
            o->active = 1;
            o->b69 = 0;
            o->b0a = 0;
            o->box1 = 0x10;
            o->b0d = 1;
            o->box3 = 0x10;
            o->w1e = 6;
            o->w08 = 0x7c0f;
            o->anim = D_8013B0D8;
            o->d3c = ((int*)&SPAD.i2d4)[0];
            AnimLoadDuration(o);
            break;
        }
        break;
    case 1:
        if (ObjCullRegister(o))
            AnimAdvance(o);
        break;
    case 2:
        if (o->subtype == 0) {
            setEventComplete(0x77, 0);
            switch (GAME[0]) {
            case 0:
                k = 0;
                break;
            case 10:
                k = 2;
                break;
            case 4:
            case 12:
                k = 1;
                break;
            }
            ((unsigned char*)&GCD.bcd98)[k] = 9;
            ((unsigned char*)&GCD.bcd9c)[k] = 0x3c;
            D_800B146C[k] = 0x3c;
            D_800B1474[k] = 1;
            D_800B1470[k] = 0x1e;
            o->b04++;
        }
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#endif
