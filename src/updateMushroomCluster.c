// FUNC 80126fec 552 X000
// MATCHING 80126fec 552
#include "TOBJ.H"
extern unsigned char PLAYER_DRAW_DEPTH[];
extern short DAT_800a60ea[];
extern void *MUSHROOM_CLUSTER_ANIMS, *PTR_DAT_8013b1d0;
extern int DAT_1f8002d4[];
extern void AnimLoadDuration(TObj *o);
extern void AnimAdvance(TObj *o);
extern int ObjCullRegister(TObj *o);
extern void playSFX(int id);
extern void spawnMushroomClusterDebris(TObj *o, int x, int y, int z);
extern void freeObjectLayer2(TObj *o);

/* Handler of a cluster of purple mushrooms, which breaks when hit. */
void updateMushroomCluster(TObj *o)
{
    unsigned short t;
    unsigned char c;
    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 8;
        o->box1 = 0x10;
        o->box2 = 0xc;
        o->step = 0;
        o->box3 = 0x1c;
        c = PLAYER_DRAW_DEPTH[0];
        o->timer = 0;
        o->b6a = 0;
        o->b69 = 0;
        o->b0d = 0;
        o->b0f = c - 1;
        o->w1e = 9;
        o->anim = MUSHROOM_CLUSTER_ANIMS;
        o->d3c = DAT_1f8002d4[0];
        AnimLoadDuration(o);
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            break;
        switch (o->step) {
        case 0:
            if (o->b69 == 1) {
                o->step = 1;
                o->b69 = 0;
                o->anim = PTR_DAT_8013b1d0;
                AnimLoadDuration(o);
            }
            break;
        case 1:
            if (o->b69 == 0) {
                o->step = 0;
                o->anim = MUSHROOM_CLUSTER_ANIMS;
                o->timer = 0;
                AnimLoadDuration(o);
            } else if (o->b69 == 1) {
                o->b69 = 0;
                t = o->timer + 1;
                o->timer = t;
                if (DAT_800a60ea[0] != 0) {
                    if (t % 32 == 0)
                        playSFX(0x2e);
                    else if (t % 16 == 0)
                        playSFX(0x2f);
                }
            }
            break;
        }
        AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        if (o->b6a != 0)
            playSFX(0x31);
        spawnMushroomClusterDebris(o, (short)(o->a.p.whole + 8), (short)(o->y.p.whole - 6), o->b.p.whole);
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
