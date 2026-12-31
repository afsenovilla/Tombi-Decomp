// FUNC 800f2e84 468 I0NFO2
// MATCHING 800f2e84 468
#include "TOBJ.H"
#include "raw7.h"
typedef struct { short s[6]; } Pos6;
extern int showMessageBoxDirect(int a, int b, Pos6 *p);
extern unsigned char D_8009CDE1;
extern unsigned char D_8009CDE2;
extern unsigned char D_8009CE0B;
extern unsigned char D_8009CF60;
extern unsigned char D_8009CFA7[];
extern unsigned char D_8009CFAA;
extern unsigned char TOPDOWN_A16_ACTOR_DIALOGUE_IDS[][4];

/* Opens the conversation of a character of Stonetown, by who it is and the state of the story. Returns 1
 * if there was one. */
short topdownA16ActorOpenDialogue(TObj *o)
{
    Pos6 p;
    short r;
    p = *(Pos6 *)&o->a;
    r = 0;
    o->wac = 0;
    switch (U16(o, 0xBA)) {
    case 8: {
        Pos6 q;
        unsigned char c;
        c = D_8009CDE2;
        do { q = *(Pos6 *)&o->a; } while (0);
        if (c != 0) {
            S32(o, 0x90) = showMessageBoxDirect(2, 2, &q);
            r = 1;
        } else if (D_8009CDE1 == 0) {
            S32(o, 0x90) = showMessageBoxDirect(2, 0, &q);
            r = 1;
        } else {
            D_8009CFAA++;
            r = 0;
        }
        break;
    }
    case 9:
    case 10:
        if (D_8009CFA7[0] == 0) {
            D_8009CFA7[0] = 1;
        }
        break;
    case 11:
        break;
    case 12:
        S32(o, 0x90) = showMessageBoxDirect(2, 0x15, &p);
        if (D_8009CE0B == 0) {
            o->state = 2;
            o->wac = 0x67;
        }
        r++;
        break;
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 13: case 14:
        S32(o, 0x90) = showMessageBoxDirect(3, TOPDOWN_A16_ACTOR_DIALOGUE_IDS[o->b0c][D_8009CF60], &p);
        r++;
        break;
    case 15:
        S32(o, 0x90) = showMessageBoxDirect(2, 0x15, &p);
        r++;
        break;
    }
    return r;
}
