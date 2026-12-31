// FUNC 8011774c 132 X018
// MATCHING 8011774c 132
#include "TOBJ.H"
typedef struct { void **anims; int a; int b; } AT;
typedef struct { TObj o; char pc0[0xd2 - 0xc0]; unsigned short wd2; } TX;
extern AT WITCH_MIZUNO_DEFS_ANIMS[];
extern void AnimJump(TObj *, short);

/* Changes the animation of the Witch Mizuno if it is a different one. */
void witchMizunoSetAnim(TObj *o, short n, short k)
{
    if (n != ((TX *)o)->wd2) {
        o->anim = WITCH_MIZUNO_DEFS_ANIMS[o->subtype].anims[n];
        AnimJump(o, k);
        ((TX *)o)->wd2 = n;
    }
}
