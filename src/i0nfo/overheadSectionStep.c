// FUNC 800e8214 308 I0NFO
// MATCHING 800e8214 308
#include "TOBJ.H"
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void cameraModeHandler6B(TObj *o);
extern void cameraEventScrollHandler(TObj *o);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern short PLAYER_X;
extern unsigned short PLAYER_Y;

/* Controller of the Dwarf Village seen from above: camera, scenes and its two exits. */
void overheadSectionStep(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraModeHandler6B(o);
        break;
    case 1:
        if (PLAYER_X < -0x70) {
            if ((unsigned)(PLAYER_Y - 0x138) < 0x21) tryStartItemInteraction(o, 1, 0);
        } else if (PLAYER_X > 0x118) {
            if ((unsigned)(PLAYER_Y - 0x100) < 0x77) tryStartItemInteraction(o, 1, 1);
        }
        D_80079AD0[o->subtype](o);
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
