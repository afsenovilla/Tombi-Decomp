// FUNC 8011926c 240 X000
// MATCHING 8011926c 240
// VERSION SLPM_80165 x00 80111D90 260
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 8011926C (updateA00SplashDroplets.c): advances to state 2 (not 3) when the animation ends.
typedef struct P { char p[0x24]; int w24; char q[0x3c - 0x28]; int w3c; } P;
extern int DAT_1f8002d4;
extern int A00_SPLASH_DROPLETS_ANIM;
extern int ObjCullRegister(char *);
extern int AnimAdvance(char *);
extern void AnimLoadDuration(char *);
extern void playSFX(int);
extern void ObjFree(char *);

/* Handler of the drops of a splash in area 0. */
void updateA00SplashDroplets(char *o)
{
    unsigned char s = o[4];
    switch (s) {
    case 0:
        o[4] = s + 1;
        *(short *)(o + 0x1e) = 8;
        o[0xd] = 0;
        o[0xa] = 0;
        o[3] = 0;
        *(signed char *)&o[0xf] = -8;
        *(short *)(o + 0x2e) = 0;
        ((P *)o)->w3c = DAT_1f8002d4;
        ((P *)o)->w24 = A00_SPLASH_DROPLETS_ANIM;
        AnimLoadDuration(o);
        playSFX(0x30);
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            o[4] = 3;
        else if (AnimAdvance(o) != 0)
            o[4]++;
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#else
typedef struct P { char p[0x24]; int w24; char q[0x3c - 0x28]; int w3c; } P;
extern int DAT_1f8002d4;
extern int A00_SPLASH_DROPLETS_ANIM;
extern int ObjCullRegister(char *);
extern int AnimAdvance(char *);
extern void AnimLoadDuration(char *);
extern void playSFX(int);
extern void ObjFree(char *);

/* Handler of the drops of a splash in area 0. */
void updateA00SplashDroplets(char *o)
{
    unsigned char s = o[4];
    switch (s) {
    case 0:
        o[4] = s + 1;
        *(short *)(o + 0x1e) = 8;
        o[0xd] = 0;
        o[0xa] = 0;
        o[3] = 0;
        *(signed char *)&o[0xf] = -8;
        *(short *)(o + 0x2e) = 0;
        ((P *)o)->w3c = DAT_1f8002d4;
        ((P *)o)->w24 = A00_SPLASH_DROPLETS_ANIM;
        AnimLoadDuration(o);
        playSFX(0x30);
        break;
    case 1:
        if (ObjCullRegister(o) == 0 || AnimAdvance(o) != 0)
            o[4] = 3;
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
