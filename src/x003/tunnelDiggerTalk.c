// FUNC 8012c00c 1664 X003
// MATCHING 8012c00c 1664
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

typedef struct V { char c[12]; } V;
typedef struct { void **p; int pad[2]; } E12;
typedef struct { TObj o; char pc0[2]; unsigned short wc2; } TX;
#define X(o) ((TX *)(o))
extern E12 TUNNEL_DIGGER_DEFS_ANIMS[];
extern unsigned char D_8009CDC5b; /* same byte as GCD.bcdc5: second name makes chk() reload it (game reloads; volatile does not match) */
extern TObj *showMessageBoxDirect(int, int, V *);
extern void AnimJump(TObj *, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern short probeWallAt(TObj *, short, short, short);

/* Checks if the event that this character talks about is under way. */
static __inline__ int chk(void)
{
    return GAME.selectedSection == 5 && D_8009CDC5b == 1;
}

/* Conversation with the character who digs a tunnel, which starts and completes his event. */
void tunnelDiggerTalk(TObj *o)
{
    V v;
    int f;
    TObj *p;
    unsigned char c;

    switch (o->state) {
    case 0:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->animFrame = o->b68 & 1;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        o->state++;
        break;
    case 1:
        ((unsigned char*)&GVARS.b3e)[0] = 1;
        o->state = 10;
        break;
    case 10:
        c = GCD.bcdc5;
        if (c != 0xff) {
            if (chk()) {
                v = *(V *)&o->a;
                o->d90 = (int)showMessageBoxDirect(2, 3, &v);
                o->state = 0x5a;
                X(o)->wc2 = 0x46;
                break;
            }
            if (c == 0) {
                o->state = 0x1e;
                break;
            }
        }
        v = *(V *)&o->a;
        o->d90 = (int)showMessageBoxDirect(2, 3, &v);
        o->state = 0x5a;
        X(o)->wc2 = 0x7a;
        break;
    case 30:
        v = *(V *)&o->a;
        o->d90 = (int)showMessageBoxDirect(2, 0, &v);
        o->state = 0x5a;
        X(o)->wc2 = 0x1f;
        break;
    case 31:
        v = *(V *)&o->a;
        o->d90 = (int)showMessageBoxDirect(2, 1, &v);
        o->state = 0x5a;
        X(o)->wc2 = 0x32;
        break;
    case 50:
        setEventStarted(0x21, 0, 0);
        o->state = 0x5a;
        X(o)->wc2 = 0x33;
        break;
    case 51:
        v = *(V *)&o->a;
        o->d90 = (int)showMessageBoxDirect(2, 2, &v);
        o->state = 0x5a;
        X(o)->wc2 = 0x34;
        break;
    case 70:
        o->animFrame = 1;
        o->velX = -0xa0;
        o->b69 = 0;
        o->state = 0x47;
        o->anim = TUNNEL_DIGGER_DEFS_ANIMS[o->subtype].p[6];
        AnimJump(o, 0);
        break;
    case 71:
        o->h->raw += o->velX << 8;
        if (probeWallAt(o, o->h->p.whole, o->y.p.whole, o->animFrame) == 2) {
            o->state = 0x48;
        }
        break;
    case 72:
        setEventComplete(0x21, 0);
        o->anim = TUNNEL_DIGGER_DEFS_ANIMS[o->subtype].p[4];
        AnimJump(o, 0);
    case 52:
        o->state = 0x7a;
        X(o)->wc2 = 0xfb;
        break;
    case 90:
        o->anim = TUNNEL_DIGGER_DEFS_ANIMS[o->subtype].p[1];
        AnimJump(o, 0);
        o->state = 0x5b;
        break;
    case 91:
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        if (GCD.bcdc5 != 0xff) {
            o->anim = TUNNEL_DIGGER_DEFS_ANIMS[o->subtype].p[5];
            AnimJump(o, 0);
        } else {
            o->anim = TUNNEL_DIGGER_DEFS_ANIMS[o->subtype].p[4];
            AnimJump(o, 0);
        }
        goto next;
    case 110:
        o->timer = 200;
        o->state = 0x6f;
        break;
    case 111:
        if (--o->timer == 0)
            goto next;
        break;
    case 100:
        GAME.fadeScreenControl = 4;
        goto next;
    case 101:
        GAME.fadeScreenControl = 3;
        goto next;
    case 102:
        GAME.fadeScreenControl = 4;
        o->state = 0x68;
        break;
    case 103:
        GAME.fadeScreenControl = 3;
        o->state = 0x68;
        break;
    case 104:
        if ((unsigned char)(GAME.fadeScreenControl - 3) < 2)
            break;
    next:
        o->state = X(o)->wc2;
        break;
    case 120:
        o->animFrame = 1;
        o->timer = 200;
        o->state = 0x79;
        break;
    case 121:
        if (--o->timer == 0) {
            o->state = 0x7a;
        }
        break;
    case 122:
        o->animFrame = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->b68 = 0;
        switch (X(o)->wc2) {
        case 0xf0:
            o->state = 0xf0;
            break;
        case 0xfa:
            o->state = 0xfa;
            break;
        case 0xfc:
            o->state = 0;
            o->step++;
            break;
        case 0xfd:
            o->b04 = 0;
            o->step = 0;
            o->state = 0;
            break;
        case 0xfe:
            o->step = 0;
            o->state = 0;
            o->b04++;
            break;
        default:
            o->step = 0;
            o->state = 0;
            break;
        }
        break;
    case 240:
        o->anim = 0;
        break;
    case 250:
        o->b04 = 2;
        break;
    }
}
