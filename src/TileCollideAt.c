// FUNC 80040278 116 MAIN0
// MATCHING 80040278 116
typedef struct { char p[0x44]; short *q; } TO;
extern int COLLISION_SEG_PTR;
extern int g1(int a, int b);
extern short g2(TO *o, int a, int b);

/* Finds the collision segment under (a, b) in the object's room and tests the object against it. */
short TileCollideAt(TO *o, short a, short b)
{
    COLLISION_SEG_PTR = g1(a, o->q[1]);
    return g2(o, a, b);
}
