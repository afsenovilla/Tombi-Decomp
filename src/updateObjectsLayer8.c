// FUNC 8002b020 148 MAIN0
// MATCHING 8002b020 148
// VERSION PCPX_96084 tomba 80021660 148
#if defined(VERSION_PCPX_96084)
// PrePre 8 version of PAL main0 8002B020 (updateObjectsLayer8.c): PAL C of src/updateObjectsLayer8.c (0.973 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
extern char OBJECT_POOL_LAYER8[];
extern void (*PTR_DAT_80079b88[])(char *);
extern int UPDATE_OBJECT_INDEX;

/* Updates the 45 layer 8 objects. */
void updateObjectsLayer8(void)
{
    char *p = OBJECT_POOL_LAYER8;
    UPDATE_OBJECT_INDEX = 0;
    do {
        if (*p != 0)
            PTR_DAT_80079b88[(unsigned char)p[2]](p);
        UPDATE_OBJECT_INDEX++;
        p += 0xf0;
    } while (UPDATE_OBJECT_INDEX < 0x50);
}
#else
extern char OBJECT_POOL_LAYER8[];
extern void (*PTR_DAT_80079b88[])(char *);
extern int UPDATE_OBJECT_INDEX;

/* Updates the 45 layer 8 objects. */
void updateObjectsLayer8(void)
{
    char *p = OBJECT_POOL_LAYER8;
    UPDATE_OBJECT_INDEX = 0;
    do {
        if (*p != 0)
            PTR_DAT_80079b88[(unsigned char)p[2]](p);
        UPDATE_OBJECT_INDEX++;
        p += 0xd4;
    } while (UPDATE_OBJECT_INDEX < 0x2d);
}
#endif
