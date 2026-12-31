// FUNC 8002a034 200 MAIN0
// MATCHING 8002a034 200
// Ported from psx_tomba (inventory.c, updateLookScroll); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/game/inventory", removeItemFromInventory);

/* Straightens the camera and goes on with the look-around scroll. */
void updateLookScroll(u8* self)
{
    s16 v = VIEW_CAMERA_ROT_Y;
    s32 w;

    if (v != 0) {
        if (v > 0) {
            v = v - 2;
            VIEW_CAMERA_ROT_Y = v;
            if (v < 0) {
                VIEW_CAMERA_ROT_Y = 0;
            }
        } else {
            v = v + 2;
            VIEW_CAMERA_ROT_Y = v;
            if (v > 0) {
                VIEW_CAMERA_ROT_Y = 0;
            }
        }
    }
    w = *(s32*)(self + 0x24);
    if (w != 0) {
        if (w > 0) {
            *(s32*)(self + 0x24) = w - 0x80;
        } else {
            *(s32*)(self + 0x24) = w + 0x80;
        }
    } else {
        self[0x71] = 0;
        self[0x72] = 0;
        self[0x73] = 0;
    }
    cameraFollowTargetY(self);
    lookScrollStepX(self);
}
