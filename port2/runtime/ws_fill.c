/* --widescreen / --zoom-out: more of a room's own scenery where the wider or taller frame showed that it ends
 * (docs/PORT.md "Scenery past the 4:3 frame").
 *
 * The holly leaves of the Forest of All Beginnings (type 0x24) and the balloon canopies of the Forest of 100 Flowers
 * (type 0x19) are scenery objects: a sprite of a few parts, set by a spawn record with a palette, a scale, a turn and
 * a place.  The records stop where the 4:3 frame stopped, so the holly on the right end let the sky through and the
 * canopies ended in the straight cut of their sheet's top.  The Lava Caves' wall of flames (type 0x39) ends in a
 * straight cut on a frame wider than 16:9.
 *
 * Each entry below is one more of them, written like a record.  It is drawn right after the game's own objects of that
 * list with the game's own drawer, from a copy of a live object of the same type and subtype (its frame, texture page
 * and palette base); no object is allocated and nothing of the game's state changes.  Nothing here runs at 4:3. */
#include <stdint.h>
#include <string.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;

extern int port_ws_cull, port_zoom_top;
extern void drawObjectSpriteRotScaled(void *);

extern void drawObjectSpriteScaled(void *);

enum { HOLLY = 0x24, CANOPY = 0x19, ROUND = 6, FLAT = 7,     /* the canopies' type; subtypes: round top / flat cut top */
       FLAME = 0x39 };                  /* the Lava Caves' wall of flames: turn and scale are not used */
enum { WIDE = 1, ZOOM = 2 };            /* when: with any wide frame / only with the zoom's rows shown */

typedef struct {
    u8 area, secs, when, type, sub, pal, flip, turn;      /* secs: a bit per section; turn: 256 to the circle */
    s16 scale, x, y, z, order;                            /* scale: 256 = 1; order: the record's ordering-table bias */
} Fill;

static const Fill FILL[] = {
#include "ws_fill.inc"
};

#define POOL_N 200
#define OBJ_SIZE 0xD4
#define S16(o, at) (*(s16 *)((o) + (at)))

/* a live object of that type and subtype, scenery (category 3) already set up (+4 = 1); 0: none in this room */
static const u8 *model_of(int type, int sub)
{
    for (int k = 0; k < POOL_N; k++) {
        const u8 *o = PORT_M0(PORT_A_OBJECT_POOL + (uint32_t)k * OBJ_SIZE);
        if (o[0] && (o[0x1C] & 0x7F) == 3 && o[2] == type && o[3] == sub && o[4] == 1) return o;
    }
    return 0;
}

/* Draws one filling object from the table as if it were a game object. */
static void draw_fill(const Fill *f, int cam)
{
    static uint32_t copy[OBJ_SIZE / 4];
    u8 *o = (u8 *)copy;
    const u8 *src;
    int reach = 160 + 2 * port_ws_cull + 400;                       /* the far ones are nearer to the centre */
    int across = *(volatile s16 *)PORT_SPAD(0x1C8) & 1 ? f->z : f->x;   /* the rooms seen from the side run along z */
    if (across < cam + 160 - reach || across > cam + 160 + reach) return;
    if ((src = model_of(f->type, f->sub)))
        memcpy(o, src, OBJ_SIZE);
    else if (f->type == CANOPY && f->sub == ROUND && (src = model_of(CANOPY, FLAT))) {
        memcpy(o, src, OBJ_SIZE);
        *(uint32_t *)(o + 0x24) -= 8;       /* the round clump's animation is the one before the flat sheet's */
    } else return;
    S16(o, 0x08) = (s16)(S16(src, 0x08) + 0x40 * (f->pal - src[0x0C]));     /* the palettes are one VRAM row apart */
    o[0x0C] = f->pal;
    o[0x0F] = (u8)f->order;
    S16(o, 0x10) = S16(o, 0x14) = S16(o, 0x18) = 0;
    S16(o, 0x12) = f->x;
    S16(o, 0x16) = f->y;
    S16(o, 0x1A) = f->z;
    S16(o, 0x2E) = f->flip;
    if (f->type == FLAME) {
        drawObjectSpriteScaled(o);
        return;
    }
    *(int *)(o + 0x64) = f->scale * 16;
    *(int *)(o + 0x8C) = f->turn;
    drawObjectSpriteRotScaled(o);
}

/* after drawCategory3Objects (port/fixes.txt, drawGameplayScene) */
void port_ws_fill(void)
{
    if (!port_ws_cull) return;
    int area = *(volatile u16 *)port_ram_ptr(PORT_A_GAME), sec = *(volatile u16 *)port_ram_ptr(PORT_A_GAME + 2);
    int cam = *(volatile s16 *)PORT_SPAD(0x176);
    for (unsigned i = 0; i < sizeof FILL / sizeof FILL[0]; i++) {
        const Fill *f = &FILL[i];
        if (f->area != area || sec > 7 || !(f->secs >> sec & 1)) continue;
        if (f->when == ZOOM && port_zoom_top <= 0) continue;
        draw_fill(f, cam);
    }
}
