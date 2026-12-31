// FUNC 800e8b28 368 I0NFO2
// MATCHING 800e8b28 368
#include "TOBJ.H"
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void cameraModeHandler6B(TObj *o);
extern void cameraEventScrollHandler(TObj *o);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern unsigned short PLAYER_X;
extern short PLAYER_Y;

/* Controller of a room seen from above: camera, scenes and its three exits. */
void topdownSectionStepA(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraModeHandler6B(o);
        break;
    case 1:
        if (PLAYER_Y > 0x272) {
            if ((unsigned)(PLAYER_X - 0x106) < 0x4B) tryStartItemInteraction(o, 1, 0);
        } else if ((short)PLAYER_X < -0x73) {
            if ((unsigned short)(PLAYER_Y - 0x1B9) < 0x1D) tryStartItemInteraction(o, 1, 1);
        } else if ((unsigned short)((short)PLAYER_X - 0x117) < 0x39) {
            if ((unsigned short)(PLAYER_Y - 0x1A7) < 9) tryStartItemInteraction(o, 1, 2);
        }
        D_80079AD0[o->subtype](o);
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
