// FUNC 801194ac 612 X002
// MATCHING 801194ac 612
#include "gcd.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char *SECTION_FADE_TABLES[];
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;

/* Controller of the darkness of a room without light, with its fade and background colour. */
void updateLightsOutDarkness(TObj *o)
{
    unsigned char *p;
    unsigned char r, g, b;
    unsigned char *k;
    unsigned char n;

    switch (o->b04) {
    case 0:
        p = SECTION_FADE_TABLES[GAME.selectedArea] + GAME.selectedSection * 4;
        r = *p++;
        g = p[0];
        b = p[1];
        GAME.fadeScreenControl = 1;
        GAME.fadeScreenAmount = 0;
        DISPLAY_BUFFER_0_BG_R = r;
        DISPLAY_BUFFER_0_BG_G = g;
        DISPLAY_BUFFER_0_BG_B = b;
        DISPLAY_BUFFER_1_BG_R = r;
        DISPLAY_BUFFER_1_BG_G = g;
        DISPLAY_BUFFER_1_BG_B = b;
        o->b04++;
        switch (GCD.bce57) {
        case 1: case 2: case 3:
            GAME.fadeScreenControl = 0x10;
            GAME.fadeScreenAmount = 0xc0;
            o->b04 = 5;
            break;
        }
        break;
    case 1:
        k = &GAME.fadeScreenControl;
        n = GAME.fadeScreenAmount + 8;
        *k = 2;
        GAME.fadeScreenAmount = n;
        if (n == 0) {
            *k = 0;
            o->b04++;
        }
        break;
    case 2:
        k = &GAME.fadeScreenControl;
        if (*k == 3) {
            { int m = -GAME.fadeScreenAmount;
            *k = 2;
            GAME.fadeScreenAmount = m; }
            o->b04++;
        }
        break;
    case 3:
        k = &GAME.fadeScreenControl;
        n = GAME.fadeScreenAmount - 8;
        *k = 2;
        GAME.fadeScreenAmount = n;
        if (n == 0) {
            *k = 1;
            o->b04++;
            DISPLAY_BUFFER_0_BG_R = 0;
            DISPLAY_BUFFER_0_BG_G = 0;
            DISPLAY_BUFFER_0_BG_B = 0;
            DISPLAY_BUFFER_1_BG_R = 0;
            DISPLAY_BUFFER_1_BG_G = 0;
            DISPLAY_BUFFER_1_BG_B = 0;
        }
        break;
    case 4:
        if (GAME.fadeScreenControl == 4) o->b04 = 0;
        break;
    case 5:
        k = &GAME.fadeScreenControl;
        if (*k == 3) {
            n = -GAME.fadeScreenAmount;
            *k = 2;
            GAME.fadeScreenAmount = n;
            o->b04 = 3;
        } else if (GCD.bce57 == 0xff) {
            o->b04 = 1;
        }
        break;
    }
}
