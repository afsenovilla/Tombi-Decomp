// FUNC 800f548c 260 I0NFO2
// MATCHING 800f548c 260
// VERSION SLPS_01144 info2 800F6804 260
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern void AnimAdvance(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownA18ActorInit(TObj *o);
extern void **TOPDOWN_A18_ACTOR_ANIMS[][3];

/* Handler of a character of the Civilization Village. Start changes its animation, as a test left in the
 * game. */
void func_800F6804(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA18ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        if (*(unsigned short *)0x1F8001FC & 0x10) {
            o->wb4 = (o->wb4 + 1) & 7;
            o->anim = TOPDOWN_A18_ACTOR_ANIMS[o->subtype][0][(unsigned short)o->wb4];
            AnimLoadDuration(o);
        }
        AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern void AnimAdvance(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownA18ActorInit(TObj *o);
extern void **TOPDOWN_A18_ACTOR_ANIMS[][3];

/* Handler of a character of the Civilization Village. Start changes its animation, as a test left in the
 * game. */
void topdownA18ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA18ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        if (*(unsigned short *)0x1F8001FC & 0x1000) {
            o->wb4 = (o->wb4 + 1) & 7;
            o->anim = TOPDOWN_A18_ACTOR_ANIMS[o->subtype][0][(unsigned short)o->wb4];
            AnimLoadDuration(o);
        }
        AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
