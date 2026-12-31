// FUNC 8013bc24 380 X001
// MATCHING 8013bc24 380
#include "gcd.h"
#include "TOBJ.H"

void initRaceEventObj(TObj *o);
short checkRaceEventTrigger(TObj *o);
void raceStartCountdown(TObj *o);
void raceOfferRematch(TObj *o);
void raceStartRematch(TObj *o);
void raceResult(TObj *o);
void PoolFree_1F800210(TObj *o);

/* Controller of the race event: creates the rival and runs its scenes. */
void updateRaceEventObj(TObj *o)
{
    switch (o->b04) {
    case 0:
        initRaceEventObj(o);
        break;
    case 1:
        if (checkRaceEventTrigger(o)) {
            switch (GCD.bce59) {
            case 1:
                switch (GCD.bcede) {
                case 0:
                    raceStartCountdown(o);
                    break;
                case 1:
                    raceResult(o);
                    break;
                }
                break;
            case 2:
                if (GCD.bcede == 0) {
                    raceOfferRematch(o);
                }
                break;
            case 3:
                if (GCD.bcede == 0) {
                    raceStartRematch(o);
                }
                break;
            case 0xff:
                raceResult(o);
                break;
            }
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
