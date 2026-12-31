// FUNC 800edce4 404 I0NFO3
// MATCHING 800edce4 404
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001FE6C(TObj *o); /* AnimLoadDuration */
extern unsigned char D_8009CE34[];
extern int SPR_DATA[];
typedef struct { unsigned char b0, b1, b2, b3; unsigned short w1e; short spad; void **anims; } EntD5C;
extern EntD5C TUNNEL_ACTOR_DEFS[];

/* Sets up a character of the tunnels, and removes it if its event is over. */
void tunnelActorInit(TObj *o)
{
    o->box0 = TUNNEL_ACTOR_DEFS[o->subtype].b0;
    o->box1 = TUNNEL_ACTOR_DEFS[o->subtype].b1;
    o->box2 = TUNNEL_ACTOR_DEFS[o->subtype].b2;
    o->box3 = TUNNEL_ACTOR_DEFS[o->subtype].b3;
    o->w1e = TUNNEL_ACTOR_DEFS[o->subtype].w1e;
    o->d3c = SPR_DATA[TUNNEL_ACTOR_DEFS[o->subtype].spad];
    o->anim = TUNNEL_ACTOR_DEFS[o->subtype].anims[U16(o, 0xB4)];
    func_8001FE6C(o);
    o->b6b = 0x7F;
    S8(o, 0xF) = -4;
    o->d8c = 0;
    o->b0d = 0;
    o->category |= 0x80;
    o->b04++;
    if (D_8009CE34[0] != 0) {
        int v = U16(o, 0xBA);
        if (v < 6) {
            if (v >= 4) {
                o->b04 = 3;
            }
        }
    }
}
