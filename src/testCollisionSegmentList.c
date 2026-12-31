// FUNC 80040f78 596 MAIN0
// MATCHING 80040f78 596
/* Debt: r is pinned to $4 with register asm (global-alloc gives the COLLISION_SEG_PTR pointer pseudo a0 first:
   20 refs/23 insns beats r's 22/41). r doubles as the second word b, r = 0 goes before if (w & 0x10)
   (beqz delay slot), int inline in the a/y-passed branch.
   Tried without asm: separate b local (score 76, r then lands in a2), short/ushort r, r = 0 in the else, while loop, int w/n: pointer pseudo always outranks r. */
extern unsigned short *COLLISION_SEG_PTR;
extern unsigned short COLLISION_HIT_FLAGS, COLLISION_HIT_SURFACE;
extern int testCollisionSegment(int, int);
extern int testCollisionSegmentStep(int, int);
extern int testCollisionSegmentSlopeA(int, int);
extern int testCollisionSegmentSlopeB(int, int);

/* Checks if a value is inside a range. */
static __inline__ int inr(short m, short lo, short hi)
{
    if (m < lo || lo + hi < m) return 0;
    return 1;
}

/* Tests a point against every segment of the current collision plane, by kind, and stores what it hits. */
int testCollisionSegmentList(void *o, int x, int y)
{
    short n, m;
    register int r asm("$4");
    unsigned short w, a, c;
    int lo, hi;
    unsigned short s;
    n = *(short *)COLLISION_SEG_PTR++;
    if (n == 0)
        return 0;
    do {
        w = *COLLISION_SEG_PTR++;
        n--;
        if ((w & 0x1f) == 0) {
            COLLISION_SEG_PTR += 3;
            continue;
        }
        r = 0;
        if (w & 0x10) {
            COLLISION_HIT_SURFACE = (w & 0xe00) >> 9;
            a = *COLLISION_SEG_PTR++;
            r = *COLLISION_SEG_PTR++;
            c = *COLLISION_SEG_PTR++;
            lo = c & 0xf;
            hi = (c >> 4) & 0xf;
            s = a + r;
            if ((short)a >= (short)y && (short)y >= (short)s)
                r = inr((short)x % 8, lo, hi);
            else
                r = 0;
        } else {
            COLLISION_HIT_SURFACE = (w & 0xe00) >> 9;
            switch (w & 0xf) {
            case 1: r = testCollisionSegment((short)x, (short)y); break;
            case 2: r = testCollisionSegmentStep((short)x, (short)y); break;
            case 4: r = testCollisionSegmentSlopeA((short)x, (short)y); break;
            case 8: r = testCollisionSegmentSlopeB((short)x, (short)y); break;
            }
        }
        if (r) {
            COLLISION_HIT_FLAGS = w;
            return 1;
        }
    } while (n);
    return 0;
}
