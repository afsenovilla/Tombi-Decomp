// FUNC 8011ab10 328 X000
// MATCHING 8011ab10 328
extern void ObjCullRegister(unsigned char *), AnimLoadDuration(unsigned char *), ObjFree(unsigned char *);
extern int AnimAdvance(unsigned char *);
extern unsigned char *A00_POOL_TYPE11_ANIM;
extern int DAT_1f8002d4;
extern unsigned char *PLAYER_EXT;

/* Handler of a short animated effect of area 0. */
void updateA00PoolType11(unsigned char *o)
{
    unsigned char s;
    int t;
    unsigned char *u;
    s = o[4];
    switch (s) {
    case 0:
        o[4] = s + 1;
        *(short *)(o + 0x2e) = 0;
        *(short *)(o + 0x1e) = 0xc;
        t = DAT_1f8002d4;
        o[0xd] = 0;
        o[0xa] = 0;
        *(signed char *)(o + 0xf) = -7;
        u = A00_POOL_TYPE11_ANIM;
        *(int *)(o + 0x3c) = t;
        *(unsigned char **)(o + 0x24) = u;
        AnimLoadDuration(o);
        break;
    case 1:
        ObjCullRegister(o);
        switch (o[5]) {
        case 0:
            if (PLAYER_EXT[10] == o[0xc]) {
                *(unsigned char **)(o + 0x24) = A00_POOL_TYPE11_ANIM;
                AnimLoadDuration(o);
                o[5]++;
            }
            break;
        case 1:
            if (AnimAdvance(o) != 0)
                o[5] = 0;
            break;
        }
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
