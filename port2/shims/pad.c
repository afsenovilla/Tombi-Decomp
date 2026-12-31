/* libpad replacement.  The game's pad driver (PadInitDirect, the _pad* SIO state machine, ...) talks to the
 * controller port registers; port/tools/gen_port.py leaves those files out (GAME_SKIP) and this file provides
 * the Psy-Q API on top of host input.  Each vblank fills the receive buffers the game registered with
 * PadInitDirect exactly like the driver does: [0] = 0 (ok), [1] = 0x41 (digital pad), [2..3] = buttons,
 * active low.  The game reads them in readPadPort / updatePadInput.  Carried over from port/shims/pad.c.
 *
 * --dualshock (launcher: "Mando DualShock (analógico)"): the pad reports itself as a DualShock in analog mode (id 0x73)
 * with the left stick in bytes 6 / 7, as the real driver fills them.  Tombi! supports it natively: readPadPort keeps
 * the stick for type 7, playerDecodePadInput turns it into three walking speeds (dead zone 0x50..0xAF, then 0x30 / 0x10
 * steps), setVelXFromPadLR / playerUpdateSpeedFromPad scale the speed by it, and menus see the d-pad bits the driver
 * derives at the stick's ends.  As on the real pad in analog mode the game ignores the d-pad bits where it reads the
 * stick (playerDecodePadInput rebuilds them from the axes), so a held d-pad direction is sent as the stick at that end.
 * The game's vibration (startPadVibration / updatePadVibration: PadSetAct with the small motor on/off in byte 0 and the
 * big motor's level in byte 1, when the player is hurt, grabbed, bitten...) goes to the host controller's rumble
 * (port_window_rumble: SDL_GameControllerRumble on the PC, the controller's or the phone's vibrator on Android). */
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
static u8 *rx_buf[2];
static int started;
u16 port_pad_buttons[2];       /* active high, PSX bit order: 0 Select,3 Start,4 Up,5 Right,6 Down,7 Left,
                                  8 L2,9 R2,10 L1,11 R1,12 Triangle,13 Circle,14 Cross,15 Square */
int port_autostart;            /* headless test input: tap Start (and Cross) every autostart frames */
int port_dualshock;            /* --dualshock: analog pad (0x73) with the host's left stick, and vibration */
int port_pad_lx = 0x80, port_pad_ly = 0x80;   /* the host's left stick, 0..255 (0x80 centre; set by runtime/sdl.c) */
static const u8 *act_data;     /* PadSetAct: the game's actuator bytes (read every vblank, as the driver does) */
static int act_sent = -1;
void port_window_rumble(int small, int big);

/* --pad-script "FRAME:BUTTONS[:LEN[xCOUNT/PERIOD]],...": hold BUTTONS (names joined by '+': start select up down
   left right cross circle square triangle l1 r1 l2 r2, the port's actions zoom turbo rewind, or a hex mask) from vblank
   FRAME for LEN vblanks (default 4); with xCOUNT/PERIOD the press repeats COUNT times, every PERIOD vblanks. */
#define MAX_SCRIPT 64
static struct {
    int frame, len, count, period;
    unsigned mask;   /* PS1 bits, the actions over bit 16 (as runtime/sdl.c's A_*) */
} script[MAX_SCRIPT];
static int n_script;
/* before the command line is parsed again (--load) */
void port_pad_script_reset(void) {
    n_script = 0;
    port_autostart = 0;
}
static const struct {
    const char *n;
    unsigned m;
} pad_names[] = {
    {"select", 0x0001}, {"start", 0x0008}, {"up", 0x0010}, {"right", 0x0020}, {"down", 0x0040}, {"left", 0x0080},
    {"l2", 0x0100}, {"r2", 0x0200}, {"l1", 0x0400}, {"r1", 0x0800}, {"triangle", 0x1000}, {"circle", 0x2000},
    {"cross", 0x4000}, {"square", 0x8000}, {"zoom", 0x10000}, {"turbo", 0x20000}, {"rewind", 0x40000}, {0, 0}};
/* reads a decimal or hex number at *p and moves *p past it */
static int num(const char **p, int base) {
    int value = 0;
    for (;;) {
        char c = **p;
        int digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (base == 16 && (c | 32) >= 'a' && (c | 32) <= 'f') digit = (c | 32) - 'a' + 10;
        else return value;
        value = value * base + digit;
        (*p)++;
    }
}
/* the port's own actions (docs/PORT.md "Port actions"), bound in the launchers like the PS1 buttons (L2 / R2 by
   default: the game reads neither).  bit 0 zoom: a press toggles the zoom out (shims/gpu.c port_zoom_user_off; the
   launcher's level, or 4 = 64 rows when its option is off: main.c --zoom-start off); bit 1 turbo: fast forward while
   held (shims/psyq.c port_turbo); bit 2 rewind: back in time while held (runtime/rewind.c) */
int port_turbo;
/* Runs the port's own button actions, such as the camera zoom and fast forward. */
static void port_actions_step(unsigned a) {
    static unsigned held;
    extern int port_zoom_on, port_zoom_user_off;
    if ((a & 1) && !(held & 1)) {
        if (port_zoom_on) {
            port_zoom_user_off = !port_zoom_user_off;
            port_printf("[port2] frame %d: zoom out %s (action)\n", port_frame, port_zoom_user_off ? "off" : "on");
        } else
            port_printf("[port2] frame %d: zoom action: no --zoom-out\n", port_frame);
    }
    if ((a & 2) != (held & 2)) port_printf("[port2] frame %d: turbo %s\n", port_frame, a & 2 ? "on" : "off");
    port_turbo = (a & 2) != 0;
    port_rewind_held = (a & 4) != 0;
    held = a;
}
/* Reads the button presses given on the command line. */
void port_pad_script(const char *s) {
    while (*s && n_script < MAX_SCRIPT) {
        int start_frame = num(&s, 10),
            len = 4;
        unsigned buttons = 0;
        if (*s == ':') s++;
        while (*s && *s != ':' && *s != ',') {
            if (s[0] == '0' && s[1] == 'x') {
                s += 2;
                buttons |= num(&s, 16);
            } else {
                int k, hit = 0;
                for (k = 0; pad_names[k].n; k++) {
                    const char *name = pad_names[k].n,
                               *cursor = s;
                    while (*name && *name == (*cursor | 32)) {
                        name++;
                        cursor++;
                    }
                    if (!*name && (*cursor == '+' || *cursor == ':' || *cursor == ',' || !*cursor)) {
                        buttons |= pad_names[k].m;
                        s = cursor;
                        hit = 1;
                        break;
                    }
                }
                if (!hit) port_fatal("--pad-script: unknown button at \"%s\"", s);
            }
            if (*s == '+') s++;
        }
        int count = 1, period = 0;
        if (*s == ':') {
            s++;
            len = num(&s, 10);
        }
        if (*s == 'x') {
            s++;
            count = num(&s, 10);
            if (*s == '/') {
                s++;
                period = num(&s, 10);
            }
        }
        if (*s && *s != ',') port_fatal("--pad-script: bad entry at \"%s\"", s);
        if (*s == ',') s++;
        script[n_script].frame = start_frame;
        script[n_script].len = len;
        script[n_script].mask = buttons;
        script[n_script].count = count;
        script[n_script].period = period > 0 ? period : (len > 0 ? len : 1);
        n_script++;
    }
}

/* Gives the game the state of the controllers for this frame. */
void port_pad_vblank(void) {
    unsigned actions = 0;
    if (n_script) {
        unsigned held_mask = 0;
        for (int i = 0; i < n_script; i++) {
            int elapsed = port_frame - script[i].frame;
            /* inside one of the entry's COUNT presses, each LEN vblanks long, every PERIOD */
            if (elapsed >= 0 && elapsed / script[i].period < script[i].count
                && elapsed % script[i].period < script[i].len) held_mask |= script[i].mask;
        }
        port_pad_buttons[0] = (u16)held_mask;
        actions = held_mask >> 16;
    }
    {   /* --window: the keyboard / game controller state (merged with a script, if any) */
        u16 host;
        if (port_window_poll_pad(&host)) {
            if (n_script) port_pad_buttons[0] |= host;
            else port_pad_buttons[0] = host;
            actions |= port_window_poll_actions();
        }
    }
    port_actions_step(actions);
    if (port_autostart && port_frame % port_autostart < 4)
        port_pad_buttons[0] = (port_frame / port_autostart) & 1 ? 0x4000 : 0x0008;
    else if (port_autostart)
        port_pad_buttons[0] = 0;
    {
        extern int port_debug_menu;
        extern void port_debug_pad(u16 *);
        if (port_debug_menu) port_debug_pad(&port_pad_buttons[0]);
    }
    {   /* the achievements screen (runtime/ach_menu.c) takes the pad while it is open */
        extern void port_am_pad(unsigned short *);
        port_am_pad(&port_pad_buttons[0]);
    }
    {   /* the "2" plaque's close-up (runtime/leftovers.c) takes it while the plaque is up */
        extern void port_rock_pad(unsigned short *);
        port_rock_pad(&port_pad_buttons[0]);
    }
    if (!started) return;
    for (int i = 0; i < 2; i++) {
        if (!rx_buf[i]) continue;
        /* port 2: nothing connected */
        if (i == 1) {
            rx_buf[i][0] = 0xFF;
            continue;
        }
        u16 bits = (u16)~port_pad_buttons[i];
        rx_buf[i][0] = 0;
        rx_buf[i][1] = 0x41;
        rx_buf[i][2] = bits & 0xFF;
        rx_buf[i][3] = bits >> 8;
        if (port_dualshock) {
            int lx = port_pad_lx,
                ly = port_pad_ly,
                held_mask = port_pad_buttons[i];
            /* the d-pad: the stick at that end */
            if (held_mask & 0x80) lx = 0x00;
            else if (held_mask & 0x20) lx = 0xFF;
            if (held_mask & 0x10) ly = 0x00;
            else if (held_mask & 0x40) ly = 0xFF;
            rx_buf[i][1] = 0x73;
            rx_buf[i][4] = 0x80;
            rx_buf[i][5] = 0x80;
            rx_buf[i][6] = (u8)lx;
            rx_buf[i][7] = (u8)ly;
        }
    }
    if (port_dualshock && act_data) {
        int rumble = (act_data[0] ? 0x100 : 0) | act_data[1];
        if (rumble != act_sent) {
            act_sent = rumble;
            port_window_rumble(act_data[0] != 0, act_data[1]);
        }
    }
}

/* The JP game (SLPS-01144) drives the pads with the older libetc (PadInit / PadRead over the BIOS InitPAD buffers), not
   libpad: its vblank handler reads PadRead(1) (port/fixes.txt, @version jp).  PadRead's word is pad 1 in the low half,
   pad 2 in the high half, each the two BIOS bytes big-endian and inverted (pressed = 1): select 0x0100, start 0x0800,
   up/right/down/left 0x1000..0x8000, L2 R2 L1 R1 0x01..0x08, triangle circle cross square 0x10..0x80. */
int port_pad_read_libetc(void) {
    u16 b = port_pad_buttons[0];
    return ((b & 0xFF) << 8) | (b >> 8);
}
/* Psy-Q libpad: sets the memory for the state of the controllers. */
void PadInitDirect(u8 *a, u8 *b) {
    if (port_verbose) port_printf("[port] PadInitDirect(%p, %p) frame %d\n", a, b, port_frame);
    rx_buf[0] = a;
    rx_buf[1] = b;
    if (a) a[0] = 0xFF;
    if (b) b[0] = 0xFF;
}
/* Psy-Q libpad: starts reading the controllers. */
void PadStartCom(void) {
    if (port_verbose) port_printf("[port] PadStartCom frame %d\n", port_frame);
    started = 1;
}
/* Psy-Q libpad: stops reading the controllers. */
void PadStopCom(void) {
    if (port_verbose) port_printf("[port] PadStopCom frame %d\n", port_frame);
    started = 0;
}
/* Psy-Q libpad: internal. Not needed here. */
int PadChkVsync(void) { return 0; }
int PadGetState(int port) { return port == 0 ? 6 /* PadStateStable */ : 0 /* PadStateDiscon */; }
/* Psy-Q libpad: tells the kind of controller. */
int PadInfoMode(int port, int term, int offs) {
    if (port_verbose > 1 && port == 0 && rx_buf[0])
        port_printf("[pad] frame %d: game reads %04x\n", port_frame, (~(rx_buf[0][2] | rx_buf[0][3] << 8)) & 0xFFFF);
    if (port_dualshock && port == 0) {
        if (term == 1) return 7;   /* InfoModeCurID: analog (DualShock) */
        if (term == 2) return 0x73; /* InfoModeCurExID: a DualShock (setAnalogPadMode asks it) */
        return 0;
    }
    if (term == 1) return 4;      /* InfoModeCurID: standard digital pad */
    return 0;                      /* no analog modes, no actuators */
}
/* Psy-Q libpad: tells what the vibration motors can do. */
int PadInfoAct(int port, int act, int term) { return 0; }
/* Psy-Q libpad: tells which motors can run together. */
int PadInfoComb(int port, int a, int b) { return 0; }
/* Psy-Q libpad: sets the memory for the vibration. */
int PadSetAct(int port, u8 *data, int len) {
    if (port == 0 && len >= 2) act_data = data;
    return 1;
}
/* Psy-Q libpad: says which byte moves each motor. */
int PadSetActAlign(int port, u8 *data) { return 1; }
/* Psy-Q libpad: changes the controller between digital and analogue. */
int PadSetMainMode(int port, int offs, int lock) { return 1; }
/* Psy-Q libpad: checks if there is a multitap. Never here. */
int PadChkMtap(void) { return 0; }
