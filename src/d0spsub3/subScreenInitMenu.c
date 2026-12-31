// FUNC 800ec2e8 212 D0SPSUB3
// MATCHING 800ec2e8 212
typedef struct { short x, y, w, h; } RECT;
typedef struct { char p[0x10]; short w10; char p12[0xc]; short w1e; char p20[0x28]; void *p48, *p4c, *p50, *p54, *p58, *p5c, *p60, *p64; } Menu;
extern char SUBSCREEN_CLUT_IMAGE[], SUBSCREEN_WFM3_2[], SUBSCREEN_TAB_FRAMES[], D_800F543C[], D_800F5448[], SUBSCREEN_DIGIT_FRAMES[], D_800F54D8[], D_800F57D8[], SUBSCREEN_TAB_EXTRA_FRAMES[], D_800F5400[];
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
    m->p48 = SUBSCREEN_TAB_FRAMES;
    m->p4c = D_800F5448;
    m->p50 = D_800F543C;
    m->p54 = SUBSCREEN_TAB_EXTRA_FRAMES + 8; /* == D_800F543C: the game reloads the address (a distinct constant) */
    m->p58 = D_800F5400 + 0x48; /* == D_800F5448 */
    m->p5c = SUBSCREEN_DIGIT_FRAMES;
    m->p60 = D_800F57D8;
    m->p64 = D_800F54D8;
    m->w10 = 1;
    m->w1e = -1;
}
