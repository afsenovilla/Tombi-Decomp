// FUNC 8003e960 848 MAIN0
// MATCHING 8003e960 848
// VERSION SLPS_01144 slps01144 8003F598 744
#if defined(VERSION_SLPS_01144)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { short h; short v; } VT;
extern VT L5_TYPE09_ITEM_VEL_TABLE[];
extern unsigned char REWARD_HANDLER_BY_SUBTYPE[];
extern void rewardNone();
extern void rewardItem();
extern void rewardHeart();
extern void rewardEffectOnly();
extern void rewardBakedYam();
extern void rewardDirtyMirror();
extern void rewardVitalityMaxUp();
extern void rewardWoodBoomerang();
extern void rewardStoneBoomerang();
extern void rewardIronBoomerang();
extern void rewardOneUp();
extern void rewardGoldenBowl();
extern void rewardBitingPlantFlower();
extern void rewardGrapple();
extern void rewardGrappleJack();
extern void rewardCrystalBalls();
extern void rewardMysteriousMushroom();
extern void rewardFlowerSeeds();
extern void rewardPigBag();
extern void rewardConditionalItem();
extern void rewardJewel();
extern void rewardSafeMushroom();
extern void rewardAnimalDash();
extern void rewardPants();
static void (*REWARD_HANDLERS[24])(TObj *) = {
    rewardNone, rewardItem, rewardHeart, rewardEffectOnly,
    rewardBakedYam, rewardDirtyMirror, rewardVitalityMaxUp, rewardWoodBoomerang,
    rewardStoneBoomerang, rewardIronBoomerang, rewardOneUp, rewardGoldenBowl,
    rewardBitingPlantFlower, rewardGrapple, rewardGrappleJack, rewardCrystalBalls,
    rewardMysteriousMushroom, rewardFlowerSeeds, rewardPigBag, rewardConditionalItem,
    rewardJewel, rewardSafeMushroom, rewardAnimalDash, rewardPants,
};
extern void initItemObject(TObj *);
extern int ObjCullRegister(TObj *);
extern void ObjApplyVelocity(TObj *);
extern short TileCollideAt(TObj *, short, short);
extern void AnimAdvance(TObj *);
extern void setSectionFlagBit(int);
extern void freeObjectLayer5(TObj *);

/* Handler of layer 5 type 9: an item that falls to the ground and marks its section flag when taken. */
void probeTileShapeThreePoints(TObj *o)
{
    int k;
    switch (o->b04) {
    case 0:
        initItemObject(o);
        o->timer = 30;
        o->step = 0;
        o->b04++;
        break;
    case 1:
        if (o->subtype == 2 && o->b0c >= 4)
            k = 0x1c;
        k = 8;
        if (ObjCullRegister(o) == 0)
            break;
        switch (o->step) {
        case 0:
            ObjApplyVelocity(o);
            if (o->velV <= 0x800)
                o->velV += 0x20;
            if (o->b68 & 1) {
                o->b68 = 0;
                o->velH = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].h;
                o->velV = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].v;
            } else if (o->b69 & 1) {
                o->b69 = 0;
                if (o->velV <= 0x100) {
                    o->active = 2;
                    o->step++;
                } else {
                    o->velV = -o->velV / 4;
                }
            } else if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + k)) {
                if (o->velV <= 0x100) {
                    o->active = 2;
                    o->step++;
                } else {
                    o->velV = -o->velV / 4;
                }
            }
            if (o->subtype == 0x94 && GAME.selectedSection == 3 && o->y.p.whole >= -0x3bf) {
                o->y.p.whole = -0x3c0;
                o->active = 2;
                o->step++;
            }
            break;
        case 1:
            if (o->b68 & 1) {
                o->b68 = 0;
                o->velH = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].h;
                o->velV = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].v;
                o->step = 0;
            }
            break;
        }
        AnimAdvance(o);
        if (o->timer && --o->timer == 0)
            o->active = 1;
        break;
    case 2:
        if (o->b0c & 0x8000) {
            setSectionFlagBit(o->b6b);
            o->b0c &= 0x7f;
        }
        REWARD_HANDLERS[REWARD_HANDLER_BY_SUBTYPE[o->subtype]](o);
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#endif
#else
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { short h; short v; } VT;
extern VT L5_TYPE09_ITEM_VEL_TABLE[];
extern unsigned char REWARD_HANDLER_BY_SUBTYPE[];
extern void rewardNone();
extern void rewardItem();
extern void rewardHeart();
extern void rewardEffectOnly();
extern void rewardBakedYam();
extern void rewardDirtyMirror();
extern void rewardVitalityMaxUp();
extern void rewardWoodBoomerang();
extern void rewardStoneBoomerang();
extern void rewardIronBoomerang();
extern void rewardOneUp();
extern void rewardGoldenBowl();
extern void rewardBitingPlantFlower();
extern void rewardGrapple();
extern void rewardGrappleJack();
extern void rewardCrystalBalls();
extern void rewardMysteriousMushroom();
extern void rewardFlowerSeeds();
extern void rewardPigBag();
extern void rewardConditionalItem();
extern void rewardJewel();
extern void rewardSafeMushroom();
extern void rewardAnimalDash();
extern void rewardPants();
static void (*REWARD_HANDLERS[24])(TObj *) = {
    rewardNone, rewardItem, rewardHeart, rewardEffectOnly,
    rewardBakedYam, rewardDirtyMirror, rewardVitalityMaxUp, rewardWoodBoomerang,
    rewardStoneBoomerang, rewardIronBoomerang, rewardOneUp, rewardGoldenBowl,
    rewardBitingPlantFlower, rewardGrapple, rewardGrappleJack, rewardCrystalBalls,
    rewardMysteriousMushroom, rewardFlowerSeeds, rewardPigBag, rewardConditionalItem,
    rewardJewel, rewardSafeMushroom, rewardAnimalDash, rewardPants,
};
extern void initItemObject(TObj *);
extern int ObjCullRegister(TObj *);
extern void ObjApplyVelocity(TObj *);
extern short TileCollideAt(TObj *, short, short);
extern void AnimAdvance(TObj *);
extern void setSectionFlagBit(int);
extern void freeObjectLayer5(TObj *);

/* Handler of layer 5 type 9: an item that falls to the ground and marks its section flag when taken. */
void updateL5Type09Item(TObj *o)
{
    int k;
    switch (o->b04) {
    case 0:
        initItemObject(o);
        o->timer = 30;
        o->step = 0;
        o->b04++;
        break;
    case 1:
        k = 8;
        if (o->subtype == 2 && o->b0c >= 4)
            k = 0x1c;
        if (ObjCullRegister(o) == 0)
            break;
        switch (o->step) {
        case 0:
            ObjApplyVelocity(o);
            if (o->velV <= 0x800)
                o->velV += 0x20;
            if (o->b68 & 1) {
                o->b68 = 0;
                o->velH = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].h;
                o->velV = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].v;
            } else if (o->b69 & 1) {
                o->b69 = 0;
                if (o->velV <= 0x100) {
                    o->active = 2;
                    o->step++;
                } else {
                    o->velV = -o->velV / 4;
                }
            } else if (o->velV >= 0) {
                if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + k)) {
                    if (o->velV <= 0x100) {
                        o->active = 2;
                        o->step++;
                    } else {
                        o->velV = -o->velV / 4;
                    }
                }
            }
            if (o->subtype == 0x94 && GAME.selectedSection == 3 && o->y.p.whole >= -0x3bf) {
                o->y.p.whole = -0x3c0;
                o->active = 2;
                o->step++;
            }
            break;
        case 1:
            if (o->b68 & 1) {
                o->b68 = 0;
                o->velH = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].h;
                o->velV = L5_TYPE09_ITEM_VEL_TABLE[o->animFrame].v;
                o->step = 0;
            }
            break;
        }
        AnimAdvance(o);
        if (o->timer && --o->timer == 0)
            o->active = 1;
        break;
    case 2:
        if (o->b0c & 0x80) {
            setSectionFlagBit(o->b6b);
            o->b0c &= 0x7f;
        }
        REWARD_HANDLERS[REWARD_HANDLER_BY_SUBTYPE[o->subtype]](o);
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#endif
