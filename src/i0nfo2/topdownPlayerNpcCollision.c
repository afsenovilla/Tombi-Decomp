// FUNC 800edeec 368 I0NFO2
// MATCHING 800edeec 368
#include "TOBJ.H"
extern unsigned char D_1F8001A5;
extern TObj **CAT2_OBJECT_LIST;
extern short LIST_COUNTER, CAT2_OBJECT_COUNT;
extern void topdownResolveNpcContact(unsigned char *s, TObj *o);
extern unsigned char GVARS_PLAYER_LANDED, D_8009C942[];
extern unsigned char PLAYER[];
extern TObj *PLAYER_ANIM;
extern signed char D_800A60A1;
extern unsigned short D_800A60A4[], D_800A60A6[], D_800A60A8[], D_800A60AA[];
extern unsigned short TOPDOWN_PLAYER_CONTACT_BOXES[][4];

/* Checks the player against the characters and objects of the room. */
void topdownPlayerNpcCollision(void)
{
    unsigned short *p;
    TObj **list;
    TObj *o;
    unsigned char *s;
    if (D_1F8001A5 == 0) {
        p = TOPDOWN_PLAYER_CONTACT_BOXES[*(short *)&PLAYER_ANIM->type];
        D_800A60A4[0] = *p++;
        D_800A60A6[0] = *p++;
        D_800A60A8[0] = *p;
        D_800A60AA[0] = p[1];
        s = PLAYER;
        if (D_8009C942[0] == 0) {
        switch (*s) {
        case 1: case 2: case 3:
        if (GVARS_PLAYER_LANDED != 0) {
            list = CAT2_OBJECT_LIST;
            D_800A60A1 = 0;
            for (LIST_COUNTER = CAT2_OBJECT_COUNT; LIST_COUNTER != 0; ) {
                o = *list;
                LIST_COUNTER--;
                list++;
                if (o->active & 1) {
                    switch (o->type) {
                    case 0x2D:
                    case 0x2E:
                    case 0x30:
                        topdownResolveNpcContact(s, o);
                    }
                }
            }
        }
        }
        }
    }
}
