// VERSION BETA_980203 beta980203 8002C00C 616
#if defined(VERSION_BETA_980203)
// Beta version: SCUS_94236 C of src/updateCameraFollow_scus94236.c (updateCameraFollow, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// USA version of PAL updateCameraFollow.c (src/updateCameraFollow.c): o->w30 - 0x5c)=>o->w30 - 0x54); o->w30 - 0x5c;=>o->w30 - 0x54;; o->w30 - 0x90)=>o->w30 - 0x88); o->w30 - 0x90;=>o->w30 - 0x88;.
#include "spad.h"
#include "gvars.h"
#include "gamestate.h"
typedef struct { unsigned char b0; char p0[0x15]; short w16; char p1[0x16]; unsigned short w2e; char p2[0x79]; unsigned char ba9; } S;
typedef struct { short w0; short w2; } P;
typedef struct {
    char p0[0x24]; int d24; char p1[8]; short w30; short w32; P *d34; P *d38;
    unsigned char b3c; unsigned char b3d; char p2[0x1a]; unsigned short w58;
} O;
extern S PLAYER;
extern P *PLAYER_H;
extern P *PLAYER_D;
extern unsigned short D_8009C960h;
extern unsigned char D_800A5436;
extern void cameraFollowPlayerX(O *);
extern void cameraFollowPlayerY(O *);
extern void cameraFollowRampStep(O *);
extern void updateCameraScroll(O *);

/* Keeps the player near the camera. */
static __inline__ void Clamp(O *o)
{
    S *s = &PLAYER;
    char pad;
    if (s->b0 < 4 || s->b0 == 7) {
        unsigned short x = o->d34->w2;
        short t;
        t = x - 0x90;
        if (PLAYER_H->w2 < t) {
            PLAYER_H->w2 = t;
        } else {
            t = x + 0x90;
            if (t < PLAYER_H->w2)
                PLAYER_H->w2 = t;
        }
        if ((*(int*)&GAME.selectedArea) == 0x2000E) {
            if (s->w16 < o->w30 - 0x54)
                s->w16 = o->w30 - 0x54;
        } else {
            if (s->w16 < o->w30 - 0x88)
                s->w16 = o->w30 - 0x88;
        }
    }
}

/* Follows the player in the way their current mode needs, and applies the scroll and the limits. */
void updateCameraFollow(O *o)
{
    S *s = &PLAYER;
    int t;
    if (GVARS.b39 == 0) {
        switch (D_800A5436) {
        case 4:
            if (D_8009C960h != 10 && s->ba9 == 0)
                goto c4;
        case 0: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
            cameraFollowPlayerX(o);
            cameraFollowPlayerY(o);
            o->b3d = 0;
            o->b3c = 0;
            break;
        c4:
            t = s->w2e & 1;
            if (t != o->w58) {
                o->w58 = t;
                o->b3d = 0;
                o->b3c = 0;
            }
            if (o->b3c == 0)
                cameraFollowPlayerX(o);
            cameraFollowPlayerY(o);
            o->b3d = 0;
            break;
        case 3:
            t = s->w2e & 1;
            if (t != o->w58) {
                o->w58 = t;
                o->b3d = 0;
            }
            cameraFollowPlayerX(o);
            if (o->b3d == 0)
                cameraFollowPlayerY(o);
            break;
        case 1: case 2: case 5:
            t = s->w2e & 1;
            if (t != o->w58) {
                o->w58 = t;
                o->b3d = 0;
                o->b3c = 0;
            }
            if (o->b3c == 0)
                cameraFollowPlayerX(o);
            if (o->b3d == 0)
                cameraFollowPlayerY(o);
            break;
        }
        o->d38->w2 = PLAYER_D->w2;
    }
    cameraFollowRampStep(o);
    updateCameraScroll(o);
    SPAD.s286 = -o->d24 >> 6;
    Clamp(o);
}
#endif
