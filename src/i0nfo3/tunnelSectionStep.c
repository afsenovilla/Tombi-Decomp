// FUNC 800e86ac 568 I0NFO3
// MATCHING 800e86ac 568
#include "TOBJ.H"
extern void tryStartItemInteraction(TObj *o, int a, int b);
extern void cameraModeHandler6B(TObj *o);
extern void cameraEventScrollHandler(TObj *o);
extern void tunnelClampPlayerToGates(TObj *o);
extern void (*D_80079AD0[])(TObj *o);
extern unsigned char GVARS_PLAYER_LANDED;
extern unsigned char D_8009CFED;
extern TObj PLAYER;
extern short PLAYER_X;
extern short PLAYER_Y;

/* Controller of the Underground Maze: camera, closed gates, scenes and its exits. */
void tunnelSectionStep(TObj *o)
{
    TObj *p = &PLAYER;
    switch (o->step) {
    case 0:
        *(int *)&o->anim = 0;
        *(int *)&o->timer = -0x1E00;
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraModeHandler6B(o);
        break;
    case 1:
        tunnelClampPlayerToGates(p);
        D_80079AD0[o->subtype](o);
#ifdef PORT2
        { extern int port_noclip; if (port_noclip) break; }   /* --noclip: the exits do not fire */
#endif
        if (PLAYER_X >= 0x448 && PLAYER_X < 0x478 && PLAYER_Y >= -0x474 && PLAYER_Y < -0x460) {
            tryStartItemInteraction(o, 1, 0);
        } else if (p->a.p.whole < 0x99 && p->y.p.whole >= -0x4FE && p->y.p.whole < -0x47E) {
            tryStartItemInteraction(o, 1, 1);
        } else if (p->a.p.whole < 0x99 && p->y.p.whole >= -0x2E8 && p->y.p.whole < -0x268) {
            D_8009CFED = 1;
            tryStartItemInteraction(o, 1, 2);
        } else if (p->a.p.whole >= 0x65F && p->a.p.whole < 0x6A7 && p->y.p.whole >= -0x2D0 && p->y.p.whole < -0x2BC) {
            tryStartItemInteraction(o, 1, 3);
        } else if (p->a.p.whole >= 0x667 && p->a.p.whole < 0x6AF && p->y.p.whole >= -0x4B0 && p->y.p.whole < -0x497) {
            tryStartItemInteraction(o, 1, 4);
        }
        break;
    case 2:
        cameraEventScrollHandler(o);
        break;
    }
}
