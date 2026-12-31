// FUNC 800e9300 88 I0NFO2
// MATCHING 800e9300 88
#include "TOBJ.H"
extern void AnimJump(TObj *o, int n);
extern void **D_800FEBD8[][3];

/* Sets the animation of a shadow. No caller found. */
void topdownShadowSetAnim(TObj *o, short sub, short i, short n)
{
    o->anim = D_800FEBD8[sub][0][i];
    AnimJump(o, n);
}
