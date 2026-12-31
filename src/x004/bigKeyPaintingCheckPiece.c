// FUNC 8012ee14 640 X004
// MATCHING 8012ee14 640
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { unsigned short w0, w2, w4, w6, w8, wa, wc; } E;
extern E BIG_KEY_PAINTING_PIECE_DEFS[];
extern unsigned short PLAYER_Y[];
extern TObj *allocObjectLayer2(void);
extern void FUN_80026e0c(int, int); /* removeItemFromInventory */

/* When the player uses a piece of the painting, puts it in its place and takes it from the inventory. */
void bigKeyPaintingCheckPiece(TObj *o)
{
    switch (o->state) {
    case 0: {
        int c;
        int i;
        E *p;
        TObj *n;

        if (GVARS.useItemPending == 0) break;
        c = GVARS.useItemId;
        i = c - 0x2e;
        if (((unsigned char*)&GCD.bcf24)[i]) break;
        c &= 0xff;
        if (c >= 0x33) break;
        if (c < 0x2e) break;
        p = &BIG_KEY_PAINTING_PIECE_DEFS[i];
        n = allocObjectLayer2();
        if (n) {
            n->active = 4;
            n->type = 0x32;
            n->animFrame = p->w0;
            n->subtype = p->w2;
            n->b0c = p->w4;
            n->b6b = p->wc;
            n->velX = p->w6;
            n->velY = p->w8;
            n->h->p.whole = (*(unsigned short **)&PLAYER.obj.h)[1];
            n->y.p.whole = PLAYER_Y[0];
            n->b.p.whole = p->wa;
            n->velV = 3;
            n->velH = 3;
        }
        ((unsigned char*)&GCD.bcf24)[i] = 1;
        FUN_80026e0c(i + 0x2e, 1);
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        o->state++;
        GCD.bcf29 = 1;
        break;
    }
    case 1:
        if (GCD.bcf29 == 0) o->state++;
        break;
    case 2:
        ((unsigned char*)&GVARS.b3e)[0] = 1;
        o->w08 = 0x3c;
        o->state++;
        break;
    case 3:
        if (--o->w08 <= 0) o->state = 15;
        break;
    case 15:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        o->state = 0;
        o->step++;
        break;
    }
}
