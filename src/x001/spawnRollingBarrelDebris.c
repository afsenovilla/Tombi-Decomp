// FUNC 80132698 200 X001
// MATCHING 80132698 200
#include "TOBJ.H"

static short D_8013C9A4[14] = {
    -0x10, -8, -8, -8, -8, 8, 0, 0,
    8, -8, 8, 8, 0x10, 8,
};
extern TObj *ObjAlloc(void);

/* Creates the seven pieces of a broken rolling barrel. */
void spawnRollingBarrelDebris(short x, short y, short z)
{
    short *t = D_8013C9A4;
    int i;
    TObj *o;

    for (i = 0; i < 7; i++) {
        o = ObjAlloc();
        if (o != 0) {
            o->active = 2;
            o->type = 0x21;
            o->subtype = i;
            o->h->raw = (x + *t++) << 16;
            o->y.raw = (y + *t++) << 16;
            o->d->raw = z << 16;
        }
    }
}
