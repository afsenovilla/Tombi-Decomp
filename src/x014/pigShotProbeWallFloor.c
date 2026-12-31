// FUNC 80121b4c 444 X014
// MATCHING 80121b4c 444
// VERSION SLPS_01144 x14 8011EE54 444
// VERSION SCUS_94236 x14 80120E90 444
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x014 80121B4C (x014/pigShotProbeWallFloor.c): 128 -> 120.
#include "TOBJ.H"

extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern short probeSlopeWallSideAt(TObj *, short, short);
extern short probeFloorPlaneAt(TObj *, short, short);

/* Checks if the shot touches a wall or the ground. */
static __inline__ short hitWall(TObj *o, short r)
{
    short v = probeSlopeWallSideAt(o, o->h->p.whole, o->y.p.whole);
    if (v != 0) {
        if (r != v) return 0;
        return 1;
    }
    if (probeFloorPlaneAt(o, o->h->p.whole, o->y.p.whole) != 0) return 1;
    return 0;
}

/* Checks if the shot is outside the room. */
static __inline__ int offScreen(TObj *o)
{
    if (o->h->p.whole < CAMERA_SCROLL.minX - 0xa0) return 1;
    if (CAMERA_SCROLL.maxX + 0xa0 < o->h->p.whole) return 1;
    return CAMERA_SCROLL.maxY + 0x78 < o->y.p.whole;
}

/* Moves a shot in a straight line until it hits a wall or the ground or leaves the screen. */
void pigShotProbeWallFloor(TObj *o)
{
    short r;

    switch (o->step) {
    case 0:
        o->velH = 0x500;
        o->step++;
        break;
    case 1:
        r = 2;
        {
            int i = o->d38;
            int dx = (o->velH * COS_TABLE[i]) << 4 >> 16;
            int dy = (o->velH * NEG_SIN_TABLE[i]) << 4 >> 16;
            o->h->raw += dx << 8;
            o->y.raw += dy << 8;
        }
        if (((o->d38 - 0x40) & 0xff) > 0x80) r = 1;
        if (hitWall(o, r)) {
            o->active = 2;
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
        } else if (offScreen(o)) {
            o->active = 2;
            o->b04 = 3;
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"

extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern short probeSlopeWallSideAt(TObj *, short, short);
extern short probeFloorPlaneAt(TObj *, short, short);

/* Checks if the shot touches a wall or the ground. */
static __inline__ short hitWall(TObj *o, short r)
{
    short v = probeSlopeWallSideAt(o, o->h->p.whole, o->y.p.whole);
    if (v != 0) {
        if (r != v) return 0;
        return 1;
    }
    if (probeFloorPlaneAt(o, o->h->p.whole, o->y.p.whole) != 0) return 1;
    return 0;
}

/* Checks if the shot is outside the room. */
static __inline__ int offScreen(TObj *o)
{
    if (o->h->p.whole < CAMERA_SCROLL.minX - 0xa0) return 1;
    if (CAMERA_SCROLL.maxX + 0xa0 < o->h->p.whole) return 1;
    return CAMERA_SCROLL.maxY + 0x80 < o->y.p.whole;
}

/* Moves a shot in a straight line until it hits a wall or the ground or leaves the screen. */
void pigShotProbeWallFloor(TObj *o)
{
    short r;

    switch (o->step) {
    case 0:
        o->velH = 0x500;
        o->step++;
        break;
    case 1:
        r = 2;
        {
            int i = o->d38;
            int dx = (o->velH * COS_TABLE[i]) << 4 >> 16;
            int dy = (o->velH * NEG_SIN_TABLE[i]) << 4 >> 16;
            o->h->raw += dx << 8;
            o->y.raw += dy << 8;
        }
        if (((o->d38 - 0x40) & 0xff) > 0x80) r = 1;
        if (hitWall(o, r)) {
            o->active = 2;
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
        } else if (offScreen(o)) {
            o->active = 2;
            o->b04 = 3;
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
#endif
