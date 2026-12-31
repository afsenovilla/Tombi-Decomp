// VERSION SLPS_01144 info 800EDAB8 356
// JP version of PAL i0nfo 800ec5e8 (overheadPlayerNpcCollision.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern TObj **CAT2_OBJECT_LIST;
extern short LIST_COUNTER, CAT2_OBJECT_COUNT;
extern void overheadResolveNpcContact(unsigned char *s, TObj *o);
extern unsigned char D_8009E4E2, D_8009E4EA[];
extern unsigned char D_800A7B78[];
extern TObj *PLAYER_ANIM;
extern signed char D_800A7BE1;
extern unsigned short D_800A7BE4[], D_800A7BE6[], D_800A7BE8[], D_800A7BEA[];
extern unsigned short D_800EFD74[][4];

/* Checks the player against the characters and objects of the room. */
void func_800EDAB8(void)
{
    unsigned short *p;
    TObj **list;
    TObj *o;
    unsigned char *s;
    p = D_800EFD74[*(short *)&PLAYER_ANIM->type];
    D_800A7BE4[0] = *p++;
    D_800A7BE6[0] = *p++;
    D_800A7BE8[0] = *p;
    D_800A7BEA[0] = p[1];
    s = D_800A7B78;
    if (D_8009E4EA[0] == 0) {
    switch (*s) {
    case 1: case 2: case 3:
    if (D_8009E4E2 != 0) {
        list = CAT2_OBJECT_LIST;
        D_800A7BE1 = 0;
        for (LIST_COUNTER = CAT2_OBJECT_COUNT; LIST_COUNTER != 0; ) {
            o = *list;
            LIST_COUNTER--;
            list++;
            if (o->active & 1) {
                switch (o->type) {
                case 0x19:
                case 0x25:
                case 0x26:
                    overheadResolveNpcContact(s, o);
                }
            }
        }
    }
    }
    }
}
#endif
