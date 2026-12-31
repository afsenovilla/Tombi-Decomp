// FUNC 801198f0 3660 X006
// MATCHING 801198f0 3660
// VERSION SLPS_01144 x06 80118AD8 3644
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gvars.h"
/* Real start 801198F0 (3660 B) covers csv pieces 8011A0B4 and 8011A448. Case 2 clamp written as `if (r <= d) y += r - d` (leaves the game's dead copy of y). */
#include "TOBJ.H"
#include "gamestate.h"

typedef struct {
    short a;     /* 0xb4 */
    short b;     /* 0xb6 */
    short ang;   /* 0xb8 */
    short ba;    /* 0xba */
    int rad;     /* 0xbc */
    int div;     /* 0xc0 */
    int c4;      /* 0xc4 */
    short c8;    /* 0xc8 */
    short ca;    /* 0xca */
    short cc;    /* 0xcc */
    short ce;    /* 0xce */
    short d0;    /* 0xd0 */
    short d2;    /* 0xd2 */
} Sub;
typedef struct { short x, y, z, w; } E;

#include "camera.h"
extern short D_800A457E;
extern volatile unsigned short PAD_PRESSED[];
extern char D_8011FEA0[], MOTOCROSS_COURSE_PATH[];
extern E MOTOCROSS_COURSE_PATH_E[];
extern unsigned short D_8011F3E8[];
extern void *D_801229A8[], *D_801229CC[], *D_801229E0[];
extern short VIEW_CAMERA_X[];
extern int CAMERA_TARGET_Y_FIX;
extern short PLAYER_H_WHOLE[], PLAYER_Y_WHOLE[];
extern short D_8009CFE2;
extern int Rand(void);
extern int rsin(int);
extern int rcos(int);
extern void AnimLoadDuration(TObj *);
extern void startPadVibration(int, int, int, int);
extern void motocrossFindPathSegment(TObj *);
extern void motocrossAdvanceAlongPath(TObj *);
extern void motocrossBikeSetSpeed(TObj *);
extern void motocrossBikePickBump(TObj *);
extern void motocrossBikeJumpStepB(TObj *);
extern void motocrossBikeSlopeSpeed(TObj *);
extern void motocrossBikeJumpStepA(TObj *);

#define SUB(o) ((Sub *)((char *)(o) + 0xb4))

/* Changes the bike's state by the point of the jump. */
static __inline__ void upd(TObj *o, Sub *t)
{
    switch (SUB(o)->c8) {
    case 0:
        if (o->animTimer < 0x40) {
            if (o->animTimer >= 0x3e && (PAD_PRESSED[0] & 0x1000)) {
                *(char **)&o->wa8 = D_8011FEA0;
                SUB(o)->c8 = 2;
                o->animTimer -= 0x3e;
            }
        } else {
            SUB(o)->c8 = 1;
        }
        break;
    case 1:
        if ((unsigned short)(o->animTimer - 0x72) < 0x12) SUB(o)->cc = 1;
        else SUB(o)->cc = 0;
        break;
    case 2:
        if ((unsigned short)(o->animTimer - 0x35) < 0x19) SUB(o)->cc = 1;
        else SUB(o)->cc = 0;
        if (o->animTimer == 0x77) {
            *(char **)&o->wa8 = MOTOCROSS_COURSE_PATH;
            o->animTimer = 0xaa;
            t->c8 = 1;
        }
        break;
    }
}

/* Places the bike by the current point of its jump. */
static __inline__ void pos(TObj *o)
{
    Sub *s;
    E *e;
    int v;

    motocrossBikeSetSpeed(o);
    upd(o, SUB(o));
    motocrossAdvanceAlongPath(o);
    s = SUB(o);
    e = *(E **)&o->wa8;
    e += o->animTimer;
    o->d34 = (SUB(o)->div > 0 ? (o->d34 = SUB(o)->rad * o->w76 / SUB(o)->div) + e->y : e->y) - 0x20;
    o->d38 = (rsin(s->ang) * s->rad) >> 20;
    o->d30 = (rcos(s->ang) * s->rad) >> 20;
    o->a.p.whole = e->x + o->d30;
    o->b.p.whole = e->z + o->d38;
}

/* Turns an angle little by little to the target angle. Returns the new angle. */
static __inline__ int turn(int a, unsigned short target)
{
    unsigned short u = (target - a) & 0xfff;
    short d = u;
    short r;

    if (d == 0) return a & 0xfff;
    if (u < 0x800) {
        if (d >= 0x28) r = a + 0x28;
        else if (d >= 0x18) r = a + 0x18;
        else { r = a; r += u; }
    } else {
        if (d < 0xfd9) r = a - 0x28;
        else if (d < 0xfe9) r = a - 0x18;
        else { r = a; r += u; }
    }
    return r & 0xfff;
}

/* Turns the bike little by little to its target angle. */
static __inline__ void turn4(int *p, int target)
{
    int a = p[9];
    unsigned short u = (target - a) & 0xfff;
    short d = u;

    if (d != 0) {
        if (u < 0x800) {
            if (d < 4) p[9] = a + d;
            else p[9] = a + 4;
        } else {
            if (d < 0xffd) p[9] = a - 4;
            else p[9] = a + d;
        }
        p[9] &= 0xfff;
    }
    p[9] &= 0xfff;
}

/* Rides the bike: speed, side movement, bumps, jumps, falls and camera. */
void func_80118AD8(TObj *o)
{
    CameraScroll *g = &CAMERA_SCROLL;
    TObj *p = (*(TObj **)&GVARS.p50);
    Sub *t = SUB(o);
    E *e;
    unsigned short y;
    short lim;
    int r;
    int a;
    unsigned short u;
    short d;


    switch (o->step) {
    case 0:
        o->b9c = 0;
        o->state = 0;
        o->step++;
        SPAD.se6 = -0x1e;
        (*(short*)((char*)&SPAD.ie0 + 2)) = 0x50;
        g->rotX = 0x80;
        g->rotYOffset = -0xf00;
        SPAD.sea = -0x2a8;
        o->b69 = 1;
        t->b = 0;
        t->a = 0;
        t->rad = 0;
        t->c4 = 0;
        t->c8 = 0;
        o->animTimer = 0;
        o->velH = 0;
        *(char **)&o->wa8 = MOTOCROSS_COURSE_PATH;
        o->a.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].x;
        o->y.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].y - 0x20;
        o->b.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].z;
        PLAYER_H_WHOLE[0] = o->a.p.whole;
        PLAYER_Y_WHOLE[0] = o->y.p.whole;
        (*(short*)((char*)&SPAD.i170 + 2)) = o->b.p.whole;
        GAME.selectedPlane = 0;
        motocrossFindPathSegment(o);
        t->d0 = 0x80;
        t->ce = 0x1e;
        t->d2 = 0;
        t->cc = 0;
        t->ca = 0;
        D_8009CFE2 = 0;
        t->c4 += t->div;
        ((unsigned char*)&GVARS.playerLanded)[0] = 1;
        p->anim = D_801229A8[0];
        AnimLoadDuration(p);
        o->w7a = 0;
        break;
    case 1:
        pos(o);
        motocrossBikePickBump(o);
        if (o->b69) {
            if (GVARS.b3e == 0 && t->cc == 0 && (SPAD.s1fc & SPAD.s3c6)) {
                short vv = -0x300;
                p->anim = D_801229CC[0];
                AnimLoadDuration(p);
                o->b69 = 0;
                o->velV = vv;
                o->step++;
                o->velV = vv - (t->b >> 1);
                o->b9c = 1;
            }
            o->velX = t->b >> 1;
        } else {
            o->velX -= 0x10;
            if (o->velX < 0) {
                o->velX = 0;
            } else if (o->velV > 0x200) {
                o->step = 3;
                o->b9c = 2;
                p->anim = D_801229E0[0];
                AnimLoadDuration(p);
            }
        }
        break;
    case 2:
        pos(o);
        o->velX -= 0x10;
        if (o->velX < 0) o->velX = 0;
        o->velV += 0x40;
        if (o->velV > 0) {
            o->velV = 0;
            o->b9c = 2;
            o->step++;
        }
        o->y.raw += o->velV << 8;
        d = o->y.p.whole;
        r = o->d34;
        if (r <= d) o->y.p.whole += r - d;
        break;
    case 3:
        pos(o);
        o->velX -= 0x10;
        if (o->velX < 0) o->velX = 0;
        o->velV += 0x40;
        if (o->velV > 0x800) o->velV = 0x800;
        o->y.raw += o->velV << 8;
        y = o->y.p.whole;
        switch (o->w7a & 3) {
        case 0:
            o->w74 = 0;
            break;
        case 1:
            o->w74 = Rand() & 3;
            if (SUB(o)->b == 0) o->w74 = 2;
            break;
        case 2:
            o->w74 = (Rand() & 3) + 2;
            if (SUB(o)->b == 0) o->w74 = 4;
            break;
        case 3:
            o->w74 = 4;
            break;
        }
        lim = o->d34 + (unsigned short)o->w74;
        if ((short)lim <= (short)y) {
            r = 1;
            o->b69 = 1;
            o->y.p.whole += lim - y;
        } else {
            r = 0;
            o->b69 = 0;
        }
        if (r) {
            p->anim = D_801229A8[0];
            AnimLoadDuration(p);
            o->b9c = 0;
            motocrossBikeSlopeSpeed(o);
        }
        break;
    case 4:
        motocrossBikeJumpStepB(o);
        break;
    case 5:
        motocrossBikeJumpStepA(o);
        break;
    }
    if (t->ca != 0 && o->animTimer < 0xc1) {
        D_8009CFE2 = ++t->d2;
        if (t->d0 == 0 || t->d2 >= 0x2a31) {
            t->b -= 0xe;
            if (t->b < 0) {
                t->b = 0;
                ((unsigned char*)&GVARS.b3f)[0] = 1;
                GVARS.b42 = 1;
                o->b04 = 2;
                o->step = 0;
            }
        } else if (--t->ce == 0) {
            d = 0x500 - t->b;
            d = d < 0 ? 0 : d >> 8;
            t->ce = D_8011F3E8[d];
            if (--t->d0 <= 0) t->d0 = 0;
        }
    }
    o->velH += o->velX;
    if (VIEW_CAMERA_X[0] < D_800A457E) {
        CAMERA_TARGET_Y_FIX = o->y.raw;
        ((int*)&SPAD.iec)[0] = o->a.raw;
        SPAD.if4 = o->b.raw;
    }
    if (o->b69) o->d8c = turn(o->d8c, (unsigned short)t->ba);
    o->d88 = turn(o->d88, 0x1000 - (unsigned short)t->ang);
    if (o->animTimer < 0xc1) {
        (*(int*)&GVARS.p48) = t->c4 >> 8;
        turn4(g, (0x1000 - o->d88) & 0xfff);
    }
}
#else
#include "spad.h"
#include "gvars.h"
/* Real start 801198F0 (3660 B) covers csv pieces 8011A0B4 and 8011A448. Case 2 clamp written as `if (r <= d) y += r - d` (leaves the game's dead copy of y). */
#include "TOBJ.H"
#include "gamestate.h"

typedef struct {
    short a;     /* 0xb4 */
    short b;     /* 0xb6 */
    short ang;   /* 0xb8 */
    short ba;    /* 0xba */
    int rad;     /* 0xbc */
    int div;     /* 0xc0 */
    int c4;      /* 0xc4 */
    short c8;    /* 0xc8 */
    short ca;    /* 0xca */
    short cc;    /* 0xcc */
    short ce;    /* 0xce */
    short d0;    /* 0xd0 */
    short d2;    /* 0xd2 */
} Sub;
typedef struct { short x, y, z, w; } E;

#include "camera.h"
extern short D_800A457E;
extern volatile unsigned short PAD_PRESSED[];
extern char D_8011FEA0[], MOTOCROSS_COURSE_PATH[];
extern E MOTOCROSS_COURSE_PATH_E[];
extern unsigned short D_8011F3E8[];
extern void *D_801229A8[], *D_801229CC[], *D_801229E0[];
extern short VIEW_CAMERA_X[];
extern int CAMERA_TARGET_Y_FIX;
extern short PLAYER_H_WHOLE[], PLAYER_Y_WHOLE[];
extern short D_8009CFE2;
extern int Rand(void);
extern int rsin(int);
extern int rcos(int);
extern void AnimLoadDuration(TObj *);
extern void startPadVibration(int, int, int, int);
extern void motocrossFindPathSegment(TObj *);
extern void motocrossAdvanceAlongPath(TObj *);
extern void motocrossBikeSetSpeed(TObj *);
extern void motocrossBikePickBump(TObj *);
extern void motocrossBikeJumpStepB(TObj *);
extern void motocrossBikeSlopeSpeed(TObj *);
extern void motocrossBikeJumpStepA(TObj *);

#define SUB(o) ((Sub *)((char *)(o) + 0xb4))

/* Changes the bike's state by the point of the jump. */
static __inline__ void upd(TObj *o, Sub *t)
{
    switch (SUB(o)->c8) {
    case 0:
        if (o->animTimer < 0x40) {
            if (o->animTimer >= 0x3e && (PAD_PRESSED[0] & 0x10)) {
                *(char **)&o->wa8 = D_8011FEA0;
                SUB(o)->c8 = 2;
                o->animTimer -= 0x3e;
            }
        } else {
            SUB(o)->c8 = 1;
        }
        break;
    case 1:
        if ((unsigned short)(o->animTimer - 0x72) < 0x12) SUB(o)->cc = 1;
        else SUB(o)->cc = 0;
        break;
    case 2:
        if ((unsigned short)(o->animTimer - 0x35) < 0x19) SUB(o)->cc = 1;
        else SUB(o)->cc = 0;
        if (o->animTimer == 0x77) {
            *(char **)&o->wa8 = MOTOCROSS_COURSE_PATH;
            o->animTimer = 0xaa;
            t->c8 = 1;
        }
        break;
    }
}

/* Places the bike by the current point of its jump. */
static __inline__ void pos(TObj *o)
{
    Sub *s;
    E *e;
    int v;

    motocrossBikeSetSpeed(o);
    upd(o, SUB(o));
    motocrossAdvanceAlongPath(o);
    s = SUB(o);
    e = *(E **)&o->wa8;
    e += o->animTimer;
    o->d34 = (SUB(o)->div > 0 ? (o->d34 = SUB(o)->rad * o->w76 / SUB(o)->div) + e->y : e->y) - 0x20;
    o->d38 = (rsin(s->ang) * s->rad) >> 20;
    o->d30 = (rcos(s->ang) * s->rad) >> 20;
    o->a.p.whole = e->x + o->d30;
    o->b.p.whole = e->z + o->d38;
}

/* Turns an angle little by little to the target angle. Returns the new angle. */
static __inline__ int turn(int a, unsigned short target)
{
    unsigned short u = (target - a) & 0xfff;
    short d = u;
    short r;

    if (d == 0) return a & 0xfff;
    if (u < 0x800) {
        if (d >= 0x28) r = a + 0x28;
        else if (d >= 0x18) r = a + 0x18;
        else { r = a; r += u; }
    } else {
        if (d < 0xfd9) r = a - 0x28;
        else if (d < 0xfe9) r = a - 0x18;
        else { r = a; r += u; }
    }
    return r & 0xfff;
}

/* Turns the bike little by little to its target angle. */
static __inline__ void turn4(int *p, int target)
{
    int a = p[9];
    unsigned short u = (target - a) & 0xfff;
    short d = u;

    if (d != 0) {
        if (u < 0x800) {
            if (d < 4) p[9] = a + d;
            else p[9] = a + 4;
        } else {
            if (d < 0xffd) p[9] = a - 4;
            else p[9] = a + d;
        }
        p[9] &= 0xfff;
    }
    p[9] &= 0xfff;
}

/* Rides the bike: speed, side movement, bumps, jumps, falls and camera. */
void motocrossBikeRide(TObj *o)
{
    CameraScroll *g = &CAMERA_SCROLL;
    TObj *p = (*(TObj **)&GVARS.p50);
    Sub *t = SUB(o);
    E *e;
    unsigned short y;
    short lim;
    int r;
    int a;
    unsigned short u;
    short d;


    switch (o->step) {
    case 0:
        o->b9c = 0;
        o->state = 0;
        o->step++;
        SPAD.se6 = -0x1e;
        (*(short*)((char*)&SPAD.ie0 + 2)) = 0x50;
        g->rotX = 0x80;
        g->rotYOffset = -0xf00;
        SPAD.sea = -0x2a8;
        o->b69 = 1;
        t->b = 0;
        t->a = 0;
        t->rad = 0;
        t->c4 = 0;
        t->c8 = 0;
        o->animTimer = 0;
        o->velH = 0;
        *(char **)&o->wa8 = MOTOCROSS_COURSE_PATH;
        o->a.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].x;
        o->y.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].y - 0x20;
        o->b.p.whole = MOTOCROSS_COURSE_PATH_E[o->animTimer].z;
        PLAYER_H_WHOLE[0] = o->a.p.whole;
        PLAYER_Y_WHOLE[0] = o->y.p.whole;
        (*(short*)((char*)&SPAD.i170 + 2)) = o->b.p.whole;
        GAME.selectedPlane = 0;
        motocrossFindPathSegment(o);
        t->d0 = 0x80;
        t->ce = 0x1e;
        t->d2 = 0;
        t->cc = 0;
        t->ca = 0;
        D_8009CFE2 = 0;
        t->c4 += t->div;
        ((unsigned char*)&GVARS.playerLanded)[0] = 1;
        p->anim = D_801229A8[0];
        AnimLoadDuration(p);
        o->w7a = 0;
        break;
    case 1:
        pos(o);
        motocrossBikePickBump(o);
        if (o->b69) {
            if (GVARS.b3e == 0 && t->cc == 0 && (SPAD.s1fc & SPAD.s3c6)) {
                short vv = -0x300;
                p->anim = D_801229CC[0];
                AnimLoadDuration(p);
                o->b69 = 0;
                o->velV = vv;
                o->step++;
                o->velV = vv - (t->b >> 1);
                o->b9c = 1;
            }
            o->velX = t->b >> 1;
        } else {
            o->velX -= 0x10;
            if (o->velX < 0) {
                o->velX = 0;
            } else if (o->velV > 0x200) {
                o->step = 3;
                o->b9c = 2;
                p->anim = D_801229E0[0];
                AnimLoadDuration(p);
            }
        }
        break;
    case 2:
        pos(o);
        o->velX -= 0x10;
        if (o->velX < 0) o->velX = 0;
        o->velV += 0x40;
        if (o->velV > 0) {
            o->velV = 0;
            o->b9c = 2;
            o->step++;
        }
        o->y.raw += o->velV << 8;
        d = o->y.p.whole;
        r = o->d34;
        if (r <= d) o->y.p.whole += r - d;
        break;
    case 3:
        pos(o);
        o->velX -= 0x10;
        if (o->velX < 0) o->velX = 0;
        o->velV += 0x40;
        if (o->velV > 0x800) o->velV = 0x800;
        o->y.raw += o->velV << 8;
        y = o->y.p.whole;
        switch (o->w7a & 3) {
        case 0:
            o->w74 = 0;
            break;
        case 1:
            o->w74 = Rand() & 3;
            if (SUB(o)->b == 0) o->w74 = 2;
            break;
        case 2:
            o->w74 = (Rand() & 3) + 2;
            if (SUB(o)->b == 0) o->w74 = 4;
            break;
        case 3:
            o->w74 = 4;
            break;
        }
        lim = o->d34 + (unsigned short)o->w74;
        if ((short)lim <= (short)y) {
            r = 1;
            o->b69 = 1;
            o->y.p.whole += lim - y;
        } else {
            r = 0;
            o->b69 = 0;
        }
        if (r) {
            startPadVibration(0, 0, 0xe0, 5);
            p->anim = D_801229A8[0];
            AnimLoadDuration(p);
            o->b9c = 0;
            motocrossBikeSlopeSpeed(o);
        }
        break;
    case 4:
        motocrossBikeJumpStepB(o);
        break;
    case 5:
        motocrossBikeJumpStepA(o);
        break;
    }
    if (t->ca != 0 && o->animTimer < 0xc1) {
        D_8009CFE2 = ++t->d2;
        if (t->d0 == 0 || t->d2 >= 0x2a31) {
            t->b -= 0xe;
            if (t->b < 0) {
                t->b = 0;
                ((unsigned char*)&GVARS.b3f)[0] = 1;
                GVARS.b42 = 1;
                o->b04 = 2;
                o->step = 0;
            }
        } else if (--t->ce == 0) {
            d = 0x500 - t->b;
            d = d < 0 ? 0 : d >> 8;
            t->ce = D_8011F3E8[d];
            if (--t->d0 <= 0) t->d0 = 0;
        }
    }
    o->velH += o->velX;
    if (VIEW_CAMERA_X[0] < D_800A457E) {
        CAMERA_TARGET_Y_FIX = o->y.raw;
        ((int*)&SPAD.iec)[0] = o->a.raw;
        SPAD.if4 = o->b.raw;
    }
    if (o->b69) o->d8c = turn(o->d8c, (unsigned short)t->ba);
    o->d88 = turn(o->d88, 0x1000 - (unsigned short)t->ang);
    if (o->animTimer < 0xc1) {
        (*(int*)&GVARS.p48) = t->c4 >> 8;
        turn4(g, (0x1000 - o->d88) & 0xfff);
    }
}
#endif
