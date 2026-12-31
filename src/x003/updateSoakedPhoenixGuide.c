// FUNC 801332cc 380 X003
// MATCHING 801332cc 380
#include "gcd.h"
#include "TOBJ.H"
#include "gamestate.h"

extern void spawnSoakedPhoenixGuideNpcs(TObj *);
extern void soakedPhoenixGuideIntroScene(TObj *);
extern void soakedPhoenixGuideTalk(TObj *);
extern void phoenixSpiritHintTalkB(TObj *);
extern void soakedPhoenixGuideSection1Scene(TObj *);
extern void flameBlockedNpcTalk(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the Phoenix guide's event. */
void updateSoakedPhoenixGuide(TObj *o)
{
    switch (o->b04) {
    case 0:
        spawnSoakedPhoenixGuideNpcs(o);
        o->b04++;
        if (GAME.selectedSection == 0 && GCD.bcdc1 == 0) o->step = 2;
        break;
    case 1:
        if (GAME.selectedSection == 0) {
            switch (o->step) {
            case 0:
                soakedPhoenixGuideIntroScene(o);
                break;
            case 1:
                soakedPhoenixGuideTalk(o);
                break;
            case 2:
                phoenixSpiritHintTalkB(o);
                break;
            }
        } else if (GAME.selectedSection == 1) {
            if (o->step == 0) soakedPhoenixGuideSection1Scene(o);
        } else {
            flameBlockedNpcTalk(o);
        }
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
