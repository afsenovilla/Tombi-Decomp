// FUNC 800feb28 168 I0NFO2
// MATCHING 800feb28 168
#include "TOBJ.H"
extern void PoolFree_1F800210(TObj *o);
extern void spawnNpcSet11(TObj *o);
extern void stepNpcSet11(TObj *o);

/* Handler of the controller of the Hidden Village: creates its characters and runs its scenes. */
void updateNpcSet11(TObj *o)
{
    switch (o->b04) {
    case 0:
        spawnNpcSet11(o);
        o->b04++;
        break;
    case 1:
        stepNpcSet11(o);
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
