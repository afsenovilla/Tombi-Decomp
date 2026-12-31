/*
 * ach_scenes.c - the achievements whose Steam icon is a picture of a scene of the game (the wise man, the frog, the
 * golden items...): made by the game itself, once, and kept as files (port only; docs/ACHIEVEMENTS.md "The icons").
 *
 * --ach-scenes-make [DIR]: a headless run that starts in the first scene's room from the debug area select, then for
 * each scene: waits for gameplay, sets the scene up (event flags, Tomba's moves through the pad), waits, crops the
 * picture as Steam's icon is cropped and writes it as DIR/scene_NN.rgba (NN: the achievement's number; u16 width,
 * u16 height, then RGBA), then warps to the next scene's room as the debug menu does; it exits when they are all
 * written (status 0).  DIR: the folder of ws_cache/ (--cache-dir, else the save folder) + ach_scenes.
 * The launchers run it when the files are missing; ach_icons.c reads them (port_ach_scene_load).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#ifdef _WIN32
#include <windows.h>
#elif defined(__linux__) && !defined(__wasm__) && !defined(__ANDROID__)
#include <spawn.h>
#include <unistd.h>
#define SPAWN_POSIX 1
extern char **environ;
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;

#define S 128   /* the pictures' side (ach_icons.c) */
/* the file written once every scene is made; its name changes with the scenes (a new table: made again).  The Android
   launcher (LauncherActivity ACH_SCENES_DONE) looks for the same name */
#define SCENES_DONE "done_7"

/* one scene: the room, what is done there (pad: --pad-script entries, frames counted from the moment gameplay
   runs), when the picture is taken, and the square cropped from the 320 x 256 (PAL) picture */
typedef struct {
    int ach;              /* the achievement's number (1..32, docs/ACHIEVEMENTS.md) */
    u8 area, sec, spawn;
    const char *pad;      /* "FRAME:BUTTONS[:LEN],..." relative to the start of gameplay, or 0 */
    int wait;             /* frames from the start of gameplay to the picture */
    int x, y, n;          /* the crop (n x n) */
    const char *set;      /* or 0; comma-separated:
                               "EV=VAL" (hex): a byte of SCRIPT_FLAGS (event flags, then the rest of GCD and GV2) set before
                                            the warp and during the room's first 200 frames; "EV=VAL@N": from frame N;
                               "X=hex" / "Y=hex" / "Z=hex": Tomba's place for the first 10 frames ("H=N": N frames);
                               "Ghex=hex" / "Bhex=hex": a u16 / u8 of GAME (first 200 frames);
                               "Otype.sub": the pool's objects of that type and subtype moved out of the picture;
                               "A=area.sec" (hex): the room the picture is taken in, when the moves lead to another;
                               "C=hex": the picture when Tomba's x reaches that (around WAIT); "V=dec": and when his y
                               comes down to that */
} Scene;

static const Scene SCENES_BUILT_IN[] = {
    { 3, 0x00, 3, 0, "100:cross:3x6/60", 500, 83, 127, 113 },            /* the 100 Year Old Wise Man: his hut */
    { 5, 0x00, 5, 0, "30:right:41", 230, 59, 19, 221 },  /* Frog Friend: the Ol' Pond */
    { 16, 0x0A, 8, 0, "30:right:8", 300, 106, 105, 125 },          /* 5 Golden Items: the 10000 Year Old Man */
    { 4, 0x02, 1, 0, "20:left:24", 150, 48, 34, 200, 0 },          /* Beginner's Dwarf Language: the Dwarf Elder's Hut
                                                                     (Tomba out of the picture, as on Steam) */
    { 9, 0x11, 5, 0, 0, 300, 87, 115, 125, "49=0,66=1" },          /* Civilized World: the Iron Castle's engine room
                                                                     (on Steam the boy in orange stands there too) */
    { 10, 0x01, 3, 0, 0, 154, 48, 88, 152, "B5=1,BA=0,X=1000" },    /* Ready, Set, Go!: the race's start at the Watch
                                                                     Tower (event 181 under way); cropped under the
                                                                     racer's "Get set... go!" bubble (its words would
                                                                     stay in the language the scenes were made in) */
    { 2, 0x00, 0, 0, 0, 430, 113, 100, 156, "X=600,Y=FE00,H=200,2F1=1,O24.5" },   /* Blow Away The Thick Fog: on the
                                                                     roof by the fog (the villager on the straw
                                                                     block moved away, the talk not started) */
    /* Leftovers (the port's own, list index 49): the "2" plaque of the Dwarf Forest up close, read with Up as in
       PrePre Vol. 9 (runtime/leftovers.c; the user, 2026-12-17: the icon is the plaque itself); before the races,
       whose Right is still held when they end */
    { 51, 0x01, 1, 1, "80:up:3", 95, 42, 70, 116, "X=1008,H=30" },
    { 53, 0x01, 0, 0, 0, 120, 34, 140, 64, "X=3F2,H=30" },        /* Signs? What Signs?: the Dwarf Village's save
                                                                     signpost, Tomba stepped right of it */
    /* Green Thumb: Old Tree Hill, Tomba landing on the pump rock under the Tree of Knowledge, the parrot and the
       strawberry above (event 63 done: GCD.bcde3, parrotPumpRocksClutFlash).  Held up in the air at the rock's x until
       the game puts him back by the tree (804, -193), then a jump onto the rock: the picture as he lands, the rock
       not pressed down yet (2026-12-18; before the races, whose Right is still held when they end) */
    { 19, 0x0A, 2, 0, "100:cross:25,115:right:8", 153, 38, 0, 200, "3F=FF,X=345,Y=FEF0,H=80" },
    /* Gold Medal Champ: the race, the cart leaving the cliff over the sea (GCD.bcfce: the first talk heard; last in the
       table: the race is fitted for that state) */
    { 15, 0x06, 0, 0, "30:cross:3x25/40,400:right:3000", 1720, 32, 54, 144, "22A=1,C=D32,V=-290" },
    /* Running on Fumes (the port's own, list index 36): the same race at its finish: Tomba on the gogocar just before
       the goal gate (the user, 2026-12-17: the finish line, the picture BEFORE crossing it), with the game's own HUD
       and its nearly empty gauge */
    { 38, 0x06, 0, 0, "30:cross:3x25/40,400:right:3000", 2400, 46, 58, 188, "22A=1,C=E08" },
    /* Rise (and Shine) of the Phoenix: the Phoenix Nest, the Phoenix spreading its wings with Tomba on its back
       (masterOfTheSkiesScene: GCD.bd004 with event 35 done; GV2.bc3 7F: the purified sky, as on Steam; last: it
       changes the other rooms) */
    { 11, 0x03, 3, 0, 0, 476, 15, 0, 194, "23=FF,260=1@60,51F=7F" },
};
/* TOMBI_ACH_SCENES="ACH/AREA/SEC/SPAWN/WAIT/PAD[/SET];..." (hex area, PAD as --pad-script, may be empty): other scenes
   instead, to find the places (frames with -v -v) */
static Scene try_sc[32];
static char try_pad[32][1024];
static const Scene *SCENES = SCENES_BUILT_IN;
static int NSCENES = (int)(sizeof SCENES_BUILT_IN / sizeof SCENES_BUILT_IN[0]);
/* Reads the list of scenes to try, from the environment (tests). */
static void try_scenes(void) {
    const char *e = getenv("TOMBI_ACH_SCENES");
    int n = 0;
    while (e && *e && n < 32) {
        Scene *t = &try_sc[n];
        unsigned a = 0, sec = 0, sp = 0;
        memset(t, 0, sizeof *t);
        if (sscanf(e, "%d/%x/%u/%u/%d/", &t->ach, &a, &sec, &sp, &t->wait) != 5) break;
        t->area = (u8)a, t->sec = (u8)sec, t->spawn = (u8)sp, t->x = 0, t->y = 0, t->n = 320;
        for (int k = 0; k < 5; k++) e = strchr(e, '/') + 1;
        const char *end = strchr(e, ';');
        size_t l = end ? (size_t)(end - e) : strlen(e);
        if (l >= sizeof try_pad[n]) l = sizeof try_pad[n] - 1;
        memcpy(try_pad[n], e, l), try_pad[n][l] = 0;
        char *st = strrchr(try_pad[n], '/');   /* (the last one: PAD may have "xCOUNT/PERIOD") */
        if (st && !strchr(st, '=')) st = 0;
        if (st) *st++ = 0;
        t->pad = try_pad[n][0] ? try_pad[n] : 0;
        t->set = st && *st ? st : 0;
        n++;
        e = end ? end + 1 : 0;
    }
    if (n) SCENES = try_sc, NSCENES = n;
}

static char dir[1024];
static int making, cur = -1, phase, t0, left;

extern const char *port_save_file(const char *base, char *out, int n);   /* shims/card.c */
extern void port_mkdir(const char *dir);                                 /* shims/gpu.c */
extern const char *port_cache_dir;                                      /* ws_cache.c (--cache-dir) */
extern int port_gpu_frame(u8 *rgb, int *w, int *h);                      /* shims/gpu.c */
extern void port_pad_script(const char *s);                              /* shims/pad.c */
extern void port_poke_add(const char *s);                                /* shims/psyq.c */
extern int port_hud_hide;                                                /* runtime/panel_hud.c */

/* the folder of the pictures: next to ws_cache/ */
const char *port_ach_scenes_dir(void) {
    static char d[1024];
    if (!d[0]) {
        if (port_cache_dir && *port_cache_dir) {
            size_t l = strlen(port_cache_dir);
            snprintf(d, sizeof d, "%s%sach_scenes", port_cache_dir,
                     port_cache_dir[l - 1] == '/' || port_cache_dir[l - 1] == '\\' ? "" : "/");
        } else
            port_save_file("ach_scenes", d, sizeof d);
    }
    return d;
}

/* Checks if the pictures of the achievements are being made. */
int port_ach_scenes_making(void) { return making; }

/* --ach-scenes-make [DIR] (main.c): the first room from the debug area select, as the launchers' preview still */
void port_ach_scenes_make(const char *d) {
    char b[64];
    making = 1;
    try_scenes();
    if (d) snprintf(dir, sizeof dir, "%s", d);   /* (else at the first vblank: --save-dir may come later) */
    port_poke_add("900:1F8001B4:1");
    /* (the Village of All Beginnings, then a warp to every scene: the warp takes the spawn point) */
    { int sa = 0, ss = 0; const char *e = getenv("TOMBI_ACH_START"); if (e) sscanf(e, "%x:%d", &sa, &ss);
    snprintf(b, sizeof b, "1250:%X:%X:2", PORT_A_GAME, sa), port_poke_add(b);
    snprintf(b, sizeof b, "1250:%X:%X:2", PORT_A_GAME + 2, ss), port_poke_add(b); }
    port_pad_script("1000:start,1300:circle:3");
}

/* the main task's state words: gameplay (runtime/debugmenu.c in_gameplay) */
static u8 *task_main(void) {   /* the task table's entry running gameMainTask (shims/psyq.c menu_open) */
    extern void gameMainTask(void);
    for (int i = 0; i < 3; i++) {
        u8 *t = (u8 *)port_hiram + i * 0x70;
        if (*(u32 *)(t + 0xC) == (u32)(size_t)gameMainTask) return t;
    }
    return 0;
}
/* Checks if the player is in a room of the game. */
static int in_gameplay(void) {
    u8 *t = task_main();
    u16 *w;
    if (!port_is_ram_ptr(t)) return 0;
    w = (u16 *)(t + 0x48);
    extern int port_loading_frame;   /* runtime/panel_hud.c: the last NOW LOADING screen */
    return w[0] == 1 && w[1] == 1 && w[2] != 3 && w[2] != 7 && port_frame - port_loading_frame > 4;
}

/* the crop, at S x S: bilinear (the crops are smaller than S, as Steam's pictures are the game's scaled up) */
static void save(const Scene *sc) {
    static u8 rgb[1024 * 512 * 3];
    static u8 out[S * S * 4];
    int w, h;
    char p[1200];
    FILE *f;
    port_gpu_frame(rgb, &w, &h);
    int x0 = sc->x, y0 = sc->y - (256 - h) / 2, n = sc->n;   /* (USA: 240 rows, the same picture without 8 rows at
                                                                top and bottom) */
    if (y0 + n > h && n <= h) y0 = h - n;   /* (a crop past a shorter picture's last row: moved up, not smeared) */
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float fx = x0 + (x + 0.5f) * n / S - 0.5f, fy = y0 + (y + 0.5f) * n / S - 0.5f;
            int ix = (int)fx, iy = (int)fy;
            float ax = fx - ix, ay = fy - iy;
            for (int c = 0; c < 3; c++) {
                float v = 0;
                for (int k = 0; k < 4; k++) {
                    int X = ix + (k & 1), Y = iy + (k >> 1);
                    if (X < 0) X = 0;
                    if (Y < 0) Y = 0;
                    if (X >= w) X = w - 1;
                    if (Y >= h) Y = h - 1;
                    v += rgb[(Y * w + X) * 3 + c] * ((k & 1) ? ax : 1 - ax) * ((k >> 1) ? ay : 1 - ay);
                }
                out[(y * S + x) * 4 + c] = (u8)(v + 0.5f);
            }
            out[(y * S + x) * 4 + 3] = 255;
        }
    {   /* the folder and the one above it (a --cache-dir not made yet) */
        char up[1024];
        snprintf(up, sizeof up, "%s", dir);
        char *sl = strrchr(up, '/'), *bs = strrchr(up, '\\');
        if (bs > sl) sl = bs;
        if (sl && sl != up) *sl = 0, port_mkdir(up);
        port_mkdir(dir);
    }
    if (port_verbose > 1) {   /* -v -v: the whole picture too (frame_NN.rgb: u16 w, u16 h, RGB), to fit the crops */
        snprintf(p, sizeof p, "%s/frame_%02d.rgb", dir, sc->ach);
        if ((f = fopen(p, "wb"))) {
            u8 hd[4] = { (u8)w, (u8)(w >> 8), (u8)h, (u8)(h >> 8) };
            fwrite(hd, 1, 4, f);
            fwrite(rgb, 1, (size_t)w * h * 3, f);
            fclose(f);
        }
    }
    snprintf(p, sizeof p, "%s/scene_%02d.rgba", dir, sc->ach);
    if ((f = fopen(p, "wb"))) {
        u8 hd[4] = { S, 0, S, 0 };
        fwrite(hd, 1, 4, f);
        fwrite(out, 1, sizeof out, f);
        fclose(f);
        port_printf("[ach] scene %d written: %s\n", sc->ach, p);
    } else
        port_printf("[ach] cannot write %s\n", p);
}

/* to a scene's room: as the debug menu's warp (raceOfferRematch): next area / section / spawn, then the main task's
   area transition (mode 7) */
static void warp(const Scene *sc) {
    u8 *t = task_main();
    if (!t) return;
    for (const char *e = sc->set; e && *e;) {   /* event flags (and other GCD bytes: GCD + 0xA4 + id) */
        unsigned ev = 0, v = 0;
        const char *at = strchr(e, '@'), *end = strchr(e, ',');
        if (*e != 'X' && *e != 'Y' && *e != 'Z' && !(e[0] == 'A' && e[1] == '=') && (!at || (end && at > end)) && sscanf(e, "%x=%x", &ev, &v) == 2 && ev < 0x600)
            *(u8 *)PORT_M0(PORT_A_SCRIPT_FLAGS + ev) = (u8)v;
        e = strchr(e, ',');
        if (e) e++;
    }
    *(u16 *)PORT_M0(PORT_A_GAME + 0x434) = sc->area;
    *(u16 *)PORT_M0(PORT_A_GAME + 0x436) = sc->sec;
    *(u16 *)PORT_M0(PORT_A_GAME + 0x440) = sc->spawn;
    *(s16 *)(t + 0x4C) = 7;
    *(s16 *)(t + 0x4E) = 0;
}

/* every vblank (achievements.c port_ach_vblank), after the frame is shown */
void port_ach_scenes_tick(void) {
    const Scene *sc;
    if (!making) return;
    if (!dir[0]) snprintf(dir, sizeof dir, "%s", port_ach_scenes_dir());
    port_hud_hide = 1;
    if (port_frame > 1500 + 3500 * (NSCENES + 1)) {   /* (never for ever, in the background) */
        port_printf("[ach] scenes: given up at frame %d\n", port_frame);
        exit(1);
    }
    if (cur < 0) {   /* the village from the debug select, in play: off to the first scene */
        if (port_frame < 1500 || !in_gameplay()) return;
        cur = 0;
        warp(&SCENES[0]);
        t0 = port_frame;
        return;
    }
    sc = &SCENES[cur];
    if (port_verbose && port_frame % 100 == 0) { u8 *t_ = task_main(); u16 *w_ = port_is_ram_ptr(t_) ? (u16 *)(t_ + 0x48) : 0; port_printf("[ach] scenes: frame %d scene %d phase %d gameplay %d task %p w %d %d %d\n", port_frame, cur, phase, in_gameplay(), (void *)t_, w_ ? w_[0] : -1, w_ ? w_[1] : -1, w_ ? w_[2] : -1); }
    if (phase == 0) {   /* waiting for gameplay in the scene's room */
        static int steady;
        int here = *(u16 *)PORT_M0(PORT_A_GAME) == sc->area && *(u16 *)PORT_M0(PORT_A_GAME + 2) == sc->sec;
        if (!in_gameplay()) left = 1;   /* (the warp's loading) */
        if (port_frame - t0 > 3000) goto skip;
        if (!in_gameplay() || !here || !left) {
            steady = 0;
            /* still playing in the last room: the warp did not start (a dialogue running, say): again */
            if (in_gameplay() && (!left || !here) && (port_frame - t0) % 200 == 199) warp(sc);
            return;
        }
        if (++steady < 30) return;   /* (the room's first frames: still loading) */
        steady = 0;
        phase = 1;
        t0 = port_frame;
        if (sc->pad) {   /* the moves, at frames from now */
            char b[512], *o = b;
            const char *s = sc->pad;
            while (*s && o < b + sizeof b - 32) {
                int f = atoi(s);
                while (*s >= '0' && *s <= '9') s++;
                o += sprintf(o, "%d", t0 + f);
                while (*s && *s != ',') *o++ = *s++;
                if (*s == ',') *o++ = *s++;
            }
            *o = 0;
            port_pad_script(b);
        }
        return;
    }
    if (port_frame - t0 < 200) {   /* set again for the room's first frames (its loading may have reset a flag), and
                                      "X=hex" / "Y=hex": Tomba's place, held for the first 10 frames ("H=dec": that
                                      many) */
        const char *h = sc->set ? strstr(sc->set, "H=") : 0;
        int hold = h ? atoi(h + 2) : 10;
        for (const char *e = sc->set; e && *e;) {
            unsigned v = 0, ev = 0;
            if (*e == 'H' || (e[0] == 'A' && e[1] == '=')) {
            } else if (*e == 'G' || *e == 'B') {   /* "Ghex=hex" / "Bhex=hex": a u16 / u8 of GAME */
                if (sscanf(e + 1, "%x=%x", &ev, &v) == 2 && ev < 0x1000) {
                    if (*e == 'G') *(u16 *)PORT_M0(PORT_A_GAME + ev) = (u16)v;
                    else *(u8 *)PORT_M0(PORT_A_GAME + ev) = (u8)v;
                }
            } else if ((*e == 'X' || *e == 'Y' || *e == 'Z') && sscanf(e + 2, "%x", &v) == 1) {
                if (port_frame - t0 < hold)
                    *(s16 *)PORT_M0(PORT_A_PLAYER + (*e == 'X' ? 0x12 : *e == 'Y' ? 0x16 : 0x1A)) = (s16)v;
            } else if (sscanf(e, "%x=%x", &ev, &v) == 2 && ev < 0x600) {   /* ("ID=VAL@dec": from that frame on) */
                const char *at = strchr(e, '@'), *end = strchr(e, ',');
                if (!at || (end && at > end) || port_frame - t0 >= atoi(at + 1))
                    *(u8 *)PORT_M0(PORT_A_SCRIPT_FLAGS + ev) = (u8)v;
            }
            e = strchr(e, ',');
            if (e) e++;
        }
    }
    for (const char *e = sc->set; e && *e;) {   /* "Otype.sub": those objects hidden (a villager in the way) */
        unsigned ty = 0, sb = 0;
        if (*e == 'O' && sscanf(e + 1, "%u.%u", &ty, &sb) == 2)
            for (int k = 0; k < 200; k++) {
                u8 *o = PORT_M0(PORT_A_OBJECT_POOL + (u32)k * 0xD4);
                if (o[0] && o[2] == ty && o[3] == sb) *(short *)(o + 0x16) = 0x3000;   /* (far below) */
            }
        e = strchr(e, ',');
        if (e) e++;
    }
    {   /* "C=hex": the picture once Tomba's x reaches that, from 120 frames before WAIT on (to 120 after at most):
           a moving moment that a frame count misses by a frame or two */
        const char *c = sc->set ? strstr(sc->set, "C=") : 0;
        unsigned cx = 0;
        if (c && sscanf(c + 2, "%x", &cx) == 1) {
            int dt = port_frame - t0;
            if (dt < sc->wait - 120) return;
            if (port_verbose > 1) port_printf("[ach] scene %d dt %d x %d y %d\n", sc->ach, dt, *(s16 *)PORT_M0(PORT_A_PLAYER + 0x12), *(s16 *)PORT_M0(PORT_A_PLAYER + 0x16));
            {   /* "V=dec" with it: and Tomba's y down to that again after being above it (a jump's way down: the
                       camera has caught up) */
                static int above;
                const char *vv = strstr(sc->set, "V=");
                int y = *(s16 *)PORT_M0(PORT_A_PLAYER + 0x16), vy = vv ? atoi(vv + 2) : 0;
                if (dt == sc->wait - 120) above = 0;
                if (vv && y < vy) above = 1;
                if (dt < sc->wait + 120 && (*(s16 *)PORT_M0(PORT_A_PLAYER + 0x12) < (int)cx || (vv && (!above || y < vy))))
                    return;
            }
        } else if (port_frame - t0 < sc->wait)
            return;
    }
    {   /* the picture only in the scene's room, in play: never a NOW LOADING screen or another room (a move that took
           Tomba through a door); the scene is played again, twice at most */
        static int tries;
        unsigned pa = sc->area, ps = sc->sec;   /* ("A=area.sec", hex: the picture is taken in that room, walked to) */
        for (const char *ar = sc->set; ar && *ar; ar = strchr(ar, ',') ? strchr(ar, ',') + 1 : 0)
            if (ar[0] == 'A' && ar[1] == '=') sscanf(ar + 2, "%x.%x", &pa, &ps);   /* (a key of its own: not "22A=") */
        int here = *(u16 *)PORT_M0(PORT_A_GAME) == pa && *(u16 *)PORT_M0(PORT_A_GAME + 2) == ps;
        if (!here || !in_gameplay()) {
            port_printf("[ach] scene %d: not in %X:%d in play at the picture (try %d)\n", sc->ach, sc->area, sc->sec,
                        tries + 1);
            if (++tries < 3) {
                if (in_gameplay()) warp(sc);   /* (in a loading: the warp once it is in play again, below) */
                t0 = port_frame;
                phase = 0;
                left = 0;
                return;
            }
            tries = 0;
            goto skip;
        }
        tries = 0;
    }
    save(sc);
    if (0) {
    skip:
        port_printf("[ach] scene %d: no gameplay in %X:%d, skipped\n", sc->ach, sc->area, sc->sec);
    }
    if (++cur == NSCENES) {
        char p[1200];
        FILE *f;
        snprintf(p, sizeof p, "%s/" SCENES_DONE, dir);   /* the launchers' sign that the pictures are there */
        if (SCENES == SCENES_BUILT_IN && (f = fopen(p, "wb"))) fputs("ach_scenes\n", f), fclose(f);
        port_printf("[ach] %d scenes made in %s\n", NSCENES, dir);
        exit(0);
    }
    warp(&SCENES[cur]);
    t0 = port_frame;
    phase = 0;
    left = 0;
}

/* at the start of a game with the achievements on (main.c), on the PC: when the pictures are not there yet, the same
   program with the same command line and --ach-scenes-make, in the background (a few seconds; the achievements screen
   takes them once they are written).  Android: its launcher runs it (LauncherActivity makeAchScenes) */
void port_ach_scenes_spawn(int argc, char **argv) {
    char p[1200];
    FILE *f;
    if (making) return;
    snprintf(p, sizeof p, "%s/" SCENES_DONE, port_ach_scenes_dir());
    if ((f = fopen(p, "rb"))) {
        fclose(f);
        return;
    }
#ifdef _WIN32
    (void)argc, (void)argv;
    {
        const wchar_t *cl = GetCommandLineW();
        size_t n = wcslen(cl) + 32;
        wchar_t *cmd = (wchar_t *)malloc(n * sizeof(wchar_t)), exe[1024];
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        if (!cmd || !GetModuleFileNameW(NULL, exe, 1024)) return free(cmd);
        _snwprintf(cmd, n, L"%ls --ach-scenes-make", cl);
        cmd[n - 1] = 0;
        memset(&si, 0, sizeof si);
        si.cb = sizeof si;
        if (CreateProcessW(exe, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, NULL, NULL, &si,
                           &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            port_printf("[ach] making the scene pictures in the background\n");
        }
        free(cmd);
    }
#elif defined(SPAWN_POSIX)
    {
        char **av = (char **)malloc(sizeof(char *) * (size_t)(argc + 2)), exe[1024];
        ssize_t l = readlink("/proc/self/exe", exe, sizeof exe - 1);
        pid_t pid;
        if (!av || l <= 0) return free(av);
        exe[l] = 0;
        for (int i = 0; i < argc; i++) av[i] = argv[i];
        av[argc] = (char *)"--ach-scenes-make";
        av[argc + 1] = 0;
        if (!posix_spawn(&pid, exe, NULL, NULL, av, environ))
            port_printf("[ach] making the scene pictures in the background (pid %d)\n", (int)pid);
        free(av);
    }
#else
    (void)argc, (void)argv;
#endif
}
