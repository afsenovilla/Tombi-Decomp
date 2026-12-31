/* FuzzynessUK's Tomba mods for the native port (ported from the Tomba Recomp mods).
 *
 * Hold X to Skip Text (--hold-skip-text) and Instant text (--instant-text).
 * The message box (USA func_8002FA24, port/fixes.txt) asks port_text_press() instead of testing
 * SPAD->joypad_state & SPAD->buttonJump itself:
 *   - typing (subState 0): a press makes the box run every remaining glyph of the page in one frame;
 *     instant text answers yes every frame, so each page is drawn in full on the frame it opens;
 *   - end of page (subState 1): a press turns the page; Hold X answers yes while Cross is held.
 * The box's own button mask (buttonJump) still decides which buttons count, and nothing else in the
 * game sees the held button as a fresh press: Tomba, menus and choices read the untouched pad words.
 */
#include <string.h>
#include <stdint.h>
#include "port_runtime.h"

#define PAD_CROSS 0x4000

int port_hold_skip_text;   /* --hold-skip-text */
int port_warp_anywhere;    /* --warp-anywhere: WARP_* flags */
int port_instant_text;     /* --instant-text */

/* held = PAD_PRESSED[0], the buttons held now (updatePadInput; passed in by the game C, whose link resolves it) */
int port_text_press(unsigned pressed, unsigned mask, int typing, unsigned held)
{
    if (typing && port_instant_text)
        return 1;
    if (port_hold_skip_text && (held & PAD_CROSS))
        pressed |= PAD_CROSS;
    return (pressed & mask) != 0;
}

/* the save prompt's Cross test (choice boxes), as the recomp's 5th site: held Cross counts as a press */
int port_text_cross(unsigned pressed, unsigned held)
{
    if (port_hold_skip_text && (held & PAD_CROSS))
        pressed |= PAD_CROSS;
    return (pressed & PAD_CROSS) != 0;
}

/* ------------------------------------------------------------------------------------------------ Warp Anywhere
 * Charity Wings and Baron work inside buildings (SCUS-94236; from the Tomba Recomp mod).
 * When Cross picks an item in the item menu, the menu code runs that item's rule list: 8-byte entries
 * {s16 next, u8 test, u8 mode, s16 a, s16 b}. A true test jumps to entry `next`; a false one falls through; an entry
 * with next == -1 ends the list with its own result (test 0 refuse, 1 allow). Tests: 5 area, 6 section, 9 event flag,
 * 10 script var; modes 0 == 1 != 2 < 3 <= 4 > 5 >=.  The warp items refuse in area 2 section 2 (the prison) and in
 * areas 4 / 12 from section 4 up (the mansion rooms); this lifts both and refuses in area 14 (the pig rooms) instead.
 * The lists live in the item menu's overlay (plain bytes in the overlay region of port_ram, loaded at a different
 * address per area and only while the menu is open), so each vblank with a menu up finds them by content and patches
 * them.  WARP_BARON_ANYTIME also drops Baron's events 0x31 / 0x32 test (the Archipelago client asks for it). */
#define GAME_STATE_3 0x801FD84Cu /* 3 = in a menu */
#define SCAN_LO 0x800E0000u
#define SCAN_HI 0x80120000u
#define BARON_FROM_WINGS 0x950u /* Baron's list follows the Wings' list */

/* Reads a byte of the game's memory. */
static uint8_t rd8(uint32_t a) { uint8_t *p = port_ram_ptr(a); return p ? *p : 0; }
/* Reads a 32-bit value of the game's memory. */
static uint32_t rd32(uint32_t a) { uint8_t *p = port_ram_ptr(a); return p ? (uint32_t)p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24 : 0; }
/* Writes a byte of the game's memory. */
static void wr8(uint32_t a, uint8_t v) { uint8_t *p = port_ram_ptr(a); if (p) *p = v; }

typedef struct Edit {
    uint16_t offset;
    uint8_t original, patched;
    unsigned flag; /* WARP_* that asks for this edit */
} Edit;

#define WARP_INDOORS 1u       /* buildings open, pig rooms closed */
#define WARP_BARON_ANYTIME 2u /* Baron without events 0x31 / 0x32 */

/* Charity Wings (item 0x07) rule list, entries 0..29 */
static const uint8_t k_wings[240] = {
    0x03,0x00,0x09,0x01,0xb3,0x00,0xff,0x00, 0x03,0x00,0x09,0x01,0x15,0x00,0x00,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x06,0x00,0x0a,0x01,0x70,0x00,0x01,0x00,
    0x06,0x00,0x09,0x01,0xb5,0x00,0x00,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
    0x09,0x00,0x09,0x00,0x14,0x00,0x00,0x00, 0x09,0x00,0x09,0x00,0x14,0x00,0xff,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x0c,0x00,0x09,0x00,0x2e,0x00,0x00,0x00,
    0x0c,0x00,0x09,0x00,0x2e,0x00,0xff,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
    0x0f,0x00,0x09,0x00,0x31,0x00,0x00,0x00, 0x0f,0x00,0x09,0x00,0x31,0x00,0xff,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x12,0x00,0x09,0x00,0x32,0x00,0x00,0x00,
    0x12,0x00,0x09,0x00,0x32,0x00,0xff,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
    0x15,0x00,0x05,0x01,0x02,0x00,0x00,0x00, 0x15,0x00,0x06,0x01,0x02,0x00,0x00,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x1d,0x00,0x0a,0x00,0x07,0x00,0x03,0x00,
    0x1d,0x00,0x09,0x00,0x31,0x00,0x01,0x00, 0x1d,0x00,0x08,0xff,0x00,0x00,0x00,0x00,
    0x1b,0x00,0x05,0x00,0x04,0x00,0x00,0x00, 0x1b,0x00,0x05,0x00,0x0c,0x00,0x00,0x00,
    0xff,0xff,0x01,0xff,0x00,0x00,0x00,0x00, 0x1d,0x00,0x06,0x05,0x04,0x00,0x00,0x00,
    0xff,0xff,0x01,0xff,0x00,0x00,0x00,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
};

/* Baron (item 0x0E) rule list, entries 0..26 */
static const uint8_t k_baron[216] = {
    0x03,0x00,0x09,0x01,0xb3,0x00,0xff,0x00, 0x03,0x00,0x09,0x01,0x15,0x00,0x00,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x06,0x00,0x0a,0x01,0x70,0x00,0x01,0x00,
    0x06,0x00,0x09,0x01,0xb5,0x00,0x00,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
    0x09,0x00,0x09,0x00,0x14,0x00,0x00,0x00, 0x09,0x00,0x09,0x00,0x14,0x00,0xff,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x0c,0x00,0x09,0x00,0x2e,0x00,0x00,0x00,
    0x0c,0x00,0x09,0x00,0x2e,0x00,0xff,0x00, 0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
    0x1a,0x00,0x09,0x01,0x31,0x00,0xff,0x00, 0x1a,0x00,0x09,0x01,0x32,0x00,0xff,0x00,
    0x1a,0x00,0x0a,0x00,0x07,0x00,0x03,0x00, 0x1a,0x00,0x09,0x00,0x31,0x00,0x01,0x00,
    0x1a,0x00,0x08,0xff,0x00,0x00,0x00,0x00, 0x1a,0x00,0x11,0xff,0x00,0x00,0x00,0x00,
    0x15,0x00,0x05,0x01,0x02,0x00,0x00,0x00, 0x15,0x00,0x06,0x01,0x02,0x00,0x00,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00, 0x18,0x00,0x05,0x00,0x04,0x00,0x00,0x00,
    0x18,0x00,0x05,0x00,0x0c,0x00,0x00,0x00, 0xff,0xff,0x01,0xff,0x00,0x00,0x00,0x00,
    0x1a,0x00,0x06,0x05,0x04,0x00,0x00,0x00, 0xff,0xff,0x01,0xff,0x00,0x00,0x00,0x00,
    0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,
};

static const Edit k_wings_edits[] = {
    { 18 * 8 + 2, 5, 1, WARP_INDOORS },  /* area != 2 -> always: no prison rule */
    { 24 * 8 + 4, 4, 14, WARP_INDOORS }, /* area == 4  -> area == 14 */
    { 25 * 8 + 4, 12, 14, WARP_INDOORS },/* area == 12 -> area == 14 */
    { 27 * 8 + 4, 4, 0, WARP_INDOORS },  /* section >= 4 -> >= 0: every pig room */
};
static const Edit k_baron_edits[] = {
    { 12 * 8 + 2, 9, 0, WARP_BARON_ANYTIME }, /* event 0x31 != FF -> never */
    { 13 * 8 + 2, 9, 0, WARP_BARON_ANYTIME }, /* event 0x32 != FF -> never */
    { 18 * 8 + 2, 5, 1, WARP_INDOORS },
    { 21 * 8 + 4, 4, 14, WARP_INDOORS },
    { 22 * 8 + 4, 12, 14, WARP_INDOORS },
    { 24 * 8 + 4, 4, 0, WARP_INDOORS },
};
#define N_WINGS_EDITS (sizeof k_wings_edits / sizeof *k_wings_edits)
#define N_BARON_EDITS (sizeof k_baron_edits / sizeof *k_baron_edits)

static uint32_t s_found; /* Wings list address of the loaded menu, or 0 */

/* Checks if a list of the menu is at an address, changed or not. */
static int is_list(uint32_t at, const uint8_t *list, unsigned size, const Edit *edits, unsigned n_edits)
{
    for (unsigned i = 0; i < size; ++i) {
        uint8_t have = rd8(at + i);
        if (have == list[i])
            continue;
        unsigned e = 0;
        while (e < n_edits && !(edits[e].offset == i && edits[e].patched == have))
            ++e;
        if (e == n_edits)
            return 0;
    }
    return 1;
}

/* Checks if the menu's lists are at an address. */
static int lists_at(uint32_t wings)
{
    return is_list(wings, k_wings, sizeof k_wings, k_wings_edits, N_WINGS_EDITS) &&
           is_list(wings + BARON_FROM_WINGS, k_baron, sizeof k_baron, k_baron_edits, N_BARON_EDITS);
}

/* Changes the lists for the options that are on. */
static void patch(uint32_t at, const Edit *edits, unsigned n, unsigned flags)
{
    for (unsigned e = 0; e < n; ++e)
        if ((edits[e].flag & flags) && rd8(at + edits[e].offset) == edits[e].original)
            wr8(at + edits[e].offset, edits[e].patched);
}

/* Looks for the menu's lists in memory. */
static uint32_t find_lists(void)
{
    for (uint32_t a = SCAN_LO; a < SCAN_HI; a += 4)   /* the list starts with "03 00 09 01 b3 00 ff 00" */
        if (rd32(a) == 0x01090003u && rd32(a + 4) == 0x00FF00B3u && lists_at(a))
            return a;
    return 0;
}

/* patch the warp rules of the item menu that is open (WARP_* flags); shared with the Archipelago client later.
   Edits are never undone while that menu stays loaded, so two callers add up.  Cheap when no menu is open. */
void port_warp_rules_apply(unsigned flags)
{
    if (rd8(GAME_STATE_3) != 3) {
        s_found = 0;
        return;
    }
    if (!s_found || !lists_at(s_found))
        s_found = find_lists();
    if (!s_found)
        return;
    patch(s_found, k_wings_edits, N_WINGS_EDITS, flags);
    patch(s_found + BARON_FROM_WINGS, k_baron_edits, N_BARON_EDITS, flags);
}

/* ------------------------------------------------------------------------------------------------ every vblank
   (shims/psyq.c port_vblank, after the --poke writes) */
extern void port_ft_vblank(void);
extern void port_ft_configure(int on, int cutscenes, int speed);
static int ft_on, ft_cut, ft_speed = 4;
int port_ap_active;   /* the Archipelago client is connected (Fast Tomba stands some skips down then) */
int tomba_ap_active(void) { return port_ap_active; }

extern void port_ap_vblank(void), port_tracker_vblank(void);
extern int port_ap_arg(const char *a);

/* Runs the mods on every frame. */
void port_fuzzy_vblank(void)
{
    port_ap_vblank();   /* runtime/fuzzy_ap.c: nothing unless --archipelago / --solo-randomizer / --check-tracker */
    port_tracker_vblank();   /* runtime/fuzzy_tracker.c: nothing unless --check-tracker */
    port_ft_vblank();
    if (port_warp_anywhere)
        port_warp_rules_apply(port_warp_anywhere);
}

/* main.c's option loop: 1 when the switch is one of ours */
int port_fuzzy_arg(const char *a)
{
    if (!strcmp(a, "--hold-skip-text")) { port_hold_skip_text = 1; return 1; }
    if (!strcmp(a, "--instant-text")) { port_instant_text = 1; return 1; }
    if (!strcmp(a, "--fast-tomba")) {
        extern int port_skip_all;
        ft_on = 1;
        ft_cut = 1;   /* one tick in the launcher: the faster cutscene waits come with it (user, 2026-12-23) */
        port_skip_all = 1;   /* every movie, the logos and intro too (the recomp option skip-fmvs), with or without
                                --skip-intro, which by itself skips only those before the game starts */
        port_ft_configure(ft_on, ft_cut, ft_speed);
        return 1;
    }
    if (!strncmp(a, "--fast-tomba-cutscenes", 22)) {   /* --fast-tomba-cutscenes[=4|8|max] */
        ft_cut = 1;
        ft_speed = !strcmp(a + 22, "=max") ? 0 : !strcmp(a + 22, "=8") ? 8 : 4;
        port_ft_configure(ft_on, ft_cut, ft_speed);
        return 1;
    }
    if (!strcmp(a, "--warp-anywhere")) { port_warp_anywhere |= WARP_INDOORS; return 1; }
    return port_ap_arg(a);
}
