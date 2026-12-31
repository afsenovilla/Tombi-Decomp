// FUNC 800e9174 396 I0NFO2
// MATCHING 800e9174 396
#include "TOBJ.H"
extern void cameraEventScrollHandler(TObj *o);
extern void cameraModeHandler6B(TObj *o);
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern unsigned short GAME_SELECTED_SECTION;
extern short PLAYER_X;
extern short PLAYER_Y;

/* Controller of the rooms seen from above: camera, scenes and the exits of each section. */
void topdownSectionStepBySection(TObj *o)
{
    unsigned char s = o->step;
    switch (s) {
    case 0:
        if (GVARS_PLAYER_LANDED != 0) {
            o->step = s + 1;
        }
        cameraModeHandler6B(o);
        break;
    case 1:
        switch (GAME_SELECTED_SECTION) {
        case 0:
            if (PLAYER_X < -0x70) {
                if ((unsigned int)((unsigned short)PLAYER_Y - 0x138) < 0x21) {
                    tryStartItemInteraction(o, 1, 0);
                }
            } else if (PLAYER_X >= 0x119 && (unsigned int)((unsigned short)PLAYER_Y - 0x100) < 0x77) {
                tryStartItemInteraction(o, 1, 1);
            }
            break;
        case 2:
            if (PLAYER_Y >= 0x1C8 && (unsigned int)((unsigned short)PLAYER_X - 0x2A) < 0x10) {
                tryStartItemInteraction(o, 1, 0);
            }
            break;
        }
        D_80079AD0[o->subtype](o);
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
