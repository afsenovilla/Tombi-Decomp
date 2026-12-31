// FUNC 8012855c 520 X010
// MATCHING 8012855c 520
// VERSION SLPS_01144 x10 80126B90 504
#if defined(VERSION_SLPS_01144)
extern char D_8012E9EC[];   /* JP: other contents, the retail table at its JP address */
#define D_80132894 D_8012E9EC
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "gamestate.h"
extern int ObjCullRegister(char *);
extern void freeObjectLayer2(char *);
extern void swimTeacherIntroTalk(char *);
extern void swimTeacherNoBananasTalk(char *);
extern void swimTeacherJumpInTalk(char *);
extern void swimTeacherFloatTalk(char *);

/* Handler of the monkey who teaches to swim. */
void func_80126B90(char *o)
{
    unsigned char s = o[4];

    switch (s) {
    case 0:
        if (GCD.bcdac == 0xff || GCD.bd078 == 4) {
            o[4] = 3;
            break;
        }
        o[0] = 2;
        *(short *)(o + 0x6c) = 10;
        *(short *)(o + 0x6e) = 0x14;
        *(short *)(o + 0x70) = 0x10;
        *(short *)(o + 0x72) = 0x20;
        *(short *)(o + 0x2e) = 1;
        *(int *)(o + 0x3c) = SPAD.i2e0;
        o[0xd] = 0;
        o[0x6a] = 0;
        o[0xa] = 0;
        o[0x69] = 0;
        o[0x68] = 0;
        *(short *)(o + 0x1e) = 0xb;
        *(char **)(o + 0xa8) = D_80132894;
        o[0xa7] = 0;
        o[4]++;
        if (GCD.bd078) {
            if (GAME.selectedSection == 0) {
                o[5] = 1;
                *(short *)(o + 0x12) = 0xc64;
                *(short *)(o + 0x16) = -0x6d;
                *(short *)(o + 0x2e) = 1;
                *(signed char *)(o + 0xf) = -7;
            } else {
                o[5] = 3;
            }
        }
        break;
    case 1:
        ObjCullRegister(o);
        switch (o[5]) {
        case 0:
            swimTeacherIntroTalk(o);
            break;
        case 1:
            swimTeacherNoBananasTalk(o);
            break;
        case 2:
            swimTeacherJumpInTalk(o);
            break;
        case 3:
            swimTeacherFloatTalk(o);
            break;
        }
        break;
    case 2:
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "gamestate.h"
#if defined(VERSION_SCUS_94236)  /* USA: the PAL pointers are other addresses; the retail table at its USA address */
extern char D_80131C18[];
#define D_80132894 D_80131C18
#elif defined(VERSION_SCES_01331_R0)  /* PAL Rev 0: the PAL pointers are other addresses; the retail table at its Rev 0 address */
extern char D_80132350[];
#define D_80132894 D_80132350
#else
static char D_80132894[40] = {
    -0x44, 0x28, 0x13, -0x80, -0x3c, 0x28, 0x13, -0x80, -0x34, 0x28, 0x13, -0x80, -0x24, 0x28, 0x13, -0x80,
    -0x14, 0x28, 0x13, -0x80, -0xc, 0x28, 0x13, -0x80, 8, 0x29, 0x13, -0x80, 0x1c, 0x29, 0x13, -0x80,
    0x34, 0x29, 0x13, -0x80, 0x44, 0x29, 0x13, -0x80,
};
#endif
extern int ObjCullRegister(char *);
extern void freeObjectLayer2(char *);
extern void swimTeacherIntroTalk(char *);
extern void swimTeacherNoBananasTalk(char *);
extern void swimTeacherJumpInTalk(char *);
extern void swimTeacherFloatTalk(char *);

/* Handler of the monkey who teaches to swim. */
void updateSwimTeacher(char *o)
{
    unsigned char s = o[4];

    switch (s) {
    case 0:
        if (GCD.bcdac == 0xff || GCD.bd078 == 4) {
            o[4] = 3;
            break;
        }
        o[0] = 2;
        *(short *)(o + 0x6c) = 10;
        *(short *)(o + 0x6e) = 0x14;
        *(short *)(o + 0x70) = 0x10;
        *(short *)(o + 0x72) = 0x20;
        *(short *)(o + 0x2e) = 1;
        *(int *)(o + 0x3c) = SPAD.i2e0;
        o[0xd] = 0;
        o[0x6a] = 0;
        o[0xa] = 0;
        o[0x69] = 0;
        o[0x68] = 0;
        *(short *)(o + 0x1e) = 0xb;
        *(char **)(o + 0xa8) = D_80132894;
        o[0xa7] = 0;
        o[4]++;
        if (GCD.bd078) {
            if (GAME.selectedSection == 0) {
                o[5] = 1;
                *(short *)(o + 0x12) = 0xc64;
                *(short *)(o + 0x16) = -0x6d;
                *(short *)(o + 0x2e) = 1;
                *(signed char *)(o + 0xf) = -7;
            } else {
                o[5] = 3;
                GVARS.b3f = 1;
            }
        }
        break;
    case 1:
        ObjCullRegister(o);
        switch (o[5]) {
        case 0:
            swimTeacherIntroTalk(o);
            break;
        case 1:
            swimTeacherNoBananasTalk(o);
            break;
        case 2:
            swimTeacherJumpInTalk(o);
            break;
        case 3:
            swimTeacherFloatTalk(o);
            break;
        }
        break;
    case 2:
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
