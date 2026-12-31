// FUNC 80117dbc 36 X001
// MATCHING 80117dbc 36
#include "TOBJ.H"

/* Sets a fixed collision box of 0x66 by 0x34. */
void setBox33x66(TObj *o)
{
    o->box0 = 0x33;
    o->box1 = 0x66;
    o->box2 = 0x1a;
    o->box3 = 0x34;
}
