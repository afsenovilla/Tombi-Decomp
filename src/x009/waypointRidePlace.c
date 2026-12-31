// FUNC 80119e4c 272 X009
// MATCHING 80119e4c 272
#include "player.h"
#include "TOBJ.H"
typedef struct { short x, y, z, pad; } P3;
extern P3 WAYPOINT_RIDE_PATH[];
extern int rsin(int);
extern int rcos(int);

#define DBC (*(int *)&o->wbc)

/* Places the ride and the player at the current point of the path. */
void waypointRidePlace(TObj *o)
{
    o->d38 = rsin(o->wb8) * DBC >> 20;
    o->d30 = rcos(o->wb8) * DBC >> 20;
    o->d34 = rsin(o->wba) * DBC >> 20;
    o->a.p.whole = WAYPOINT_RIDE_PATH[o->wb4].x + o->d30;
    o->y.p.whole = WAYPOINT_RIDE_PATH[o->wb4].y + (short)(o->d34 - 8);
    o->b.p.whole = WAYPOINT_RIDE_PATH[o->wb4].z + o->d38;
    ((short*)&PLAYER.obj.a.p.whole)[0] = o->a.p.whole;
    ((short*)&PLAYER.obj.y.p.whole)[0] = o->y.p.whole;
    PLAYER.obj.b.p.whole = o->b.p.whole;
}
