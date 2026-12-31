// FUNC 8002795c 792 MAIN0
// MATCHING 8002795c 792
// VERSION SLPS_01144 slps01144 8002876C 792
// VERSION BETA_980203 beta980203 80029CB4 792
// VERSION SCUS_94236 scus94236 8002A480 792
#if defined(VERSION_SLPS_01144)
typedef struct O { char p0[0x18]; int b; char p1[0x30-0x1c]; short h30; short h32; char p2[0x3d-0x34];
  unsigned char b3d; unsigned char b3e; char p3[0x44-0x3f]; unsigned short h44; } O;
typedef struct G { char p0[0x14]; int d14; char p1[0x9c-0x18]; unsigned char f9c; char p2; unsigned char f9e;
  char p3[0xa9-0x9f]; unsigned char fa9; } G;
extern G PLAYER;
extern signed char GAME_PLAYER_MODE;
extern int VIEW_CAMERA_Y_FIX;
extern int PLAYER_Y_FIX;
extern int F0a[], F0b[];
extern short VIEW_CAMERA_Y;

/* Follows the player vertically with a dead zone and a speed that ramps up, stopping at the section's
 * lower limit. */
void cameraFollowPlayerY(O *o)
{
    G *g;
    unsigned char flag;
    int v;
    int k;
    int m;   /* 0x340000 as an early local: sched2 leaves its lui last, reorg puts it in the bgez slot instead of flag=0 */

    g = &PLAYER;
    if (GAME_PLAYER_MODE >= 3)
        return;
    flag = 0;
    k = 0x400000;
    m = 0x340000;
    v = PLAYER_Y_FIX - 0x780000;
    v -= VIEW_CAMERA_Y_FIX;
    v += k;
    if (v < 0) {
        v += m;
        if (v >= 0) {
            o->b = 0;
            o->b3d = 1;
            o->b3e = 0;
            return;
        }
        flag = 1;
    }
    if (!flag) {
        if (o->b3e) {
            switch (g->f9e) {
            case 4:
                if (g->fa9)
                    goto clampA;
                goto clr;
            case 0:
            case 7:
            case 8:
            case 9:
            clampA:
                F0a[0] = g->d14 + k - 0x780000;
                if (VIEW_CAMERA_Y > o->h32) {
                    F0b[0] = o->h32 << 16;
                    o->b = 0;
                    o->h44 |= 8;
                }
                return;
            default:
            clr:
                o->b3e = 0;
                break;
            }
        }
        if (v > 0x10000) {
            if (v < o->b) {
                if (v < 0x40000)
                    o->b = v;
                else {
                    o->b = 0x40000;
                    o->b3e = 1;
                }
            } else {
                if (o->b < 0)
                    o->b = 0;
                o->b += 0x8000;
            }
            F0a[0] += o->b;
            if (VIEW_CAMERA_Y > o->h32) {
                F0b[0] = o->h32 << 16;
                o->b = 0;
                o->h44 |= 8;
            }
            return;
        }
        F0a[0] = g->d14 + k - 0x780000;
        if (VIEW_CAMERA_Y > o->h32) {
            F0b[0] = o->h32 << 16;
            o->b = 0;
            o->h44 |= 8;
        }
        return;
    }
    if (g->f9c == 0) {
        if (v < -0x40000) {
            if (o->b < v) {
                if (v > -0x40000)
                    goto set;
                o->b = -0x40000;
            } else {
                if (o->b > 0)
                    o->b = 0;
                o->b -= 0x4000;
            }
        } else
            goto set;
    } else {
        if (v >= -0x400000)
            return;
        v += 0x400000;
        if (v > -0x40000) {
        set:
            o->b = v;
        } else
            o->b = -0x40000;
    }
    F0a[0] += o->b;
    if (VIEW_CAMERA_Y < o->h30) {
        F0b[0] = o->h30 << 16;
        o->b = 0;
        o->h44 |= 4;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 8002795C (cameraFollowPlayerY.c): SLPS_01144 branch of src/cameraFollowPlayerY.c [-O2 -G0] (tools/demo_sweep.py)
typedef struct O { char p0[0x18]; int b; char p1[0x30-0x1c]; short h30; short h32; char p2[0x3d-0x34];
  unsigned char b3d; unsigned char b3e; char p3[0x44-0x3f]; unsigned short h44; } O;
typedef struct G { char p0[0x14]; int d14; char p1[0x9c-0x18]; unsigned char f9c; char p2; unsigned char f9e;
  char p3[0xa9-0x9f]; unsigned char fa9; } G;
extern G PLAYER;
extern signed char GAME_PLAYER_MODE;
extern int VIEW_CAMERA_Y_FIX;
extern int PLAYER_Y_FIX;
extern int F0a[], F0b[];
extern short VIEW_CAMERA_Y;

/* Follows the player vertically with a dead zone and a speed that ramps up, stopping at the section's
 * lower limit. */
void cameraFollowPlayerY(O *o)
{
    G *g;
    unsigned char flag;
    int v;
    int k;
    int m;   /* 0x340000 as an early local: sched2 leaves its lui last, reorg puts it in the bgez slot instead of flag=0 */

    g = &PLAYER;
    if (GAME_PLAYER_MODE >= 3)
        return;
    flag = 0;
    k = 0x400000;
    m = 0x340000;
    v = PLAYER_Y_FIX - 0x780000;
    v -= VIEW_CAMERA_Y_FIX;
    v += k;
    if (v < 0) {
        v += m;
        if (v >= 0) {
            o->b = 0;
            o->b3d = 1;
            o->b3e = 0;
            return;
        }
        flag = 1;
    }
    if (!flag) {
        if (o->b3e) {
            switch (g->f9e) {
            case 4:
                if (g->fa9)
                    goto clampA;
                goto clr;
            case 0:
            case 7:
            case 8:
            case 9:
            clampA:
                F0a[0] = g->d14 + k - 0x780000;
                if (VIEW_CAMERA_Y > o->h32) {
                    F0b[0] = o->h32 << 16;
                    o->b = 0;
                    o->h44 |= 8;
                }
                return;
            default:
            clr:
                o->b3e = 0;
                break;
            }
        }
        if (v > 0x10000) {
            if (v < o->b) {
                if (v < 0x40000)
                    o->b = v;
                else {
                    o->b = 0x40000;
                    o->b3e = 1;
                }
            } else {
                if (o->b < 0)
                    o->b = 0;
                o->b += 0x8000;
            }
            F0a[0] += o->b;
            if (VIEW_CAMERA_Y > o->h32) {
                F0b[0] = o->h32 << 16;
                o->b = 0;
                o->h44 |= 8;
            }
            return;
        }
        F0a[0] = g->d14 + k - 0x780000;
        if (VIEW_CAMERA_Y > o->h32) {
            F0b[0] = o->h32 << 16;
            o->b = 0;
            o->h44 |= 8;
        }
        return;
    }
    if (g->f9c == 0) {
        if (v < -0x40000) {
            if (o->b < v) {
                if (v > -0x40000)
                    goto set;
                o->b = -0x40000;
            } else {
                if (o->b > 0)
                    o->b = 0;
                o->b -= 0x4000;
            }
        } else
            goto set;
    } else {
        if (v >= -0x400000)
            return;
        v += 0x400000;
        if (v > -0x40000) {
        set:
            o->b = v;
        } else
            o->b = -0x40000;
    }
    F0a[0] += o->b;
    if (VIEW_CAMERA_Y < o->h30) {
        F0b[0] = o->h30 << 16;
        o->b = 0;
        o->h44 |= 4;
    }
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL main0 8002795C (cameraFollowPlayerY.c): SLPS_01144 branch of src/cameraFollowPlayerY.c [-O2 -G0] (tools/demo_sweep.py)
typedef struct O { char p0[0x18]; int b; char p1[0x30-0x1c]; short h30; short h32; char p2[0x3d-0x34];
  unsigned char b3d; unsigned char b3e; char p3[0x44-0x3f]; unsigned short h44; } O;
typedef struct G { char p0[0x14]; int d14; char p1[0x9c-0x18]; unsigned char f9c; char p2; unsigned char f9e;
  char p3[0xa9-0x9f]; unsigned char fa9; } G;
extern G PLAYER;
extern signed char GAME_PLAYER_MODE;
extern int VIEW_CAMERA_Y_FIX;
extern int PLAYER_Y_FIX;
extern int F0a[], F0b[];
extern short VIEW_CAMERA_Y;

/* Follows the player vertically with a dead zone and a speed that ramps up, stopping at the section's
 * lower limit. */
void cameraFollowPlayerY(O *o)
{
    G *g;
    unsigned char flag;
    int v;
    int k;
    int m;   /* 0x340000 as an early local: sched2 leaves its lui last, reorg puts it in the bgez slot instead of flag=0 */

    g = &PLAYER;
    if (GAME_PLAYER_MODE >= 3)
        return;
    flag = 0;
    k = 0x400000;
    m = 0x340000;
    v = PLAYER_Y_FIX - 0x780000;
    v -= VIEW_CAMERA_Y_FIX;
    v += k;
    if (v < 0) {
        v += m;
        if (v >= 0) {
            o->b = 0;
            o->b3d = 1;
            o->b3e = 0;
            return;
        }
        flag = 1;
    }
    if (!flag) {
        if (o->b3e) {
            switch (g->f9e) {
            case 4:
                if (g->fa9)
                    goto clampA;
                goto clr;
            case 0:
            case 7:
            case 8:
            case 9:
            clampA:
                F0a[0] = g->d14 + k - 0x780000;
                if (VIEW_CAMERA_Y > o->h32) {
                    F0b[0] = o->h32 << 16;
                    o->b = 0;
                    o->h44 |= 8;
                }
                return;
            default:
            clr:
                o->b3e = 0;
                break;
            }
        }
        if (v > 0x10000) {
            if (v < o->b) {
                if (v < 0x40000)
                    o->b = v;
                else {
                    o->b = 0x40000;
                    o->b3e = 1;
                }
            } else {
                if (o->b < 0)
                    o->b = 0;
                o->b += 0x8000;
            }
            F0a[0] += o->b;
            if (VIEW_CAMERA_Y > o->h32) {
                F0b[0] = o->h32 << 16;
                o->b = 0;
                o->h44 |= 8;
            }
            return;
        }
        F0a[0] = g->d14 + k - 0x780000;
        if (VIEW_CAMERA_Y > o->h32) {
            F0b[0] = o->h32 << 16;
            o->b = 0;
            o->h44 |= 8;
        }
        return;
    }
    if (g->f9c == 0) {
        if (v < -0x40000) {
            if (o->b < v) {
                if (v > -0x40000)
                    goto set;
                o->b = -0x40000;
            } else {
                if (o->b > 0)
                    o->b = 0;
                o->b -= 0x4000;
            }
        } else
            goto set;
    } else {
        if (v >= -0x400000)
            return;
        v += 0x400000;
        if (v > -0x40000) {
        set:
            o->b = v;
        } else
            o->b = -0x40000;
    }
    F0a[0] += o->b;
    if (VIEW_CAMERA_Y < o->h30) {
        F0b[0] = o->h30 << 16;
        o->b = 0;
        o->h44 |= 4;
    }
}
#else
typedef struct O { char p0[0x18]; int b; char p1[0x30-0x1c]; short h30; short h32; char p2[0x3d-0x34];
  unsigned char b3d; unsigned char b3e; char p3[0x44-0x3f]; unsigned short h44; } O;
typedef struct G { char p0[0x14]; int d14; char p1[0x9c-0x18]; unsigned char f9c; char p2; unsigned char f9e;
  char p3[0xa9-0x9f]; unsigned char fa9; } G;
extern G PLAYER;
extern signed char GAME_PLAYER_MODE;
extern int VIEW_CAMERA_Y_FIX;
extern int PLAYER_Y_FIX;
extern int F0a[], F0b[];
extern short VIEW_CAMERA_Y;

/* Follows the player vertically with a dead zone and a speed that ramps up, stopping at the section's
 * lower limit. */
void cameraFollowPlayerY(O *o)
{
    G *g;
    unsigned char flag;
    int v;
    int k;
    int m;   /* 0x340000 as an early local: sched2 leaves its lui last, reorg puts it in the bgez slot instead of flag=0 */

    g = &PLAYER;
    if (GAME_PLAYER_MODE >= 3)
        return;
    flag = 0;
    k = 0x400000;
    m = 0x340000;
    v = PLAYER_Y_FIX - 0x800000;
    v -= VIEW_CAMERA_Y_FIX;
    v += k;
    if (v < 0) {
        v += m;
        if (v >= 0) {
            o->b = 0;
            o->b3d = 1;
            o->b3e = 0;
            return;
        }
        flag = 1;
    }
    if (!flag) {
        if (o->b3e) {
            switch (g->f9e) {
            case 4:
                if (g->fa9)
                    goto clampA;
                goto clr;
            case 0:
            case 7:
            case 8:
            case 9:
            clampA:
                F0a[0] = g->d14 + k - 0x800000;
                if (VIEW_CAMERA_Y > o->h32) {
                    F0b[0] = o->h32 << 16;
                    o->b = 0;
                    o->h44 |= 8;
                }
                return;
            default:
            clr:
                o->b3e = 0;
                break;
            }
        }
        if (v > 0x10000) {
            if (v < o->b) {
                if (v < 0x40000)
                    o->b = v;
                else {
                    o->b = 0x40000;
                    o->b3e = 1;
                }
            } else {
                if (o->b < 0)
                    o->b = 0;
                o->b += 0x8000;
            }
            F0a[0] += o->b;
            if (VIEW_CAMERA_Y > o->h32) {
                F0b[0] = o->h32 << 16;
                o->b = 0;
                o->h44 |= 8;
            }
            return;
        }
        F0a[0] = g->d14 + k - 0x800000;
        if (VIEW_CAMERA_Y > o->h32) {
            F0b[0] = o->h32 << 16;
            o->b = 0;
            o->h44 |= 8;
        }
        return;
    }
    if (g->f9c == 0) {
        if (v < -0x40000) {
            if (o->b < v) {
                if (v > -0x40000)
                    goto set;
                o->b = -0x40000;
            } else {
                if (o->b > 0)
                    o->b = 0;
                o->b -= 0x4000;
            }
        } else
            goto set;
    } else {
        if (v >= -0x400000)
            return;
        v += 0x400000;
        if (v > -0x40000) {
        set:
            o->b = v;
        } else
            o->b = -0x40000;
    }
    F0a[0] += o->b;
    if (VIEW_CAMERA_Y < o->h30) {
        F0b[0] = o->h30 << 16;
        o->b = 0;
        o->h44 |= 4;
    }
}
#endif
