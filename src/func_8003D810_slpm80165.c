// VERSION SLPM_80165 slpm80165 8003D810 336
// FLAGS -O2 -G0
#if defined(VERSION_SLPM_80165)
// Demo version of testCollisionSegmentSlopeB (src/testCollisionSegmentSlopeB.c).
extern unsigned short *COLLISION_SEG_PTR;

/* Tests a falling slope segment. Returns how far the point is inside it. */
int testCollisionSegmentSlopeB(short u, int a)
{
    unsigned short x, w, m;
    short sw;
    int sx, sa;
    short lo, hi; short s;
    short k; short t2; short u2, lo2, hi2;
    x = *COLLISION_SEG_PTR++;
    w = *COLLISION_SEG_PTR++;
    m = *COLLISION_SEG_PTR++;
    lo = m & 0xf;
    hi = (m >> 4) & 0xf;
    sw = w;
    s = lo;
    if (sw == 0) goto ret0;
    sa = (short)a;
    sx = (short)x;
    if (sx + 0x10 < sa) return 0;
    if ((unsigned short)(a - x - w - 1) > -sw) return 0;
    u = u % 8;
    k = u;
    u2 = u;
    lo2 = lo;
    hi2 = hi;
    t2 = 0;
    if (u2 > lo2 + hi2) {
ret0:
        return 0;
    }
    if (u2 < lo2) {
        t2 = lo - u;
        k = s;
    }
    return (short)(k - lo - hi2 * (sa - sx) / sw - t2) <= 0;
}
#endif
