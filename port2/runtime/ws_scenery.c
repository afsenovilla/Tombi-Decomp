/* --widescreen / --zoom-out: scenery of the neighbouring section (port/fixes.txt, spawnSectionObjects,
 * spawnSectionObjectsWithPrevious, updateSectionSpawnManager; docs/PORT.md "Scenery across a section change").
 *
 * The Village of All Beginnings (AREA00 s0-s1; s1|s2 is left out: section 1 has no free objects to spare) and the
 * Forest of 100 Flowers (AREA01 s0-s1) are one scrolling room cut in sections: when Tomba walks over a boundary, the
 * game removes the objects of the section he leaves and creates those of the next one.  Records with a negative section (~s) live in both s and s + 1: the game marks so what a 4:3
 * frame shows from the other side.  A wider frame shows more, and there things vanished or popped up at the crossing
 * (the thatched tower at the left of the village's red roof: dimx, Steam forum, 2026-12-26).  With extra columns the
 * scenery (layers 3, 4 and 8, whole chains) near a boundary is made to live in both sections too.  Actors, pickups and
 * backdrops stay as they are.  Nothing changes at 4:3 (port_ws_cull 0). */
#include "port_runtime.h"
#include <stdint.h>

typedef struct {
    signed char sec;                                    /* its section s, or ~s: shared with s + 1 */
    unsigned char layer, type, variant, subtype, anim;
    short x, y, z;
    unsigned char kind, b0f, model, link;               /* link & 3: 0 alone, 1 head of a chain, 2 a link, 3 the last */
} Rec;
extern Rec ***AREA_SECTION_SPAWN_LISTS[];
extern unsigned short GAME, GAME_SELECTED_SECTION;
extern unsigned char DAT_8009c981;                      /* 1: the objects shared with the previous section count */
extern void spawnObjectFromRecord();
extern void port_ntsc_apd_rec(void *);
extern int port_ws_cull, port_verbose;

/* A pool keeps this many free objects: those the game makes while playing (dust, weapons, pigs, event letters). */
#define KEEP_FREE 24
extern short FREE_OBJECT_COUNT, FREE_OBJECT_COUNT_LAYER8;

/* have[s]: which records of list s are there now as shared objects (one bit each).  walk: the crossing being handled,
   1 forward, -1 back, 0 a door.  pending: the neighbours' scenery is still to be created */
static unsigned char have[3][32];
static signed char walk, pending;
/* The rewind keeps them with the game's state. */
void port_ws_scenery_rw(void)
{
    port_rw_add(have, sizeof have, PORT_RW_PLAIN, "ws_scenery");
    port_rw_add(&walk, sizeof walk, PORT_RW_PLAIN, "ws_scenery");
    port_rw_add(&pending, sizeof pending, PORT_RW_PLAIN, "ws_scenery");
}

/* The X where section s ends and s + 1 starts (updateA00ScrollController, updateAreaScroll), 0 = not a scrolling one.
   Not the village's 1 | 2 (0x9DD): section 1 leaves 14 of the pool's 200 objects free, no room for the tree's vines. */
static int boundary(int s)
{
    if (GAME == 0) return s == 0 ? 0x4ED : 0;
    if (GAME == 1) return s == 0 ? 0xB6E : 0;
    return 0;
}
/* The lower section of the pair a record of section s is to be shared by (s or s - 1), or -1. */
static int pair_of(const Rec *r, int s)
{
    int reach = 230 + port_ws_cull * 3 / 2, layer = r->layer & 0x7f, end = boundary(s), start = s > 0 ? boundary(s - 1) : 0;
    if (!port_ws_cull || s > 2 || r->sec != s || (layer != 3 && layer != 4 && layer != 8)) return -1;
    if (end && r->x > end - reach && r->x < end + reach) return s;
    if (start && r->x < start + reach && r->x > start - reach) return s - 1;
    return -1;
}
/* Creates the object of record i of list s as one shared by sections a and a + 1. */
static void spawn_shared(const Rec *r, int s, int i, int a)
{
    port_ntsc_apd_rec((void *)r);                        /* (it compares whole records: before the change below) */
    Rec c = *r;
    c.sec = (signed char)~a;
    spawnObjectFromRecord(&c, -1);
    if (i < 256) have[s][i >> 3] |= 1 << (i & 7);
}
/* updateSectionSpawnManager: Tomba came in by a door (0) or walked over a boundary (1 forward, -1 back); called before
   the objects of the section are created.  Only the scenery shared by the two sections he walked between stays. */
void port_ws_section_enter(int dir)
{
    int cur = GAME_SELECTED_SECTION, a = dir > 0 ? cur - 1 : cur;
    walk = dir;
    pending = port_ws_cull > 0;
    if (!pending) return;
    for (int s = 0; s < 3; s++) {
        int pair = -1, i = 0;
        if (dir && (s == a || s == a + 1))
            for (const Rec *r = *AREA_SECTION_SPAWN_LISTS[GAME][s]; r->type < 0xff && i < 256; r++, i++) {
                if ((r->link & 3) < 2) pair = pair_of(r, s);
                if (pair != a) have[s][i >> 3] &= ~(1 << (i & 7));
            }
        for (; i < 256; i++) have[s][i >> 3] &= ~(1 << (i & 7));
    }
}

/* A record of the current section's own list: created as the game does, shared, or left out (it is already there). */
void port_ws_section_spawn(const void *rec)
{
    static int pair;
    const Rec *r = rec;
    int cur = GAME_SELECTED_SECTION, i;
    if ((r->link & 3) < 2) pair = pair_of(r, cur);       /* (a chain goes with its head) */
    if (pair < 0) {
        spawnObjectFromRecord(r, -1);
        return;
    }
    i = r - *AREA_SECTION_SPAWN_LISTS[GAME][cur];
    if (i < 256 && have[cur][i >> 3] >> (i & 7) & 1) return;
    spawn_shared(r, cur, i, pair);
}
/* The records of list s that belong to the pair (a, a + 1), while the pools have room. */
static void spawn_pair(int s, int a)
{
    int pair = -1, i = 0;
    if (s < 0 || s > 2 || !boundary(a)) return;
    for (const Rec *l = *AREA_SECTION_SPAWN_LISTS[GAME][s], *r = l; r->type < 0xff && i < 256; r++, i++) {
        if ((r->link & 3) < 2) {
            int n = 1;                                  /* the whole chain fits or none of it */
            if (r->link & 3) while (r[n].type < 0xff && (r[n].link & 3) >= 2) n++;
            pair = pair_of(r, s);
            if (((r->layer & 0x7f) == 8 ? FREE_OBJECT_COUNT_LAYER8 : FREE_OBJECT_COUNT) < KEEP_FREE + n) pair = -1;
        }
        if (pair == a && !(have[s][i >> 3] >> (i & 7) & 1)) spawn_shared(r, s, i, a);
    }
}
/* updateSectionSpawnManager, the vblank after the section's objects were created: the neighbours' scenery shared with
   it that is not there yet. */
void port_ws_section_neighbours(void)
{
    int cur = GAME_SELECTED_SECTION, n = FREE_OBJECT_COUNT;
    if (!pending) return;
    pending = 0;
    spawn_pair(cur + 1, cur);
    if (cur > 0 && (walk || DAT_8009c981 == 1)) spawn_pair(cur - 1, cur - 1);
    if (port_verbose)
        port_printf("[port2] section %d: scenery of the next ones, %d -> %d free objects\n", cur, n, FREE_OBJECT_COUNT);
}
