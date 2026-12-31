// FUNC 8012dedc 476 X000
// MATCHING 8012dedc 476
typedef struct {
    char p0[1]; unsigned char vis; char p1[2]; unsigned char st, step; char p2[4]; unsigned char b0a; char p3[2]; unsigned char b0d; char p4; unsigned char b0f;
    char p5[0x1e - 0x10]; unsigned short w1e; char p6[2]; int anim; char p7[0x3c - 0x28]; int d3c; char p8[0x68 - 0x40]; unsigned char b68, b69, p9, b6b;
    unsigned short w6c, w6e, w70, w72;
} O;
extern int G2d4[], CHICK_ANIM;
extern void AnimLoadDuration(O *), ObjCullRegister(O *), chickDropToGround(O *), chickWander(O *), AnimAdvance(O *), setAreaFlagBit(int), freeObjectLayer2(O *);
extern int isObjectInView(O *);
extern void addItemToInventory(int, int, int);

/* Handler of a chick, which wanders and can be caught. */
void updateChick(O *o)
{
    unsigned char c = o->st;
    switch (c) {
    case 0:
        o->w6c = 6;
        o->w6e = 0xc;
        o->w70 = 6;
        o->w72 = 0xc;
        o->w1e = 0xb;
        o->d3c = G2d4[0];
        o->b0a = 0;
        o->b0d = 0;
        o->b69 = 0;
        o->b68 = 0;
        o->anim = CHICK_ANIM;
        *(signed char *)&o->b0f = -9;
        AnimLoadDuration(o);
        if (isObjectInView(o))
            o->st = o->st + 1;
        break;
    case 1:
        ObjCullRegister(o);
        if (o->vis != 0) {
            switch (o->step) {
            case 0:
                chickDropToGround(o);
                break;
            case 1:
                chickWander(o);
                break;
            }
        }
        break;
    case 2:
        ObjCullRegister(o);
        if (o->vis != 0) {
            switch (o->step) {
            case 0:
                o->step = 1;
                break;
            case 1:
                AnimAdvance(o);
                break;
            case 2:
                addItemToInventory(0, 1, 1);
                setAreaFlagBit(o->b6b);
                o->st = 3;
                break;
            }
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
