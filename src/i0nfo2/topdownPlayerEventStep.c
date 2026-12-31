// FUNC 800eb2c8 648 I0NFO2
// MATCHING 800eb2c8 648
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001FC14(TObj *o, int a, int b); /* setObjectSpeedPolar2 */
extern void func_8001FCE4(TObj *o); /* ObjApplyVelocity */
extern void func_8001FEC0(TObj *o); /* AnimAdvance */
extern void topdownPlayerStatusAnim(TObj *o);
extern void topdownPlayerSetMoveAnim(TObj *o);
extern void topdownPlayerDropExitStep(TObj *o);
extern void topdownPlayerLandStep(TObj *o);
extern void topdownCollideMapTile(TObj *o, int x, int y, int z);
extern TObj *PLAYER_EXT;
extern unsigned char TALK_POSE;

/* Runs the player during an event: stand, walk, talk, leave or arrive. */
void topdownPlayerEventStep(TObj *o)
{
    unsigned short k;
    switch (o->step) {
    case 0:
        if (TALK_POSE != 0) {
            topdownPlayerStatusAnim(o);
        } else if (o->active == 5) {
            func_8001FEC0(o);
        } else {
            PLAYER_EXT->animTimer = o->animFrame |= 8;
            topdownPlayerSetMoveAnim(o);
        }
        break;
    case 1:
        switch (o->state) {
        case 0:
            PLAYER_EXT->animTimer = o->animFrame |= 8;
            topdownPlayerSetMoveAnim(o);
            o->b9e = 1;
            o->state++;
        case 1:
            func_8001FEC0(o);
            if (--o->timer <= 0) {
                o->b9e = 0;
                o->step = 0;
                o->state = 0;
            }
            break;
        }
        break;
    case 2:
        U8(o, 0xAC) = 0;
        switch (o->state) {
        case 0:
            PLAYER_EXT->animTimer = o->animFrame &= 7;
            topdownPlayerSetMoveAnim(o);
            o->b9e = 1;
            o->state++;
        case 1:
            func_8001FEC0(o);
            k = o->animFrame & 7;
            o->wb6 = k << 5;
            func_8001FC14(o, k << 5, o->wb2);
            func_8001FCE4(o);
            topdownCollideMapTile(o, o->h->p.whole, o->y.p.whole, (short)o->animFrame);
            if (--o->timer <= 0) {
                o->b9e = 0;
                o->step = 0;
                o->state = 0;
            }
            break;
        }
        break;
    case 3:
        U8(o, 0xAC) = 0;
        switch (o->state) {
        case 0:
            PLAYER_EXT->animTimer = o->animFrame |= 8;
            topdownPlayerSetMoveAnim(o);
            o->state++;
        case 1:
            if (TALK_POSE != 0) topdownPlayerStatusAnim(o);
            else topdownPlayerSetMoveAnim(o);
            break;
        }
        break;
    case 4:
        topdownPlayerDropExitStep(o);
        break;
    case 5:
        topdownPlayerLandStep(o);
        break;
    case 6:
        o->visible = 1;
        break;
    case 7:
        break;
    }
}
