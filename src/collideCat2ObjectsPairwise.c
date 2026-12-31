// FUNC 80048e68 404 MAIN0
// MATCHING 80048e68 404
// VERSION SLPM_80165 slpm80165 8004D850 388
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80048E68 (collideCat2ObjectsPairwise.c): type 7 shares the 0xe/0x10 handler.
#define CNT (*(short *)0x1f800246)
extern short LIST_COUNTER;
#define LST (*(unsigned char ***)0x1f80021c)
extern unsigned char DAT_8007b6a4[];
extern short pushCat2ObjectOutOfType04(void *, void *);
extern short pushObjectOutOfObjectX(void *, void *);
extern short pushCat2ObjectOutOfType07(void *, void *);
extern short pushObjectOutOfObjectBoxB(void *, void *);
extern void func_80121934(void *);
extern void func_801217F8(void *);

/* Tests the category 2 objects against each other and pushes them out of the solid ones. */
void collideCat2ObjectsPairwise(void)
{
    short n;
    unsigned char **p;
    unsigned char *o, *q;
    unsigned char **r;
    short v;

    n = CNT;
    p = LST;
    while (n != 0) {
        o = *p;
        p++;
        n--;
        if (o[0] != 2 && DAT_8007b6a4[o[2]] != 0) {
            r = LST;
            LIST_COUNTER = CNT;
            while (LIST_COUNTER != 0) {
                q = *r;
                LIST_COUNTER = LIST_COUNTER - 1;
                r++;
                if (q[0] != 2) {
                    switch (q[2]) {
                    case 4:
                        v = pushCat2ObjectOutOfType04(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 6:
                        v = pushObjectOutOfObjectX(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 7:
                        v = pushObjectOutOfObjectBoxB(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 0xe:
                    case 0x10:
                        v = pushObjectOutOfObjectBoxB(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 0x1c:
                        func_80121934(o);
                        break;
                    case 0x21:
                        func_801217F8(o);
                        break;
                    }
                }
            }
        }
    }
}
#else
#define CNT (*(short *)0x1f800246)
extern short LIST_COUNTER;
#define LST (*(unsigned char ***)0x1f80021c)
extern unsigned char DAT_8007b6a4[];
extern short pushCat2ObjectOutOfType04(void *, void *);
extern short pushObjectOutOfObjectX(void *, void *);
extern short pushCat2ObjectOutOfType07(void *, void *);
extern short pushObjectOutOfObjectBoxB(void *, void *);
extern void func_80121934(void *);
extern void func_801217F8(void *);

/* Tests the category 2 objects against each other and pushes them out of the solid ones. */
void collideCat2ObjectsPairwise(void)
{
    short n;
    unsigned char **p;
    unsigned char *o, *q;
    unsigned char **r;
    short v;

    n = CNT;
    p = LST;
    while (n != 0) {
        o = *p;
        p++;
        n--;
        if (o[0] != 2 && DAT_8007b6a4[o[2]] != 0) {
            r = LST;
            LIST_COUNTER = CNT;
            while (LIST_COUNTER != 0) {
                q = *r;
                LIST_COUNTER = LIST_COUNTER - 1;
                r++;
                if (q[0] != 2) {
                    switch (q[2]) {
                    case 4:
                        v = pushCat2ObjectOutOfType04(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 6:
                        v = pushObjectOutOfObjectX(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 7:
                        v = pushCat2ObjectOutOfType07(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 0xe:
                    case 0x10:
                        v = pushObjectOutOfObjectBoxB(o, q);
                        if (v != 0) LIST_COUNTER = 0;
                        break;
                    case 0x1c:
                        func_80121934(o);
                        break;
                    case 0x21:
                        func_801217F8(o);
                        break;
                    }
                }
            }
        }
    }
}
#endif
