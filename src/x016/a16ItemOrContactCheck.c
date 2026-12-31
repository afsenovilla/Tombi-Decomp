// FUNC 80118824 116 X016
// MATCHING 80118824 116
#include "gvars.h"
#include "TOBJ.H"
extern unsigned char D_8009D12F;

/* Starts a conversation when the player talks to the character, or the squeezing when they use the
 * bananas. */
void a16ItemOrContactCheck(TObj *o)
{
    if (GVARS.useItemPending != 0) {
        if (GVARS.useItemId == 3 && D_8009D12F == 0) {
            o->step = 2;
            o->state = 0;
        }
        GVARS.useItemPending = 0;
    } else if (o->b68 != 0) {
        o->step = 1;
        o->state = 0;
    }
}
