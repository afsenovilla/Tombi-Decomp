// FUNC 80121bac 780 X010
// MATCHING 80121bac 780
#include "TOBJ.H"

extern void *BITING_PLANT_ANIMS[];
extern unsigned short BITING_PLANT_BOXES[];
extern unsigned char PLAYER_DRAW_DEPTH;
extern unsigned char PLAYER;
extern int ObjCullRegister(TObj *);
extern void bitingPlantSway(TObj *);
extern void bitingPlantLunge(TObj *);
extern void area10Type07SwingChain(TObj *);
extern void area10Type07StepDChain(TObj *);
extern void freeObjectLayer2(TObj *);

/* Checks if the object is near the player or the camera. */
static __inline__ int nearCam(TObj *o)
{
    short dv;
    if ((unsigned short)(o->d->p.whole - *(unsigned short *)0x1F800172 + 45) >= 91) return 0;
    dv = *(unsigned short *)0x1F80016E - o->y.p.whole;
    if (dv >= -31 || (unsigned short)(dv + 172) >= 173) return 0;
    return (unsigned short)(o->h->p.whole - *(unsigned short *)0x1F80016A + 16) < 33;
}

/* Handler of the biting plants and vines of the jungle: sway, lunge at the player and carry them. */
void updateA10BitingPlant(TObj *o)
{
    unsigned short *b;
    int r;

    switch (o->b04) {
    case 0:
        o->w1e = 12;
        o->animFrame = 1;
        o->b0d = 0;
        o->b0a = 2;
        o->anim = BITING_PLANT_ANIMS[o->subtype];
        b = &BITING_PLANT_BOXES[o->subtype * 4];
        o->d3c = ((struct { char pad[0x2d4]; int v; } *)0x1F800000)->v;
        o->box0 = *b++;
        o->box1 = *b++;
        o->box2 = b[0];
        o->box3 = b[1];
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->b6b = 0;
        o->b6a = 0;
        o->b69 = 0;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        o->d34 = o->y.p.whole;
        o->b04++;
        switch (o->subtype) {
        case 0:
            o->w7a = 2;
            break;
        case 1:
            o->w7a = -2;
            break;
        case 2:
            o->w7a = -1;
            o->active = 2;
            break;
        }
        break;
    case 1:
        o->b0f = PLAYER_DRAW_DEPTH + *(unsigned char *)&o->w7a;
        ObjCullRegister(o);
        if (o->step == 0) {
            r = nearCam(o);
            if (r) {
                if (PLAYER == 1) {
                    o->step = 1;
                    o->state = 0;
                }
            } else if (o->b68) {
                o->step = 2;
                o->state = 0;
            }
        }
        switch (o->step) {
        case 0:
            bitingPlantSway(o);
            break;
        case 1:
            bitingPlantLunge(o);
            break;
        case 2:
            area10Type07SwingChain(o);
            break;
        case 3:
            area10Type07StepDChain(o);
            break;
        }
        o->b68 = 0;
        o->b69 = 0;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
