// FUNC 800e9f60 452 I0NFO
// MATCHING 800e9f60 452
#include "TOBJ.H"
typedef struct { unsigned short v; } SpW;
#define SPAD16(a) (((SpW *)(0x1F800000 + (a)))->v)
extern void func_80025D90(signed char *p); /* playerDecodePadInput */
extern void func_8005BD88(void *dst, void *src, int n); /* memcpy */
extern void overheadPlayerInit(TObj *o);
extern void overheadPlayerMainStep(TObj *o);
extern void overheadPlayerEventStep(TObj *o);
extern unsigned short D_8007A034, D_8007A036;
extern signed char GAME_PLAYER_MODE[];
extern unsigned short PAD_INFO;
extern unsigned short PAD_PRESSED[];
extern unsigned char PAD_BUFFERS;
extern unsigned short D_800A6040, D_800A60FC;

/* Handler of the player in the rooms seen from above. */
void overheadPlayerHandler(TObj *o)
{
    unsigned short pad[4];
    unsigned short b0, b1;
    signed char *m;
    func_8005BD88(pad, PAD_PRESSED, 8);
    b0 = *(unsigned short *)0x1F8001FC;
    b1 = *(unsigned short *)0x1F8001FE;
    if (o->subtype == 1) {
        D_800A6040 = D_8007A034;
        D_800A60FC = D_8007A036;
    }
    if (o->subtype == 2) {
        D_800A6040 = D_8007A034;
        D_800A60FC = D_8007A036;
    }
    m = GAME_PLAYER_MODE;
    if (*m >= 5) goto clr;
    if (*m < 3) {
    clr:
        *m = 0;
    }
    if (PAD_BUFFERS == 0 && PAD_INFO == 7) func_80025D90(m);
    switch (o->b04) {
    case 0:
        overheadPlayerInit(o);
        break;
    case 1:
        overheadPlayerMainStep(o);
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        break;
    case 4:
        overheadPlayerEventStep(o);
        break;
    }
    SPAD16(0x16A) = o->h->p.whole;
    SPAD16(0x16E) = o->y.p.whole;
    SPAD16(0x172) = o->d->p.whole;
    func_8005BD88(PAD_PRESSED, pad, 8);
    *(unsigned short *)0x1F8001FC = b0;
    *(unsigned short *)0x1F8001FE = b1;
}
