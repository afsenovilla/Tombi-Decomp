// FUNC 8010db0c 568 X000
// MATCHING 8010db0c 568
// VERSION SLPS_01144 x00 8010D638 540
#if defined(VERSION_SLPS_01144)
// VERSION SLPS_01144 x00 8010D638 540
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct {
    char pad0[8];
    unsigned char b8;
    char pad9[0x17];
    short w20;
    char pad22[0xa];
    short w2c;
} G330;
#define OB(o, n) (((unsigned char *)(o))[n])
extern G330 *PLAYER_EXT;
extern short GVARS_PLAYER_DRIFT_H[2];
extern int GRABBED_OBJECT;
extern void FUN_8001e560(int, int);
extern void FUN_8001e5f4(int, int);
extern void FUN_8001fec0(TObj *);
extern void spawnPlayerSplashEffect(int, int, int, int);
extern void FUN_800ee680(TObj *);
extern void playerAirSpinToFall(TObj *);
extern void FUN_8003facc(TObj *);
extern void playerSetAnim(TObj *, int, int);
extern int playerProbeGrab(TObj *, int);
extern void playerEnterGrabStep(TObj *, int);
extern void spawnPlayerFootstepEffect(void);

/* Step 0x43 of the player: leaps out of the water. */
void func_8010D638(TObj *o)
{
    switch (o->state) {
    case 0:
        o->b9e = 0;
        o->b69 = 0;
        o->b9c = 1;
        OB(o, 0xca) = 0;
        OB(o, 0xac) = 0;
        o->velY = -0x780;
        o->d8c = 0;
        o->wb0 = 0;
        o->velX = 0;
        PLAYER_EXT->w20 = 10;
        FUN_8001e560(2, 4);
        FUN_8001e5f4(0xe, 0x7f);
        o->state++;
        break;
    case 1:
        o->h->raw += GVARS_PLAYER_DRIFT_H[0] << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_H[1] << 8;
        FUN_8001fec0(o);
        if (o->ba7)
            spawnPlayerSplashEffect(0, o->a.p.whole, o->y.p.whole, o->b.p.whole);
        FUN_800ee680(o);
        if (o->velY >= -0x383)
        FUN_8003facc(o);
        if (o->velY > 0) {
            PLAYER_EXT->w2c = 4;
            playerSetAnim(o, 4, 1);
            (*(unsigned char*)&o->wac) = 1;
            o->b9c = 2;
            o->timer = 10;
            o->d84 = 0;
            o->d88 = (o->animFrame & 1) ? 0xf0 : 0x10;
            o->d8c = (o->animFrame & 1) ? 0x18 : 0xe8;
            o->step = 2;
            o->state = 3;
        }
        break;
    }
    GRABBED_OBJECT = playerProbeGrab(o, 0);
    if (o->b9e) {
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w20 = 0;
        OB(o, 0xac) = 0;
        o->b9c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb2 = 0;
        playerEnterGrabStep(o, GRABBED_OBJECT == 1);
    }
    spawnPlayerFootstepEffect();
}
#endif
#else
#include "TOBJ.H"
typedef struct {
    char pad0[8];
    unsigned char b8;
    char pad9[0x17];
    short w20;
    char pad22[0xa];
    short w2c;
} G330;
#define OB(o, n) (((unsigned char *)(o))[n])
extern G330 *PLAYER_EXT;
extern short GVARS_PLAYER_DRIFT_H[2];
extern int GRABBED_OBJECT;
extern void FUN_8001e560(int, int);
extern void FUN_8001e5f4(int, int);
extern void FUN_8001fec0(TObj *);
extern void spawnPlayerSplashEffect(int, int, int, int);
extern void FUN_800ee680(TObj *);
extern void playerAirSpinToFall(TObj *);
extern void FUN_8003facc(TObj *);
extern void playerSetAnim(TObj *, int, int);
extern int playerProbeGrab(TObj *, int);
extern void playerEnterGrabStep(TObj *, int);
extern void spawnPlayerFootstepEffect(void);

/* Step 0x43 of the player: leaps out of the water. */
void playerStepWaterJumpOut(TObj *o)
{
    switch (o->state) {
    case 0:
        o->b9e = 0;
        o->b69 = 0;
        o->b9c = 1;
        OB(o, 0xca) = 0;
        OB(o, 0xac) = 0;
        o->velY = -0x780;
        o->d8c = 0;
        o->wb0 = 0;
        o->velX = 0;
        PLAYER_EXT->w20 = 0xe;
        FUN_8001e560(2, 4);
        FUN_8001e5f4(0xe, 0x7f);
        o->state++;
        break;
    case 1:
        o->h->raw += GVARS_PLAYER_DRIFT_H[0] << 8;
        o->y.raw += GVARS_PLAYER_DRIFT_H[1] << 8;
        FUN_8001fec0(o);
        if (o->ba7)
            spawnPlayerSplashEffect(0, o->a.p.whole, o->y.p.whole, o->b.p.whole);
        FUN_800ee680(o);
        if (o->velY >= -0x383)
            playerAirSpinToFall(o);
        FUN_8003facc(o);
        if (o->velY > 0) {
            PLAYER_EXT->w2c = 4;
            playerSetAnim(o, 4, 1);
            OB(o, 0xac) = 1;
            PLAYER_EXT->b8 = 1;
            o->velY = 0;
            o->velV = 0;
            o->b9c = 2;
            o->timer = 10;
            o->d84 = 0;
            o->d88 = (o->animFrame & 1) ? 0xf0 : 0x10;
            o->d8c = (o->animFrame & 1) ? 0x40 : 0xc0;
            o->step = 2;
            o->state = 3;
        }
        break;
    }
    GRABBED_OBJECT = playerProbeGrab(o, 0);
    if (o->b9e) {
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w20 = 0;
        OB(o, 0xac) = 0;
        o->b9c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb2 = 0;
        playerEnterGrabStep(o, GRABBED_OBJECT == 1);
    }
    spawnPlayerFootstepEffect();
}
#endif
