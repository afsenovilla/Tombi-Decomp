// FUNC 800f4e9c 52 X005
// MATCHING 800f4e9c 52
#include "TOBJ.H"
typedef struct { char p0[2]; short a; char p1[0xa]; short b; } G;
extern G *PLAYER_EXT;
extern unsigned char D_80115228[];

/* Sets the current and previous animation numbers from a table, by the speed. */
void playerSetAnimPairB(TObj *o)
{
    unsigned char *p = &D_80115228[o->wb2 * 2];
    G *g = PLAYER_EXT;
    g->b = p[0];
    g->a = p[1];
}
