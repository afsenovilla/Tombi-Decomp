// FUNC 8012d4ac 732 X004
// MATCHING 8012d4ac 732
#include "spad.h"
#include "TOBJ.H"

extern void *D_80135748[], *D_8013577C[], *D_801357CC[], *D_801357D8[];
extern int GetClut(int, int);
extern void AnimLoadDuration(TObj *o);
extern int ObjCullRegister(TObj *o);
extern void freeObjectLayer2(TObj *o);
extern void cableOwnerThanksTalk(TObj *o);
extern void singingMinerRumorTalk(TObj *o);
extern void homeSweetHomeTalk(TObj *o);
extern void mermaidSightingTalk(TObj *o);
extern void ownHouseThiefTalk(TObj *o);
extern void villagerRewardTalk(TObj *o);
extern void lostBossItemNpcTalk(TObj *o);
extern void lostTreasureBossTalk(TObj *o);

/* Handler of the villagers freed from the mansion, each one with their conversation. */
void updateFreedVillager(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->active = 3;
        switch (o->b0c) {
        case 0:
            o->box0 = 6;
            o->box1 = 0xc;
            o->box2 = 0x18;
            o->box3 = 0x20;
            o->w1e = 1;
            o->b0d = 1;
            o->w08 = GetClut(0x120, 0x1e0);
            o->wac = 0;
            o->anim = D_80135748[0];
            break;
        case 1:
            o->box0 = 6;
            o->box1 = 0xc;
            o->box2 = 8;
            o->box3 = 0x10;
            o->w1e = 2;
            o->b0d = 1;
            o->w08 = GetClut(0x120, 0x1e1);
            o->wac = 0;
            o->anim = D_8013577C[0];
            break;
        case 2:
            o->box0 = 0xa;
            o->box1 = 0x14;
            o->box2 = 0x1a;
            o->box3 = 0x22;
            o->w1e = 3;
            o->b0d = 1;
            o->w08 = GetClut(0x120, 0x1e2);
            o->wac = 7;
            o->anim = D_801357CC[0];
            break;
        case 3:
            o->box0 = 0x10;
            o->box1 = 0x20;
            o->box2 = 0x18;
            o->box3 = 0x30;
            o->w1e = 4;
            o->b0d = 1;
            o->w08 = GetClut(0x120, 0x1e3);
            o->wac = 0;
            o->anim = D_801357D8[0];
            break;
        }
        o->d3c = SPAD.i2dc;
        AnimLoadDuration(o);
        break;
    case 1:
        ObjCullRegister(o);
        switch (o->subtype) {
        case 0: cableOwnerThanksTalk(o); break;
        case 1: singingMinerRumorTalk(o); break;
        case 2: homeSweetHomeTalk(o); break;
        case 3: mermaidSightingTalk(o); break;
        case 4: ownHouseThiefTalk(o); break;
        case 5: villagerRewardTalk(o); break;
        case 6: lostBossItemNpcTalk(o); break;
        case 7: lostTreasureBossTalk(o); break;
        }
        break;
    case 2:
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
