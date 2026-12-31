// FUNC 800692e8 168 MAIN0
// MATCHING 800692e8 168
// CC gcc-2.8.1
typedef struct { unsigned char n; char p[3]; unsigned char *v; } E;
typedef struct { char p[8]; E *e; char q[0xea - 0xc]; unsigned char n; } T;
extern T *(*_padFuncPort2Info)();

/* Psy-Q libpad: returns information about which actuators can run together. */
int PadInfoComb(int a, int i, int j)
{
    T *t = _padFuncPort2Info();
    E *e;
    if (i < 0) return t->n;
    if (i < t->n) {
        e = &t->e[i];
        if (j < 0) return e->n;
        if (j < e->n) return e->v[j];
        return 0;
    }
    return 0;
}
