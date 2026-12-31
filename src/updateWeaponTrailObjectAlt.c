// FUNC 800ec378 168 X000
// MATCHING 800ec378 168
#include "TOBJ.H"
extern void func_800202b4(void); /* ObjCullRegister */
extern void weaponTrailFollowStep(TObj *o);
extern void weaponTrailOrbitStep(TObj *o);
extern int func_8001fec0(TObj *o); /* AnimAdvance */
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_DRAW_DEPTH;

/* Handler of the trail of a weapon, second version. No caller found. */
void updateWeaponTrailObjectAlt(TObj *o)
{
    func_800202b4();
    switch (o->subtype) {
    case 0:
    case 1:
    case 2:
        weaponTrailFollowStep(o);
        break;
    case 3:
    case 4:
        weaponTrailOrbitStep(o);
        break;
    case 9:
        o->visible = PLAYER_VISIBLE;
        o->b0f = PLAYER_DRAW_DEPTH - 1;
        if (func_8001fec0(o) != 0) {
            o->b04 = 3;
        }
        break;
    }
}
