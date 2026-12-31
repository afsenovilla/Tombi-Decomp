// FUNC 80125c50 348 X010
// MATCHING 80125c50 348
#include "gvars.h"
#include "TOBJ.H"
extern unsigned char GVARS_USE_ITEM_ID;
extern void initLostHatMan(TObj *);
extern void lostHatManTalk(TObj *);
extern int ObjCullRegister(TObj *);
extern int AnimAdvance(TObj *);
extern void freeObjectLayer2(TObj *);

/* Checks if the player is using the item that this place needs. */
static __inline__ int chk(void)
{
    return GVARS.useItemPending == 1 && GVARS_USE_ITEM_ID == 0x9f;
}

/* Handler of the man who lost his hat. */
void updateLostHatMan(TObj *o)
{
    switch (o->b04) {
    case 0:
        initLostHatMan(o);
        break;
    case 1:
        ObjCullRegister(o);
        if (o->b0c == 0x28) {
            switch (o->step) {
            case 0:
                if (o->b68 || chk()) o->step++;
                break;
            case 1:
                lostHatManTalk(o);
                break;
            }
        }
        if (o->anim && o->active) AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
