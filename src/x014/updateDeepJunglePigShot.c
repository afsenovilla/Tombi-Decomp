// FUNC 801251b4 1072 X014
// MATCHING 801251b4 1072
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
extern void *D_8012A004[];
extern TObj *allocObjectLayer2(void);
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_8001fec0(TObj *); /* AnimAdvance */
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void freeObjectLayer2(TObj *);
extern void deepJunglePigShotHop(TObj *);
extern void deepJunglePigShotSubtype2Step(TObj *);

/* Sets the collision box of the object. */
static __inline__ void setbox(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a;
    o->box1 = b;
    o->box2 = c;
    o->box3 = d;
}

#define SPAWN(o, st, c) { \
    TObj *e = allocObjectLayer2(); \
    if (e) { \
        e->active = 2; \
        e->type = 0x50; \
        e->subtype = st; \
        e->b0c = c; \
        e->a.raw = o->a.p.whole << 16; \
        e->y.raw = o->y.p.whole << 16; \
        e->b.raw = o->b.p.whole << 16; \
        e->animFrame = o->animFrame & 1; \
    } }

/* Creates another object and ends this one. */
static __inline__ void fin(TObj *o, unsigned char st, unsigned char n)
{
    SPAWN(o, st, 1);
    o->b04 = n;
    o->y.p.whole -= 8;
}

/* Creates a second shot and ends this one. */
static __inline__ void sp2(TObj *o, unsigned char st)
{
    SPAWN(o, st, 0);
    fin(o, st, 3);
}

/* Handler of the shots of the Evil Pig of the jungle. */
void updateDeepJunglePigShot(TObj *o)
{
    switch (o->b04) {
    case 0:
        switch (o->subtype) {
        case 0:
            o->active = 1;
            setbox(o, 0x10, 0x20, 0x10, 0x20);
            o->b0a = 0;
            o->b0d = 0x80;
            break;
        case 1:
            setbox(o, 8, 0x10, 10, 0x14);
            o->b0a = 2;
            o->b0d = 0;
            break;
        case 2:
            o->active = 1;
            setbox(o, 0x10, 0x18, 4, 8);
            o->b0a = 10;
            o->velX = 0xc0;
            o->ba5 = 0;
            o->ba6 = 0;
            o->ba7 = 0;
            o->b0d = 0x80;
            break;
        }
        *(signed char *)&o->b0f = -12;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->w1e = 1;
        o->b04++;
        o->d3c = ((int*)&SPAD.i2dc)[0];
        o->anim = D_8012A004[o->subtype];
        FUN_8001fe6c(o);
        break;
    case 1:
        switch (o->subtype) {
        case 0:
            if (GVARS.b42 == 1) goto anim;
            if (!FUN_8001fec0(o)) goto anim;
            o->y.p.whole += 8;
            sp2(o, 2);
            goto anim;
        case 1:
            if (GVARS.b42 != 1) deepJunglePigShotHop(o);
            goto anim;
        case 2:
            if (GVARS.b42 == 1) {
                if (o->visible == 1) FUN_800202b4(o);
            } else {
                deepJunglePigShotSubtype2Step(o);
                if (o->visible == 1) goto anim;
            }
            break;
        }
        break;
    case 2:
        if (GVARS.b42 == 1) {
        anim:
            FUN_800202b4(o);
            break;
        }
        FUN_800202b4(o);
        if (o->subtype == 1) {
            SPAWN(o, 0, 0);
            o->b04++;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
