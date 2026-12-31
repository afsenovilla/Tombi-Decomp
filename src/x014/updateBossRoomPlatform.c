// FUNC 8011a5fc 996 X014
// MATCHING 8011a5fc 996
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"

static short D_80125C80[8] = {
    0, 0x80, 0, 0, 0, 0, 0x80, 0x80,
};
extern unsigned short D_80125C70[];
extern short D_80125C9C, D_80125C9E;
extern void *D_80129F78;
extern int D_1F8002DCx[];
extern short COS_TABLE[], D_8007A1F0[];
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void ObjFreeDup(TObj *);
extern void bossRoomPlatformDescend(TObj *);
extern void bossRoomPlatformCaptureBoss(TObj *);

/* Handler of the object of each Evil Pig's room that turns or moves and captures the defeated Evil Pig. */
void updateBossRoomPlatform(TObj *o)
{
    TObj *p;
    int v;
    int c, sn;
    int n;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->d84 = 0;
        o->d88 = 0;
        v = D_80125C80[((unsigned short*)&GAME.selectedSection)[0]];
        o->b0a = 9;
        o->w1e = 8;
        o->d8c = v;
        o->ba6 = 0;
        o->ba5 = 0;
        o->ba7 = 0;
        o->b6a = 0;
        o->b0d = 1;
        o->d38 = v;
        o->d30 = o->d8c;
        o->w08 = (D_80125C70[((unsigned short*)&GAME.selectedSection)[0]] << 6) | 0xf;
        o->d3c = D_1F8002DCx[0];
        o->anim = D_80129F78;
        AnimLoadDuration(o);
        break;
    case 1:
        ObjCullRegister(o);
        if (GVARS.hurtState) break;
        switch (((unsigned short*)&GAME.selectedSection)[0]) {
        case 0:
            p = (*(TObj **)&GVARS.p54);
            if (!o->b6a && p) {
                o->d8c = ((0x1000 - p->d8c) >> 4) & 0xff;
                o->h->p.whole = p->a.p.whole;
                o->y.p.whole = p->y.p.whole;
            }
            break;
        case 2:
            p = (*(TObj **)&GVARS.p54);
            if (!o->b6a && p) {
                {
                    int i = (o->d30 + 1) & 0xff;
                    o->d30 = i;
                    c = COS_TABLE[i];
                    sn = D_8007A1F0[i];
                }
                o->h->raw = p->h->raw + c * 0x700;
                o->y.raw = p->y.raw + sn * 0x700;
                o->d8c = (o->d30 + 0x80) & 0xff;
            }
            break;
        case 3:
            if (!o->b6a) o->d8c = (o->d8c - 1) & 0xff;
            break;
        case 4:
            if (!o->b6a) o->d8c = (o->d8c + 1) & 0xff;
            break;
        case 5:
            if (!o->b6a) {
                o->d8c = (o->d8c + 1) & 0xff;
                bossRoomPlatformDescend(o);
            }
            break;
        case 6:
            if (!o->b6a) {
                o->d8c = (o->d8c + 1) & 0xff;
                switch (o->substep) {
                case 0:
                    *(short *)((char *)o + 0x74) = D_80125C9C;
                    o->w76 = D_80125C9E;
                    o->substep++;
                    break;
                case 1:
                    if (++o->a.p.whole > o->w74) {
                        o->a.p.whole = o->w74;
                        n = o->substep + 1;
                        goto set;
                    }
                    break;
                case 2:
                    if (--o->a.p.whole < o->w76) {
                        n = 1;
                        o->a.p.whole = o->w76;
                    set:
                        o->substep = n;
                    }
                    break;
                }
            }
            break;
        case 1:
        case 7:
            if (!o->b6a) bossRoomPlatformDescend(o);
            break;
        default:
            return;
        }
        bossRoomPlatformCaptureBoss(o);
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
