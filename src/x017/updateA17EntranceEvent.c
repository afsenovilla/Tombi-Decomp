// FUNC 80118880 140 X017
// MATCHING 80118880 140
#include "TOBJ.H"
extern void a17EntranceEventStep(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the scene of the entrance. */
void updateA17EntranceEvent(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        break;
    case 1:
        a17EntranceEventStep(o);
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
