// FUNC 8004db4c 196 MAIN0
// MATCHING 8004db4c 196
extern int WFM3_DATA;
extern void drawMessageGlyph(int, int);

void drawInfoMessageText(int a, int idx)
{
    short *base = (short *)(WFM3_DATA + *(short *)(WFM3_DATA + 8));
    short *p;
    unsigned short v;

    p = (short *)((char *)base + *(short *)((char *)base + (idx << 1)));
#ifdef PORT2
    /* the Italian / French "obtained" word, said for every item in the feminine: a neutral verb (runtime/msg_fixes.c) */
    if (idx == 2) {
        extern int port_popup_verb(int, short *);
        short w[16];
        int n = port_popup_verb(WFM3_DATA, w), i;
        if (n) {   /* -1: the name alone */
            for (i = 0; i < n; i++) drawMessageGlyph(a, w[i]);
            return;
        }
    }
#endif

    while (1) {
        v = *p;
        p++;
        if ((unsigned short)(v + 2) < 2) break;
        idx = (short)v;
        if (idx != -3 && idx != -7) {
            if (idx == -6) p += 2;
            else drawMessageGlyph(a, idx);
        }
    }
}
