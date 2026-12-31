// FUNC 800370a4 268 MAIN0
// MATCHING 800370a4 268
#include "plx.h"
#include "TOBJ.H"
typedef struct { char p[0xc]; unsigned char b; } G338;
extern G338 *WEAPON_STATE;
extern unsigned char *PLAYER_EXT;
void weapon8to9Init(TObj *o);
void ObjCullRegister(TObj *o);
void weapon8to9Update(TObj *o);
void freeObjectLayer1(TObj *o);

/* Handler of weapon types 8 and 9: sets the grapple up, updates it and removes it when it ends. */
void weapon8to9ObjTick(TObj *o)
{
    if (PLX.b60ff) o->b04 = 2;
    switch (o->b04) {
    case 0:
        weapon8to9Init(o);
        o->b04++;
        break;
    case 1:
        ObjCullRegister(o);
        weapon8to9Update(o);
        break;
    case 2:
        WEAPON_STATE->b = 0;
        *PLAYER_EXT = 0;
#if defined(VERSION_SLPS_01144)
        { extern unsigned char D_800A7C4B; if ((signed char)--D_800A7C4B < 0) D_800A7C4B = 0; }   /* JP: PLX.b611b at PLX + 0x13 */
#else
        if ((signed char)--PLX.b611b < 0) PLX.b611b = 0;
#endif
        o->b04 = 3;
        break;
    case 3:
        freeObjectLayer1(o);
        break;
    }
}
