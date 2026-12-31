// FUNC 801162d0 200 X013
// MATCHING 801162d0 200
/* debt: second extern name D_1F8000F0_b for the clamp stores (game reloads lui per access, no CSE of the address) */
#include "TOBJ.H"
#include "gamestate.h"
typedef struct {
    char pad[0x2c];
    short xmin, xmax, ymin, ymax;
    Fix16 *pos;
} Cam;
extern TObj PLAYER;
extern Fix16 VIEW_CAMERA_Y_FIX;
extern int D_1F8000F0_b;
extern void updateAreaScroll(Cam *);

/* Runs the camera controller of each section of area 9. */
void dispatchAreaScroll(Cam *c)
{
    TObj *pl;

    if (GAME.selectedSection == 0) {
        updateAreaScroll(c);
        return;
    }
    pl = &PLAYER;
    c->pos->raw = pl->h->raw;
    if (c->xmax < c->pos->p.whole) {
        c->pos->raw = c->xmax << 16;
    } else if (c->pos->p.whole < c->xmin) {
        c->pos->raw = c->xmin << 16;
    }
    VIEW_CAMERA_Y_FIX.raw = pl->y.raw;
    if (VIEW_CAMERA_Y_FIX.p.whole > c->ymax) {
        D_1F8000F0_b = c->ymax << 16;
    } else if (VIEW_CAMERA_Y_FIX.p.whole < c->ymin) {
        D_1F8000F0_b = c->ymin << 16;
    }
}
