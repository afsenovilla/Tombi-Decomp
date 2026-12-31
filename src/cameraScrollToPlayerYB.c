// FUNC 800285ec 360 MAIN0
// MATCHING 800285ec 360
// VERSION SLPS_01144 slps01144 800293FC 360
#if defined(VERSION_SLPS_01144)
typedef struct { char p[0x30]; short y; } TObj;
extern unsigned char DAT_800a60d6;
extern int DAT_800a606c;
extern unsigned short VIEW_CAMERA_Y;
extern short F2;
extern struct { short v; } F2s;
extern unsigned short PLAYER_Y_WHOLE;
extern short E[];
extern short VIEW_CAMERA_ROT_Y;

/* Works out the distance between the camera and the player. */
static __inline__ int calc(void)
{
    int t;
    if (DAT_800a60d6 == 3) {
        t = VIEW_CAMERA_Y - 0x14;
        return t - DAT_800a606c;
    }
    return VIEW_CAMERA_Y - PLAYER_Y_WHOLE;
}

/* Moves the view the other way while the player looks around, within the room's limits (the counterpart of
 * cameraScrollToPlayerYA). */
void func_800293FC_slps01144(TObj *o)
{
    char pad;
    short n;
    int s;
    int r;
    r = calc();
    s = r;
    r = 0;
    n = s;
    n += E[0];
    if (n != -0x50) {
        if (n > -0x50) {
            if (n >= -0x33) {
                F2 -= 2;
                if (F2 < *(short *)((char *)o + 0x30)) F2 = *(short *)((char *)o + 0x30);
                else s -= 2;
            } else {
                E[0] -= 2;
            }
            if ((short)s + E[0] < -0x50)
                E[0] = -0x50 - s;
        } else {
            E[0] += 2;
            if ((short)s + E[0] > -0x50)
                E[0] = -0x50 - s;
        }
    }
    if (F2 + VIEW_CAMERA_ROT_Y < o->y)
        VIEW_CAMERA_ROT_Y = o->y - F2;
}
#else
typedef struct { char p[0x30]; short y; } TObj;
extern unsigned char DAT_800a60d6;
extern int DAT_800a606c;
extern unsigned short VIEW_CAMERA_Y;
extern short F2;
extern struct { short v; } F2s;
extern unsigned short PLAYER_Y_WHOLE;
extern short E[];
extern short VIEW_CAMERA_ROT_Y;

/* Works out the distance between the camera and the player. */
static __inline__ int calc(void)
{
    int t;
    if (DAT_800a60d6 == 3) {
        t = VIEW_CAMERA_Y - 0x14;
        return t - DAT_800a606c;
    }
    return VIEW_CAMERA_Y - PLAYER_Y_WHOLE;
}

/* Moves the view the other way while the player looks around, within the room's limits (the counterpart of
 * cameraScrollToPlayerYA). */
void cameraScrollToPlayerYB(TObj *o)
{
    char pad;
    short n;
    int s;
    int r;
    r = calc();
    s = r;
    r = 0;
    n = s;
    n += E[0];
    if (n != -0x50) {
        if (n > -0x50) {
            if (n >= -0x33) {
                F2 -= 2;
                if (F2 < *(short *)((char *)o + 0x30)) F2 = *(short *)((char *)o + 0x30);
                else s -= 2;
            } else {
                E[0] -= 2;
            }
            if ((short)s + E[0] < -0x50)
                E[0] = -0x50 - s;
        } else {
            E[0] += 2;
            if ((short)s + E[0] > -0x50)
                E[0] = -0x50 - s;
        }
    }
    if (F2 + VIEW_CAMERA_ROT_Y < o->y)
        VIEW_CAMERA_ROT_Y = o->y - F2;
}
#endif
