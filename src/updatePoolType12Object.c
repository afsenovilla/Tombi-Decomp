// FUNC 8002c43c 316 MAIN0
// MATCHING 8002c43c 316
#include "TOBJ.H"
static char D_80014744[32] = {
    0, 0, 0, 0, 0, 0, 2, 0, 1, 0, 0, 0, 0, 0, 2, 0,
    2, 0, 0, 0, 0, 0, 2, 0, 3, 0, 0, 0, 0, 0, 2, -0x80,
};
extern char POOL_TYPE12_ANIM[];
extern void AnimLoadDuration(TObj *);
extern void ObjCullRegister(TObj *);
extern void ObjFree(TObj *);
extern void poolType12DirectionalStep(TObj *);
extern void poolType12FollowPlayerStep(TObj *);

/* Handler of type 0x12: a short effect that follows the player, or moves in a direction, while its
 * animation plays. */
void updatePoolType12Object(TObj *o)
{
    switch (o->b04) {
    case 0:
        switch (o->subtype) {
        case 0:
            o->anim = D_80014744;
            AnimLoadDuration(o);
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            break;
        case 1:
            o->anim = POOL_TYPE12_ANIM;
            AnimLoadDuration(o);
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            break;
        }
        break;
    case 1:
        ObjCullRegister(o);
        switch (o->subtype) {
        case 0:
            poolType12DirectionalStep(o);
            break;
        case 1:
            poolType12FollowPlayerStep(o);
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
