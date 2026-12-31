// FUNC 80134190 376 X000
// MATCHING 80134190 376
#include "TOBJ.H"
extern int Rand(void);
extern void AnimLoadDuration(TObj *o);
extern void AnimAdvance(TObj *o);
extern void *A00_DARK_CLOAKED_FIGURE_ANIMS;
extern void *PTR_DAT_8013b274;

/* Idle step of the dark cloaked figure: moves at random moments. */
void a00DarkCloakedFigureIdle(TObj *o)
{
    switch (o->step) {
    case 0:
        switch (o->state) {
        case 0:
            if (Rand() & 1) {
                o->anim = A00_DARK_CLOAKED_FIGURE_ANIMS;
                AnimLoadDuration(o);
                o->timer = 0x40;
                o->state = 2;
                break;
            }
            o->anim = PTR_DAT_8013b274;
            AnimLoadDuration(o);
            o->timer = 0x20;
            o->state = 1;
            break;
        case 1:
            AnimAdvance(o);
            if (--o->timer == 0)
                o->state = 0;
            break;
        case 2:
            AnimAdvance(o);
            if (--o->timer == 0)
                o->state = 0;
            break;
        }
        break;
    case 1:
        switch (o->state) {
        case 0:
            switch (Rand() & 3) {
            case 0:
            case 1:
                o->anim = A00_DARK_CLOAKED_FIGURE_ANIMS;
                AnimLoadDuration(o);
                o->timer = 0x40;
                o->state = 1;
                break;
            case 2:
                o->anim = PTR_DAT_8013b274;
                AnimLoadDuration(o);
                o->timer = 0x20;
                o->state = 1;
                break;
            case 3:
                o->anim = PTR_DAT_8013b274;
                AnimLoadDuration(o);
                o->timer = 0x20;
                o->state = 1;
                break;
            }
            break;
        case 1:
            AnimAdvance(o);
            if (--o->timer == 0)
                o->state = 0;
            break;
        }
        break;
    }
}
