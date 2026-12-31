// FUNC 800f6c34 332 X000
// MATCHING 800f6c34 332
// VERSION SLPM_80165 x00 800F32E0 284
// VERSION SLPS_01144 x00 800F6684 328
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800F6C34 (playerSwingHandlePad.c): d-pad bits 0x1000-0x8000 (PAL 0x10-0x80). fixed pad bit 0x40; letting go keeps the timer and spin.
#include "TOBJ.H"
extern unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_B;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned char *PLAYER_EXT;
extern unsigned char *GRABBED_OBJECT;

/* Pad of the player who hangs from an object: jump or Up to climb, Down to drop. */
void playerSwingHandlePad(TObj *o)
{
    int a;
    short s;
    int s1;
    unsigned short u;
    Fix16 *h;
    if (PAD_PRESSED[0] & 0x40) {
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x1000) {
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x4000) {
        PLAYER_EXT[9] = 0;
        *(unsigned char *)&o->wac = 1;
        u = o->animFrame;
        h = o->h;
        o->b9e = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d30 = 0;
        o->d34 = 0;
        o->velX = 0;
        o->velY = 0;
        s1 = h->p.whole;
        if (u & 1)
            s = s1 + 0xe;
        else
            s = s1 - 0xe;
        h->p.whole = s;
        o->step = 2;
        o->state = 3;
        o->d8c = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
}
#elif defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_B;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned char *PLAYER_EXT;
extern unsigned char *GRABBED_OBJECT;

/* Pad of the player who hangs from an object: jump or Up to climb, Down to drop. */
void func_800F6684(TObj *o)
{
    int a;
    short s;
    int s1;
    unsigned short u;
    Fix16 *h;
    if (PAD_PRESSED[0] & BUTTON_MASK_B) {
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x1000) {
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x4000) {
        PLAYER_EXT[9] = 0;
        *(unsigned char *)&o->wac = 1;
        u = o->animFrame;
        h = o->h;
        o->b9e = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d30 = 0;
        o->d34 = 0;
        o->velX = 0;
        o->velY = 0;
        s1 = h->p.whole;
        if (u & 1)
            s = s1 + 0xe;
        else
            s = s1 - 0xe;
        h->p.whole = s;
        a = 0x10;
        o->timer = 10;
        o->d84 = 0;
        if (o->animFrame & 1)
            a = 0xf0;
        o->step = 2;
        o->state = 3;
        o->d88 = a;
        o->d8c = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
}
#else
#include "TOBJ.H"
extern unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_B;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned char *PLAYER_EXT;
extern unsigned char *GRABBED_OBJECT;

/* Pad of the player who hangs from an object: jump or Up to climb, Down to drop. */
void playerSwingHandlePad(TObj *o)
{
    int a;
    short s;
    int s1;
    unsigned short u;
    Fix16 *h;
    if (PAD_PRESSED[0] & BUTTON_MASK_B) {
        GAME_PLAYER_MODE = 0;
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x10) {
        PLAYER_EXT[9] = 0;
        o->step = 0xb;
        o->state = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
    if (PAD_PRESSED[0] & 0x40) {
        PLAYER_EXT[9] = 0;
        *(unsigned char *)&o->wac = 1;
        u = o->animFrame;
        h = o->h;
        o->b9e = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d30 = 0;
        o->d34 = 0;
        o->velX = 0;
        o->velY = 0;
        s1 = h->p.whole;
        if (u & 1)
            s = s1 + 0xe;
        else
            s = s1 - 0xe;
        h->p.whole = s;
        a = 0x10;
        o->timer = 10;
        o->d84 = 0;
        if (o->animFrame & 1)
            a = 0xf0;
        o->step = 2;
        o->state = 3;
        o->d88 = a;
        o->d8c = 0;
        GRABBED_OBJECT[0x69] = 0;
    }
}
#endif
