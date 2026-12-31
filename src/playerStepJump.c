// FUNC 800f2b98 2632 X000
// MATCHING 800f2b98 2632
// VERSION SLPS_01144 x00 800F27AC 2960
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct {
    unsigned char b0;
    unsigned char p1[3];
    unsigned char b4, b5;
    unsigned char p6[2];
    unsigned char b8;
    unsigned char p9[0x20 - 9];
    unsigned short w20;
    unsigned char p22[0x28 - 0x22];
    unsigned short w28, w2a, w2c, w2e;
} P800F2B98;
typedef struct {
    unsigned char p0[0xc3];
    unsigned char c3;
    unsigned char p4[0xc9 - 0xc4];
    unsigned char c9;
    unsigned char pa[0xcc - 0xca];
    unsigned char cc;
    unsigned char pd[0xd4 - 0xcd];
    unsigned char *d4;
} X800F2B98;
#define X(o) ((X800F2B98 *)(o))
typedef struct { void *p[74]; } T800F2B98;

extern P800F2B98 *PLAYER_EXT;
extern unsigned char *PLAYER_HELD_OBJECT;
extern unsigned char *BITTEN_OBJECT;
extern volatile unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_B, JOYPAD_STATE, TICK_COUNT;
extern short FREE_OBJECT_COUNT;
extern short GVARS_PLAYER_DRIFT_H, GVARS_PLAYER_DRIFT_Y[];
extern unsigned char GAME_PLAYER_MODE, GAME_BITTEN_JUMP_KIND[], DAT_8009c990;
extern int GRABBED_OBJECT;
extern unsigned char SLOPE_TILT_TABLE[];
extern short PLAYER_FOOT_OFFSET_BY_DIR[];
extern T800F2B98 PLAYER_ANIM_TABLE;
extern short MulCos(int, int);
extern void playerSetJumpRiseVelocity(TObj *);
extern void AnimLoadDuration(TObj *);
extern void SfxPlay2(int, int);
extern void AnimAdvance(TObj *);
extern short spawnPlayerFootstepEffect(void);
extern TObj *ObjAlloc(void);
extern void playerUpdateSpeedFromPad(TObj *);
extern void playerAirAccelerateX(TObj *);
extern void ObjGravityStep(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void playerAirSpinToFall(TObj *);
extern int ObjCheckHeadCollision(TObj *);
extern void TileCollideAt(TObj *, short, short);
extern void playerJumpArea3Float(TObj *);
extern void playerUpdateFall(TObj *);
extern void playerLandFromJump(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern int playerProbeGrab(TObj *, int);
extern void playerEnterGrabStep(TObj *, int);

extern unsigned char D_8009EAAEA[], D_8009EA09;
extern void func_8001E458(int, int);
extern void func_8001C988(int, int);

/* The player lands from a jump: sound, and the horizontal speed gets a little lower. */
static __inline__ void landFromJump(TObj *o)
{
    short v;
    o->ba7 = 0;
    PLAYER_EXT->b8 = 0;
    func_8001E458(0x1c, 0x7f);
    o->b9c = 0;
    *(unsigned char *)&o->wac = 0;
    v = o->velX;
    if (v > 0) {
        o->velX = v - 208;
        if ((short)(v - 208) < 0) o->velX = 0;
    } else {
        o->velX = v + 208;
        if ((short)(v + 208) > 0) o->velX = 0;
    }
    o->wb2 = o->velX;
    o->velX = 0;
    o->velY = 0;
    o->d8c = SLOPE_TILT_TABLE[o->wb0];
    o->ba5 = 0;
    PLAYER_EXT->w20 = 0;
    if (D_8009EAAEA[0] != 0 && o->subtype != 1) {
        o->subtype = 1;
        if (D_8009EA09 != 0xff) func_8001C988(189, 1);
    }
}

/* Step 2 of the player: jump, higher while the button is held, and fall. */
void func_800F27AC(TObj *o)
{
    T800F2B98 tab;
    short s;
    int d;
    unsigned char v;
    unsigned short m;
    unsigned char bb;

    switch (o->state) {
    case 0:
        d = o->wb2;
        o->timer = 10;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->b69 = 0;
        o->b9e = 0;
        *(unsigned char *)&o->waa = 0;
        X(o)->c3 = 0;
        o->b69 = 0;
        o->b9c = 1;
        o->wb0 = 0;
        *(unsigned char *)&o->da0 = 0;
        *((unsigned char *)&o->da0 + 1) = 0;
        o->wb6 = 0;
        o->velX = MulCos(0, d);
        o->velY = 0;
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w2c = 4;
        PLAYER_EXT->w20 = 0;
        PLAYER_EXT->b5 = 0;
        *(unsigned char *)&o->wac = 0;
        playerSetJumpRiseVelocity(o);
        tab = PLAYER_ANIM_TABLE;
        o->anim = tab.p[PLAYER_EXT->w2c];
        AnimLoadDuration(o);
        PLAYER_EXT->w2e = PLAYER_EXT->w2c;
        SfxPlay2(2, 4);
        o->state = 1;
    case 1:
        if (o->velY >= 0) {
            PLAYER_EXT->b8 = 1;
            o->state = 2;
        }
        if (PAD_PRESSED[0] & BUTTON_MASK_B) {
            if (PLAYER_EXT->b8 != 0) goto common;
            if (++PLAYER_EXT->w20 >= 0xe) {
                PLAYER_EXT->b8 = 1;
                o->state = 2;
            }
        } else {
            PLAYER_EXT->b8 = 1;
            if (PLAYER_EXT->w20 >= 5) {
                o->state = 2;
                goto common;
            }
            PLAYER_EXT->w20++;
        }
        playerSetJumpRiseVelocity(o);
    case 2:
    common:
        o->h->raw += GVARS_PLAYER_DRIFT_H << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_Y[0] << 8;
        AnimAdvance(o);
        if (o->ba7 != 0) {
            short a = o->a.p.whole, y = o->y.p.whole, b = o->b.p.whole;
            TObj *q;
            if (spawnPlayerFootstepEffect() == 0 && FREE_OBJECT_COUNT >= 6 && (q = ObjAlloc()) != 0) {
                short *t;
                q->active = 1;
                q->type = 0x31;
                q->subtype = 1;
                q->a.p.whole = a;
                q->y.p.whole = y;
                q->b.p.whole = b;
                t = &PLAYER_FOOT_OFFSET_BY_DIR[(TICK_COUNT & 7) * 2];
                q->h->p.whole += t[0];
                q->y.p.whole += t[1];
            }
        }
        playerUpdateSpeedFromPad(o);
        playerAirAccelerateX(o);
        o->h->raw += o->velX << 8;
        ObjGravityStep(o);
        ObjAddVelY7E(o);
        if (o->velY >= -899) playerAirSpinToFall(o);
        if (o->velY > 0) {
            { int e;
            PLAYER_EXT->b8 = 1;
            e = 0x10;
            o->velY = 0;
            o->velV = 0;
            o->d84 = 0;
            if (o->animFrame & 1) e = 0xf0;
            o->timer = 10;
            o->b9c = 2;
            o->d88 = e;
            *(unsigned char *)&o->wac = 1;
            o->state = 3; }
        }
        if (ObjCheckHeadCollision(o)) {
            { int e;
            PLAYER_EXT->b8 = 1;
            e = 0x10;
            o->velY = 0;
            o->velV = 0;
            o->d84 = 0;
            if (o->animFrame & 1) e = 0xf0;
            o->timer = 10;
            o->b9c = 2;
            o->d88 = e;
            *(unsigned char *)&o->wac = 1;
            o->state = 3; }
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10);
        o->b69 = 0;
        break;
    case 3:
        o->h->raw += GVARS_PLAYER_DRIFT_H << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_Y[0] << 8;
        AnimAdvance(o);
        if (X(o)->c9 != 0) playerJumpArea3Float(o);
        else playerUpdateFall(o);
        playerUpdateSpeedFromPad(o);
        PLAYER_EXT->b8 = 1;
        o->b9e = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        if (*(unsigned char *)&o->wac == 2) {
            BITTEN_OBJECT = X(o)->d4;
            PLAYER_EXT->b8 = 0;
            o->ba7 = 0;
            o->ba5 = 0;
            o->step = 0xe;
            o->state = 0;
            *((unsigned char *)&o->waa + 1) &= 0x7f;
        } else if (o->b69 == 1) {
            landFromJump(o);
            if (*((unsigned char *)&o->waa + 1) & 0x80) {
                o->ba4 = 0;
                switch (GAME_BITTEN_JUMP_KIND[0]) {
                case 1: o->step = 0x2a; o->state = 0; break;
                case 2: o->step = 0x2b; o->state = 0; break;
                default: o->state = 0; break;
                }
            } else if (o->bbe & 8) {
                PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                o->step = 0x1b;
                o->state = 0;
            } else {
                o->ba4 = 0;
                PLAYER_EXT->w2e = 0xffff;
                PLAYER_EXT->w28 = 0xffff;
                PLAYER_EXT->w2a = 0xffff;
                o->d8c = SLOPE_TILT_TABLE[o->wb0];
                o->step = 1;
                o->state = 0;
                if (JOYPAD_STATE & BUTTON_MASK_B) {
                    o->step = 2;
                    o->state = 0;
                }
            }
        } else if (probeSidesAndApplyTileResponse(o, 4, 0) != 0) {
            landFromJump(o);
            if (*((unsigned char *)&o->waa + 1) & 0x80) {
                o->ba4 = 0;
                o->ba5 = 0;
                PLAYER_EXT->w20 = 0;
                switch (GAME_BITTEN_JUMP_KIND[0]) {
                case 1: o->step = 0x2a; o->state = 0; break;
                case 2: o->step = 0x2b; o->state = 0; break;
                default: o->state = 0; break;
                }
            } else if (o->bbe != 0) {
                o->step = 1;
                o->velY = 0;
                o->state = 0;
                if (o->step == 0x10 || o->step == 0x17 || o->step == 0x1b || o->step == 0x1e) goto l33e8;
                bb = o->bbe;
                if ((bb & 2) && o->b9c == 0) {
                    if (bb & 1) {
                        if (o->wb2 < -0x144) goto l3344;
                    } else if (o->wb2 > 0x144) {
                    l3344:
                        PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                        o->step = 0x10;
                        o->state = 0;
                    }
                } else if (bb & 4) {
                    PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                    o->step = 0x17;
                    o->state = 0;
                } else if (bb & 0x10) {
                    if (bb & 1) {
                        if (o->wb2 < -0x144) goto l33c8;
                    } else if (o->wb2 > 0x144) {
                    l33c8:
                        PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                        o->step = 0x1e;
                        o->state = 0;
                    }
                }
            l33e8:
                if (o->bbe & 0x20) {
                    PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                    o->step = 0x1f;
                    o->state = 0;
                }
            } else {
                o->ba4 = 0;
                o->ba5 = 0;
                PLAYER_EXT->w2e = 0xffff;
                PLAYER_EXT->w28 = 0xffff;
                PLAYER_EXT->w2a = 0xffff;
                PLAYER_EXT->w20 = 0;
                o->step = 1;
                o->state = 0;
                if (JOYPAD_STATE & BUTTON_MASK_B) {
                    o->step = 2;
                    o->state = 0;
                }
            }
        } else {
            if (DAT_8009c990 == 3 && (JOYPAD_STATE & BUTTON_MASK_B)) {
                if (X(o)->cc == 1) {
                    PLAYER_EXT->b4 = 0;
                    s = o->wb2;
                    if (s < 0) {
                        short t = s;
                        if (!(o->animFrame & 1)) t = -s;
                        o->wb2 = t;
                    } else {
                        if (o->animFrame & 1) s = -s;
                        o->wb2 = s;
                    }
                    o->step = 0x45;
                    o->state = 0;
                    return;
                }
            }
        }
    tail:
        if (o->velY > 0) o->b9c = 2;
        break;
    }
    if (*(unsigned char *)&o->wac < 2 && (GRABBED_OBJECT = playerProbeGrab(o, 0)) != 0) {
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w20 = 0;
        *(unsigned char *)&o->wac = 0;
        o->ba7 = 0;
        o->b9c = 0;
        o->wb2 = 0;
        playerEnterGrabStep(o, GRABBED_OBJECT == 1);
    }
    spawnPlayerFootstepEffect();
}
#else
#include "TOBJ.H"
typedef struct {
    unsigned char b0;
    unsigned char p1[3];
    unsigned char b4, b5;
    unsigned char p6[2];
    unsigned char b8;
    unsigned char p9[0x20 - 9];
    unsigned short w20;
    unsigned char p22[0x28 - 0x22];
    unsigned short w28, w2a, w2c, w2e;
} P800F2B98;
typedef struct {
    unsigned char p0[0xc3];
    unsigned char c3;
    unsigned char p4[0xc9 - 0xc4];
    unsigned char c9;
    unsigned char pa[0xcc - 0xca];
    unsigned char cc;
    unsigned char pd[0xe4 - 0xcd];
    unsigned char *e4;
} X800F2B98;
#define X(o) ((X800F2B98 *)(o))
typedef struct { void *p[90]; } T800F2B98;

extern P800F2B98 *PLAYER_EXT;
extern unsigned char *PLAYER_HELD_OBJECT;
extern unsigned char *BITTEN_OBJECT;
extern volatile unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_B, JOYPAD_STATE, TICK_COUNT;
extern short FREE_OBJECT_COUNT;
extern short GVARS_PLAYER_DRIFT_H, GVARS_PLAYER_DRIFT_Y[];
extern unsigned char GAME_PLAYER_MODE, GAME_BITTEN_JUMP_KIND[], DAT_8009c990;
extern int GRABBED_OBJECT;
extern unsigned char SLOPE_TILT_TABLE[];
extern short PLAYER_FOOT_OFFSET_BY_DIR[];
extern T800F2B98 PLAYER_ANIM_TABLE;
extern short MulCos(int, int);
extern void playerSetJumpRiseVelocity(TObj *);
extern void AnimLoadDuration(TObj *);
extern void SfxPlay2(int, int);
extern void AnimAdvance(TObj *);
extern short spawnPlayerFootstepEffect(void);
extern TObj *ObjAlloc(void);
extern void playerUpdateSpeedFromPad(TObj *);
extern void playerAirAccelerateX(TObj *);
extern void ObjGravityStep(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void playerAirSpinToFall(TObj *);
extern int ObjCheckHeadCollision(TObj *);
extern void TileCollideAt(TObj *, short, short);
extern void playerJumpArea3Float(TObj *);
extern void playerUpdateFall(TObj *);
extern void playerLandFromJump(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern int playerProbeGrab(TObj *, int);
extern void playerEnterGrabStep(TObj *, int);

/* Step 2 of the player: jump, higher while the button is held, and fall. */
void playerStepJump(TObj *o)
{
    T800F2B98 tab;
    short s;
    int d;
    unsigned char v;
    unsigned short m;
    unsigned char bb;

    switch (o->state) {
    case 0:
        d = o->wb2;
        o->timer = 10;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->b69 = 0;
        o->b9e = 0;
        *(unsigned char *)&o->waa = 0;
        X(o)->c3 = 0;
        o->b69 = 0;
        o->b9c = 1;
        o->wb0 = 0;
        *(unsigned char *)&o->da0 = 0;
        *((unsigned char *)&o->da0 + 1) = 0;
        o->wb6 = 0;
        o->velX = MulCos(0, d);
        o->velY = 0;
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w2c = 4;
        PLAYER_EXT->w20 = 0;
        PLAYER_EXT->b5 = 0;
        if (*(unsigned char *)&o->wac >= 2) {
            BITTEN_OBJECT = PLAYER_HELD_OBJECT;
            PLAYER_HELD_OBJECT[4] = 2;
            BITTEN_OBJECT[5] = 2;
            BITTEN_OBJECT[6] = 0;
        }
        *(unsigned char *)&o->wac = 0;
        playerSetJumpRiseVelocity(o);
        tab = PLAYER_ANIM_TABLE;
        o->anim = tab.p[PLAYER_EXT->w2c];
        AnimLoadDuration(o);
        PLAYER_EXT->w2e = PLAYER_EXT->w2c;
        SfxPlay2(2, 4);
        o->state = 1;
    case 1:
        if (o->velY >= 0) {
            PLAYER_EXT->b8 = 1;
            o->state = 2;
        }
        if (PAD_PRESSED[0] & BUTTON_MASK_B) {
            if (PLAYER_EXT->b8 != 0) goto common;
            if (++PLAYER_EXT->w20 >= 0xe) {
                PLAYER_EXT->b8 = 1;
                o->state = 2;
            }
        } else {
            PLAYER_EXT->b8 = 1;
            if (PLAYER_EXT->w20 >= 5) {
                o->state = 2;
                goto common;
            }
            PLAYER_EXT->w20++;
        }
        playerSetJumpRiseVelocity(o);
    case 2:
    common:
        o->h->raw += GVARS_PLAYER_DRIFT_H << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_Y[0] << 8;
        AnimAdvance(o);
        if (o->ba7 != 0) {
            short a = o->a.p.whole, y = o->y.p.whole, b = o->b.p.whole;
            TObj *q;
            if (spawnPlayerFootstepEffect() == 0 && FREE_OBJECT_COUNT >= 6 && (q = ObjAlloc()) != 0) {
                short *t;
                q->active = 1;
                q->type = 0x31;
                q->subtype = 1;
                q->a.p.whole = a;
                q->y.p.whole = y;
                q->b.p.whole = b;
                t = &PLAYER_FOOT_OFFSET_BY_DIR[(TICK_COUNT & 7) * 2];
                q->h->p.whole += t[0];
                q->y.p.whole += t[1];
            }
        }
        playerUpdateSpeedFromPad(o);
        playerAirAccelerateX(o);
        o->h->raw += o->velX << 8;
        ObjGravityStep(o);
        ObjAddVelY7E(o);
        if (o->velY >= -899) playerAirSpinToFall(o);
        if (o->velY > 0) {
            { int e;
            PLAYER_EXT->b8 = 1;
            e = 0x10;
            o->velY = 0;
            o->velV = 0;
            o->d84 = 0;
            if (o->animFrame & 1) e = 0xf0;
            o->timer = 10;
            o->b9c = 2;
            o->d88 = e;
            *(unsigned char *)&o->wac = 1;
            o->state = 3; }
        }
        if (ObjCheckHeadCollision(o)) {
            { int e;
            PLAYER_EXT->b8 = 1;
            e = 0x10;
            o->velY = 0;
            o->velV = 0;
            o->d84 = 0;
            if (o->animFrame & 1) e = 0xf0;
            o->timer = 10;
            o->b9c = 2;
            o->d88 = e;
            *(unsigned char *)&o->wac = 1;
            o->state = 3; }
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10);
        o->b69 = 0;
        break;
    case 3:
        o->h->raw += GVARS_PLAYER_DRIFT_H << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_Y[0] << 8;
        AnimAdvance(o);
        if (X(o)->c9 != 0) playerJumpArea3Float(o);
        else playerUpdateFall(o);
        playerUpdateSpeedFromPad(o);
        PLAYER_EXT->b8 = 1;
        o->b9e = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        ObjCheckHeadCollision(o);
        if (*(unsigned char *)&o->wac == 2) {
            BITTEN_OBJECT = X(o)->e4;
            PLAYER_EXT->b8 = 0;
            o->ba7 = 0;
            o->ba5 = 0;
            o->step = 0xe;
            o->state = 0;
            *((unsigned char *)&o->waa + 1) &= 0x7f;
        } else if (o->b69 == 1) {
            playerLandFromJump(o);
            if (*((unsigned char *)&o->waa + 1) & 0x80) {
                o->ba4 = 0;
                switch (GAME_BITTEN_JUMP_KIND[0]) {
                case 1: o->step = 0x2a; o->state = 0; break;
                case 2: o->step = 0x2b; o->state = 0; break;
                default: o->state = 0; break;
                }
            } else if (o->bbe & 8) {
                PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                o->step = 0x1b;
                o->state = 0;
            } else {
                o->ba4 = 0;
                PLAYER_EXT->w2e = 0xffff;
                PLAYER_EXT->w28 = 0xffff;
                PLAYER_EXT->w2a = 0xffff;
                o->d8c = SLOPE_TILT_TABLE[o->wb0];
                o->step = 1;
                o->state = 0;
                if (JOYPAD_STATE & BUTTON_MASK_B) {
                    GAME_PLAYER_MODE = 0;
                    o->step = 2;
                    o->state = 0;
                }
            }
        } else if (probeSidesAndApplyTileResponse(o, 4, 0) != 0) {
            playerLandFromJump(o);
            if (*((unsigned char *)&o->waa + 1) & 0x80) {
                o->ba4 = 0;
                o->ba5 = 0;
                PLAYER_EXT->w20 = 0;
                switch (GAME_BITTEN_JUMP_KIND[0]) {
                case 1: o->step = 0x2a; o->state = 0; break;
                case 2: o->step = 0x2b; o->state = 0; break;
                default: o->state = 0; break;
                }
            } else if (o->bbe != 0) {
                o->step = 1;
                o->velY = 0;
                o->state = 0;
                if (o->step == 0x10 || o->step == 0x17 || o->step == 0x1b || o->step == 0x1e) goto l33e8;
                bb = o->bbe;
                if ((bb & 2) && o->b9c == 0) {
                    if (bb & 1) {
                        if (o->wb2 < -0x144) goto l3344;
                    } else if (o->wb2 > 0x144) {
                    l3344:
                        PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                        o->step = 0x10;
                        o->state = 0;
                    }
                } else if (bb & 4) {
                    PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                    o->step = 0x17;
                    o->state = 0;
                } else if (bb & 0x10) {
                    if (bb & 1) {
                        if (o->wb2 < -0x144) goto l33c8;
                    } else if (o->wb2 > 0x144) {
                    l33c8:
                        PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                        o->step = 0x1e;
                        o->state = 0;
                    }
                }
            l33e8:
                if (o->bbe & 0x20) {
                    PLAYER_EXT->b8 = *(unsigned char *)&o->animFrame & 1;
                    o->step = 0x1f;
                    o->state = 0;
                }
            } else {
                o->ba4 = 0;
                o->ba5 = 0;
                PLAYER_EXT->w20 = 0;
                PLAYER_EXT->w2e = 0xffff;
                PLAYER_EXT->w28 = 0xffff;
                PLAYER_EXT->w2a = 0xffff;
                o->step = 1;
                o->state = 0;
                if (JOYPAD_STATE & BUTTON_MASK_B) {
                    GAME_PLAYER_MODE = 0;
                    o->step = 2;
                    o->state = 0;
                }
            }
        } else {
            if (DAT_8009c990 == 3 && (JOYPAD_STATE & BUTTON_MASK_B)) {
                GAME_PLAYER_MODE = 0;
                if (X(o)->cc == 1) {
                    *(unsigned char *)&o->wac = 0;
                    PLAYER_EXT->b4 = 0;
                    s = o->wb2;
                    if (s < 0) {
                        short t = s;
                        if (!(o->animFrame & 1)) t = -s;
                        o->wb2 = t;
                    } else {
                        if (o->animFrame & 1) s = -s;
                        o->wb2 = s;
                    }
                    o->step = 0x45;
                    o->state = 0;
                    return;
                }
            }
        }
    tail:
        if (o->velY > 0) o->b9c = 2;
        break;
    }
    if (*(unsigned char *)&o->wac < 2 && (GRABBED_OBJECT = playerProbeGrab(o, 0)) != 0) {
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w20 = 0;
        *(unsigned char *)&o->wac = 0;
        o->ba7 = 0;
        o->b9c = 0;
        o->wb2 = 0;
        playerEnterGrabStep(o, GRABBED_OBJECT == 1);
    }
    spawnPlayerFootstepEffect();
}
#endif
