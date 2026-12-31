// FUNC 8004db4c 196 MAIN0
// MATCHING 8004db4c 196
extern int WFM3_DATA;
extern void drawMessageGlyph(int, int);

/* Lays out the text of an information message (item or event obtained), glyph by glyph. */
void drawInfoMessageText(int a, int idx)
{
    short *base = (short *)(WFM3_DATA + *(short *)(WFM3_DATA + 8));
    short *p;
    unsigned short v;

    p = (short *)((char *)base + *(short *)((char *)base + (idx << 1)));
#ifdef PORT2
    /* a verb split by a line break: one part before the item name, the other after it (runtime/msg_fixes.c) */
    {
        extern int port_popup_split_idx(int, int), port_popup_part, port_popup_last;
        port_popup_last = idx;
        if (port_popup_split_idx(WFM3_DATA, idx)) {
            int part = 0;
            while (1) {
                v = *p++;
                if ((unsigned short)(v + 2) < 2) return;
                if ((short)v == -3) part++;
                else if ((short)v == -6) p += 2;
                else if ((short)v != -7 && part == port_popup_part) drawMessageGlyph(a, (short)v);
            }
        }
    }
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
