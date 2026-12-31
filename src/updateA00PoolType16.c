// FUNC 8011b0d4 268 X000
// MATCHING 8011b0d4 268
#include "TOBJ.H"
extern int DAT_1f8002d4[];
extern void *A00_POOL_TYPE16_ANIMS[];
extern int ObjCullRegister();
extern void AnimAdvance();
extern void AnimLoadDuration();
extern void ObjFree();

/* Handler of another short animated effect of area 0. */
void updateA00PoolType16(TObj *o)
{
    unsigned char t = o->b04;
    int iv;
    void *pv;
    switch (t) {
    case 0:
        o->b04 = t + 1;
        o->b0a = 1;
        o->d64 = 0x1400;
        o->animFrame = 1;
        o->b0d = 0;
        o->w1e = 0xc;
        iv = DAT_1f8002d4[0];
        o->b0f = 0;
        pv = A00_POOL_TYPE16_ANIMS[0];
        o->d3c = iv;
        o->anim = pv;
        AnimLoadDuration(o);
        o->timer = 0x3c;
        break;
    case 1:
        if (ObjCullRegister(o)) {
            AnimAdvance(o);
            if (--o->timer != -1)
                break;
        }
        o->b04 = 3;
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
