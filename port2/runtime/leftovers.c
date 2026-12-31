/* Leftovers (the port's own secret achievement, the user's idea, 2026-12-17): the graffiti plaque with the Maya "2" in
 * the Dwarf Forest (AREA01 sections 1 and 3, the layer-4 type 0x13 object at x 4110, y -399, just left of the way into
 * the Dwarf Village) can be read again, as in PrePre Vol. 9 (docs/CUT_CONTENT.md, "PrePre Vol. 9: the "2" rock can be
 * examined"): Up in front of it pops the big "?" bubble over Tomba (the pool icon 0x0D with b0c 1, which retail never
 * spawns), the plaque comes forward at twice its size, waits for a button and goes back; the achievement unlocks.
 *
 * Retail reduced the type to the draw-only updateStaticDecorModel; port/fixes.txt calls port_rock_tick for every
 * such object in its idle state (in the game loop).  The close-up is the demo's, read from its code: 10 frames toward
 * the camera (z -24 a frame, x 6 a frame: to the left, clear of Tomba and his "?" (the demo's side comes from an
 * object not identified), up 3 a frame (the demo: a tenth of a camera offset), the scale 0x1000 -> 0x2000 through
 * the drawObjectModelRotScaled path, b0a 0x13), held until a button, 10 frames back.  The demo left a copy of the plaque
 * on the cliff; here the plaque itself moves.  While it is up the pad is taken (port_rock_pad, shims/pad.c).
 *
 * The other placed plaque, the "5" of the Haunted Mansion (AREA04 sections 0 and 1, x 1080, y -675, z 940; the same
 * object type, drawn by the same function's mansion branch), is read the same way; the achievement asks for both, in
 * any order (the user, 2026-12-18): each one read is kept in the save's record (port_ach_plaque_read). */
#include <string.h>
#include "port_runtime.h"
#include "panel_addrs.h"

#define G8(a) (*(unsigned char *)PORT_M0(a))
#define PLAYER_ PV_PLAYER
/* the two plaques placed in retail (docs/CUT_CONTENT.md "Graffiti rocks"): the room, the object's place */
/* the room, the object's place, where Tomba stands to read it (x range, y within dy) */
/* and its close-up, per frame of the 10: z toward the camera, x, y (the scale goes to 2x) */
static const struct { unsigned char area, area2, sec_mask; short x, y, px0, px1, dy; signed char mz, mx, my; } PLAQUE[2] = {
    { 0x01, 0x01, 1 << 1 | 1 << 3, 4110, -399, 4093, 4112, 40, -24, -6, -3 },   /* the "2", Dwarf Forest (the demo: 4093..4112) */
    /* the "5", Haunted Mansion (the purified mansion too), on the fenced ledge right of the north side's slope: no
       path reaches it, so it is read from the foot of the slope below it (x 1005, y -658, where the way ends) */
    /* (far behind the way: brought no nearer, only twice as big, up and to the right, clear of Tomba) */
    { 0x04, 0x0C, 1 << 0 | 1 << 1, 1080, -675, 985, 1090, 60, 0, 3, -3 },
};

extern void spawnItemPickupObject(char);
extern void ObjSetAnimFromTable(void *);
extern void AnimJump(void *, int);
extern unsigned char *PLAYER_EXT;   /* (PLAYER + 0xF8) */
extern unsigned char D_8009C93F, D_8009C942, GAME_PLAYER_MODE[];
extern void port_ach_plaque_read(int k);   /* achievements.c (ach_record.inc) */

static int phase;            /* 0 idle, 1 coming forward, 2 held, 3 going back */
static int step, cur;   /* cur: the plaque being read */

static short x0, z0;
static unsigned short pad_now, pad_prev, pressed;   /* the player's buttons, taken before the game sees them;
                                                      pressed: new presses since the last tick */
static int last_tick;

/* shims/pad.c, every vblank before the pad reaches the game: remembered here; cleared while the plaque is up (and
   let go if the plaque's tick stops: the room left) */
void port_rock_pad(unsigned short *b) {
    if (phase && port_frame - last_tick > 8) phase = 0;
    pad_prev = pad_now;
    pad_now = *b;
    pressed |= pad_now & ~pad_prev;
    if (phase) *b = 0;
}

/* Work of the port's own rock on every frame. */
void port_rock_tick(char *o) {
    short *ox = (short *)(o + 0x12), *oy = (short *)(o + 0x16), *oz = (short *)(o + 0x1A);
    short *scale = (short *)(o + 0x74);
    int k = phase ? cur : -1;
    if (PORT_VERSION_JP) return;
    if (!phase)
        for (int i = 0; i < 2; i++)
            if ((G8(PV_GAME_AREA) == PLAQUE[i].area || G8(PV_GAME_AREA) == PLAQUE[i].area2) &&
                G8(PV_GAME_SECTION) < 8 && (PLAQUE[i].sec_mask >> G8(PV_GAME_SECTION) & 1) && *ox == PLAQUE[i].x &&
                *oy == PLAQUE[i].y)
                k = i;
    if (k < 0) return;   /* (only the two plaques) */
    const int ROCK_Y = PLAQUE[k].y;
    unsigned pr = pressed;
    pressed = 0;
    last_tick = port_frame;
    if (phase == 0) {
        int px = *(short *)PORT_M0(PLAYER_ + 0x12), py = *(short *)PORT_M0(PLAYER_ + 0x16);
        if (!(pr & 0x10) || (pad_now & 0xA0)) return;   /* Up, without Left / Right */
        if (px < PLAQUE[k].px0 || px > PLAQUE[k].px1 || py < ROCK_Y - PLAQUE[k].dy || py > ROCK_Y + PLAQUE[k].dy) return;
        if (!G8(PV_GVARS_LANDED) || G8(PLAYER_ + 4) != 1 || G8(PV_GAME_FADE)) return;
        {   /* Tomba reads it as a sign: retail playerStepIdle's check press at a sign (contact 4): event mode, step
               0x61 (the anim goes on, no tilt), the message-box player mode; undone as the sign's handler does */
            char *P = (char *)PORT_M0(PLAYER_);
            /* the turn to the sign: playerIdleAnimUpdate's Up at a sign (contact 4), SETANIM_IF(0x24) */
            *(unsigned short *)(PLAYER_EXT + 0x2C) = 0x24;
            if (*(unsigned short *)(PLAYER_EXT + 0x2E) != 0x24) {
                ObjSetAnimFromTable(P);
                AnimJump(P, 0);
                *(unsigned short *)(PLAYER_EXT + 0x2E) = 0x24;
            }
            P[4] = 5, P[5] = 0x61, P[6] = 0, P[7] = 0, P[1] = 1;
            *(short *)(P + 0xB2) = 0;
            P[0xDE] = P[0xDF] = 0;
            D_8009C93F = 1, D_8009C942 = 1, GAME_PLAYER_MODE[0] = 2;
        }
        spawnItemPickupObject(1);
        x0 = *ox, z0 = *oz;
        cur = k;
        phase = 1, step = 0;
        memset(o + 0x84, 0, 12);   /* (no rotation) */
        scale[0] = scale[1] = scale[2] = 0x1000;
        *(unsigned char *)(o + 0x0A) = 0x13;
        port_ach_plaque_read(k);
        return;
    }
    if (phase == 1 || phase == 3) {
        int j = phase == 1 ? ++step : 10 - ++step;
        *oz = (short)(z0 + PLAQUE[k].mz * j);
        *ox = (short)(x0 + PLAQUE[k].mx * j);
        *oy = (short)(ROCK_Y + PLAQUE[k].my * j);
        scale[0] = scale[1] = scale[2] = (short)(0x1000 + 0x199 * j + (j == 10 ? 6 : 0));
        if (step == 10) {
            step = 0;
            if (phase == 1) phase = 2;
            else {
                char *P = (char *)PORT_M0(PLAYER_);
                phase = 0, *ox = x0, *oy = ROCK_Y, *oz = z0, *(unsigned char *)(o + 0x0A) = 0x10;
                D_8009C942 = 0, D_8009C93F = 0;
                P[4] = 1, P[5] = 0, P[6] = 0;
                scale[0] = scale[1] = scale[2] = 0x1000;
            }
        }
        return;
    }
    if (pr & 0xF000) phase = 3, step = 0;   /* (a face button) */
}

/* the rewind action (runtime/rewind.c): the plaque's steps (last_tick stays: it counts port_frame, which goes on) */
void port_leftovers_rw(void) {
    port_rw_add(&phase, sizeof phase, PORT_RW_PLAIN, "leftovers");
    port_rw_add(&step, sizeof step, PORT_RW_PLAIN, "leftovers");
    port_rw_add(&cur, sizeof cur, PORT_RW_PLAIN, "leftovers");
    port_rw_add(&x0, sizeof x0, PORT_RW_PLAIN, "leftovers");
    port_rw_add(&z0, sizeof z0, PORT_RW_PLAIN, "leftovers");
}
