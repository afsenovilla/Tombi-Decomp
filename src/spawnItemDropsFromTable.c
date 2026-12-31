// FUNC 80111b40 648 X000
// MATCHING 80111b40 648
// VERSION SLPS_01144 x00 80110E9C 652
#if defined(VERSION_SLPS_01144)
typedef struct { short lo, hi; } HL;
typedef union { int i; HL s; } FX;
typedef struct { FX x, y, z; } V3;
typedef struct { char p0[2]; short s2; } H;
typedef struct { short a, b; } AB;
typedef struct O {
    char p0[0x16]; unsigned short w16; char p1[0x40 - 0x18]; H *h, *h44; char p2[0x6a - 0x48]; unsigned char b6a;
} O;
extern unsigned char ITEM_DROP_ENTRIES[][6];
extern unsigned char *ITEM_DROP_LISTS[];
extern AB ITEM_DROP_VELOCITIES[];
extern unsigned char DAT_8009d0b8;
extern int D_8009E52C;
extern int FUN_8001f9e0(void);
extern void spawnItemFromEntry(unsigned char *, V3 *, int, int, O *);

/* Throws out the items that an object holds, by its drop table. */
void func_80110E9C(O *o)
{
    V3 v;
    unsigned char *e, *l;
    int i;
    v.x.s.hi = o->h->s2;
    v.y.s.hi = o->w16;
    v.z.s.hi = o->h44->s2;
    e = ITEM_DROP_ENTRIES[o->b6a];
    if (e[0] == 0xff) {
        l = ITEM_DROP_LISTS[e[1]];
        for (i = 0; *l != 0xff; i++) {
            spawnItemFromEntry(l, &v, ITEM_DROP_VELOCITIES[i].a, ITEM_DROP_VELOCITIES[i].b, o);
            l += 6;
        }
    } else if (e[0] == 0xfe) {
        switch (e[1]) {
        case 0:
            if ((FUN_8001f9e0() & 7) < 4) {
                spawnItemFromEntry(ITEM_DROP_LISTS[1], &v, 0, -0x400, o);
            } else {
                l = ITEM_DROP_LISTS[0];
                for (i = 0; *l != 0xff; i++) {
                    spawnItemFromEntry(l, &v, ITEM_DROP_VELOCITIES[i].a, ITEM_DROP_VELOCITIES[i].b, o);
                    l += 6;
                }
            }
            break;
        case 1:
            if (D_8009E52C & 0x40) spawnItemFromEntry(ITEM_DROP_LISTS[8], &v, 0, -0x400, o);
            else spawnItemFromEntry(ITEM_DROP_LISTS[7], &v, 0, -0x400, o);
            break;
        case 2:
            if (DAT_8009d0b8 == 0) spawnItemFromEntry(ITEM_DROP_LISTS[9], &v, 0, -0x400, o);
            else spawnItemFromEntry(ITEM_DROP_LISTS[10], &v, 0, -0x400, o);
            break;
        }
    } else {
        spawnItemFromEntry(e, &v, 0, -0x400, o);
    }
}
#else
typedef struct { short lo, hi; } HL;
typedef union { int i; HL s; } FX;
typedef struct { FX x, y, z; } V3;
typedef struct { char p0[2]; short s2; } H;
typedef struct { short a, b; } AB;
typedef struct O {
    char p0[0x16]; unsigned short w16; char p1[0x40 - 0x18]; H *h, *h44; char p2[0x6a - 0x48]; unsigned char b6a;
} O;
extern unsigned char ITEM_DROP_ENTRIES[][6];
extern unsigned char *ITEM_DROP_LISTS[];
extern AB ITEM_DROP_VELOCITIES[];
extern unsigned char DAT_8009ce4a, DAT_8009d0b8;
extern int FUN_8001f9e0(void);
extern void spawnItemFromEntry(unsigned char *, V3 *, int, int, O *);

/* Throws out the items that an object holds, by its drop table. */
void spawnItemDropsFromTable(O *o)
{
    V3 v;
    unsigned char *e, *l;
    int i;
    v.x.s.hi = o->h->s2;
    v.y.s.hi = o->w16;
    v.z.s.hi = o->h44->s2;
    e = ITEM_DROP_ENTRIES[o->b6a];
    if (e[0] == 0xff) {
        l = ITEM_DROP_LISTS[e[1]];
        for (i = 0; *l != 0xff; i++) {
            spawnItemFromEntry(l, &v, ITEM_DROP_VELOCITIES[i].a, ITEM_DROP_VELOCITIES[i].b, o);
            l += 6;
        }
    } else if (e[0] == 0xfe) {
        switch (e[1]) {
        case 0:
            if ((FUN_8001f9e0() & 7) < 4) {
                spawnItemFromEntry(ITEM_DROP_LISTS[1], &v, 0, -0x400, o);
            } else {
                l = ITEM_DROP_LISTS[0];
                for (i = 0; *l != 0xff; i++) {
                    spawnItemFromEntry(l, &v, ITEM_DROP_VELOCITIES[i].a, ITEM_DROP_VELOCITIES[i].b, o);
                    l += 6;
                }
            }
            break;
        case 1:
            if (DAT_8009ce4a == 0xff) spawnItemFromEntry(ITEM_DROP_LISTS[8], &v, 0, -0x400, o);
            else spawnItemFromEntry(ITEM_DROP_LISTS[7], &v, 0, -0x400, o);
            break;
        case 2:
            if (DAT_8009d0b8 == 0) spawnItemFromEntry(ITEM_DROP_LISTS[9], &v, 0, -0x400, o);
            else spawnItemFromEntry(ITEM_DROP_LISTS[10], &v, 0, -0x400, o);
            break;
        }
    } else {
        spawnItemFromEntry(e, &v, 0, -0x400, o);
    }
}
#endif
