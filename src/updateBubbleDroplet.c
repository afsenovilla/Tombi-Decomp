// FUNC 80119468 284 X000
// MATCHING 80119468 284
// VERSION SLPM_80165 x00 80111FA0 276
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80119468 (updateBubbleDroplet.c):  Inline GetClut.
typedef struct P { char p[0x24]; void *anim; char q[0x3c - 0x28]; int w3c; } P;
extern int DAT_1f8002d4;
extern char DAT_8013b810[];
extern int ObjCullRegister(char *);
extern void despawnObjectOffscreen(char *);
extern int AnimAdvance(char *);
extern short GetClut(int, int);
extern void AnimLoadDuration(char *);
extern void ObjFree(char *);

/* Handler of a small bubble or drop that rises and disappears. */
void updateBubbleDroplet(char *o)
{
    switch ((unsigned char)o[4]) {
    case 0:
        o[4]++;
        *(short *)(o + 0x1e) = 10;
        *(short *)(o + 8) = (0x1e4 << 6) | (0xe0 >> 4);
        o[0xd] = 1;
        o[0xa] = 0;
        o[3] = 0;
        *(signed char *)&o[0xf] = -13;
        *(short *)(o + 0x2e) = 0;
        ((P *)o)->anim = DAT_8013b810;
        ((P *)o)->w3c = DAT_1f8002d4;
        AnimLoadDuration(o);
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            despawnObjectOffscreen(o);
        if (AnimAdvance(o) != 0)
            o[4]++;
        break;
    case 2:
        o[4]++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#else
typedef struct P { char p[0x24]; void *anim; char q[0x3c - 0x28]; int w3c; } P;
extern int DAT_1f8002d4;
static char DAT_8013b810[40] = {
    -0x7e, 0, 0, 0, 0, 0, 3, 0, -0x7d, 0, 0, 0, 0, 0, 3, 0,
    -0x7c, 0, 0, 0, 0, 0, 3, 0, -0x7b, 0, 0, 0, 0, 0, 3, 0,
    -0x7a, 0, 0, 0, 0, 0, 3, -0x80,
};
extern int ObjCullRegister(char *);
extern void despawnObjectOffscreen(char *);
extern int AnimAdvance(char *);
extern short GetClut(int, int);
extern void AnimLoadDuration(char *);
extern void ObjFree(char *);

/* Handler of a small bubble or drop that rises and disappears. */
void updateBubbleDroplet(char *o)
{
    switch ((unsigned char)o[4]) {
    case 0:
        o[4]++;
        *(short *)(o + 0x1e) = 10;
        *(short *)(o + 8) = GetClut(0xe0, 0x1e4);
        o[0xd] = 1;
        o[0xa] = 0;
        o[3] = 0;
        *(signed char *)&o[0xf] = -13;
        *(short *)(o + 0x2e) = 0;
        ((P *)o)->anim = DAT_8013b810;
        ((P *)o)->w3c = DAT_1f8002d4;
        AnimLoadDuration(o);
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            despawnObjectOffscreen(o);
        if (AnimAdvance(o) != 0)
            o[4]++;
        break;
    case 2:
        o[4]++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
