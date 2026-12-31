// FUNC 80040ea8 208 MAIN0
// MATCHING 80040ea8 208
extern unsigned short *COLLISION_SEG_PTR;

/* Checks if a value is inside a range. */
static __inline__ short inrange(short m, char lo, int w)
{
    if (m < lo) return 0;
    if (lo + w < m) return 0;
    return 1;
}

/* Tests a wall segment. No caller found. */
int testCollisionSegmentWall(int x, short y)
{
    unsigned short a, b, c;
    int lo, w, e;
    a = *COLLISION_SEG_PTR++;
    b = *COLLISION_SEG_PTR++;
    c = *COLLISION_SEG_PTR++;
    lo = c & 0xf;
    w = (c >> 4) & 0xf;
    e = b + a;
    if ((short)a >= y && y >= (short)e) {
        return inrange((short)x % 8, lo, w);
    }
    return 0;
}
