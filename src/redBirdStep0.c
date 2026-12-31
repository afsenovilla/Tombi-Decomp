// FUNC 801307a0 312 X000
// MATCHING 801307a0 312
#include "TOBJ.H"
extern void FUN_8001fe6c(TObj *o); /* AnimLoadDuration */
extern void FUN_8001fec0(TObj *o); /* AnimAdvance */
extern unsigned FUN_8001f9e0(void); /* Rand */
extern void *RED_BIRD_ANIMS[];
extern unsigned short RED_BIRD_RAND_STATE_TABLE[];
extern Fix16 *PLAYER_D;
extern Fix16 *PLAYER_H;
extern unsigned short PLAYER_Y;

/* Red bird: rests and chooses its next action. */
void redBirdStep0(TObj *o)
{
    switch (o->substep) {
    case 0:
        o->timer = 0x70;
        o->wb4 = 0;
        o->wac = 0;
        o->anim = RED_BIRD_ANIMS[0];
        FUN_8001fe6c(o);
        o->substep++;
    case 1:
        if (--o->timer == 0) {
            o->state = RED_BIRD_RAND_STATE_TABLE[FUN_8001f9e0() & 0xf];
            o->substep = 0;
            if (o->d->p.whole == PLAYER_D->p.whole) {
                int dy = PLAYER_Y - (unsigned short)o->y.p.whole + 0x30;
                int dx = (unsigned short)PLAYER_H->p.whole - (unsigned short)o->h->p.whole + 0x80;
                if ((unsigned short)dx < 0x100 && (unsigned short)dy < 0xf8) {
                    o->state = 4;
                    o->substep = 0;
                }
            }
        }
    }
    FUN_8001fec0(o);
}
