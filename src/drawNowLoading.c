// FUNC 800212b4 140 MAIN0
// MATCHING 800212b4 140
// VERSION BETA_980203 beta980203 80023750 140
// VERSION SCES_01331_R0 sces01331r0 8002129C 88
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL main0 800212B4 (drawNowLoading.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#if defined(VERSION_BETA_980203)
// Beta version of PAL main0 800212B4 (drawNowLoading.c): PAL C of src/drawNowLoading.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
extern int GetGraphType(void);
extern void g(int a, int b, int c, int d, int e);

/* Draws the two sprites of the "now loading" picture. */
void drawNowLoading(short p)
{
    int v;
    if (0 == 1 || 0 == 2) v = 0x24;
    else v = 0x14;
    g(0x70, 0x60, 1, v, p);
    g(0x98, 0x60, 2, v, p);
}
#else
extern int GetGraphType(void);
extern void g(int a, int b, int c, int d, int e);

/* Draws the two sprites of the "now loading" picture. */
void drawNowLoading(short p)
{
    int v;
    if (0 == 1 || 0 == 2) v = 0x24;
    else v = 0x14;
    g(0x68, 0x60, 1, v, p);
    g(0xa0, 0x60, 2, v, p);
}
#endif
#else
#if defined(VERSION_BETA_980203)
// Beta version of PAL main0 800212B4 (drawNowLoading.c): PAL C of src/drawNowLoading.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
extern int GetGraphType(void);
extern void g(int a, int b, int c, int d, int e);

/* Draws the two sprites of the "now loading" picture. */
void drawNowLoading(short p)
{
    int v;
    if (GetGraphType() == 1 || GetGraphType() == 2) v = 0x24;
    else v = 0x14;
    g(0x70, 0x60, 1, v, p);
    g(0x98, 0x60, 2, v, p);
}
#else
extern int GetGraphType(void);
extern void g(int a, int b, int c, int d, int e);

/* Draws the two sprites of the "now loading" picture. */
void drawNowLoading(short p)
{
    int v;
    if (GetGraphType() == 1 || GetGraphType() == 2) v = 0x24;
    else v = 0x14;
    g(0x68, 0x60, 1, v, p);
    g(0xa0, 0x60, 2, v, p);
}
#endif
#endif
