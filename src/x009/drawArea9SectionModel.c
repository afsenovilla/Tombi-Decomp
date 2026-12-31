// FUNC 80120280 140 X009
// MATCHING 80120280 140
// VERSION SLPM_80165 slpm80165 80023EC8 124
// VERSION SLPS_01144 slps01144 8002493C 124
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x009 80120280 (drawArea9SectionModel.c): the last four draw calls take (f, ot).
extern long *drawArea9ModelFT3(long *, unsigned long *);
extern long *drawArea9ModelFT4(long *, unsigned long *);
extern long *drawArea9ModelGT3(long *, unsigned long *);
extern long *drawArea9ModelGT4(long *, unsigned long *);
extern long *modelDrawF3Lit(long *, unsigned long *);
extern long *modelDrawF4Lit(long *, unsigned long *);
extern long *modelDrawG3Lit(long *, unsigned long *);
extern long *modelDrawG4Lit(long *, unsigned long *);

/* Draws a whole model of area 9, one kind of polygon after another. */
void drawArea9SectionModel(long *f, unsigned long *ot)
{
    f = drawArea9ModelFT3(f, ot);
    f = drawArea9ModelFT4(f, ot);
    f = drawArea9ModelGT3(f, ot);
    f = drawArea9ModelGT4(f, ot);
    f = modelDrawF3Lit(f, ot);
    f = modelDrawF4Lit(f, ot);
    f = modelDrawG3Lit(f, ot);
    modelDrawG4Lit(f, ot);
}
#elif defined(VERSION_SLPS_01144)
#if defined(VERSION_SLPS_01144)
extern long *drawArea9ModelFT3(long *, unsigned long *);
extern long *drawArea9ModelFT4(long *, unsigned long *);
extern long *drawArea9ModelGT3(long *, unsigned long *);
extern long *drawArea9ModelGT4(long *, unsigned long *);
extern long *modelDrawF3Lit(long *, unsigned long *);
extern long *modelDrawF4Lit(long *, unsigned long *);
extern long *modelDrawG3Lit(long *, unsigned long *);
extern long *modelDrawG4Lit(long *, unsigned long *);

/* Draws a whole model of area 9, one kind of polygon after another. */
void func_8002493C(long *f, unsigned long *ot)
{
    f = drawArea9ModelFT3(f, ot);
    f = drawArea9ModelFT4(f, ot);
    f = drawArea9ModelGT3(f, ot);
    f = drawArea9ModelGT4(f, ot);
    f = modelDrawF3Lit(f, ot);
    f = modelDrawF4Lit(f, ot);
    f = modelDrawG3Lit(f, ot);
    modelDrawG4Lit(f, ot);
}
#endif
#else
extern long *drawArea9ModelFT3(long *, unsigned long *);
extern long *drawArea9ModelFT4(long *, unsigned long *);
extern long *drawArea9ModelGT3(long *, unsigned long *);
extern long *drawArea9ModelGT4(long *, unsigned long *);
extern long *modelDrawF3Lit(long *, long *, unsigned long *);
extern long *modelDrawF4Lit(long *, long *, unsigned long *);
extern long *modelDrawG3Lit(long *, long *, unsigned long *);
extern long *modelDrawG4Lit(long *, long *, unsigned long *);

/* Draws a whole model of area 9, one kind of polygon after another. */
void drawArea9SectionModel(long *f, unsigned long *ot)
{
    f = drawArea9ModelFT3(f, ot);
    f = drawArea9ModelFT4(f, ot);
    f = drawArea9ModelGT3(f, ot);
    f = drawArea9ModelGT4(f, ot);
    f = modelDrawF3Lit(f, f + 1, ot);
    f = modelDrawF4Lit(f, f + 1, ot);
    f = modelDrawG3Lit(f, f + 1, ot);
    modelDrawG4Lit(f, f + 1, ot);
}
#endif
