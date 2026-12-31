// VERSION SCUS_94236 dspsub 800ED160 820
#if defined(VERSION_SCUS_94236)
// USA version of PAL d0spsub 800ee028 (subScreenEventListStep.c)
typedef struct { unsigned char state, sub; char p2[0x10]; short mode; short page; short cursor; char p18[6]; short sel; } Menu;
extern unsigned short JOYPAD_STATE;
extern unsigned char SUBSCREEN_EVENT_ORDER[];
extern unsigned char GAME_INVENTORY_SCREEN[];
extern unsigned char SUBSCREEN_MESSAGE_BOX[];
extern unsigned char SUBSCREEN_MESSAGE_STATE;
extern int subScreenMoveTabCursor(Menu *m, int a);
extern int subScreenMoveEventCursor(Menu *m);
extern int subScreenCountEvents(void);
extern void subScreenOpenMessage(int kind, int add, int bank);
extern void subScreenMessageStep(void *o, int a);
extern void playSFX(int id);
extern void playSFXAndSetNote(int a, int b);
extern void SfxPlay2(int a, int b);

/* Step of the event list: moves the cursor, changes page and shows the description of an event. */
int subScreenEventListStep(Menu *m)
{
    int pages;
    switch (m->sub) {
    case 0:
        m->cursor = 0;
        m->page = 0;
        m->sub++;
    case 1:
        if (subScreenMoveTabCursor(m, 1)) return 0;
        pages = (subScreenCountEvents() + 7) / 8;
        if (JOYPAD_STATE & 0x400) goto left;
        if (JOYPAD_STATE & 0x800) goto right;
        if (JOYPAD_STATE & 0x2000) {
            SfxPlay2(0x1B, 0x1C);
            return 1;
        } else if (JOYPAD_STATE & 0x4008) {
            switch (m->cursor) {
            case 0:
                m->sel = m->page * 8;
                m->sub++;
                break;
            case 4:
                m->mode = 1;
                m->cursor = 0;
                m->sel = -1;
                m->sub = 0;
                break;
            case 5:
                m->mode = 2;
                m->cursor = 0;
                m->sel = -1;
                m->sub = 0;
                break;
            case 6:
                m->mode = 0;
                m->sub = 0;
                break;
            case 7:
                m->mode = 3;
                m->sub = 0;
                playSFXAndSetNote(10, 10);
                return 2;
            case 8:
            case 9:
            case 10:
            case 11:
                SfxPlay2(10, 10);
                return 1;
            }
            playSFXAndSetNote(10, 10);
        }
        return 0;
    case 2:
        if (subScreenMoveEventCursor(m)) return 0;
        pages = (subScreenCountEvents() + 7) / 8;
        if (JOYPAD_STATE & 0x400) {
        left:
            if (m->page > 0) {
                playSFX(8);
                m->page--;
                m->sel -= 8;
            }
        } else if (JOYPAD_STATE & 0x800) {
        right:
            if (m->page < pages - 1) {
                playSFX(8);
                m->page++;
                m->sel += 8;
                if (m->sel >= pages * 8) m->sel = pages * 8;
            }
        } else if (JOYPAD_STATE & 0x2000) {
            m->sel = -1;
            SfxPlay2(0x1B, 0x1C);
            m->sub = 1;
        } else if (JOYPAD_STATE & 0x4008) {
            int k = SUBSCREEN_EVENT_ORDER[m->sel];
            if (GAME_INVENTORY_SCREEN[k]) {
                subScreenOpenMessage(0, k - 1, 3);
                SUBSCREEN_MESSAGE_STATE = 0;
                SfxPlay2(10, 10);
                m->sub++;
            }
        }
        return 0;
    case 3:
        subScreenMessageStep(SUBSCREEN_MESSAGE_BOX, 3);
        if (SUBSCREEN_MESSAGE_STATE == 2) m->sub = 2;
        return 0;
    }
    return 0;
}
#endif
