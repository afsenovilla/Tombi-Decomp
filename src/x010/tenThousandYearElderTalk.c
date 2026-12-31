// FUNC 801268d4 1484 X010
// MATCHING 801268d4 1484
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[];
extern void AnimJump(TObj *, int);
extern int showMessageBoxDirect(int, int, V6 *);
extern void setEventComplete(int, int);
extern void setEventStarted(int, int, int);

/* First conversation with the 10000 Year Old Man, who lost ten numbered beads under the water, and their
 * reminders. */
void tenThousandYearElderTalk(TObj *o)
{
    V6 v;
    TObj *e;
    unsigned char n;

    switch (o->state) {
    case 0:
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        o->state++;
        break;
    case 1:
        if (GCD.bce3d == 0xff) {
            if (!GCD.bcf2f) n = 0xf;
            else n = 0x12;
        } else {
            if (!GCD.bcf2e) n = 2;
            else n = 8;
        }
        o->state = n;
        break;
    case 2:
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 0, &v);
        o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 3:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            setEventComplete(0x76, 0);
            o->timer = 0x12c;
            o->state++;
        }
        break;
    case 4:
        if (--o->timer <= 0) {
            v = *(V6 *)&o->a;
            o->d90 = showMessageBoxDirect(5, 1, &v);
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
            AnimJump(o, 0);
            o->state++;
        }
        break;
    case 5:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            setEventStarted(0x7e, 0, 0);
            o->timer = 0x12c;
            o->state++;
        }
        break;
    case 6:
        if (--o->timer <= 0) {
            v = *(V6 *)&o->a;
            o->d90 = showMessageBoxDirect(5, 2, &v);
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
            AnimJump(o, 0);
            o->state++;
        }
        break;
    case 7:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            o->state++;
        }
        break;
    case 8:
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 3, &v);
        o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 9:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            GCD.bcf2e = 1;
            o->state = 0x1e;
        }
        break;
    case 15:
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 4, &v);
        o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 16:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            if (GCD.bce18 == 0) {
                setEventStarted(0x74, 0, 0);
                o->timer = 0x12c;
            } else {
                o->timer = 1;
            }
            o->state++;
        }
        break;
    case 17:
        if (--o->timer <= 0) {
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            o->state++;
        }
        break;
    case 18:
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 5, &v);
        o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 19:
        e = (TObj *)o->d90;
        if (e->b04 == 2) {
            e->b04 = 3;
            o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[0];
            AnimJump(o, 0);
            GCD.bcf2f = 1;
            o->state = 0x1e;
        }
        break;
    case 30:
        PLAYER.obj.b04 = 1;
        GVARS.b3f = 0;
        GVARS.b42 = 0;
        PLAYER.obj.wb2 = 0;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        o->animFrame = 1;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
