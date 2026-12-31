// FUNC 8002fe78 168 MAIN0
// MATCHING 8002fe78 168
// VERSION SLPM_80165 slpm80165 8002EB24 164
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8002FE78 (updatePlayerEffect4E.c): a stub object (clears its hit box, only registers for culling).
#include "TOBJ.H"
extern unsigned char PLAYER;
extern void playerEffect4EInit(TObj *);
extern void playerEffect4EDispatchB(TObj *);
extern void ObjFree(TObj *);
extern void ObjCullRegister(TObj *);

/* Handler of type 0x4E: the magic and footstep effects that follow the player. */
void updatePlayerEffect4E(TObj *o)
{
    unsigned char s = o->b04;
    switch (s) {
    case 0:
        o->box0 = 0;
        o->box1 = 0;
        o->box2 = 0;
        o->box3 = 0;
        o->b04++;
        break;
    case 1:
        ObjCullRegister(o);
        break;
    case 2:
        o->b04 = s + 1;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern unsigned char PLAYER;
extern void playerEffect4EInit(TObj *);
extern void playerEffect4EDispatchB(TObj *);
extern void ObjFree(TObj *);

/* Handler of type 0x4E: the magic and footstep effects that follow the player. */
void updatePlayerEffect4E(TObj *o)
{
    switch (o->b04) {
    case 0:
        playerEffect4EInit(o);
        break;
    case 1:
        if (PLAYER != 5)
            playerEffect4EDispatchB(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
