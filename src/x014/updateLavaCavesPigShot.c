// FUNC 8012415c 704 X014
// MATCHING 8012415c 704
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char D_801266F0[];
extern void *D_80129FA4[];
extern void playSFX(int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern void freeObjectLayer2(TObj *);
extern void lavaCavesPigShotDrop(TObj *);
extern void lavaCavesPigShotFragmentArc(TObj *);
extern void spawnLavaCavesPigShotFragments(TObj *);

#define SFX() do { int c = 0xda; if (GAME.selectedSection == 7) c = 0xf2; playSFX(c); } while (0)

/* Handler of the shots of the Evil Pig of the Lava Caves and their pieces. */
void updateLavaCavesPigShot(TObj *o)
{
    unsigned char *t;
    int a;

    switch (o->b04) {
    case 0:
        o->b04++;
        t = &D_801266F0[o->subtype * 2];
        {
        int b;
        a = t[0];
        o->box0 = a;
        a <<= 1;
        o->box1 = a;
        b = t[1];
        o->box2 = b;
        b <<= 1;
        o->box3 = b;
        o->w1e = 1;
        o->d84 = 0;
        o->d88 = 0;
        }
        if (o->b0c == 1) {
            o->b0d = 0;
            o->w22 = 0;
            SFX();
            o->w22++;
        } else {
            o->b0d = 0x80;
        }
        o->d3c = SPAD.i2dc;
        o->anim = D_80129FA4[o->b0c];
        AnimLoadDuration(o);
        break;
    case 1:
        switch (o->subtype) {
        case 0:
            if (GVARS.b42 == 1) goto cull;
            ObjCullRegister(o);
            AnimAdvance(o);
            break;
        case 1:
            if (GVARS.b42 == 1) {
            cull:
                ObjCullRegister(o);
                break;
            }
            if (!(o->w22 & 0x3f)) {
                SFX();
            }
            o->w22++;
            lavaCavesPigShotDrop(o);
            break;
        case 2:
            lavaCavesPigShotFragmentArc(o);
            break;
        }
        break;
    case 2:
        if (o->subtype == 0) {
            ObjCullRegister(o);
            if (GVARS.b42) break;
            AnimAdvance(o);
            o->velX -= 4;
            if (o->velX <= 0) {
                o->velX = 0;
                o->b04++;
            }
        } else if (o->subtype != 1) {
            o->b04++;
        } else {
            o->b04++;
            ((TObj *)o->d94)->b04 = 2;
            spawnLavaCavesPigShotFragments(o);
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
