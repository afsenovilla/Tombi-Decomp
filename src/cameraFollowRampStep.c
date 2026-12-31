// FUNC 80028be0 948 MAIN0
// MATCHING 80028be0 948
// VERSION SLPM_80165 slpm80165 80028AD8 944
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80028BE0 (cameraFollowRampStep.c): player state switches end at 11 (PAL 12).
#include "gvars.h"
#include "TOBJ.H"
typedef struct { char p[0x24]; int d24; char q[0x70 - 0x28]; signed char b70, b71, b72, b73; } S;
extern TObj PLAYER;

/* Handles one stage of the camera's speed ramp. Returns 1 when the stage has ended. */
static __inline__ int approach(S *o)
{
    switch (o->b71) {
    case 0:
        if ((o->b73 << 8) < o->d24) {
            o->d24 -= 0x80;
            return 0;
        }
        return 1;
    case 1:
        if (o->d24 >= (o->b73 << 8)) return 1;
        o->d24 += 0x80;
        return 0;
    }
    return 0;
}

/* Lowers a value towards zero step by step. */
static __inline__ int decel(S *o)
{
    int v = o->d24;
    if (v != 0) {
        if (v > 0) v -= 0x80;
        else v += 0x80;
        o->d24 = v;
        return 0;
    }
    o->b71 = 0;
    o->b72 = 0;
    o->b73 = 0;
    return 1;
}

/* Speeds the camera up in the direction the player faces and slows it down afterwards. */
void cameraFollowRampStep(S *o)
{
    TObj *p;
    if (GVARS.b3f) {
        if (o->d24 != 0) {
            if (o->d24 > 0) o->d24 -= 0x80;
            else o->d24 += 0x80;
        } else {
            o->b71 = 0;
            o->b72 = 0;
            o->b73 = 0;
        }
        return;
    }
    p = &PLAYER;
    switch (o->b70) {
    case 0:
        if (p->ba4) {
            o->b70 = 5;
            if (p->animFrame & 1) {
                o->b71 = 0;
                o->b73 = -10;
            } else {
                o->b71 = 1;
                o->b73 = 10;
            }
            break;
        }
        switch (p->b9e) {
        case 0: case 1: case 4: case 7: case 10: case 11:
            break;
        case 2: case 3: case 5: case 6: case 8: case 9:
            o->b70 = 1;
            if (p->animFrame & 1) {
                o->b71 = 1;
                o->b73 = 10;
            } else {
                o->b71 = 0;
                o->b73 = -10;
            }
            break;
        }
        break;
    case 1:
        if ((p->animFrame & 1) != o->b71) {
            o->b71 = p->animFrame & 1;
            o->b73 = -o->b73;
        }
        if (approach(o)) o->b70 = 2;
    case 2:
        switch (p->b9e) {
        case 0: case 1: case 4: case 7: case 10: case 11:
            o->b70 = 3;
            o->b71 = 0;
            break;
        case 2: case 3: case 5: case 6: case 8: case 9:
            if ((p->animFrame & 1) != o->b71) {
                o->b70 = 1;
                o->b71 = p->animFrame & 1;
                o->b73 = -o->b73;
            }
            break;
        }
        break;
    case 3:
        if (decel(o)) o->b70 = 0;
        break;
    case 4:
        if (approach(o)) o->b70 = 0;
        break;
    case 5:
        if (approach(o)) o->b70++;
    case 6:
        if (!p->ba4) o->b70++;
        break;
    case 7:
        if (decel(o)) o->b70 = 0;
        break;
    }
}
#else
#include "gvars.h"
#include "TOBJ.H"
typedef struct { char p[0x24]; int d24; char q[0x70 - 0x28]; signed char b70, b71, b72, b73; } S;
extern TObj PLAYER;

/* Handles one stage of the camera's speed ramp. Returns 1 when the stage has ended. */
static __inline__ int approach(S *o)
{
    switch (o->b71) {
    case 0:
        if ((o->b73 << 8) < o->d24) {
            o->d24 -= 0x80;
            return 0;
        }
        return 1;
    case 1:
        if (o->d24 >= (o->b73 << 8)) return 1;
        o->d24 += 0x80;
        return 0;
    }
    return 0;
}

/* Lowers a value towards zero step by step. */
static __inline__ int decel(S *o)
{
    int v = o->d24;
    if (v != 0) {
        if (v > 0) v -= 0x80;
        else v += 0x80;
        o->d24 = v;
        return 0;
    }
    o->b71 = 0;
    o->b72 = 0;
    o->b73 = 0;
    return 1;
}

/* Speeds the camera up in the direction the player faces and slows it down afterwards. */
void cameraFollowRampStep(S *o)
{
    TObj *p;
    if (GVARS.b3f) {
        if (o->d24 != 0) {
            if (o->d24 > 0) o->d24 -= 0x80;
            else o->d24 += 0x80;
        } else {
            o->b71 = 0;
            o->b72 = 0;
            o->b73 = 0;
        }
        return;
    }
    p = &PLAYER;
    switch (o->b70) {
    case 0:
        if (p->ba4) {
            o->b70 = 5;
            if (p->animFrame & 1) {
                o->b71 = 0;
                o->b73 = -10;
            } else {
                o->b71 = 1;
                o->b73 = 10;
            }
            break;
        }
        switch (p->b9e) {
        case 2: case 3: case 5: case 6: case 8: case 9:
            o->b70 = 1;
            if (p->animFrame & 1) {
                o->b71 = 1;
                o->b73 = 10;
            } else {
                o->b71 = 0;
                o->b73 = -10;
            }
            break;
        }
        break;
    case 1:
        if ((p->animFrame & 1) != o->b71) {
            o->b71 = p->animFrame & 1;
            o->b73 = -o->b73;
        }
        if (approach(o)) o->b70 = 2;
    case 2:
        switch (p->b9e) {
        case 0: case 1: case 4: case 7: case 10: case 11: case 12:
            o->b70 = 3;
            o->b71 = 0;
            break;
        case 2: case 3: case 5: case 6: case 8: case 9:
            if ((p->animFrame & 1) != o->b71) {
                o->b70 = 1;
                o->b71 = p->animFrame & 1;
                o->b73 = -o->b73;
            }
            break;
        }
        break;
    case 3:
        if (decel(o)) o->b70 = 0;
        break;
    case 4:
        if (approach(o)) o->b70 = 0;
        break;
    case 5:
        if (approach(o)) o->b70++;
    case 6:
        if (!p->ba4) o->b70++;
        break;
    case 7:
        if (decel(o)) o->b70 = 0;
        break;
    }
}
#endif
