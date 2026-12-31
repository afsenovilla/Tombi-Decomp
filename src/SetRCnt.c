// FUNC 8006efa8 156 MAIN0
// MATCHING 8006efa8 156
typedef struct { short s0, s2, s4, s6, s8, sa, sc, se; } E;
extern E *_rootCounter0;

/* Psy-Q libapi: configures a root counter's target and mode. Returns 0 for a counter that does not exist. */
int SetRCnt(unsigned short p, short v, unsigned int f)
{
    int i = p;
    int r = 0x48;
    volatile E *e;
    if (i >= 3)
        return 0;
    e = (E *)((i << 4) + (int)_rootCounter0);
    e->s4 = 0;
    e->s8 = v;
    if ((unsigned)i < 2) {
        if (f & 0x10) r = 0x49;
        if (!(f & 1)) r |= 0x100;
    } else if (i == 2) {
        if (!(f & 1)) r = 0x248;
    }
    if (f & 0x1000) r |= 0x10;
    e = (E *)((i << 4) + (int)_rootCounter0);
    e->s4 = r;
    return 1;
}
