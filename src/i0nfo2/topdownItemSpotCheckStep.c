// FUNC 800ee4bc 408 I0NFO2
// MATCHING 800ee4bc 408
#include "TOBJ.H"
extern void AnimLoadDuration(TObj *o);
extern void addItemToInventory(int item, int a, int b);
extern void printInfoMessage(int a, int b);
extern unsigned char D_8009D064[];
extern unsigned char D_8009D0AA;
extern unsigned char D_8009D0C8;
extern unsigned char D_8009D0D0;
extern unsigned char D_8009D0D1;
extern short TOPDOWN_ITEM_SPOT_DEFS[][4];
extern short TOPDOWN_ITEM_SPOT_KINDS[];
extern void *TOPDOWN_ITEM_SPOT_ANIMS[];

/* When the player touches the spot, checks if they have the item it needs and gives the prize. */
void topdownItemSpotCheckStep(TObj *o)
{
    int ok;
    switch (o->state) {
    case 0:
        o->anim = TOPDOWN_ITEM_SPOT_ANIMS[TOPDOWN_ITEM_SPOT_DEFS[o->subtype][0]];
        AnimLoadDuration(o);
        o->b68 = 0;
        o->state++;
        break;
    case 1:
        if (o->b68 != 0) {
            switch (TOPDOWN_ITEM_SPOT_KINDS[o->b0c]) {
            case 0:
                ok = D_8009D0AA != 0;
                break;
            case 1:
                ok = D_8009D0C8 != 0;
                break;
            case 2:
                ok = D_8009D0D0 != 0;
                break;
            case 3:
                ok = D_8009D0D1 != 0;
                break;
            default:
                printInfoMessage(0, 2);
                ok = 0;
                break;
            }
            if (ok) {
                D_8009D064[o->b0c] = 2;
                addItemToInventory(TOPDOWN_ITEM_SPOT_DEFS[o->subtype][1], 1, 1);
                o->step = 2;
                o->state = 0;
            }
        }
        o->b68 = 0;
        break;
    }
}
