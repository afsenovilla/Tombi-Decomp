// FUNC 80118338 80 X017
// MATCHING 80118338 80
#include "TOBJ.H"
extern void AnimAdvance(TObj *);
extern void raftReturnTalk(TObj *);

/* Runs the character with the raft. */
void stepRaftReturnTalk(TObj *o)
{
    switch (o->step) {
    case 0:
        AnimAdvance(o);
        break;
    case 1:
        raftReturnTalk(o);
        break;
    }
}
