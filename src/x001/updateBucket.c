// FUNC 8011fb10 620 X001
// MATCHING 8011fb10 620
#include "gcd.h"
#include "TOBJ.H"
typedef struct {
    unsigned short b0, b1, b2, b3, w1e;
    short idx;
    void **tab;
} Ent;
extern Ent BUCKET_DEFS[];
extern int SPR_DATA[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_8001fec0(TObj *); /* AnimAdvance */
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void FUN_80018838(TObj *); /* ObjFreeDup */
extern void bucketFillWithWater(TObj *);
extern void bucketThrowWater(TObj *);

/* Handler of the bucket: filling it and throwing the water. */
void updateBucket(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->box0 = BUCKET_DEFS[o->subtype].b0;
        o->box1 = BUCKET_DEFS[o->subtype].b1;
        o->box2 = BUCKET_DEFS[o->subtype].b2;
        o->box3 = BUCKET_DEFS[o->subtype].b3;
        o->w1e = BUCKET_DEFS[o->subtype].w1e;
        o->d3c = SPR_DATA[BUCKET_DEFS[o->subtype].idx];
        o->anim = *BUCKET_DEFS[o->subtype].tab;
        o->d8c = 0;
        o->b0d = 0;
        o->category |= 0x80;
        o->b0a = 2;
        FUN_8001fe6c(o);
        o->b04 = 1;
        break;
    case 1:
        FUN_800202b4(o);
        if (o->visible) {
            switch (o->step) {
            case 0:
                break;
            case 1:
                bucketFillWithWater(o);
                break;
            case 2:
                bucketThrowWater(o);
                break;
            }
        }
        break;
    case 2:
        FUN_800202b4(o);
        switch (o->step) {
        case 0:
            o->step = 1;
            break;
        case 1:
            FUN_8001fec0(o);
            break;
        case 2:
            o->step = 5;
            o->state = 0;
            break;
        case 3:
            o->b04 = 3;
            break;
        }
        break;
    case 3:
        GCD.bcef7 = 0;
        FUN_80018838(o);
        break;
    }
}
