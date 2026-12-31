// FUNC 801298dc 56 X004
// MATCHING 801298dc 56
// VERSION PCPX_96084 tomba 80057BF4 56
// ASPSX.PCPX_96084 2.34
#include "TOBJ.H"
extern void scaredGoldVolunteerTalk(TObj *);

/* Runs the conversation of the character who is scared of the Evil Pigs. */
void stepScaredGoldVolunteerTalk(TObj *o)
{
    switch (o->step) {
    case 0:
        scaredGoldVolunteerTalk(o);
        break;
    case 1:
        scaredGoldVolunteerTalk(o);
        break;
    }
}
