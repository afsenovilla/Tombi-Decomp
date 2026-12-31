// FUNC 80118f90 544 X000
// MATCHING 80118f90 544
// VERSION SLPS_01144 x00 801180EC 612
// VERSION SCES_01331_R0 x00 80118A4C 504
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL x000 80118F90 (updateA00SporeCloud.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void a00SporeCloudStunPigs(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjFree(TObj *);
extern int DAT_1f8002d4[];
extern void *A00_SPORE_CLOUD_ANIMS[];

/* Handler of a spore cloud, which grows, stuns the Koma pigs and disappears. */
void func_801180EC(TObj *o)
{
    short q;
    unsigned char k;

    k = o->b04;
    switch (k) {
    case 0:
        o->wb4 = 1;
        o->wb6 = 0x80;
        o->wb8 = 0;
        o->wba = 0;
        if (o->subtype == 0)
            o->w1e = (0 == 1 || 0 == 2) ? 0xa : 0xa;
        else
            o->w1e = (0 == 1 || 0 == 2) ? 0x8a : 0x2a;
        o->w08 = GetClut(0xe0, 0x1e0);
        o->b0d = 0x80;
        o->d3c = DAT_1f8002d4[0];
        o->anim = A00_SPORE_CLOUD_ANIMS[o->subtype];
        AnimLoadDuration(o);
        o->timer = 0x38;
        o->w22 = 0;
        o->b04++;
        break;
    case 1:
        if (ObjCullRegister(o) == 0) {
            o->b04 = 3;
            break;
        }
        if (o->subtype == k) {
            if (--o->timer == 0) {
                o->timer++;
                if (*(unsigned short *)&o->wb6 != 0) o->wb6--;
                o->w22 += 2;
                q = o->w22 / 10;
                if (q > 0) {
                    o->w22 %= 10;
                    o->wb8++;
                    o->wba++;
                }
            }
            if (o->subtype == 1 && o->b0c == 1) a00SporeCloudStunPigs(o);
        }
        if (AnimAdvance(o)) o->b04++;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void a00SporeCloudStunPigs(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjFree(TObj *);
extern int DAT_1f8002d4[];
extern void *A00_SPORE_CLOUD_ANIMS[];

/* Handler of a spore cloud, which grows, stuns the Koma pigs and disappears. */
void updateA00SporeCloud(TObj *o)
{
    short q;

    switch (o->b04) {
    case 0:
        o->wb4 = 1;
        o->wb6 = 0x80;
        o->wb8 = 0;
        o->wba = 0;
        o->w1e = (0 == 1 || 0 == 2) ? 0x8a : 0x2a;
        o->w08 = GetClut(0xe0, 0x1e0);
        o->b0d = 0x80;
        o->d3c = DAT_1f8002d4[0];
        o->anim = A00_SPORE_CLOUD_ANIMS[o->subtype];
        AnimLoadDuration(o);
        o->timer = 0x38;
        o->w22 = 0;
        o->b04++;
        break;
    case 1:
        if (ObjCullRegister(o) == 0) {
            o->b04 = 3;
            break;
        }
        if (--o->timer == 0) {
            o->timer++;
            if (*(unsigned short *)&o->wb6 != 0) o->wb6--;
            o->w22 += 2;
            q = o->w22 / 10;
            if (q > 0) {
                o->w22 %= 10;
                o->wb8++;
                o->wba++;
            }
        }
        if (o->subtype == 1 && o->b0c == 1) a00SporeCloudStunPigs(o);
        if (AnimAdvance(o)) o->b04++;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#else
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void a00SporeCloudStunPigs(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjFree(TObj *);
extern int DAT_1f8002d4[];
extern void *A00_SPORE_CLOUD_ANIMS[];

/* Handler of a spore cloud, which grows, stuns the Koma pigs and disappears. */
void func_801180EC(TObj *o)
{
    short q;
    unsigned char k;

    k = o->b04;
    switch (k) {
    case 0:
        o->wb4 = 1;
        o->wb6 = 0x80;
        o->wb8 = 0;
        o->wba = 0;
        if (o->subtype == 0)
            o->w1e = (GetGraphType() == 1 || GetGraphType() == 2) ? 0xa : 0xa;
        else
            o->w1e = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x8a : 0x2a;
        o->w08 = GetClut(0xe0, 0x1e0);
        o->b0d = 0x80;
        o->d3c = DAT_1f8002d4[0];
        o->anim = A00_SPORE_CLOUD_ANIMS[o->subtype];
        AnimLoadDuration(o);
        o->timer = 0x38;
        o->w22 = 0;
        o->b04++;
        break;
    case 1:
        if (ObjCullRegister(o) == 0) {
            o->b04 = 3;
            break;
        }
        if (o->subtype == k) {
            if (--o->timer == 0) {
                o->timer++;
                if (*(unsigned short *)&o->wb6 != 0) o->wb6--;
                o->w22 += 2;
                q = o->w22 / 10;
                if (q > 0) {
                    o->w22 %= 10;
                    o->wb8++;
                    o->wba++;
                }
            }
            if (o->subtype == 1 && o->b0c == 1) a00SporeCloudStunPigs(o);
        }
        if (AnimAdvance(o)) o->b04++;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void a00SporeCloudStunPigs(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjFree(TObj *);
extern int DAT_1f8002d4[];
extern void *A00_SPORE_CLOUD_ANIMS[];

/* Handler of a spore cloud, which grows, stuns the Koma pigs and disappears. */
void updateA00SporeCloud(TObj *o)
{
    short q;

    switch (o->b04) {
    case 0:
        o->wb4 = 1;
        o->wb6 = 0x80;
        o->wb8 = 0;
        o->wba = 0;
        o->w1e = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x8a : 0x2a;
        o->w08 = GetClut(0xe0, 0x1e0);
        o->b0d = 0x80;
        o->d3c = DAT_1f8002d4[0];
        o->anim = A00_SPORE_CLOUD_ANIMS[o->subtype];
        AnimLoadDuration(o);
        o->timer = 0x38;
        o->w22 = 0;
        o->b04++;
        break;
    case 1:
        if (ObjCullRegister(o) == 0) {
            o->b04 = 3;
            break;
        }
        if (--o->timer == 0) {
            o->timer++;
            if (*(unsigned short *)&o->wb6 != 0) o->wb6--;
            o->w22 += 2;
            q = o->w22 / 10;
            if (q > 0) {
                o->w22 %= 10;
                o->wb8++;
                o->wba++;
            }
        }
        if (o->subtype == 1 && o->b0c == 1) a00SporeCloudStunPigs(o);
        if (AnimAdvance(o)) o->b04++;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#endif
