// FUNC 800fde6c 184 I0NFO2
// MATCHING 800fde6c 184
#include "TOBJ.H"
extern void PoolFree_1F800210(TObj *o);
extern void AnimAdvance(TObj *o);
extern void spawnNpcSet10(TObj *o);

/* Handler of the controller of the Civilization Village: creates its character. */
void updateNpcSet10(TObj *o)
{
    switch (o->b04) {
    case 0:
        spawnNpcSet10(o);
        o->b04++;
        break;
    case 1:
        if (o->step == 0) AnimAdvance(o);
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
