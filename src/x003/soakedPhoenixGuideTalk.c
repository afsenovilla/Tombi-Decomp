// FUNC 80132214 1868 X003
// MATCHING 80132214 1868
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { char c[12]; } B12;

extern TObj *SCRIPT_OBJECTS, *D_8009F2DC;
extern TObj *showMessageBoxDirect(int, int, void *);
extern void npcSetAnim(TObj *, int, int);
extern void setEventStarted(int, int, int);
extern int Rand(void);

#define SPAWN(x, k) { v = *(B12 *)&(x)->a; (x)->d90 = (int)showMessageBoxDirect(2, k, &v); }
#define DONE(x) (((TObj *)(x)->d90)->b04 == 2)
#define KILL(x) ((TObj *)(x)->d90)->b04 = 3

/* Conversation with the soaked character, who explains that the Phoenix can take the player to the jungle. */
void soakedPhoenixGuideTalk(TObj *o)
{
    TObj *a = SCRIPT_OBJECTS;
    TObj *b = D_8009F2DC;
    B12 v;

    switch (o->state) {
    case 0:
        SPAWN(b, 4);
        npcSetAnim(a, 0, 0);
        o->state++;
        break;
    case 1:
        if (DONE(b)) {
            KILL(b);
            o->w08 = 4;
            o->state++;
        }
        break;
    case 2:
        if (--o->w08 <= 0) {
            SPAWN(a, 5);
            npcSetAnim(a, 3, 0);
            npcSetAnim(b, 0, 0);
            o->state++;
        }
        break;
    case 3:
        if (DONE(a)) {
            KILL(a);
            SPAWN(b, 6);
            npcSetAnim(a, 0, 0);
            npcSetAnim(b, 3, 0);
            o->state++;
        }
        break;
    case 4:
        if (DONE(b)) {
            KILL(b);
            SPAWN(a, 7);
            npcSetAnim(a, 3, 0);
            npcSetAnim(b, 0, 0);
            o->state++;
        }
        break;
    case 5:
        if (DONE(a)) {
            KILL(a);
            SPAWN(b, 8);
            npcSetAnim(a, 0, 0);
            npcSetAnim(b, 3, 0);
            o->state++;
        }
        break;
    case 6:
        if (DONE(b)) {
            KILL(b);
            SPAWN(a, 9);
            npcSetAnim(a, 3, 0);
            npcSetAnim(b, 0, 0);
            o->state++;
        }
        break;
    case 7:
        if (DONE(a)) {
            KILL(a);
            o->w08 = 200;
            setEventStarted(0x23, 0, 0);
            o->state = 0x10;
        }
        break;
    case 8:
        a->h->p.whole = a->d30 + (o->w08 & 1);
        a->y.p.whole = a->d34 + (Rand() & 1);
        if (--o->w08 <= 0) {
            SPAWN(a, 0xa);
            npcSetAnim(a, 3, 0);
            npcSetAnim(b, 0, 0);
            o->state++;
        }
        break;
    case 9:
        if (DONE(a)) {
            KILL(a);
            a->animFrame = 1;
            a->step = 2;
            a->state = 0;
            o->state++;
        }
        break;
    case 10:
        if (!a->visible) {
            SPAWN(b, 0xb);
            npcSetAnim(b, 3, 0);
            a->b04 = 3;
            o->state++;
        }
        break;
    case 11:
        if (DONE(b)) {
            KILL(b);
            b->step = 2;
            b->state = 0;
            o->state++;
        }
        break;
    case 12:
        if (b->h->p.whole < 0x1d0) {
            b->h->p.whole = 0x1d0;
            b->step = 1;
            b->state = 0;
            o->w08 = 0x3c;
            o->state++;
        }
        break;
    case 13:
        if (--o->w08 <= 0) {
            SPAWN(b, 0xc);
            npcSetAnim(b, 3, 0);
            o->state++;
        }
        break;
    case 14:
        if (DONE(b)) {
            KILL(b);
            b->step = 2;
            b->state = 0;
            o->state++;
        }
        break;
    case 15:
        PLAYER.obj.animFrame = b->h->p.whole < (*(Fix16 **)&PLAYER.obj.h)->p.whole;
        if (!b->visible) {
            PLAYER.obj.b04 = 1;
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            GVARS.b3e = 0;
            PLAYER.obj.wb2 = 0;
            PLAYER.obj.step = 0;
            PLAYER.obj.state = 0;
            b->b04 = 3;
            o->b04 = 3;
        }
        break;
    case 16:
        if (--o->w08 <= 0) {
            o->w08 = 0x3c;
            npcSetAnim(a, 0, 0);
            a->d30 = a->h->p.whole;
            a->d34 = a->y.p.whole;
            o->state = 8;
        }
        break;
    }
}
