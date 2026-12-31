// FUNC 800e8c98 256 I0NFO2
// MATCHING 800e8c98 256
#include "TOBJ.H"
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void cameraModeHandler6B(TObj *o);
extern void cameraEventScrollHandler(TObj *o);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern short PLAYER_Y;

/* Controller of a room seen from above: camera, scenes and its exits at the top and the bottom. */
void topdownSectionStepB(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraModeHandler6B(o);
        break;
    case 1:
        if (PLAYER_Y > 0x1E8) tryStartItemInteraction(o, 1, 0);
        else if (PLAYER_Y < 0x50) tryStartItemInteraction(o, 1, 1);
        D_80079AD0[o->subtype](o);
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
