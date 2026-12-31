// VERSION SLPM_80165 x00 800EC020 100
// FLAGS -O2 -G0
#if defined(VERSION_SLPM_80165)
// Demo version of PlayerSetAnimIfChanged (src/x011/PlayerSetAnimIfChanged.c): one store of the new animation, and the
// frame reset takes only the object.
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern void func_800EDA04(TObj *);
extern void AnimLoadDuration(TObj *);

/* Changes the player's animation only if it is not the one already playing. */
void func_800EC020(TObj *o, unsigned short anim)
{
    TObj *p = PLAYER_EXT;
    p->animTimer = anim;
    if (p->animFrame != anim) {
        func_800EDA04(o);
        AnimLoadDuration(o);
        PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;
    }
}
#endif
