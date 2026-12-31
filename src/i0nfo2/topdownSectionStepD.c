// FUNC 800e8ed4 364 I0NFO2
// MATCHING 800e8ed4 364
#include "TOBJ.H"
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void cameraModeHandler6B(TObj *o);
extern void cameraEventScrollHandler(TObj *o);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern short PLAYER_X;
extern unsigned short PLAYER_Y;

/* Controller of a room seen from above: camera, scenes and its three exits, in other places. */
void topdownSectionStepD(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraModeHandler6B(o);
        break;
    case 1:
        if (PLAYER_X < -0x74) {
            if ((unsigned)(PLAYER_Y - 0x208) < 0xA) tryStartItemInteraction(o, 1, 0);
        } else if (PLAYER_X > 0x93) {
            if ((short)PLAYER_Y < 0x4A) tryStartItemInteraction(o, 1, 2);
        } else if ((unsigned short)(PLAYER_X - 0x6B) < 8) {
            if ((unsigned)(PLAYER_Y - 0x13F) < 2) tryStartItemInteraction(o, 1, 1);
        }
        D_80079AD0[o->subtype](o);
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
