// FUNC 8001fbac 104 MAIN0
// MATCHING 8001fbac 104
#include "TOBJ.H"
extern short MulCosDup(short a, short b);
extern short MulNegSin(short a, short b);

/* Sets the object's horizontal and vertical velocity from an angle and a speed. */
void setObjectSpeedPolar(TObj *o, short a, short b)
{
    short c, s;
    c = MulCosDup(a, b);
    s = MulNegSin(a, b);
    o->velH = c;
    o->velV = s;
}
