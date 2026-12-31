// FUNC 80041240 576 MAIN0
// MATCHING 80041240 576
/* debt: volatile read of c keeps lhu (stops combine turning cs = (short)c into lh). */
extern unsigned short *COLLISION_SEG_PTR;
extern unsigned short COLLISION_HIT_SURFACE;
extern short *getCollisionPlaneAt(int, int);

typedef struct O { char pad[0x44]; short *h; } O;

/* Tells whether a one-way wall blocks a point: 1 or 2 for the blocked side. */
int probeSlopeWallSideAt(O *o, short x, short y)
{
    short *p;
    short n;
    int cnt;
    unsigned short a;
    unsigned short b;
    unsigned short c;
    unsigned short d;
    int lo;
    int hi;
    int cs;
    short k;
    short r;
    short cc;
    char xm;
    int ys;

    p = getCollisionPlaneAt((short)x, o->h[1]);
    COLLISION_SEG_PTR = (unsigned short *)(p + 1);
    n = *p;
    if (n == 0) return 0;
    cnt = 0;
    ys = (short)y;
    xm = x & 7;
    while (n != 0) {
        a = *COLLISION_SEG_PTR++;
        n--;
        if ((a & 0xc) == 0) {
            COLLISION_SEG_PTR += 3;
            cnt++;
            continue;
        }
        b = *COLLISION_SEG_PTR++;
        c = *(volatile unsigned short *)COLLISION_SEG_PTR++;
        cs = (short)c;
        d = *COLLISION_SEG_PTR++;
        if (cs == 0) continue;
        lo = d & 0xf;
        hi = (d >> 4) & 0xf;
        if (cnt != 0 && (short)b + 0x10 < ys) break;
        cnt++;
        k = y - b;
        cc = cs;
        if (cc < 0) {
            if (k < cc) continue;
            if (k > 0) return 0;
        } else {
            if (cs < k) break;
            if (k < 0) continue;
        }
        COLLISION_HIT_SURFACE = (a & 0xe00) >> 9;
        if (a & 0x10) {
            if (a & 4) return 1;
            return (a >> 2) & 2;
        }
        r = xm - lo - hi * (ys - (short)b) / (short)c;
        if (a & 4) return r >= 0;
        if (a & 8) return (r < 1) << 1;
    }
    return 0;
}
