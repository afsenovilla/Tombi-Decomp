/* Archipelago item sprites (Tomba! USA), from the Tomba! Recomp edition's tomba_ap_sprites.c.
 *
 * A world item pickup (chests' contents too) is an object of the main table with the item id at +3 and its
 * "collected" flag index at +0x6B. initItemObject picks a sprite descriptor (DAT_8007b14c[ITEM_INIT_INDEX[id]]) and
 * copies from it: the sprite bank (SPR_DATA[d->b4] -> o->d3c), the palette (cx, cy when b6 is 0) and the animation
 * (anims[0] when b7 is 0). Item art other than fruit is part of each area's data, so another item's own descriptor
 * only draws right in that item's home area.
 *
 * So the pickup gets a sprite of its own: the item menu's icon for a Tomba item (16x16 cells, 15 a row, in
 * SYSTEM/A00014.000; palettes in SYSTEM/DSPCLUT.TIM; each item's palette row in SYSTEM/DSPSUB.BIN at 137936), or
 * the Archipelago logo for another game's item, read from the player's own disc and uploaded to VRAM below the frame
 * buffers (x 384-1023, y 480-511, unused by the game), drawn at 24x24.
 *
 * port/fixes.txt hooks initItemObject twice: port_ap_item_desc swaps the descriptor for ours, port_ap_item_bank
 * points the object at our one-frame bank. The item id stays, so collecting the pickup does what it always did.
 * The descriptor's anims and the bank are native pointers in the port (pointer-holding words), so ours live here.
 *
 * The collected flag of index i in area a is bit (i & 31) of the word at 8009BCFC + 32 * a + 4 * (i >> 5) (area 16
 * uses 7, 17 uses 12), which is the apworld's location "at" bitmask. The Archipelago client (tombi_ap.dll, both the
 * multiworld and the Solo Randomizer) hands the sprite for each such flag to port_ap_sprites_set. Without it the
 * table is empty and nothing here changes a pickup. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "fuzzy_shim.h"

#include "tomba_ap_icon.inc"
#include "tomba_ap_filler_icons.inc"

#define AREA 0x8009BCC8u
#define FLAGS_BASE 0x8009BCFCu
#define SPRITE_ARCHIPELAGO 0x100u

typedef struct Sprite {
    uint32_t address; /* flag byte */
    uint8_t mask;
    uint16_t show;    /* game id, or SPRITE_ARCHIPELAGO */
    uint8_t vanilla;  /* the item the pickup holds in the game: only that one is redrawn */
} Sprite;
#define MAX_SPRITES 512
static Sprite s_sprites[MAX_SPRITES];
static unsigned s_n_sprites;

/* Sets which sprite the pickup of each location shows. */
void port_ap_sprites_set(const uint32_t *addresses, const uint8_t *masks, const uint16_t *shows,
                         const uint8_t *vanilla, unsigned count)
{
    if (count > MAX_SPRITES) count = MAX_SPRITES;
    s_n_sprites = 0;
    for (unsigned i = 0; i < count; ++i) {
        s_sprites[i].address = addresses[i] | 0x80000000u;
        s_sprites[i].mask = masks[i];
        s_sprites[i].show = shows[i];
        s_sprites[i].vanilla = vanilla[i];
    }
    s_n_sprites = count;
    port_printf("[ap] sprites: %u pickups\n", count);
}

/* the k-th sprite row for this flag (counting from 0, wrapping) */
static int find_show(uint32_t address, uint8_t mask, uint8_t id, unsigned k, uint16_t *show)
{
    unsigned n = s_n_sprites, matches = 0;
    int first = -1;
    for (unsigned i = 0; i < n; ++i)
        /* the apworld's ids from 0xA0 up (1Up FE, Max Vitality FF, Apple FD, AP Crystal FC, Heal FB, Cry/Laugh FA)
           are its own, not the pickup's (a 1Up is 0x10 in the game): those match on the flag alone */
        if (s_sprites[i].address == address && s_sprites[i].mask == mask &&
            (s_sprites[i].vanilla >= 0xA0 || s_sprites[i].vanilla == id)) {
            if (first < 0) first = (int)i;
            ++matches;
        }
    if (first < 0) return 0;
    k %= matches;
    for (unsigned i = (unsigned)first; i < n; ++i)
        if (s_sprites[i].address == address && s_sprites[i].mask == mask &&
            (s_sprites[i].vanilla >= 0xA0 || s_sprites[i].vanilla == id)) {
            if (k == 0) {
                *show = s_sprites[i].show;
                return 1;
            }
            --k;
        }
    return 0;
}

/* Chests with two or three checks share one flag and drop that many pickups: every live pickup keeps the row it was
   given; a new one takes the next row of its flag. */
#define MAX_ASSIGN 64
typedef struct Assign {
    const uint8_t *entity;
    uint32_t address;
    uint8_t mask, index, k;
} Assign;
static Assign s_assign[MAX_ASSIGN];
static unsigned s_assign_n;

/* How well an entry fits a pickup. */
static unsigned pickup_rank(const uint8_t *e, uint32_t address, uint8_t mask, uint8_t index)
{
    unsigned w = 0;
    for (unsigned i = 0; i < s_assign_n; ++i) {
        const Assign *a = &s_assign[i];
        if (a->entity[0] == 0 || a->entity[0x6B] != a->index) continue;   /* gone, or the slot reused */
        s_assign[w++] = *a;
    }
    s_assign_n = w;
    unsigned taken = 0;
    for (unsigned i = 0; i < s_assign_n; ++i) {
        Assign *a = &s_assign[i];
        if (a->entity == e) {
            if (a->address == address && a->mask == mask) return a->k;
            a->address = address;
            a->mask = mask;
            a->index = index;
            a->k = 0;
            return 0;
        }
        if (a->address == address && a->mask == mask && a->k < 32) taken |= 1u << a->k;
    }
    unsigned k = 0;
    while (k < 31 && (taken & (1u << k))) ++k;
    if (s_assign_n < MAX_ASSIGN) {
        Assign n = { e, address, mask, index, (uint8_t)k };
        s_assign[s_assign_n++] = n;
    }
    return k;
}

/* ---- the menu icons, from the disc ---- */
#define ICON_COUNT 0xC8
static uint8_t s_icon[ICON_COUNT][12 * 12]; /* palette index, 0 transparent */
static uint16_t s_icon_clut[ICON_COUNT][16];
static int s_icons_state; /* 0 not read, 1 read, -1 failed */

/* Loads the item icons that the pickups can show. */
static void load_icons(void)
{
    if (s_icons_state) return;
    s_icons_state = -1;
    unsigned na = 0, nc = 0, ns = 0;
    uint8_t *a = port_cd_read_named("SYSTEM/A00014.000", &na);
    uint8_t *c = port_cd_read_named("SYSTEM/DSPCLUT.TIM", &nc);
    uint8_t *s = port_cd_read_named("SYSTEM/DSPSUB.BIN", &ns);
    if (a && c && s && na >= 131072 && nc >= 3072 && ns >= 137936 + ICON_COUNT) {
        for (unsigned id = 0; id < ICON_COUNT; ++id) {
            unsigned palette = s[137936 + id];
            if (palette > 31) palette = 0;
            const uint8_t *pal = c + 32 + palette * 96;
            for (unsigned k = 0; k < 16; ++k) s_icon_clut[id][k] = (uint16_t)(pal[2 * k] | (pal[2 * k + 1] << 8));
            unsigned u0 = (id % 15) * 16 + 8, v0 = (id / 15) * 16 + 8;
            uint8_t cell[16][16];
            for (unsigned y = 0; y < 16; ++y)
                for (unsigned x = 0; x < 16; ++x) {
                    unsigned tx = u0 + x;
                    uint8_t b = a[(v0 + y) * 512 + (128 + tx / 4) * 2 + (tx % 4) / 2];
                    cell[y][x] = (tx & 1) ? (b >> 4) : (b & 15);
                }
            /* the art sits on a dark panel inside a frame: keep the inner 12x12 and clear the panel (and the frame's
               bevel) reachable from its edge */
            uint16_t panel = 0x0C63, bevel = s_icon_clut[id][cell[1][3]];
            uint8_t clear[12][12];
            memset(clear, 0, sizeof(clear));
            int changed = 1;
            for (unsigned y = 0; y < 12; ++y)
                for (unsigned x = 0; x < 12; ++x) {
                    uint16_t col = s_icon_clut[id][cell[y + 2][x + 2]];
                    int edge = y == 0 || x == 0 || y == 11 || x == 11;
                    if (edge && (col == panel || col == bevel || col == 0)) clear[y][x] = 1;
                }
            while (changed) {
                changed = 0;
                for (unsigned y = 0; y < 12; ++y)
                    for (unsigned x = 0; x < 12; ++x) {
                        if (clear[y][x]) continue;
                        uint16_t col = s_icon_clut[id][cell[y + 2][x + 2]];
                        if (col != panel && col != 0) continue;
                        if ((y && clear[y - 1][x]) || (y < 11 && clear[y + 1][x]) || (x && clear[y][x - 1]) ||
                            (x < 11 && clear[y][x + 1])) {
                            clear[y][x] = 1;
                            changed = 1;
                        }
                    }
            }
            for (unsigned y = 0; y < 12; ++y)
                for (unsigned x = 0; x < 12; ++x) s_icon[id][y * 12 + x] = clear[y][x] ? 0 : cell[y + 2][x + 2];
            s_icon_clut[id][0] = 0;   /* index 0 is transparent: nothing kept may use it */
            for (unsigned k = 1; k < 16; ++k)
                if (s_icon_clut[id][k] == 0) s_icon_clut[id][k] = 0x0421; /* opaque black */
        }
        s_icons_state = 1;
    } else {
        port_printf("[ap] sprites: the item menu icons are not readable from the disc\n");
    }
    free(a);
    free(c);
    free(s);
}

/* ---- VRAM slots and the sprite records ---- */
/* Slot s: 24x24 4bpp at x = 384 + 64*(s/10) + 6*(s%10), y = 480 (texture page x/64, v 224); its palette at
   x = 384 + 16*(s%40), y = 504 + s/40. */
#define SLOTS 100
#define SLOT_AP 0
typedef struct Record {
    /* the descriptor initItemObject reads (Desc of src/initItemObject.c: 16 bytes, then the anims pointer) */
    uint8_t desc[16];
    void **anims;
    void *anim_list[1];
    uint16_t script[4];
    uint16_t bank[2 + 8];   /* frame 0 = 1 part at +4, then the 16-byte part */
} Record;
static Record s_rec[SLOTS];
static int16_t s_slot_item[SLOTS] = { -1 };
static unsigned s_next_slot = 1;
static int s_slots_init;

/* Place of an icon in VRAM. */
static void slot_vram(unsigned s, unsigned *x, unsigned *y, unsigned *cx, unsigned *cy)
{
    *x = 384 + 64 * (s / 10) + 6 * (s % 10);
    *y = 480;
    *cx = 384 + 16 * (s % 40);
    *cy = 504 + s / 40;
}

/* 24x24 4bpp pixels (an index each) and a palette into slot s (LoadImage reads our buffers directly) */
static void upload(unsigned s, const uint8_t *pixels24, const uint16_t *clut)
{
    extern int LoadImage(void *, unsigned *);
    struct { short x, y, w, h; } r;
    static uint16_t px[24 * 6];
    static uint16_t cl[16];
    unsigned x, y, cx, cy;
    slot_vram(s, &x, &y, &cx, &cy);
    for (unsigned row = 0; row < 24; ++row)
        for (unsigned k = 0; k < 6; ++k) {
            const uint8_t *p = pixels24 + row * 24 + 4 * k;
            px[row * 6 + k] = (uint16_t)((p[0] & 15) | (p[1] & 15) << 4 | (p[2] & 15) << 8 | (p[3] & 15) << 12);
        }
    memcpy(cl, clut, sizeof cl);
    r.x = (short)x, r.y = (short)y, r.w = 6, r.h = 24;
    LoadImage(&r, (unsigned *)px);
    r.x = (short)cx, r.y = (short)cy, r.w = 16, r.h = 1;
    LoadImage(&r, (unsigned *)cl);
}

/* slot s's descriptor from the pickup's own (so it moves and collides as before) and its one-frame bank */
static void *build(unsigned s, const uint8_t *original)
{
    Record *r = &s_rec[s];
    unsigned x, y, cx, cy;
    slot_vram(s, &x, &y, &cx, &cy);
    memcpy(r->desc, original, 16);
    r->desc[2] = 0;                 /* texture page base (added to the part's) */
    r->desc[6] = 0;                 /* palette from cx, cy */
    r->desc[7] = 0;                 /* one animation */
    r->desc[8] = (uint8_t)cx, r->desc[9] = (uint8_t)(cx >> 8);
    r->desc[10] = (uint8_t)cy, r->desc[11] = (uint8_t)(cy >> 8);
    r->anim_list[0] = r->script;
    r->anims = r->anim_list;
    /* frame 0, held (0x803C: 60 frames, back to the start) */
    r->script[0] = 0, r->script[1] = 0, r->script[2] = 0, r->script[3] = 0x803C;
    r->bank[0] = 1, r->bank[1] = 4;
    uint8_t *p = (uint8_t *)&r->bank[2];
    uint8_t u0 = (uint8_t)((x % 64) * 4), v0 = (uint8_t)(y - 256);
    uint16_t clut = (uint16_t)((cy << 6) | (cx >> 4));
    uint16_t tpage = (uint16_t)((x / 64) | (1u << 4) | 0x20u); /* 4bpp, y 256 */
    p[0] = u0, p[1] = v0, p[2] = (uint8_t)clut, p[3] = (uint8_t)(clut >> 8);
    p[4] = (uint8_t)(u0 + 23), p[5] = v0, p[6] = (uint8_t)tpage, p[7] = (uint8_t)(tpage >> 8);
    p[8] = u0, p[9] = (uint8_t)(v0 + 23), p[10] = 24, p[11] = 24;
    p[12] = (uint8_t)(u0 + 23), p[13] = (uint8_t)(v0 + 23);
    p[14] = (uint8_t)-12, p[15] = (uint8_t)-12;
    return r;
}

/* Gives the place for an icon and loads it if it is not there. */
static int slot_for(uint16_t show)
{
    if (!s_slots_init) {
        s_slots_init = 1;
        for (unsigned i = 0; i < SLOTS; ++i) s_slot_item[i] = -1;
    }
    if (show == SPRITE_ARCHIPELAGO) {
        upload(SLOT_AP, kApIcon, kApIconClut);
        return SLOT_AP;
    }
    uint8_t big[24 * 24];
    uint16_t clut[16];
    int filler = show >= ICON_COUNT && filler_icon(show, big, clut);
    if (show >= ICON_COUNT && !filler) return -1;
    if (!filler) {
        load_icons();
        if (s_icons_state != 1) return -1;
    }
    int s = -1;
    for (unsigned i = 1; i < SLOTS; ++i)
        if (s_slot_item[i] == (int16_t)show) {
            s = (int)i;
            break;
        }
    if (s < 0) {
        s = (int)s_next_slot;
        s_next_slot = s_next_slot + 1 >= SLOTS ? 1 : s_next_slot + 1;
        s_slot_item[s] = (int16_t)show;
    }
    /* uploaded every time: an area load may have drawn over it */
    if (filler) {
        upload((unsigned)s, big, clut);
        return s;
    }
    for (unsigned y = 0; y < 24; ++y)
        for (unsigned x = 0; x < 24; ++x) big[y * 24 + x] = s_icon[show][(y / 2) * 12 + x / 2];
    upload((unsigned)s, big, s_icon_clut[show]);
    return s;
}

/* ---- the hooks (src/initItemObject.c, port/fixes.txt) ---- */
static const uint8_t *s_pending_entity;
static void *s_pending_bank;

/* the descriptor initItemObject is about to use: ours when the pickup holds an item of the seed's list */
void *port_ap_item_desc(void *obj, void *desc)
{
    const uint8_t *e = obj;
    s_pending_entity = 0;
    if (!s_n_sprites || !e || !desc) return desc;
    uint8_t id = e[3], index = e[0x6B];
    if (index == 0xFF) return desc;
    uint8_t area = psx_mod_read_byte(AREA);
    uint8_t flag_area = area == 16 ? 7 : area == 17 ? 12 : area;
    uint32_t word = FLAGS_BASE + 32u * flag_area + 4u * (index >> 5);
    uint32_t bit = index & 31u;
    uint32_t address = word + (bit >> 3);
    uint8_t mask = (uint8_t)(1u << (bit & 7));
    uint16_t show = 0xFFFF;
    if (!find_show(address, mask, id, 0, &show) ||
        !find_show(address, mask, id, pickup_rank(e, address, mask, index), &show))
        return desc;
    int s = slot_for(show);
    if (s < 0) return desc;
    s_pending_entity = e;
    s_pending_bank = s_rec[s].bank;
    {
        static int logged;
        if (logged < 20 && ++logged)
            port_printf("[ap] sprite: item %02X flag %08X/%02X -> %X (slot %d)\n", id, address, mask, show, s);
    }
    return build((unsigned)s, desc);
}

/* the sprite bank for the object just given our descriptor (0: keep the game's) */
int port_ap_item_bank(void *obj)
{
    int b = 0;
    if (s_pending_entity && obj == (const void *)s_pending_entity) b = (int)(intptr_t)s_pending_bank;
    s_pending_entity = 0;
    return b;
}
