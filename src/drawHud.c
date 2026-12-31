// FUNC 80058680 296 MAIN0
// MATCHING 80058680 296
// VERSION SLPS_01144 slps01144 8004BA68 292
// VERSION SCUS_94236 scus94236 8004E468 296
#if defined(VERSION_SLPS_01144)
typedef struct { short x, y; } Pt;
extern void FUN_8005f990(char *);
extern void FUN_80059464(int, int);
extern void drawHudLives(char *, int, int);
extern void drawHudAP(char *, int, int);
extern void drawHudVitality(char *, int, int);
extern void drawHudWeaponIcon(char *, int, int);
extern void drawHudItemGauge(char *, int, int, int, int);
extern Pt HUD_ITEM_GAUGE_POS[];
extern short DAT_800802d4[];
extern unsigned char DAT_8009c990;
extern char HUD_ITEM_GAUGE_TIMERS[];

/* Draws the on-screen display: lives, points, vitality, weapon and item gauges. */
void func_8004BA68(char *o)
{
    char env[0x60];
    int i;
    FUN_8005f990(env);
    FUN_80059464(*(short *)(env + 0x14), 1);
    drawHudLives(o, 0x18, 0xd0);
    drawHudAP(o, 0x12c, 0x10);
    drawHudVitality(o, 0x24, 0x1c);
    drawHudWeaponIcon(o, 0x48, 0x10);
    for (i = 0; i < 3; i++) {
        if (DAT_8009c990 == DAT_800802d4[i]) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 0);
        } else if (HUD_ITEM_GAUGE_TIMERS[i] != 0) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 1);
        }
    }
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL main0 80058680 (drawHud.c): PAL C of src/drawHud.c (1.000 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct { short x, y; } Pt;
extern void FUN_8005f990(char *);
extern void FUN_80059464(int, int);
extern void drawHudLives(char *, int, int);
extern void drawHudAP(char *, int, int);
extern void drawHudVitality(char *, int, int, int);
extern void drawHudWeaponIcon(char *, int, int);
extern void drawHudItemGauge(char *, int, int, int, int);
extern Pt HUD_ITEM_GAUGE_POS[];
extern short DAT_800802d4[];
extern unsigned char DAT_8009c990;
extern char HUD_ITEM_GAUGE_TIMERS[];

/* Draws the on-screen display: lives, points, vitality, weapon and item gauges. */
void drawHud(char *o)
{
    char env[0x60];
    int i;
    FUN_8005f990(env);
    FUN_80059464(*(short *)(env + 0x14), 1);
    drawHudLives(o, 0x18, 0xd0);
    drawHudAP(o, 0x12c, 0x10);
    drawHudVitality(o, 0x24, 0x1c, *(short *)(o + 0x52));
    drawHudWeaponIcon(o, 0x48, 0x10);
    for (i = 0; i < 3; i++) {
        if (DAT_8009c990 == DAT_800802d4[i]) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 0);
        } else if (HUD_ITEM_GAUGE_TIMERS[i] != 0) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 1);
        }
    }
}
#else
typedef struct { short x, y; } Pt;
extern void FUN_8005f990(char *);
extern void FUN_80059464(int, int);
extern void drawHudLives(char *, int, int);
extern void drawHudAP(char *, int, int);
extern void drawHudVitality(char *, int, int, int);
extern void drawHudWeaponIcon(char *, int, int);
extern void drawHudItemGauge(char *, int, int, int, int);
extern Pt HUD_ITEM_GAUGE_POS[];
extern short DAT_800802d4[];
extern unsigned char DAT_8009c990;
extern char HUD_ITEM_GAUGE_TIMERS[];

/* Draws the on-screen display: lives, points, vitality, weapon and item gauges. */
void drawHud(char *o)
{
    char env[0x60];
    int i;
    FUN_8005f990(env);
    FUN_80059464(*(short *)(env + 0x14), 1);
    drawHudLives(o, 0x18, 0xf0);
    drawHudAP(o, 0x12c, 0x10);
    drawHudVitality(o, 0x24, 0x1c, *(short *)(o + 0x52));
    drawHudWeaponIcon(o, 0x48, 0x10);
    for (i = 0; i < 3; i++) {
        if (DAT_8009c990 == DAT_800802d4[i]) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 0);
        } else if (HUD_ITEM_GAUGE_TIMERS[i] != 0) {
            drawHudItemGauge(o, i, HUD_ITEM_GAUGE_POS[i].x, HUD_ITEM_GAUGE_POS[i].y, 1);
        }
    }
}
#endif
