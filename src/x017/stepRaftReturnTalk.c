// FUNC 80118338 80 X017
// MATCHING 80118338 80
#include "TOBJ.H"
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern void raftReturnTalk(TObj *);

/* Runs the character with the raft. */
void stepRaftReturnTalk(TObj *o)
{
    switch (o->step) {
    case 0:
        FUN_8001fec0(o);
        break;
    case 1:
        raftReturnTalk(o);
        break;
    }
}
