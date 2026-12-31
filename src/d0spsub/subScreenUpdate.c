// FUNC 800efaa4 620 D0SPSUB
// MATCHING 800efaa4 620
typedef struct { short x, y, w, h; } RECT;
typedef struct { unsigned char state; char p1[0x11]; short mode; } Menu;
extern Menu MENU_STATE;
extern unsigned char D_800A45D9, D_800A45DA, D_800A45DB;
extern short D_800A45E8, D_800A45F6;
extern void *D_800A4620, *D_800A4624, *D_800A4628, *D_800A462C, *D_800A4630, *D_800A4634, *D_800A4638, *D_800A463C;
extern short SUBSCREEN_POPUP_CURSOR;
extern int SUBSCREEN_PAD_LAST, SUBSCREEN_PAD_REPEAT_TIMER;
extern unsigned short PAD_PRESSED;
extern unsigned short JOYPAD_STATE;
extern void *D_1F8003A0, *D_1F8003A4;
extern char SUBSCREEN_CLUT_IMAGE[], SUBSCREEN_WFM3_2[], SUBSCREEN_WFM3_3[];
extern char SUBSCREEN_TAB_EXTRA_FRAMES[], D_800FE8E0[]; /* aliases of D_800FE8D8, D_800FE8E4 (no CSE) */
extern char SUBSCREEN_TAB_FRAMES[], D_800FE8E4[], D_800FE8D8[], SUBSCREEN_DIGIT_FRAMES[], D_800FEC74[], D_800FE974[];
extern void LoadImage(RECT *r, void *p);
extern int subScreenMainStep(Menu *m);
extern int subScreenItemListStep(Menu *m);
extern int subScreenEventListStep(Menu *m);
extern int subScreenMapStep(Menu *m);

/* Runs the inventory menu each frame: start, pad repeat and current page (main, items, events or map). */
int subScreenUpdate(void)
{
    Menu *m = &MENU_STATE;
    RECT r;
    int ret;
    int pad;
    switch (m->state) {
    case 0:
        r.x = 0x120;
        r.y = 0x1E0;
        r.w = 0x30;
        r.h = 0x1F;
        LoadImage(&r, SUBSCREEN_CLUT_IMAGE);
        D_1F8003A0 = SUBSCREEN_WFM3_2;
        D_1F8003A4 = SUBSCREEN_WFM3_3;
        D_800A4620 = SUBSCREEN_TAB_FRAMES;
        D_800A4624 = D_800FE8E4;
        D_800A4628 = D_800FE8D8;
        D_800A462C = SUBSCREEN_TAB_EXTRA_FRAMES + 8;
        D_800A4630 = D_800FE8E0 + 4;
        D_800A4634 = SUBSCREEN_DIGIT_FRAMES;
        D_800A4638 = D_800FEC74;
        D_800A463C = D_800FE974;
        D_800A45E8 = 1;
        D_800A45F6 = -1;
        SUBSCREEN_POPUP_CURSOR = -1;
        SUBSCREEN_PAD_LAST = 0;
        SUBSCREEN_PAD_REPEAT_TIMER = 0;
        D_800A45D9 = 0;
        D_800A45DA = 0;
        D_800A45DB = 0;
        m->state++;
    case 1:
        pad = *(volatile unsigned short *)&PAD_PRESSED & 0xF0;
        if (pad != SUBSCREEN_PAD_LAST) {
            SUBSCREEN_PAD_LAST = pad;
            SUBSCREEN_PAD_REPEAT_TIMER = 0x20;
        } else if (--SUBSCREEN_PAD_REPEAT_TIMER == 0) {
            SUBSCREEN_PAD_REPEAT_TIMER = 4;
            JOYPAD_STATE |= pad;
        }
        switch (m->mode) {
        case 0:
            ret = subScreenMainStep(m);
            break;
        case 1:
            ret = subScreenItemListStep(m);
            break;
        case 2:
            ret = subScreenEventListStep(m);
            break;
        case 3:
            ret = subScreenMapStep(m);
            break;
        }
        break;
    }
    return ret;
}
