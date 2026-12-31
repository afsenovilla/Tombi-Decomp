// FUNC 8011afb4 644 X006
// MATCHING 8011afb4 644
typedef struct L { char p[0x30]; int d30; char q[0x94 - 0x34]; struct L *next; } L;
typedef struct { char p[4]; int d4; } H;
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[2];
    unsigned char b0a;
    char p0b[0x20 - 0xb];
    short timer;
    char p22[0x74 - 0x22];
    short w74, w76, w78;
    char p7a[0x94 - 0x7a];
    L *next;
    char p98[0xa0 - 0x98];
    int da0;
    char pa4[4];
    int da8;
    char pac[0xc4 - 0xac];
    int dc4, dc8;
    short wcc;
} O;
extern H *D_1F80031C[];
extern char MODEL_PRIM_BUFFERS[];
extern void copyModelPrimGroups(int, int);
extern void subtractScaledVertices(int, int, int);

/* Prepares the model of the bike's body for its movement. */
int motocrossBikeBobInit(O *o)
{
    L *p;
    H *h;
    int k;

    switch (o->substep) {
    case 0:
        o->w74 = 0x300;
        o->w78 = -0x48;
        o->w76 = 0;
        o->b0a = 0x16;
        o->substep++;
        {
            /* debt: pins the base load in v1 (v0/v1 swap of two single-set block temps otherwise; o39) */
            register int t asm("$3") = (int)D_1F80031C[0];
            o->dc8 = t + D_1F80031C[0]->d4;
        }
        o->dc4 = (int)MODEL_PRIM_BUFFERS;
        o->da8 = (int)MODEL_PRIM_BUFFERS;
        copyModelPrimGroups(o->da0, o->dc4);
        return 0;
    case 1:
        o->w76 += o->w74;
        o->w74 += o->w78;
        p = o->next;
        p->d30 += -0xa000;
        p = p->next;
        p->d30 += -0xa000;
        p = p->next;
        p->d30 += 0xa000;
        p = p->next;
        p->d30 += 0xa000;
        if (o->w76 > 0x1000) {
            o->w76 = 0x1000;
            o->timer = 0xc;
            o->substep++;
        }
        goto common;
    case 2:
        if (--o->timer == -1) {
            o->w74 = 0x300;
            o->w78 = -0x48;
            o->substep++;
        }
        return 0;
    case 3:
        o->w76 -= o->w74;
        o->w74 += o->w78;
        p = o->next;
        p->d30 += 0xa000;
        p = p->next;
        p->d30 += 0xa000;
        p = p->next;
        p->d30 -= 0xa000;
        p = p->next;
        p->d30 -= 0xa000;
        if (o->w76 < 0) {
            o->w76 = 0;
            o->substep++;
        }
    common:
        o->wcc = o->w76;
        copyModelPrimGroups(o->da0, o->dc4);
        subtractScaledVertices(o->dc4, o->dc8, o->wcc);
        return 0;
    case 4:
        o->b0a = 0x15;
        o->substep = 0;
        return 1;
    }
    return 0;
}
