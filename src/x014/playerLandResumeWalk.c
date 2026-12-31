// FUNC 800f434c 132 X014
// MATCHING 800f434c 132
#include "TOBJ.H"
extern unsigned char SLOPE_TILT_TABLE[];
extern void SfxPlay3(int a, int b);

/* The player lands and goes on walking or sliding. */
void playerLandResumeWalk(TObj *o)
{
    SfxPlay3(0x1c, 0x7f);
    o->b9c = 0;
    o->ba7 = 0;
    *(char *)&o->wac = 0;
    o->b9d = 0;
    o->d8c = SLOPE_TILT_TABLE[o->wb0];
    if (o->bbe & 0x20) {
        o->step = 0x1f;
        o->state = 1;
    } else {
        o->step = 1;
        o->state = 0;
    }
}
