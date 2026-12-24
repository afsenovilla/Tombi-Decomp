/* The boundary between the game (tombi2.exe, C) and tombi_ap.dll / libtombi_ap.so (C++: the Archipelago client
 * and the Solo Randomizer, from the Tomba! Recomp edition). The game loads the library only when --archipelago or
 * --solo-randomizer (or --check-tracker) is given, hands it a table of host calls and gets one back. Nothing here links the game to
 * the library: without it the game runs as before.
 *
 * Addresses are retail (0x80xxxxxx RAM, 0x1F80xxxx scratchpad). The port keeps native pointers in RAM where the
 * retail game kept pointers: read_ptr / write_ptr turn them to and from retail addresses. */
#ifndef TOMBI_AP_H
#define TOMBI_AP_H
#include <stdint.h>

#define TOMBI_AP_VERSION 3

typedef struct tombi_ap_host {
    int version;
    uint8_t (*read8)(uint32_t addr);
    void (*write8)(uint32_t addr, uint8_t v);
    uint32_t (*read_ptr)(uint32_t addr);               /* the pointer word at addr, as a retail address (0: none) */
    void (*write_ptr)(uint32_t addr, uint32_t retail); /* store a retail address as the port's pointer */
    int (*game_started)(void);
    void (*log)(const char *line);
    /* the game's C hooks of the TombaAP patches (addItemToInventory, the interface handler, ...) */
    int (*patched)(void);
    void (*set_patched)(void);
    void (*set_clear_fog)(int on);                     /* 1: new games start with Clear the Fog cleared */
    /* the per-option hooks (runtime/fuzzy_ap.c) */
    void (*warp_rules_apply)(unsigned flags);
    void (*bunk_flowers_apply)(unsigned required);
    void (*chicks_apply)(unsigned required);
    void (*coconut_apply)(int missing);
    void (*sprites_set)(const uint32_t *addresses, const uint8_t *masks, const uint16_t *shows,
                        const uint8_t *vanilla, unsigned count);
    /* a file of the player's disc by ISO path ("SYSTEM/DSPSUB.BIN"), malloc'd by the game: give it back to free_file */
    unsigned char *(*read_file)(const char *path, unsigned *size);
    void (*free_file)(void *p);
} tombi_ap_host;

/* The Check Tracker (tombi_tracker.cpp computes, runtime/fuzzy_tracker.c draws): one line of the list or of the
   details of a row. */
typedef struct tombi_tracker_line {
    uint8_t kind;    /* TT_K_* */
    uint8_t status;  /* TT_S_* */
    uint8_t indent;  /* details: the depth of a requirement */
    uint8_t area;    /* the listed area of a header or a row */
    int32_t id;      /* header: the area id; event: its index; location: 0x10000 + its index */
    char text[124];
} tombi_tracker_line;
enum { TT_K_HEADER, TT_K_EVENT, TT_K_CHEST, TT_K_ITEM, TT_K_TITLE, TT_K_HEADING, TT_K_LINE, TT_K_NOTE };
/* rows and titles: 0 not found / not reachable, 1 found / reachable, 2 can be done now, 3 done;
   headers: Tomba is here, no access, something can be done, plain; details: met, not met, plain */
enum { TT_S_UNFOUND, TT_S_FOUND, TT_S_READY, TT_S_DONE, TT_S_HERE, TT_S_LOCKED, TT_S_AREA_READY, TT_S_AREA,
       TT_S_MET, TT_S_UNMET, TT_S_PLAIN };
/* tracker_list flags */
#define TT_EVENTS 1u
#define TT_CHESTS 2u
#define TT_ITEMS 4u
#define TT_HIDE_DONE 8u
#define TT_HIDE_UNFOUND 16u
#define TT_ONLY_HERE 32u
#define TT_NO_ACCESS 64u

typedef struct tombi_ap_api {
    int version;
    void (*vblank)(void);                 /* once a vblank, on the game thread */
    int (*active)(void);                  /* a session (server or solo seed) is set up */
    const char *(*status)(void);          /* one line for the overlay / log */
    int (*door_pairings)(uint8_t *out, int cap);
    int (*bunk_flowers_required)(void);
    int (*chicks_required)(void);
    int (*forced_events)(uint8_t *out, int cap);
    int (*checked_locations)(uint8_t *bits, int nbits);
    int (*bonus_chests_randomized)(void);
    int (*butterflies_randomized)(void);
    int (*butterflies_required)(void);
    int (*butterfly_spawn_chance)(void);
    /* the Check Tracker (game thread) */
    int (*tracker_list)(unsigned flags, tombi_tracker_line *out, int cap, int *done, int *total);
    int (*tracker_details)(int32_t id, tombi_tracker_line *out, int cap);
    int (*tracker_here)(void);            /* the listed area Tomba is in, 0xFF none */
    void (*stop)(void);                   /* at exit: ends the connection and its thread */
} tombi_ap_api;

/* The library's one export. mode: "archipelago" (server, slot and password from TOMBA_AP_SERVER / TOMBA_AP_SLOT /
 * TOMBA_AP_PASSWORD), "solo" (the Solo Randomizer: solo_randomizer.ini, which the launcher writes) or "tracker" (the
 * Check Tracker only: the game stays as it is). NULL on a version mismatch. */
#define TOMBI_AP_INIT "tombi_ap_init"
typedef const tombi_ap_api *(*tombi_ap_init_fn)(const tombi_ap_host *host, const char *mode);

#endif
