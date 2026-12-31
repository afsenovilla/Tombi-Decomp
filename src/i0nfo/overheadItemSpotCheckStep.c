// FUNC 800ee0f0 380 I0NFO
// MATCHING 800ee0f0 380
#include "TOBJ.H"
extern void AnimLoadDuration(TObj *o);
extern void addItemToInventory(int a, int b, int c);
extern void printInfoMessage(int a, int b);
extern unsigned char D_8009D064[];
extern unsigned char D_8009D0AA, D_8009D0C8, D_8009D0D0, D_8009D0D1;
extern signed char PLAYER_SUBSTATE[], PLAYER_STEP[], D_800A60E4[];
extern short OVERHEAD_ITEM_SPOT_KINDS[];
extern void *OVERHEAD_ITEM_SPOT_ANIM;

/* When the player touches the spot, checks if they have the item it needs and gives the prize. */
void overheadItemSpotCheckStep(TObj *o)
{
    int got;
    switch (o->state) {
    case 0:
        o->anim = OVERHEAD_ITEM_SPOT_ANIM;
        AnimLoadDuration(o);
        o->b68 = 0;
        o->state++;
        break;
    case 1:
        if (o->b68 != 0) {
            switch (OVERHEAD_ITEM_SPOT_KINDS[o->b0c]) {
            case 0:
                got = D_8009D0AA != 0;
                break;
            case 1:
                got = D_8009D0C8 != 0;
                break;
            case 2:
                got = D_8009D0D0 != 0;
                break;
            case 3:
                got = D_8009D0D1 != 0;
                break;
            default:
                printInfoMessage(0, 2);
                got = 0;
                break;
            }
            if (got) {
                D_8009D064[o->b0c] = 2;
                addItemToInventory(7, 1, 1);
                o->step = 2;
                o->state = 0;
            }
            D_800A60E4[0] = 0;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
        }
        o->b68 = 0;
        break;
    }
}
