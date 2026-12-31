// FUNC 801148d0 152 X002
// MATCHING 801148d0 152
extern char *allocObjectLayer2(void);
typedef struct N { char t, p1, k, b; char pad[0x10]; int y; char pad2[0x28]; int *x; int *z; char pad3[0x48]; int a; } N;

/* Creates a piece of debris at a position. No caller found. */
void spawnDebrisObjectB(int a, char b, int c, int d, short e)
{
    N *n = (N *)allocObjectLayer2();
    if (n != 0) {
        n->t = 1; n->k = 0x1f; n->b = b; *n->x = c << 16; n->y = d << 16; *n->z = e << 16; n->a = a;
    }
}
