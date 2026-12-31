// FUNC 800ec390 228 D0SPSUB
// MATCHING 800ec390 228
typedef struct { short x, y, w, h; } RECT;
typedef struct { char p[0x10]; short w10; char p12[0xc]; short w1e; char p20[0x28]; void *p48, *p4c, *p50, *p54, *p58, *p5c, *p60, *p64; } Menu;
extern char SUBSCREEN_CLUT_IMAGE[], SUBSCREEN_WFM3_2[], SUBSCREEN_WFM3_3[], SUBSCREEN_TAB_FRAMES[], D_800FE8D8[], D_800FE8E4[], SUBSCREEN_DIGIT_FRAMES[], D_800FE974[], D_800FEC74[], SUBSCREEN_TAB_EXTRA_FRAMES[], D_800FE89C[];
extern void *D_1F8003A0, *D_1F8003A4;
extern void LoadImage(RECT *r, void *p);

/* Loads the menu's picture and sets its sprite tables. */
void subScreenInitMenu(Menu *m)
{
    RECT r;
    r.x = 0x120;
    r.y = 0x1E0;
    r.w = 0x30;
    r.h = 0x1F;
    LoadImage(&r, SUBSCREEN_CLUT_IMAGE);
    D_1F8003A0 = SUBSCREEN_WFM3_2;
    D_1F8003A4 = SUBSCREEN_WFM3_3;
    m->p48 = SUBSCREEN_TAB_FRAMES;
    m->p4c = D_800FE8E4;
    m->p50 = D_800FE8D8;
    m->p54 = SUBSCREEN_TAB_EXTRA_FRAMES + 8; /* == D_800FE8D8: the game reloads the address (a distinct constant) */
    m->p58 = D_800FE89C + 0x48; /* == D_800FE8E4 */
    m->p5c = SUBSCREEN_DIGIT_FRAMES;
    m->p60 = D_800FEC74;
    m->p64 = D_800FE974;
    m->w10 = 1;
    m->w1e = -1;
}
