// FUNC 800264d0 116 MAIN0
// MATCHING 800264d0 116
// VERSION SLPS_01144 slps01144 800272BC 140
#if defined(VERSION_SLPS_01144)
typedef struct { unsigned char on; char p[7]; short cnt; } Hud;
extern Hud D_800B2EE0;
extern unsigned short GAME, GAME_SELECTED_SECTION;
extern void updateHud(Hud *);

/* Updates the on-screen display every frame. */
void func_800272BC(void)
{
    Hud *h = &D_800B2EE0;
    if (h->on != 0) {
        if (GAME == 6 && GAME_SELECTED_SECTION < 2) {
            if (h->cnt != 0)
                h->cnt = h->cnt - 1;
        } else {
            updateHud(h);
        }
    }
}
#else
extern struct { unsigned char on; char p[7]; short cnt; } HUD_STATE;
extern int GAME;
extern void updateHud(void *);

/* Updates the on-screen display every frame. */
void tickHud(void)
{
    if (HUD_STATE.on != 0) {
        if (GAME == 6) {
            if (HUD_STATE.cnt != 0)
                HUD_STATE.cnt = HUD_STATE.cnt - 1;
        } else {
            updateHud(&HUD_STATE);
        }
    }
}
#endif
