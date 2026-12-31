// FUNC 800eeae4 120 X004
// MATCHING 800eeae4 120
typedef struct P { char p0[0x2c]; unsigned short a; unsigned short b; } P;
extern P *PLAYER_EXT;
extern void ObjSetAnimFromTable(void *);
extern void AnimJump(void *, int);

/* Sets an animation of the player from a given frame, only if it is not already the current one. */
void playerSetAnimIfChangedAt(void *o, unsigned short x, short y)
{
    P *p = PLAYER_EXT;
    p->a = x;
    if (p->b != x) {
        p->a = x;
        ObjSetAnimFromTable(o);
        AnimJump(o, y);
        PLAYER_EXT->b = PLAYER_EXT->a;
    }
}
