// FUNC 800ec504 1316 D0SPSUB
// MATCHING 800ec504 1316
typedef struct { char p[0x12]; short mode; short page; short cursor; } Menu;
extern unsigned short JOYPAD_STATE;
extern void playSFX(int id);

/* Moves the cursor of the menu to an entry that exists. */
static inline int fixCursor(Menu *m, short c)
{
    if (c < 4) {
        switch (m->mode) {
        case 0:
            m->cursor = c + 4;
            return 1;
        case 1:
            if (c >= 3) {
                m->cursor = 2;
                return 1;
            }
            break;
        case 2:
            if (c > 0) {
                m->cursor = 0;
                return 1;
            }
            break;
        case 3:
            if (c > 0) {
                m->cursor = 0;
                return 1;
            }
            break;
        }
    }
    return 0;
}

/* Moves the cursor over the menu's tabs with the pad. Returns 1 if it handled the button. */
int subScreenMoveTabCursor(Menu *m, int sound)
{
    short c = m->cursor;
    if (m->cursor < 4) {
        if (JOYPAD_STATE & 0x10) {
            if (sound) playSFX(8);
            c = --m->cursor;
            if (c < 0) {
                switch (m->mode) {
                case 0:
                    m->cursor = 6;
                    break;
                case 1:
                    m->cursor = 4;
                    break;
                case 2:
                    m->cursor = 5;
                    break;
                case 3:
                    m->cursor = 7;
                    break;
                }
            } else {
                fixCursor(m, c);
            }
            return 1;
        }
        if (JOYPAD_STATE & 0x40) {
            if ((c >= 0 && c < 3) || (c >= 4 && c < 7)) {
                m->cursor = c + 1;
                if (fixCursor(m, m->cursor)) return 1;
                if (sound == 0) return 1;
                playSFX(8);
            }
            return 1;
        }
        if (JOYPAD_STATE & 0x80) {
            switch (m->mode) {
            case 0:
                m->cursor = 5;
                break;
            case 1:
                break;
            case 2:
                m->cursor = 4;
                break;
            case 3:
                m->cursor = 6;
                break;
            }
            fixCursor(m, m->cursor);
            if (m->mode == 1) return 0;
            playSFX(8);
            return 1;
        }
        if (JOYPAD_STATE & 0x20) {
            switch (m->mode) {
            case 0:
                m->cursor = 7;
                break;
            case 1:
                m->cursor = 5;
                break;
            case 2:
                m->cursor = 6;
                break;
            }
            fixCursor(m, m->cursor);
            if (m->mode == 3) return 0;
            playSFX(8);
            return 1;
        }
        return 0;
    }
    if (c < 8) {
        short v;
        if (JOYPAD_STATE & 0x80) {
            if (c >= 5 && c < 8) {
                v = c - 1;
            set:
                m->cursor = v;
                if (sound) playSFX(8);
            }
            return 1;
        }
        if (JOYPAD_STATE & 0x20) {
            if (c >= 4 && c < 7) {
                v = c + 1;
                goto set;
            }
            return 1;
        }
        if (JOYPAD_STATE & 0x10) {
            v = 8;
            goto set;
        }
        if (JOYPAD_STATE & 0x40) {
            if ((unsigned short)(m->mode - 1) < 2) {
                m->cursor = 0;
                if (sound) playSFX(8);
                return 1;
            }
        }
        return 0;
    }
    if (JOYPAD_STATE & 0x40) {
        switch (m->mode) {
        case 1:
            m->cursor = 4;
            break;
        case 0:
            m->cursor = 6;
            break;
        case 2:
            m->cursor = 5;
            break;
        case 3:
            m->cursor = 7;
            break;
        }
    sfx:
        playSFX(8);
        return 1;
    }
    return 0;
}
