// FUNC 801328b4 764 X000
// MATCHING 801328b4 764
// VERSION SLPM_80165 x00 801284CC 756
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 801328B4 (updateA00WoodenBranch.c): inline GetClut.
#include "spad.h"
#include "TOBJ.H"

typedef struct { unsigned char b[8]; } V801328B4;

extern V801328B4 A00_WOODEN_BRANCH_PARAMS[][4];
extern void *D_8013B24C[];
extern void (*A00_WOODEN_BRANCH_HANDLERS[])(TObj *);
extern unsigned short GetClut(int, int);
extern int ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern void freeObjectLayer2(TObj *);

#define COPY() \
    ((V801328B4 *)&o->wb4)[0] = A00_WOODEN_BRANCH_PARAMS[o->b0c][0]; \
    ((V801328B4 *)&o->wb4)[1] = A00_WOODEN_BRANCH_PARAMS[o->b0c][1]; \
    ((V801328B4 *)&o->wb4)[2] = A00_WOODEN_BRANCH_PARAMS[o->b0c][2]; \
    ((V801328B4 *)&o->wb4)[3] = A00_WOODEN_BRANCH_PARAMS[o->b0c][3];

/* Handler of a wooden branch with leaves in area 0. */
void updateA00WoodenBranch(TObj *o)
{
    V801328B4 *t;

    switch (o->b04) {
    case 0:
        o->box0 = 0x20;
        o->box1 = 0x40;
        o->box2 = 8;
        o->box3 = 0x10;
        o->active = 1;
        if (o->b0c == 0)
            o->active = 2;
        o->w1e = 0xf;
        o->b0d = 1;
        o->w08 = ((0x1e6) << 6) | ((0x90) >> 4);
        o->anim = D_8013B24C[o->b0c];
        o->d3c = ((int*)&SPAD.i2d4)[0];
        t = A00_WOODEN_BRANCH_PARAMS[o->b0c];
        o->b04++;
        o->b69 = 0;
        o->b6b = 0;
        o->step = 0;
        ((V801328B4 *)&o->wb4)[0] = t[0];
        ((V801328B4 *)&o->wb4)[1] = A00_WOODEN_BRANCH_PARAMS[o->b0c][1];
        ((V801328B4 *)&o->wb4)[2] = A00_WOODEN_BRANCH_PARAMS[o->b0c][2];
        ((V801328B4 *)&o->wb4)[3] = A00_WOODEN_BRANCH_PARAMS[o->b0c][3];
        AnimLoadDuration(o);
        break;
    case 1:
        if (ObjCullRegister(o)) {
            A00_WOODEN_BRANCH_HANDLERS[o->subtype](o);
        } else if (o->step) {
            COPY();
            o->step = 0;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "spad.h"
#include "TOBJ.H"

typedef struct { unsigned char b[8]; } V801328B4;

extern V801328B4 A00_WOODEN_BRANCH_PARAMS[][4];
extern char D_8013BD78[];
extern char D_8013BD80[];
extern char D_8013BD88[];
extern char D_8013BD90[];
extern char D_8013BD98[];
extern char D_8013BDA0[];
extern char D_8013BDA8[];
extern char D_8013BDB0[];
static void *D_8013B24C[8] = {
    D_8013BD78, D_8013BD80, D_8013BD88, D_8013BD90,
    D_8013BD98, D_8013BDA0, D_8013BDA8, D_8013BDB0,
};
extern void (*A00_WOODEN_BRANCH_HANDLERS[])(TObj *);
extern unsigned short GetClut(int, int);
extern int ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern void freeObjectLayer2(TObj *);

#define COPY() \
    ((V801328B4 *)&o->wb4)[0] = A00_WOODEN_BRANCH_PARAMS[o->b0c][0]; \
    ((V801328B4 *)&o->wb4)[1] = A00_WOODEN_BRANCH_PARAMS[o->b0c][1]; \
    ((V801328B4 *)&o->wb4)[2] = A00_WOODEN_BRANCH_PARAMS[o->b0c][2]; \
    ((V801328B4 *)&o->wb4)[3] = A00_WOODEN_BRANCH_PARAMS[o->b0c][3];

/* Handler of a wooden branch with leaves in area 0. */
void updateA00WoodenBranch(TObj *o)
{
    V801328B4 *t;

    switch (o->b04) {
    case 0:
        o->box0 = 0x20;
        o->box1 = 0x40;
        o->box2 = 8;
        o->box3 = 0x10;
        o->active = 1;
        if (o->b0c == 0)
            o->active = 2;
        o->w1e = 0xf;
        o->b0d = 1;
        o->w08 = GetClut(0x90, 0x1e6);
        o->anim = D_8013B24C[o->b0c];
        o->d3c = ((int*)&SPAD.i2d4)[0];
        t = A00_WOODEN_BRANCH_PARAMS[o->b0c];
        o->b04++;
        o->b69 = 0;
        o->b6b = 0;
        o->step = 0;
        ((V801328B4 *)&o->wb4)[0] = t[0];
        ((V801328B4 *)&o->wb4)[1] = A00_WOODEN_BRANCH_PARAMS[o->b0c][1];
        ((V801328B4 *)&o->wb4)[2] = A00_WOODEN_BRANCH_PARAMS[o->b0c][2];
        ((V801328B4 *)&o->wb4)[3] = A00_WOODEN_BRANCH_PARAMS[o->b0c][3];
        AnimLoadDuration(o);
        break;
    case 1:
        if (ObjCullRegister(o)) {
            A00_WOODEN_BRANCH_HANDLERS[o->subtype](o);
        } else if (o->step) {
            COPY();
            o->step = 0;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
