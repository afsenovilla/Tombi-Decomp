// FUNC 80120bcc 312 X000
// MATCHING 80120bcc 312
// VERSION SLPS_01144 x00 8011FC5C 292
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern void TileCollideAt(TObj *, int, int);
extern short COLLISION_HIT_HEIGHT;
extern Fix16 *PLAYER_H;
extern Fix16 *PLAYER_D;
typedef struct G { char p[0x16]; short y; } G;
extern G PLAYER;
extern int DAT_800a60c4;

/* Moves the platform with the player on it and tilts it by the terrain. */
void func_8011FC5C(TObj *o)
{
    int s, t;
    short y;
    s = o->state;
    t = s & 0xff;
    if (t != 1) {
        if (t < 2 && t == 0) {
        o->state = s + 1;
        o->wb6 = 0x180;
        o->wb4 = 0;
        o->velH = 0;
        }
    } else {
        o->velX = (short)*(unsigned short *)&o->wb6 >> 1;
        o->h->raw = o->h->raw + o->wb6 * 0x100;
        y = o->y.p.whole;
        o->y.p.whole = y + 2;
        TileCollideAt(o, o->h->p.whole, (short)(y + 0x12));
        o->d84 = (-(int)COLLISION_HIT_HEIGHT << 6) & 0xfff;
        PLAYER_H->p.whole = o->h->p.whole;
        PLAYER.y = o->y.p.whole - 8;
        PLAYER_D->p.whole = o->d->p.whole;
    
    }
    o->velH = o->velH - o->velX;
}
#else
#include "TOBJ.H"
extern void TileCollideAt(TObj *, int, int);
extern short COLLISION_HIT_HEIGHT;
extern Fix16 *PLAYER_H;
extern Fix16 *PLAYER_D;
typedef struct G { char p[0x16]; short y; } G;
extern G PLAYER;
extern int DAT_800a60c4;

/* Moves the platform with the player on it and tilts it by the terrain. */
void l4Type1BProbe(TObj *o)
{
    int s, t;
    short y;
    s = o->state;
    t = s & 0xff;
    if (t != 1) {
        if (t < 2 && t == 0) {
        o->state = s + 1;
        o->wb6 = 0x180;
        o->wb4 = 0;
        o->velH = 0;
        }
    } else {
        o->velX = (short)*(unsigned short *)&o->wb6 >> 1;
        o->h->raw = o->h->raw + o->wb6 * 0x100;
        y = o->y.p.whole;
        o->y.p.whole = y + 2;
        TileCollideAt(o, o->h->p.whole, (short)(y + 0x12));
        o->d84 = (-(int)COLLISION_HIT_HEIGHT << 6) & 0xfff;
        PLAYER_H->p.whole = o->h->p.whole;
        PLAYER.y = o->y.p.whole - 8;
        PLAYER_D->p.whole = o->d->p.whole;
        DAT_800a60c4 = o->d84 >> 4;
    
    }
    o->velH = o->velH - o->velX;
}
#endif
