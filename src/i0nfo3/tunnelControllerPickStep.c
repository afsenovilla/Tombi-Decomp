// FUNC 800eea0c 100 I0NFO3
// MATCHING 800eea0c 100
#include "TOBJ.H"
extern short tunnelCheckSlideZone(TObj *o);
extern unsigned char D_8009CDF3, D_8009CE21;

/* Chooses the next step of the tunnels' controller. No caller found. */
void tunnelControllerPickStep(TObj *o)
{
    if (tunnelCheckSlideZone(o)) {
        o->step = 3;
        o->state = 0;
    } else if (D_8009CDF3 != 0xFF) {
        o->step = 2;
        o->state = 0;
    } else if (D_8009CE21 == 1) {
        o->step = 1;
        o->state = 0;
    }
}
