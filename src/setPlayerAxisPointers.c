// FUNC 80020828 592 MAIN0
// MATCHING 80020828 592
// VERSION SLPS_01144 slps01144 800217A0 592
#include "camera.h"
#include "spad.h"
typedef struct { unsigned char act; char p01[0xf]; char a10[8]; char a18[0x28]; void *p40; void *p44; char rest[0xec - 0x48]; } S1;
typedef struct { unsigned char act; char p01[0xf]; char a10[8]; char a18[0x28]; void *p40; void *p44; char rest[0xd4 - 0x48]; } S2;
typedef struct { unsigned char act; char p01[0xf]; char a10[8]; char a18[0x28]; void *p40; void *p44; char rest[0x6c - 0x48]; } S3;
extern unsigned short SPAWN_AXIS_SWAP;
extern short SWAP_INDEX;
extern char PLAYER[];
extern void *PLAYER_H, *PLAYER_D;
extern S1 OBJECT_POOL_LAYER1[];
extern S2 OBJECT_POOL[];
extern S3 OBJECT_POOL_LAYER7[];

/* Points the horizontal and depth axes of the player, the camera and the weapons at X and Z, or Z and X,
 * by the room's orientation. No caller found. */
void setPlayerAxisPointers(void)
{
    S2 *e2;
    S3 *e3;
    S1 *e1;
    char *b = PLAYER;
    if (!(SPAWN_AXIS_SWAP & 1)) {
        PLAYER_H = b + 0x10;
        PLAYER_D = b + 0x18;
    } else {
        PLAYER_D = b + 0x10;
        PLAYER_H = b + 0x18;
    }
    if (!(SPAWN_AXIS_SWAP & 1)) {
        CAMERA_SCROLL.targetX = ((char*)&SPAD.iec);
        CAMERA_SCROLL.targetZ = ((char*)&SPAD.iec) + 8;
    } else {
        CAMERA_SCROLL.targetZ = ((char*)&SPAD.iec);
        CAMERA_SCROLL.targetX = ((char*)&SPAD.iec) + 8;
    }
    e1 = OBJECT_POOL_LAYER1;
    for (SWAP_INDEX = 0; SWAP_INDEX < 4; SWAP_INDEX++, e1++) {
        if (e1->act) {
            if (!(SPAWN_AXIS_SWAP & 1)) {
                e1->p40 = e1->a10;
                e1->p44 = e1->a18;
            } else {
                e1->p44 = e1->a10;
                e1->p40 = e1->a18;
            }
        }
    }
    e2 = OBJECT_POOL;
    for (SWAP_INDEX = 0; SWAP_INDEX < 200; SWAP_INDEX++, e2++) {
        if (e2->act) {
            if (!(SPAWN_AXIS_SWAP & 1)) {
                e2->p40 = e2->a10;
                e2->p44 = e2->a18;
            } else {
                e2->p44 = e2->a10;
                e2->p40 = e2->a18;
            }
        }
    }
    e3 = OBJECT_POOL_LAYER7;
    for (SWAP_INDEX = 0; SWAP_INDEX < 10; SWAP_INDEX++, e3++) {
        if (e3->act) {
            if (!(SPAWN_AXIS_SWAP & 1)) {
                e3->p40 = e3->a10;
                e3->p44 = e3->a18;
            } else {
                e3->p44 = e3->a10;
                e3->p40 = e3->a18;
            }
        }
    }
}
