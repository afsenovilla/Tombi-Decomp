// FUNC 8012d858 140 X010
// MATCHING 8012d858 140
// VERSION SLPM_80165 x00 8012A424 124
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x010 8012D858 (updatePlayerFallExitTrigger.c): a disabled object: state 0 goes straight to the free state.
#include "TOBJ.H"
extern void stepPlayerFallExitScene(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the scene in which the player falls over the left end of the jungle river. */
void updatePlayerFallExitTrigger(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04 = 3;
        break;
    case 1:
        stepPlayerFallExitScene(o);
        break;
    case 2:
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern void stepPlayerFallExitScene(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the scene in which the player falls over the left end of the jungle river. */
void updatePlayerFallExitTrigger(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        break;
    case 1:
        stepPlayerFallExitScene(o);
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
#endif
