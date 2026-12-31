// FUNC 800e9f74 500 X000
// MATCHING 800e9f74 500
// VERSION SLPS_01144 x00 800EB894 456
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern unsigned short GAME;
extern void func_8011719C_slps01144(TObj *, short, short, short, int);
extern void func_80117304(TObj *, short, short, short, int);
extern void func_80117AF8_slps01144(TObj *, short, short, short, int);
extern void func_80119278(TObj *, short, short, short, int);
extern void func_80116004(TObj *, short, short, short, int);
extern void func_8011552C(TObj *, short, short, short, int);
extern void func_801176F0(TObj *, short, short, short, int);
extern void func_80116954(TObj *, short, short, short, int);
extern void func_8011558C(TObj *, short, short, short, int);

/* Gives points and shows the number at a position, through the function of the current area. */
void func_800EB894(TObj *o, short x, short y, short z)
{
    switch (GAME) {
    case 0: func_8011719C_slps01144(o, x, y, z, 1); break;
    case 1: func_80117304(o, x, y, z, 1); break;
    case 3: func_80117AF8_slps01144(o, x, y, z, 1); break;
    case 4: func_80119278(o, x, y, z, 1); break;
    case 6: func_80116004(o, x, y, z, 1); break;
    case 7: func_8011552C(o, x, y, z, 1); break;
    case 9: func_801176F0(o, x, y, z, 1); break;
    case 10: func_80116954(o, x, y, z, 1); break;
    case 12: func_8011558C(o, x, y, z, 1); break;
    }
}
#else
#include "TOBJ.H"
extern unsigned short GAME;
extern void spawnApAwardNumber(TObj *, short, short, short, int);
extern void FUN_8011832c(TObj *, short, short, short, int);
extern void FUN_801188fc(TObj *, short, short, short, int);
extern void FUN_8011a448(TObj *, short, short, short, int);
extern void FUN_80116d50(TObj *, short, short, short, int);
extern void FUN_80116258(TObj *, short, short, short, int);
extern void FUN_80118440(TObj *, short, short, short, int);
extern void FUN_80117cbc(TObj *, short, short, short, int);
extern void FUN_801162b8(TObj *, short, short, short, int);
extern void FUN_80116920(TObj *, short, short, short, int);

/* Gives points and shows the number at a position, through the function of the current area. */
void awardAPByArea(TObj *o, short x, short y, short z)
{
    switch (GAME) {
    case 0: spawnApAwardNumber(o, x, y, z, 1); break;
    case 1: FUN_8011832c(o, x, y, z, 1); break;
    case 3: FUN_801188fc(o, x, y, z, 1); break;
    case 4: FUN_8011a448(o, x, y, z, 1); break;
    case 6: FUN_80116d50(o, x, y, z, 1); break;
    case 7: FUN_80116258(o, x, y, z, 1); break;
    case 9: FUN_80118440(o, x, y, z, 1); break;
    case 10: FUN_80117cbc(o, x, y, z, 1); break;
    case 12: FUN_801162b8(o, x, y, z, 1); break;
    case 17: FUN_80116920(o, x, y, z, 1); break;
    }
}
#endif
