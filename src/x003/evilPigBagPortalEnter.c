// FUNC 8011d59c 688 X003
// MATCHING 8011d59c 688
#include "camera.h"
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
#include "gametask.h"
extern unsigned char PLAYER[];
extern unsigned char PLAYER_VISIBLE[];
extern unsigned char PLAYER_STATE[];
extern unsigned char PLAYER_SUBSTATE[];
extern unsigned char D_800A4553[];
extern int CAMERA_TARGET_Y_FIX;
extern int CAMERA_TARGET_H_FIX;
extern unsigned char DISPLAY_BUFFER_0_BG_R[], DISPLAY_BUFFER_0_BG_G[], DISPLAY_BUFFER_0_BG_B[];
extern unsigned char DISPLAY_BUFFER_1_BG_R[], DISPLAY_BUFFER_1_BG_G[], DISPLAY_BUFFER_1_BG_B[];
extern int evilPigBagPortalCheckPlayer(TObj *);

/* The player enters the Evil Pig bag: they are held, sucked in and moved to the pig's area. */
void evilPigBagPortalEnter(TObj *o)
{
    switch (o->state) {
    case 0:
        if (o->visible && evilPigBagPortalCheckPlayer(o)) {
            o->state++;
            PLAYER[0] = 2;
            ((unsigned char*)&GVARS.b3f)[0] = 1;
            ((unsigned char*)&GVARS.b3e)[0] = 1;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            D_800A4553[0] = 3;
            CAMERA_SCROLL.velY = 0;
            CAMERA_TARGET_Y_FIX = o->y.raw;
            CAMERA_TARGET_H_FIX = o->h->raw;
            o->timer = 10;
        }
        break;
    case 1:
        if (--o->timer == -1) {
            PLAYER[0] = 5;
            PLAYER_STATE[0] = 5;
            ((unsigned char*)&GVARS.b3e)[0] = 0;
            PLAYER_VISIBLE[0] = 0;
            PLAYER_SUBSTATE[0] = 0x40;
            o->timer = 0x14;
            o->state++;
            (*(short*)&GAME.nextArea) = 0xe;
            (*(short*)&GAME.nextSection) = 6;
            (*(short*)&GAME.nextSpawnPoint) = 0;
        }
        break;
    case 2:
        if (o->timer == 0) {
            ((unsigned char*)&GAME.fadeScreenControl)[0] = 3;
            GVARS.fadeEffect = 1;
            SPAD.b3d1 = 1;
            o->state++;
        } else {
            o->timer--;
        }
        o->w74 += 0x80;
        if (o->w74 > 0x4000) {
            o->w74 = 0x4000;
            o->state++;
        }
        o->w76 = o->w74;
        o->w78 = o->w74;
        break;
    case 3:
        o->w74 += 0x80;
        if (o->w74 > 0x4000) {
            o->w74 = 0x4000;
        }
        o->w76 = o->w74;
        o->w78 = o->w74;
        if (((unsigned char*)&GAME.fadeScreenControl)[0] == 1) {
            TASK_C->mode = 7;
            TASK_C->step = 0;
            DISPLAY_BUFFER_0_BG_R[0] = 0xff;
            DISPLAY_BUFFER_0_BG_G[0] = 0xff;
            DISPLAY_BUFFER_0_BG_B[0] = 0xff;
            DISPLAY_BUFFER_1_BG_R[0] = 0xff;
            DISPLAY_BUFFER_1_BG_G[0] = 0xff;
            DISPLAY_BUFFER_1_BG_B[0] = 0xff;
        }
        break;
    }
}
