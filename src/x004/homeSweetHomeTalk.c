// FUNC 8012c3d0 420 X004
// MATCHING 8012c3d0 420
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern char D_80135834[];
extern char D_80135848[];
extern char D_80135850[];
extern char D_80135858[];
extern char D_80135860[];
extern char D_80135868[];
extern char D_80135898[];
extern char D_801358A0[];
extern char D_801358B0[];
extern char D_801358B8[];
extern char D_801358C8[];
static void *D_80135750[11] = {
    D_80135834, D_80135848, D_80135850, D_80135858,
    D_80135860, D_80135868, D_80135898, D_801358A0,
    D_801358B0, D_801358B8, D_801358C8,
};
extern void *D_80135748[];
extern TObj *showMessageBoxDirect(int, int, void *);
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);

/* Conversation with a character who is glad to be home and says that the mermaid is above. */
void homeSweetHomeTalk(TObj *o)
{
    switch (o->state) {
    case 0:
        o->animFrame = 1;
        o->b68 = 0;
        if (((unsigned char*)&GCD.bce22)[0] && ((unsigned char*)&GCD.bce3d)[0] != 0xff) o->state = 3;
        else o->state = 1;
        break;
    case 1:
        if (o->b68) {
            o->state++;
            ((unsigned char*)&GVARS.b3f)[0] = 1;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->d90 = (int)showMessageBoxDirect(5, 7, &o->a);
            o->wac = 2;
            o->animFrame = o->b68 & 1;
            o->anim = D_80135750[0];
            AnimLoadDuration(o);
        }
        break;
    case 3:
        if (o->b68) {
            o->state++;
            ((unsigned char*)&GVARS.b3f)[0] = 1;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->d90 = (int)showMessageBoxDirect(5, 8, &o->a);
            o->wac = 2;
            o->animFrame = o->b68 & 1;
            o->anim = D_80135750[0];
            AnimLoadDuration(o);
        }
        break;
    case 2:
    case 4:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            ((unsigned char*)&GVARS.b3f)[0] = 0;
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->wac = 0;
            o->anim = D_80135748[0];
            o->state = 0;
        }
        break;
    }
}
