/* Fast Tomba (SCUS-94236): shorter events.
 *
 * Skip event pauses. Tomba's event scripts run on a small bytecode machine
 * (object at *(8009E458): script position +0x8A, variables +0x1090; script
 * base at *(8009C974)). A pause is written as
 *     set   var[n] = frames          (opcode at 8003C1DC)
 *     loop: yield (0xAB); dec var[n]; if > 0 goto loop   (op 0x11, 8003C304)
 * so the loop runs once per frame. When everything between the branch target
 * and the loop op is a yield, the loop has no body: it only waits. Before its
 * decrement
 * (8003C338: addiu v0,v0,-1, v0 = the variable) this plugin sets such a wait
 * to 1, so it ends on the frame it is reached and the script carries on with
 * whatever comes next (more text, or handing control back to Tomba).
 * Loops with a body (walking, animation steps) are left alone.
 *
 * Fast cutscene sleeps. Scripted actions (an NPC leaping off a roof, walking
 * in) play while the script sleeps a fixed number of frames: run state +0x88
 * = 2, counter +0x11D0 counted up to +0x11D4. The main event object (8009EBA8)
 * has its own run loop, whose count tick (8003CAA0: lw v0,8009FD78) runs only
 * while it sleeps; other script objects (8003C604) are left alone. The
 * player is usually not in control then; area scripts also sleep in ambient
 * loops during free play, so it acts only while the cutscene lock 8009BCA7
 * is set. On each such frame this plugin asks
 * the host to fast-forward (option cutscene-speed: max = host speed, so a
 * 70-frame NPC leap is over in a blink; or 8x / 4x). The whole game runs
 * faster, so the animation and the sleep stay in step and every frame of the
 * game's own logic still runs; the player's own fast-forward still wins.
 *
 * Skip FMVs: the same runtime switch the Skip FMVs mod uses (end every movie
 * through Tomba's own completion logic), so one mod covers every cutscene.
 * Left untouched when off. If the Skip FMVs mod is also on with its Any%
 * setting, it re-decides per movie every frame and so has the last word.
 */
#include "fuzzy_shim.h"
#include <string.h>
#include <stdio.h>

#define PKG "tomba.enhancement.fast-tomba"
#define FEATURE "fast-tomba"
#define PLUGIN "tomba.fast-tomba"

#define DEC_LOOP_DECREMENT 0x8003C338u
#define DEC_LOOP_INSTRUCTION 0x2442FFFFu /* addiu v0,v0,-1 */
#define SCRIPT_YIELD 0xABu /* opcode: end this frame */
#define CUTSCENE_LOCK 0x8009BCA7u /* nonzero while a cutscene holds Tomba (script 9C / 97) */
#define EVENT_NEW_GAME 0x8009C10Cu /* event 0: set by the game's new-game setup */
#define EVENT_WISE_MAN 0x8009C10Du /* event 1: The 100 Year Old Wise Man */
#define SLEEP_TICK 0x8003CAA0u
#define SLEEP_TICK_INSTRUCTION 0x8C42FD78u /* lw v0,0x11D0 of the event object (8009FD78) */
/* The run loop has four copies of the same tick, one per branch (taken by
 * section: e.g. Dwarf Forest section 2 uses the second, the dwarf village
 * the third). */
static const uint32_t k_sleep_ticks[] = { 0x8003CAA0u, 0x8003CB90u, 0x8003CC84u, 0x8003CD6Cu };

enum { REG_V0 = 2, REG_A0 = 4, REG_A1 = 5 };

static int s_skip_pauses = 1;
static int s_fast_sleeps = 0;
static uint32_t s_cutscene_speed = 4; /* 0 = host speed */

/* Ends a waiting loop of the scripts at once. */
static void dec_loop(struct CPUState* cpu, uint32_t pc) {
    (void)pc;
    if (!s_skip_pauses || (int32_t)cpu->gpr[REG_V0] <= 1)
        return;
    uint32_t object = cpu->gpr[REG_A1];
    uint32_t script = cpu->gpr[REG_A0];
    uint32_t at = psx_mod_read_half(object + 0x8Au);
    uint32_t target = psx_mod_read_byte(script + at + 2u) |
                      ((uint32_t)psx_mod_read_byte(script + at + 3u) << 8);
    /* A pure wait jumps back over nothing but "yield one frame" ops (0xAB):
     *     2FB: AB            yield
     *     2FC: 11 n FB 02    dec var[n]; if > 0 goto 2FB */
    if (target > at || at - target > 8u)
        return;
    for (uint32_t i = target; i < at; ++i)
        if (psx_mod_read_byte(script + i) != SCRIPT_YIELD)
            return;
    cpu->gpr[REG_V0] = 1; /* decremented to 0: the wait is over */
}

/* ---- Scene skips: one event at a time, keyed on the script bytes ----
 *
 * The area script runs every frame; an event step that waits on an actor
 * sleeps with op 2C n right after the command that started the action. On
 * such a sleep the plugin compares the bytes just before the script position
 * with a known event, and if they match, puts the actor where the action
 * would leave it and ends the sleep, so the step carries on at once. */
#define SCRIPT_BASE 0x8009C974u   /* pointer to the area script */
#define SCRIPT_POS 0x8009EC32u    /* event object 8009EBA8 + 0x8A */
#define SLEEP_COUNT 0x8009FD78u   /* + 0x11D0 */
#define SLEEP_LIMIT 0x8009FD7Cu   /* + 0x11D4 */
#define ACTOR_TABLE 0x8009E640u   /* actor pointers, script actor index */

static int s_skip_scenes = 1;

/* Checks if the current script holds these commands at a place. */
static int script_matches(uint32_t pos, const uint8_t* sig, uint32_t len) {
    uint32_t base = psx_mod_read_ptr(SCRIPT_BASE);
    if (pos < len || (base >> 24) != 0x80u)
        return 0;
    for (uint32_t i = 0; i < len; ++i)
        if (psx_mod_read_byte(base + pos - len + i) != sig[i])
            return 0;
    return 1;
}

/* Ends the current wait of a script. */
static void end_sleep(void) {
    uint32_t limit = psx_mod_read_word(SLEEP_LIMIT);
    if (limit > 0)
        psx_mod_write_word(SLEEP_COUNT, limit - 1); /* the tick adds 1 */
}

/* The 100 Year Old Wise Man (Village of All Beginning, opening): he leaps
 * off his roof while the script sleeps 70 frames. Script (area base):
 *   05 03 {0,4,0}  81           actor 0: action 4 (the leap)
 *   2C 46                       sleep 70        <- position 297
 * The next step waits until he is low enough, then he talks and the event
 * banner shows. Skip: put him on his landing spot (x 127, y just above the
 * ground at -60, z 0) falling, and end the sleep; he lands the next frame. */
static const uint8_t k_wise_man_leap[] = {
    0x05, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x04, 0x00,
    0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x81, 0x2C, 0x46,
};

/* Shortens the wise man's jump. */
static void skip_wise_man_leap(uint32_t pos) {
    if (!script_matches(pos, k_wise_man_leap, sizeof k_wise_man_leap))
        return;
    uint32_t actor = psx_mod_read_ptr(ACTOR_TABLE);
    if ((actor >> 24) != 0x80u || psx_mod_read_half(actor + 0x74) != 4)
        return;
    psx_mod_write_half(actor + 0x12, 127);
    psx_mod_write_half(actor + 0x16, (uint16_t)-62);
    psx_mod_write_half(actor + 0x1A, 0);
    psx_mod_write_half(actor + 0x7E, 1736); /* falling speed at the end */
    end_sleep();
}

/* Plain waits in the same opening: he stands on the roof (sleep 10, then
 * sleep 20 after actor 0x16B's step) and stands still after landing (sleep
 * 25). Nothing moves on these, so they just end. */
static const uint8_t k_roof_wait_1[] = {
    0x05, 0x02, 0x01, 0x6B, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x92, 0x2C, 0x0A,
};
static const uint8_t k_roof_wait_2[] = {
    0x05, 0x02, 0x01, 0x6B, 0x01, 0x00, 0x00, 0x01, 0x04, 0x00, 0x00, 0x00,
    0x92, 0x2C, 0x14,
};
static const uint8_t k_landed_wait[] = {
    0x05, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x89, 0x2C, 0x19,
};
static const struct { const uint8_t* sig; uint32_t len; } k_plain_waits[] = {
    { k_roof_wait_1, sizeof k_roof_wait_1 },
    { k_roof_wait_2, sizeof k_roof_wait_2 },
    { k_landed_wait, sizeof k_landed_wait },
};

/* Skips the waits of the scripts in the list. */
static void skip_plain_waits(uint32_t pos) {
    for (unsigned i = 0; i < sizeof k_plain_waits / sizeof *k_plain_waits; ++i)
        if (script_matches(pos, k_plain_waits[i].sig, k_plain_waits[i].len)) {
            end_sleep();
            return;
        }
}

/* The opening: a new game starts with the 100 Year Old Wise Man on his roof
 * ("Hey, you with the pink hair!", leap, talk, banner). The village script
 * begins
 *   12 02 AB  2C 3C                      sleep 60        <- position 5
 *   05 01 {5} 91  ...                    var 5: 0 = play the opening
 * and the opening ends at position 677 with its own wrap-up:
 *   05 02 {5,4} 92                       var 5 = 4 (done)
 *   ... send him home, 8F/9C/97: Tomba back in normal play, goto 808.
 * On a new game (var 5 still 0) the first sleep jumps straight to that
 * wrap-up, with event 1 already found so no banner shows. */
#define SCRIPT_VAR_OPENING 0x8009C211u
#define OPENING_WRAP_UP 677u
static const uint8_t k_opening_start[] = { 0x12, 0x02, 0xAB, 0x2C, 0x3C };
static const uint8_t k_opening_wrap_up[] = {
    0x05, 0x02, 0x01, 0x05, 0x00, 0x00, 0x00, 0x01, 0x04, 0x00, 0x00, 0x00, 0x92,
};

/* Skips the scene at the start of the game. */
static void skip_opening_scene(uint32_t pos) {
    if (pos != sizeof k_opening_start || psx_mod_read_byte(0x8009BCC8u) != 0 ||
        psx_mod_read_byte(0x8009BCCAu) != 0 ||
        psx_mod_read_byte(SCRIPT_VAR_OPENING) != 0 ||
        psx_mod_read_byte(EVENT_WISE_MAN) != 0 ||
        !script_matches(pos, k_opening_start, sizeof k_opening_start) ||
        !script_matches(OPENING_WRAP_UP + sizeof k_opening_wrap_up, k_opening_wrap_up,
                        sizeof k_opening_wrap_up))
        return;
    psx_mod_write_byte(EVENT_WISE_MAN, 1); /* event 1 found: 0 AP, no banner */
    psx_mod_write_half(SCRIPT_POS, OPENING_WRAP_UP);
    end_sleep();
}

/* The puppy on the bridge (Dwarf Forest, area 1 section 2, past the house):
 * walking right the first time (script var 7 = 0), the script locks Tomba
 * and walks the dog (actor 0) slowly across in four legs. Script:
 *   53: 05 01 {1} 9C   05 02 {5,0} 97   05 02 {0x16B,0} 92   2C 05  <- 89
 *   ... the legs (loop at 123) ...
 *  351: 05 01 {0} 82   08 86 01         the dog leaves; goto 390
 *  390: 05 01 {0} 9C   05 02 {1,0} 97   05 02 {7,1} 92   Tomba back, var 7 = 1
 * On the first sleep the script jumps to 351: the dog is gone (it waits at
 * the top of the spores, as after the walk) and Tomba plays on. */
#define PUPPY_SECTION 2u
#define PUPPY_SLEEP_POS 89u
#define PUPPY_LEAVES 351u
static const uint8_t k_puppy_start[] = {
    0x05, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x9C, 0x05, 0x02, 0x01, 0x05,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x97, 0x05, 0x02, 0x01,
    0x6B, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x92, 0x2C, 0x05,
};
static const uint8_t k_puppy_leaves[] = {
    0x05, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x82, 0x08, 0x86, 0x01,
    0x05, 0x03, 0x01, 0x4F,
};
static const uint8_t k_puppy_done[] = {
    0x05, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x9C, 0x05, 0x02, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x97, 0x05, 0x02, 0x01,
    0x07, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x92,
};

/* Skips the walk of the puppy. */
static void skip_puppy_walk(uint32_t pos) {
    if (pos != PUPPY_SLEEP_POS || psx_mod_read_byte(0x8009BCC8u) != 1 ||
        psx_mod_read_byte(0x8009BCCAu) != PUPPY_SECTION ||
        !script_matches(pos, k_puppy_start, sizeof k_puppy_start) ||
        !script_matches(PUPPY_LEAVES + sizeof k_puppy_leaves, k_puppy_leaves,
                        sizeof k_puppy_leaves) ||
        !script_matches(390u + sizeof k_puppy_done, k_puppy_done, sizeof k_puppy_done))
        return;
    psx_mod_write_half(SCRIPT_POS, PUPPY_LEAVES);
    end_sleep();
}

/* A Lost Child (dwarf village, area 2): the child leads Tomba back and the
 * script runs three steps side by side - var 0x1C walks Tomba (locked with
 * 97(4,3)), var 0x24 walks the child, var 0x25 brings the parent over, says
 * "you're the one that helped my boy!", gives the Cheese (op A2, item 0x37),
 * clears event 0x0E (8F: banner, 2000 AP), sends the parent off and only
 * then (position 13903) hands Tomba back - about 10 s locked. On the first
 * sleep of the var 0x1C step (position 13012) the plugin does what the
 * scene does - event 0x0E cleared (+2000, the game's clear table), the
 * Cheese given, the two walking steps marked done - and jumps to the end of
 * the parent's step 3 (position 13806):
 *   05 01 {0x1C} 82 AB   05 02 {0x25,4} 92   08 ->13941 (AB, back to the switch)
 * so the child leaves as in the game (left standing, talking to him locks the
 * game). The plugin then turns var 0x25 from 4 to 5 before the switch reads
 * it again, which skips the parent's walk (step 4) and runs step 5 (13903):
 *   05 01 {0x1D} 82   05 02 {1,0} 97   05 02 {0x25,6} 92   parent gone, Tomba
 * back, step over. Left alone while Archipelago is connected (the Cheese and
 * the event are its locations). */
#define LOST_CHILD_AREA 2u
#define LOST_CHILD_SLEEP_POS 13012u
#define LOST_CHILD_WRAP_UP 13903u
#define LOST_CHILD_CHILD_LEAVES 13806u
#define EVENT_LOST_CHILD 0x8009C11Au /* event 0x0E */
#define LOST_CHILD_CLEAR_AP 2000u
#define ITEM_CHEESE 0x37u
#define VAR_LOST_CHILD_TOMBA 0x8009C228u  /* var 0x1C: 5 = done */
#define VAR_LOST_CHILD_CHILD 0x8009C230u  /* var 0x24: 3 = done */
#define VAR_LOST_CHILD_PARENT 0x8009C231u /* var 0x25: 6 = done */
static const uint8_t k_lost_child_start[] = {
    0x05, 0x02, 0x01, 0x1C, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x92, 0x08, 0x45, 0x33, 0x2C, 0x3C,
};
static const uint8_t k_lost_child_child_leaves[] = {
    0x05, 0x01, 0x01, 0x1C, 0x00, 0x00, 0x00, 0x82, 0xAB, 0x05, 0x02, 0x01,
    0x25, 0x00, 0x00, 0x00, 0x01, 0x04, 0x00, 0x00, 0x00, 0x92, 0x08, 0x75,
    0x36,
};
static int s_lost_child_pending;
static const uint8_t k_lost_child_wrap_up[] = {
    0x05, 0x01, 0x01, 0x1D, 0x00, 0x00, 0x00, 0x82, 0x05, 0x02, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x97, 0xAB, 0x05, 0x02,
    0x01, 0x25, 0x00, 0x00, 0x00, 0x01, 0x06, 0x00, 0x00, 0x00, 0x92,
};

extern int tomba_ap_active(void);
static void give_countable(uint8_t id);
static void clear_event(uint32_t flag, uint32_t found_ap, uint32_t clear_ap);

/* Skips the scene of the lost child. */
static void skip_lost_child(uint32_t pos) {
    if (pos != LOST_CHILD_SLEEP_POS || psx_mod_read_byte(0x8009BCC8u) != LOST_CHILD_AREA ||
        tomba_ap_active() || psx_mod_read_byte(EVENT_LOST_CHILD) == 0xFFu ||
        !script_matches(pos, k_lost_child_start, sizeof k_lost_child_start) ||
        !script_matches(LOST_CHILD_CHILD_LEAVES + sizeof k_lost_child_child_leaves,
                        k_lost_child_child_leaves, sizeof k_lost_child_child_leaves) ||
        !script_matches(LOST_CHILD_WRAP_UP + sizeof k_lost_child_wrap_up,
                        k_lost_child_wrap_up, sizeof k_lost_child_wrap_up))
        return;
    clear_event(EVENT_LOST_CHILD, 0, LOST_CHILD_CLEAR_AP);
    if (psx_mod_read_byte(0x8009C40Cu + ITEM_CHEESE) == 0)
        give_countable(ITEM_CHEESE);
    psx_mod_write_byte(VAR_LOST_CHILD_TOMBA, 5);
    psx_mod_write_byte(VAR_LOST_CHILD_CHILD, 3);
    psx_mod_write_byte(VAR_LOST_CHILD_PARENT, 3);
    psx_mod_write_half(SCRIPT_POS, LOST_CHILD_CHILD_LEAVES);
    s_lost_child_pending = 1;
    end_sleep();
}

/* vblank: the child has left (var 0x25 = 4): go straight to step 5. */
static void lost_child_parent_leaves(void) {
    if (!s_lost_child_pending)
        return;
    if (psx_mod_read_byte(0x8009BCC8u) != LOST_CHILD_AREA) {
        s_lost_child_pending = 0;
        return;
    }
    if (psx_mod_read_byte(VAR_LOST_CHILD_PARENT) == 4) {
        psx_mod_write_byte(VAR_LOST_CHILD_PARENT, 5);
        s_lost_child_pending = 0;
    }
}

/* The dwarves' gathering (area 2): once A Lost Child is cleared and every
 * dwarf is found, the village script starts step 0x22 (12 22, guarded by
 * script var 0x38 == 0): the rescued dwarves walk over one by one and talk,
 * Tomba locked ~40 s; it ends by setting var 0x38 = 1 and changes nothing
 * else that is saved. Var 0x38 is set as soon as the event is cleared. */
#define VAR_GATHERING_DONE 0x8009C244u

/* Skips the scene in which the dwarfs come together. */
static void skip_dwarf_gathering(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(0x8009BCC8u) != LOST_CHILD_AREA ||
        psx_mod_read_byte(EVENT_LOST_CHILD) != 0xFFu ||
        psx_mod_read_byte(VAR_GATHERING_DONE) != 0)
        return;
    psx_mod_write_byte(VAR_GATHERING_DONE, 1);
}

/* Advance the running sleep by speed - 1 extra frames (the tick adds the
 * last one); never past limit - 1, so the game's own tick ends it. */
static void shorten_sleep(uint32_t speed) {
    uint32_t limit = psx_mod_read_word(SLEEP_LIMIT);
    uint32_t count = psx_mod_read_word(SLEEP_COUNT);
    if (limit == 0 || count + 1 >= limit)
        return;
    uint32_t next = speed == 0 ? limit - 1 : count + (speed - 1);
    if (next > limit - 1)
        next = limit - 1;
    psx_mod_write_word(SLEEP_COUNT, next);
}

/* Runs on every wait of a script and skips the scenes that are known. */
static void sleep_tick(struct CPUState* cpu, uint32_t pc) {
    (void)cpu;
    (void)pc;
    if (s_skip_scenes) {
        uint32_t pos = psx_mod_read_half(SCRIPT_POS);
        skip_opening_scene(pos);
        skip_puppy_walk(pos);
        skip_lost_child(pos);
        skip_wise_man_leap(pos);
        skip_plain_waits(pos);
    }
    /* Area scripts also sleep in ambient loops while Tomba plays (the
     * village loops a 60-frame sleep forever, the 100 Year Old Man's room
     * too), so only while a cutscene holds him. (8009BAA3, used before, is a
     * sound voice flag, not input: it stayed 0 in free play after some room
     * changes and left the game fast-forwarding until a sound played.) */
    /* Shorter waits, not fast-forward: while a cutscene holds Tomba the
     * event script's sleeps count down s_cutscene_speed frames per frame
     * (0 = end at once). The game itself runs at normal speed, so music and
     * sound keep playing (fast-forward has to drop host audio). Only the
     * pauses between script steps shrink; a step that waits for an actor to
     * arrive still waits for it. */
    if (s_fast_sleeps && psx_mod_read_byte(CUTSCENE_LOCK) != 0)
        shorten_sleep(s_cutscene_speed);
}

/* ---- I Can't Swim (Ol' Pond) ----
 * Normally Tomba rides a turtle shell across the pond, the guard knocks him
 * in and he can't swim: the event is found (state 1, +500 AP; it is only
 * cleared, FF, once he learns to swim - FF here would let him swim), he is
 * put back on the shell, the guard says "Trust me, you're not up to it yet"
 * and throws the Bananas (the "Drown" pickup). What it leaves behind (traced):
 *   event 0x08 (8009C114) = 1, script var 0x1B (8009C227) = 3,
 *   script var 0x165 (8009C371) = 1, Drown bit 8009BF12 & 0x04,
 *   Bananas (item 0x03) and 500 AP (8009BCD4).
 * All of it is written anywhere in the village outside the pond section, so
 * a game starts with the event found and the pond builds itself in its
 * after-event state: no shell ride. A pond event already under way (var 0x1B
 * not 0) is left alone. */
#define AREA 0x8009BCC8u
#define SECTION 0x8009BCCAu
#define NEXT_AREA 0x8009C0FCu
#define NEXT_SECTION 0x8009C0FEu
#define POND_SECTION 5u
#define EVENT_I_CANT_SWIM 0x8009C114u
#define EVENT_FOUND 1u
#define POND_STAGE 0x8009C227u   /* script var 0x1B: 3 = event over */
#define POND_TALKED 0x8009C371u  /* script var 0x165: guard's last line said */
#define DROWN_PICKUP 0x8009BF12u /* bit 0x04: the pond's Bananas taken */
#define AP_COUNT 0x8009BCD4u
#define INV_AMOUNT 0x8009C40Cu   /* + item id */
#define INV_STACK 0x8009C50Cu    /* 255 item ids, newest first */
#define INV_COUNT 0x8009C60Cu
#define ITEM_BANANAS 0x03u
#define POND_AP 500u
#define AP_MAX 99999999u

extern int tomba_ap_active(void);

/* Gives the player one more of an item that is counted. */
static void give_countable(uint8_t id) {
    uint8_t count = psx_mod_read_byte(INV_COUNT);
    uint8_t amount = psx_mod_read_byte(INV_AMOUNT + id);
    int have = amount > 0;
    for (uint32_t i = 0; i < count && !have; ++i)
        have = psx_mod_read_byte(INV_STACK + i) == id;
    if (amount < 99)
        psx_mod_write_byte(INV_AMOUNT + id, (uint8_t)(amount + 1));
    if (have || count >= 0xFF)
        return;
    for (uint32_t i = 0xFE; i > 0; --i) /* shift the stack along */
        psx_mod_write_byte(INV_STACK + i, psx_mod_read_byte(INV_STACK + i - 1));
    psx_mod_write_byte(INV_STACK, id);
    psx_mod_write_byte(INV_COUNT, (uint8_t)(count + 1));
}

/* As the game's own adder (80029548): AP milestones (table 8007C290, ends
 * with -1) crossed raise the vitality cap (8009BCE8 += 3, at most 99; the
 * milestone's index + 2 to 8009BCDB), and the HUD digits (800B07AC, 8 digits,
 * most significant first) are refreshed - else the HUD shows the old total. */
#define AP_MILESTONES 0x8007C290u
#define AP_LEVEL 0x8009BCDBu
#define VITALITY_MAX 0x8009BCE8u
#define AP_HUD_DIGITS 0x800B07ACu

/* Gives the player adventure points. */
static void add_ap(uint32_t points) {
    uint32_t old = psx_mod_read_word(AP_COUNT);
    uint32_t ap = old + points;
    if (ap > AP_MAX)
        ap = AP_MAX;
    for (uint32_t i = 0; i < 16; ++i) {
        uint32_t milestone = psx_mod_read_word(AP_MILESTONES + i * 4);
        if (milestone == 0xFFFFFFFFu)
            break;
        if (old < milestone && ap >= milestone) {
            uint32_t vitality = psx_mod_read_byte(VITALITY_MAX) + 3u;
            psx_mod_write_byte(AP_LEVEL, (uint8_t)(i + 2));
            psx_mod_write_byte(VITALITY_MAX, (uint8_t)(vitality > 99 ? 99 : vitality));
        }
    }
    psx_mod_write_word(AP_COUNT, ap);
    uint32_t v = ap;
    for (int i = 7; i >= 0; --i) {
        psx_mod_write_byte(AP_HUD_DIGITS + (uint32_t)i, (uint8_t)(v % 10));
        v /= 10;
    }
}

/* Skips the scene in which the player says that they can not swim. */
static void skip_i_cant_swim(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0 ||
        psx_mod_read_byte(EVENT_NEW_GAME) == 0 ||
        psx_mod_read_byte(SECTION) == POND_SECTION ||
        psx_mod_read_byte(EVENT_I_CANT_SWIM) != 0 ||
        psx_mod_read_byte(POND_STAGE) != 0)
        return;
    psx_mod_write_byte(EVENT_I_CANT_SWIM, EVENT_FOUND);
    psx_mod_write_byte(POND_STAGE, 3);
    psx_mod_write_byte(POND_TALKED, 1);
    add_ap(POND_AP);
    uint8_t taken = psx_mod_read_byte(DROWN_PICKUP);
    if (!(taken & 0x04)) {
        psx_mod_write_byte(DROWN_PICKUP, (uint8_t)(taken | 0x04));
        /* With Archipelago the client turns the pickup into a location check
         * and gives whatever it holds. */
        if (!tomba_ap_active())
            give_countable(ITEM_BANANAS);
    }
}

/* ---- Clear the Fog ----
 * Once the opening is over (event 1 found), Clear the Fog (event 2) is marked
 * found as well (500 AP, the game's own table at 80077540): the event-found
 * routine (8001E220) then shows no "!" and no banner at the fog, and the
 * fog's message waits for nothing. */
#define EVENT_CLEAR_FOG 0x8009C10Eu
#define CLEAR_FOG_FOUND_AP 500u

/* Gives the event that clears the fog without its scene. */
static void grant_clear_fog(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0)
        return;
    if (psx_mod_read_byte(EVENT_WISE_MAN) != 0 && psx_mod_read_byte(EVENT_CLEAR_FOG) == 0) {
        psx_mod_write_byte(EVENT_CLEAR_FOG, EVENT_FOUND);
        add_ap(CLEAR_FOG_FOUND_AP);
    }
}

/* ---- Branch tips ----
 * The first branch Tomba hangs from shows "You can swing while you hang from
 * a tree branch!", then his first swing "Press the X button to jump...". The
 * village's tip checker (area code at 8013755C) runs on one saved byte:
 * 0 = wait for a hang, 1 = swing tip shown, wait for a swing, 2 = done (it
 * removes itself). Marking it done in the starting village skips both. */
#define BRANCH_TIPS 0x8009C36Du
#define BRANCH_TIPS_DONE 2u

/* Skips the advice on the branches. */
static void skip_branch_tips(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0)
        return;
    if (psx_mod_read_byte(BRANCH_TIPS) < BRANCH_TIPS_DONE)
        psx_mod_write_byte(BRANCH_TIPS, BRANCH_TIPS_DONE);
}

/* ---- The villager by the Kokka egg ----
 * Walking right past the egg house, a villager walks along its roof, leaps
 * down and asks "Ohh, heading off to the old man's hut already?". The
 * village script runs this as states of script variable 6 (saved byte
 * 8009C20C + 6): 0 = not yet, 1..5 = walk, leap, land, talk, 6 = done. In
 * state 0 nothing of it has started (he is not even spawned), so once the
 * opening (the 100 Year Old Wise Man, event 1) has begun, state 0 becomes 6
 * and the scene never plays. Every later save has it at 6. It waits until the
 * opening talk is over (Tomba free, no cutscene lock): the Archipelago client
 * takes byte 6 still 0 when the guide's Blackjack arrives as a new game (it
 * removes the Blackjack and sets up open world / entrances then). */
#define SCRIPT_VAR_ROOF_MAN 0x8009C212u
#define ROOF_MAN_DONE 6u
#define CUTSCENE_FLAG_A7 0x8009BCA7u
#define TOMBA_STATE 0x800A539Cu

/* Skips the talk of the man on the roof. */
static void skip_roof_man(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0 ||
        psx_mod_read_byte(SECTION) != 0 ||
        psx_mod_read_byte(EVENT_WISE_MAN) == 0 ||
        psx_mod_read_byte(TOMBA_STATE) != 1 || psx_mod_read_byte(CUTSCENE_FLAG_A7) != 0)
        return;
    if (psx_mod_read_byte(SCRIPT_VAR_ROOF_MAN) == 0)
        psx_mod_write_byte(SCRIPT_VAR_ROOF_MAN, ROOF_MAN_DONE);
}

/* ---- The hungry monkey starts up the tree ----
 * The monkey (object type 0x15) waits on the pig until Tomba comes near, then
 * hops up into the big tree. The village spawner (area code near 801374A8)
 * reads saved byte 8009C376 (script var 0x16A): 0 = on the pig (x 320,
 * y -50, +0x2E 1, sub-state +3 = 99), otherwise at the top (x 312, y -284,
 * +0x2E 0, +3 = 0). After the opening, the byte is set; a monkey already
 * waiting on the pig is put where the spawner would put him up the tree. */
#define MONKEY_UP 0x8009C376u
/* Object memory: Tomba's block from 800A5398, then the 200-slot actor table
 * (0xD4 each) the game clears at 80017E44, from 800A5970 to 800AFF10. The
 * scans used to run 800A4000..800B8000, which takes in GPU packet memory on
 * both sides: packet words there matched actor headers (the area 10 miner,
 * the raft) and writing their "timers" garbled the frame's textures. */
#define OBJECT_POOL_LO 0x800A5398u
#define OBJECT_POOL_HI 0x800AFF10u
/* A live actor's first byte is small (1..6 seen). The pool scan walks 4-byte
 * steps through GPU packet memory too, where a word can look like an actor
 * header (e.g. 6B 01 4D 00 during the area 10 miner's talk); writing its
 * "timer" there corrupted the frame's textures. */
static int actor_live(uint32_t o) {
    uint8_t b = psx_mod_read_byte(o);
    return b != 0 && b < 8;
}

#define MONKEY_TYPE 0x15u
#define MONKEY_ON_PIG 99u

/* Puts the monkey in its last place. */
static void put_monkey_up(void) {
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o + 2) != MONKEY_TYPE ||
            psx_mod_read_byte(o + 3) != MONKEY_ON_PIG ||
            psx_mod_read_byte(o) != 1 ||
            psx_mod_read_half(o + 0x12) != 320 ||
            psx_mod_read_half(o + 0x16) != (uint16_t)-50)
            continue;
        /* Field for field what a monkey that made the hop holds. */
        psx_mod_write_byte(o + 3, 0);
        psx_mod_write_half(o + 0x06, 3);
        psx_mod_write_half(o + 0x10, 0xC000);
        psx_mod_write_half(o + 0x12, 312);
        psx_mod_write_half(o + 0x14, 0xC000);
        psx_mod_write_half(o + 0x16, (uint16_t)-284);
        psx_mod_write_half(o + 0x1A, 0);
        psx_mod_write_half(o + 0x2E, 0);
        psx_mod_write_half(o + 0x7C, 0x00C0);
        psx_mod_write_half(o + 0x7E, 0x0200);
        psx_mod_write_half(o + 0x80, 0xFFFF);
        psx_mod_write_half(o + 0x82, 0xFFFD);
        return;
    }
}

/* Skips the jumps of the monkey. */
static void skip_monkey_hop(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0 ||
        psx_mod_read_byte(SECTION) != 0 ||
        psx_mod_read_byte(EVENT_WISE_MAN) == 0 ||
        psx_mod_read_byte(MONKEY_UP) != 0)
        return;
    put_monkey_up();
    psx_mod_write_byte(MONKEY_UP, 1);
}

/* ---- The 100 Year Old Man's hut ----
 * The old man (object type 0x34, area 0 section 3) runs his own little
 * program, not the event script: +0xB4 = program, +0xB6 = step, the step
 * list at 801389E4[program], one (op, arg) pair of halves per step; ops in
 * area code 801343BC.. (4 = walk Tomba up to him, 6 = text, 8 = wait for the
 * box, 9/10 = start/clear an event, 18 = hand Tomba back, 20 = send him out,
 * 21 = let the rope down, 22 = rope already down). The program is picked when
 * he spawns: event 1 not cleared -> 0/1/2, event 9 not cleared -> 3/4/5 (for
 * no chicks / some / all four), else 6/7 (rope down, chat on a talk).
 * Before his first step (the walk) runs, this jumps the program:
 *   all four chicks: to "let the rope down", then Tomba is free. What the
 *     skipped steps did is written here: events 1, 9, 10 cleared, 12 found,
 *     their points (+1000 +500 +1000 +500), the chicks taken, the key given.
 *   fewer: to his "bring me the chicks" line (and out, as the game does),
 *     with event 1 cleared and 9 found as the skipped lines would have.
 * Left alone while Archipelago is connected (the client owns the chick count
 * and the rewards). */
#define HUT_SECTION 3u
#define OLD_MAN_TYPE 0x34u
#define ROPE_TYPE 0x11u
#define EVENT_FIND_CHICKS 0x8009C115u  /* event 9 */
#define EVENT_GET_KEY 0x8009C116u      /* event 10 */
#define EVENT_AFTER_KEY 0x8009C118u    /* event 12 */
#define EVENT_CLEARED 0xFFu
#define ITEM_CHICKS 0x00u
#define ITEM_KEY 0x06u
#define ROOM_EXITS_ON 0x8009BCA2u /* 1: edges and doors load the next room */
#define ROOM_FLAGS 0x8009BCECu


/* Marks an event as cleared and gives its points. */
static void clear_event(uint32_t flag, uint32_t found_ap, uint32_t clear_ap) {
    uint8_t state = psx_mod_read_byte(flag);
    if (state == EVENT_CLEARED)
        return;
    add_ap((state == 0 ? found_ap : 0) + clear_ap);
    psx_mod_write_byte(flag, EVENT_CLEARED);
}

/* Takes all the items of a kind from the player. */
static void take_all(uint8_t id) {
    uint8_t count = psx_mod_read_byte(INV_COUNT);
    psx_mod_write_byte(INV_AMOUNT + id, 0);
    for (uint32_t i = 0; i < count; ++i) {
        if (psx_mod_read_byte(INV_STACK + i) != id)
            continue;
        for (uint32_t j = i; j + 1 < 0xFF; ++j)
            psx_mod_write_byte(INV_STACK + j, psx_mod_read_byte(INV_STACK + j + 1));
        psx_mod_write_byte(INV_STACK + 0xFE, 0);
        psx_mod_write_byte(INV_COUNT, (uint8_t)(count - 1));
        return;
    }
}

/* Finds an object by its type. Returns 0 if there is none. */
static uint32_t find_object(uint8_t type) {
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4)
        if (psx_mod_read_byte(o + 2) == type && actor_live(o) &&
            psx_mod_read_byte(o + 1) == 1)
            return o;
    return 0;
}

/* Skips the talk of the old man at the start. */
static void skip_old_man(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0 ||
        psx_mod_read_byte(SECTION) != HUT_SECTION || tomba_ap_active())
        return;
    uint32_t man = find_object(OLD_MAN_TYPE);
    if (!man || psx_mod_read_byte(man + 4) != 1 || psx_mod_read_half(man + 0xB6) != 0)
        return;
    uint32_t rope = psx_mod_read_ptr(man + 0x94);
    if ((rope & 0xFFE00000u) != 0x80000000u || psx_mod_read_byte(rope + 2) != ROPE_TYPE)
        return;
    /* Program -> step: the rope (all chicks) or the chicks line (not yet). */
    static const uint16_t jump_to[6] = { 12, 12, 45, 2, 2, 35 };
    uint16_t program = psx_mod_read_half(man + 0xB4);
    if (program >= 6)
        return;
    if (program == 2 || program == 5) {
        clear_event(EVENT_WISE_MAN, 0, 1000);
        clear_event(EVENT_FIND_CHICKS, 500, 1000);
        clear_event(EVENT_GET_KEY, 0, 500);
        if (psx_mod_read_byte(EVENT_AFTER_KEY) == 0)
            psx_mod_write_byte(EVENT_AFTER_KEY, EVENT_FOUND);
        take_all(ITEM_CHICKS);
        if (psx_mod_read_byte(INV_AMOUNT + ITEM_KEY) == 0)
            give_countable(ITEM_KEY);
    } else {
        clear_event(EVENT_WISE_MAN, 0, 1000);
        if (psx_mod_read_byte(EVENT_FIND_CHICKS) == 0) {
            psx_mod_write_byte(EVENT_FIND_CHICKS, EVENT_FOUND);
            add_ap(500);
        }
    }
    /* The skipped walk (op 4) ends by turning the room's exits back on:
     * without these, walking off the edge or climbing the rope does nothing. */
    psx_mod_write_byte(ROOM_EXITS_ON, 1);
    psx_mod_write_word(ROOM_FLAGS, psx_mod_read_word(ROOM_FLAGS) | 0x10u);
    psx_mod_write_byte(man + 5, 0);
    psx_mod_write_half(man + 0x20, 0);
    psx_mod_write_half(man + 0xB6, jump_to[program]);
}

/* ---- "Use an item to blow away the fog" ----
 * Reaching the fog wall in the village finds Clear the Fog (event 2); after
 * its banner a message object (type 0x0D, sub-type 1: handler 8011A800 in the
 * village code) locks Tomba, opens message 10 and waits for X: +5 = 1 wait
 * for the banner, 2 open the box, 3 wait until the box (+0x1C) has +4 = 2
 * (closed by the player), then it hands Tomba back (8009BCA7/A6/AA = 0) and
 * removes itself. Marking the box closed as soon as it is open lets that last
 * step run at once: the banner shows, then Tomba moves. The village code is
 * checked first (message 10 loaded at 8011A8BC, the box call at 8011A8CC). */
#define FOG_MESSAGE_LOAD 0x8011A8BCu
#define FOG_MESSAGE_LOAD_INSTRUCTION 0x2404000Au /* addiu a0,zero,10 */
#define FOG_BOX_CALL 0x8011A8CCu
#define FOG_BOX_CALL_INSTRUCTION 0x0C00C1CDu     /* jal 80030734 */
#define MESSAGE_TYPE 0x0Du
#define FOG_MESSAGE_SUBTYPE 1u
#define FOG_WAIT_BOX 3u
#define FOG_WAIT_BANNER 1u
#define FOG_PARKED 4u
#define CUTSCENE_FLAG_A6 0x8009BCA6u
#define CUTSCENE_FLAG_A7 0x8009BCA7u
#define CUTSCENE_FLAG_AA 0x8009BCAAu
#define TOMBA_STATE 0x800A539Cu
#define TOMBA_FREE 1u
#define TEXT_BOX_OPEN 1u
#define TEXT_BOX_CLOSED 2u

/* Closes the message about the fog. */
static void close_fog_box(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != 0 ||
        psx_mod_read_word(FOG_MESSAGE_LOAD) != FOG_MESSAGE_LOAD_INSTRUCTION ||
        psx_mod_read_word(FOG_BOX_CALL) != FOG_BOX_CALL_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o + 2) != MESSAGE_TYPE ||
            psx_mod_read_byte(o + 3) != FOG_MESSAGE_SUBTYPE || psx_mod_read_byte(o) == 0)
            continue;
        if (psx_mod_read_byte(o + 5) == FOG_WAIT_BANNER) {
            /* Banner still flying (only if Clear the Fog was not already
             * found): do the message's whole job now - drop the cut-scene
             * flags, free Tomba, park the message (state 4 does nothing). */
            psx_mod_write_byte(CUTSCENE_FLAG_A6, 0);
            psx_mod_write_byte(CUTSCENE_FLAG_A7, 0);
            psx_mod_write_byte(CUTSCENE_FLAG_AA, 0);
            psx_mod_write_byte(TOMBA_STATE, TOMBA_FREE);
            psx_mod_write_byte(TOMBA_STATE + 1, 0);
            psx_mod_write_byte(TOMBA_STATE + 2, 0);
            psx_mod_write_byte(o + 5, FOG_PARKED);
            continue;
        }
        if (psx_mod_read_byte(o + 5) != FOG_WAIT_BOX)
            continue;
        uint32_t box = psx_mod_read_ptr(o + 0x1C);
        if ((box & 0xFFE00000u) == 0x80000000u &&
            psx_mod_read_byte(box + 4) == TEXT_BOX_OPEN)
            psx_mod_write_byte(box + 4, TEXT_BOX_CLOSED);
    }
}

/* ---- Dwarf Forest (area 1): butterflies and rescued dwarves ----
 * Both lock Tomba with the cut-scene flags 8009BCA6/A7/AA (Tomba only moves
 * while all are 0) for longer than their banner or text needs.
 *
 * Butterflies: the catch object (type 0x1F, handler 80136CA0 in the area
 * code) sets the flags, finds event 0xB2, then step +6 = 2 counts +0x20 down
 * from 250 frames before it clears them. The countdown is cut to its last
 * frame: the "!" and the banner still play, Tomba is free at once.
 *
 * Rescued dwarf (type 0x16, handler around 80135560): 60 frames after the
 * rescue it sets the flags (step +6 = 2) and keeps them while it hops away;
 * only when it has gone (its +1 drops to 0) does it clear them. The flags
 * are cleared as soon as it sets them: it still hops away and goes. */
#define BUTTERFLY_TYPE 0x1Fu
#define BUTTERFLY_TIMER_CODE 0x80136DD8u
#define BUTTERFLY_TIMER_INSTRUCTION 0x240300FAu /* addiu v1,zero,250 */
#define BUTTERFLY_EVENT_CODE 0x80136D98u
#define BUTTERFLY_EVENT_INSTRUCTION 0x240400B2u /* addiu a0,zero,0xB2 */
#define DWARF_TYPE 0x16u
#define DWARF_LOCK_CODE 0x801355B4u
#define DWARF_LOCK_INSTRUCTION 0xA022BCAAu  /* sb v0,-17238(at): BCAA = 1 */
#define DWARF_WAIT_CODE 0x80135578u
#define DWARF_WAIT_INSTRUCTION 0x2402003Cu  /* addiu v0,zero,60 */
#define DWARF_FOREST 1u

/* Gives the control back to the player after a scene. */
static void release_cutscene_flags(void) {
    psx_mod_write_byte(CUTSCENE_FLAG_A6, 0);
    psx_mod_write_byte(CUTSCENE_FLAG_A7, 0);
    psx_mod_write_byte(CUTSCENE_FLAG_AA, 0);
}

/* Removes the stops of the scenes in the Dwarf Forest. */
static void dwarf_forest_locks(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != DWARF_FOREST ||
        psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0)
        return;
    int butterfly_code = psx_mod_read_word(BUTTERFLY_TIMER_CODE) == BUTTERFLY_TIMER_INSTRUCTION &&
                         psx_mod_read_word(BUTTERFLY_EVENT_CODE) == BUTTERFLY_EVENT_INSTRUCTION;
    int dwarf_code = psx_mod_read_word(DWARF_LOCK_CODE) == DWARF_LOCK_INSTRUCTION &&
                     psx_mod_read_word(DWARF_WAIT_CODE) == DWARF_WAIT_INSTRUCTION;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1)
            continue;
        uint8_t type = psx_mod_read_byte(o + 2);
        uint8_t step = psx_mod_read_byte(o + 6);
        if (butterfly_code && type == BUTTERFLY_TYPE && step == 2 &&
            (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        } else if (dwarf_code && type == DWARF_TYPE && step >= 2 && step <= 4) {
            release_cutscene_flags();
            return;
        }
    }
}

/* ---- The Flower Tower (area 1, after Flower Tears at the fountain) ----
 * The tower (type 0x53, handler 80118BC4) holds Tomba while it sparkles:
 * step 2 calls 80118AA0, which every other frame adds a sparkle and +1 to
 * +0x20, and is done once it passes 89 (180 frames). The count is moved on
 * 2 more per frame, so it is done in about 45; the next steps (count 3,
 * camera, event 0xA4 and its 480-frame hold, a k_event_holds row) run as
 * before. */
#define TOWER_TYPE 0x53u
#define TOWER_GROW_STEP 2u
#define TOWER_GROW_CALL 0x80118CC4u
#define TOWER_GROW_CALL_INSTRUCTION 0x0C0462A8u /* jal 80118AA0 */
#define TOWER_GROW_ADD 0x80118B94u
#define TOWER_GROW_ADD_INSTRUCTION 0x24630001u  /* addiu v1,v1,1 */
#define TOWER_GROW_END 0x80118B90u
#define TOWER_GROW_END_INSTRUCTION 0x3C020059u  /* lui v0,0x59 (> 89) */
#define TOWER_GROW_LAST 88

/* Skips the scene of the sparkles in the tower of flowers. */
static void flower_tower_sparkles(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != DWARF_FOREST ||
        psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(TOWER_GROW_CALL) != TOWER_GROW_CALL_INSTRUCTION ||
        psx_mod_read_word(TOWER_GROW_ADD) != TOWER_GROW_ADD_INSTRUCTION ||
        psx_mod_read_word(TOWER_GROW_END) != TOWER_GROW_END_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 2) != TOWER_TYPE ||
            psx_mod_read_byte(o + 3) != 0 || psx_mod_read_byte(o + 5) != TOWER_GROW_STEP)
            continue;
        int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
        if (t >= 0 && t < TOWER_GROW_LAST)
            psx_mod_write_half(o + 0x20, (uint16_t)(t + 2 > TOWER_GROW_LAST ? TOWER_GROW_LAST : t + 2));
    }
}

/* ---- The World's Greatest Smile (area 9): the pouting guard ----
 * The guard (object type 04/0B, handler around 80129400 in the area code)
 * locks Tomba with the cut-scene flags for the talk. When the event is found
 * (0xAF, "The World's Greatest Smile!", or 0xB0) or cleared, it sets its
 * timer (+8: 250 frames found, 298 cleared) and waits in step 0x14 until the
 * timer runs out before it clears the flags. The timer is cut to its last
 * frame: the banner still plays, Tomba moves at once.
 *
 * The Pout (talking again with 0xB0 found): pout pose (step 8), his lines
 * (9), the clear (0xB0 = FF, CLEAR! banner) and step 0x0A, then "Oh, I almost
 * forgot..." (0x0B/0x0C) and a 200-frame walk off to the left (0x0D) while
 * his actor (type 0x32) walks; Tomba stays locked to the end. At step 0x0A
 * the guard jumps to the last frame of 0x0D (it frees Tomba and itself) and
 * the actor gets the state it has when it removes itself (+0 = 2, +1 = 0,
 * +5 = 1, +6 = 2): he is gone at once. */
#define POUT_AREA 9u
#define POUT_FOUND_CODE 0x80129468u
#define POUT_FOUND_INSTRUCTION 0x240200FAu /* addiu v0,zero,250 */
#define POUT_EVENT_CODE 0x80129470u
#define POUT_EVENT_INSTRUCTION 0x240400AFu /* addiu a0,zero,0xAF */
#define POUT_WAIT_STEP 0x14u
#define POUT_CLEARED_STEP 0x0Au
#define POUT_WALK_STEP 0x0Du
#define POUT_EVENT 0x8009C1BCu /* event 0xB0 */
#define POUT_ACTOR_TYPE 0x32u

/* Checks if the character of the scene is leaving. */
static void pout_actor_leaves(void) {
    for (uint32_t a = OBJECT_POOL_LO; a < OBJECT_POOL_HI; a += 4) {
        uint8_t mode = psx_mod_read_byte(a);
        if ((mode != 0x0A && mode != 0x02) || psx_mod_read_byte(a + 1) != 1 ||
            psx_mod_read_byte(a + 2) != POUT_ACTOR_TYPE || psx_mod_read_byte(a + 3) != 0 ||
            psx_mod_read_byte(a + 4) != 1)
            continue;
        psx_mod_write_byte(a, 2);
        psx_mod_write_byte(a + 1, 0);
        psx_mod_write_byte(a + 5, 1);
        psx_mod_write_byte(a + 6, 2);
        return;
    }
}

/* Removes the stop of the guard who gets angry. */
static void pout_guard_lock(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != POUT_AREA ||
        psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(POUT_FOUND_CODE) != POUT_FOUND_INSTRUCTION ||
        psx_mod_read_word(POUT_EVENT_CODE) != POUT_EVENT_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
            psx_mod_read_byte(o + 3) != 0x0B)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (step == POUT_WAIT_STEP) {
            if ((int16_t)psx_mod_read_half(o + 8) > 1)
                psx_mod_write_half(o + 8, 1);
            return;
        }
        if (step == POUT_CLEARED_STEP && psx_mod_read_byte(POUT_EVENT) == 0xFFu) {
            psx_mod_write_byte(o + 6, POUT_WALK_STEP);
            psx_mod_write_half(o + 8, 1);
            pout_actor_leaves();
            return;
        }
    }
}

/* ---- Talking NPCs that hand out an event (shared NPC code, 800EED80) ----
 * The talk handler (steps by +6, table 800E78AC) locks Tomba with BCA7 for
 * the text; when the box closes (step 2) it finds the NPC's event (+0xAC)
 * if it is new and waits +0x20 = 200 frames (2 if it was already found) in
 * step 3 before it frees Tomba. E.g. "The 1,000 Year Old Man?" from the
 * rumour man (type 0x30). The wait is cut to its last frame: the "!" and the
 * banner still play, Tomba moves at once. */
#define NPC_FIND_CODE 0x800EEF68u
#define NPC_FIND_INSTRUCTION 0x0C007888u /* jal 8001E220 (event found) */
#define NPC_WAIT_CODE 0x800EEF70u
#define NPC_WAIT_INSTRUCTION 0x240200C8u /* addiu v0,zero,200 */
#define NPC_COUNT_CODE 0x800EEF9Cu
#define NPC_COUNT_INSTRUCTION 0x96020020u /* lhu v0,32(s0) */
#define NPC_WAIT_STEP 3u
#define EVENT_FLAGS 0x8009C10Cu

/* Removes the stops of the characters' events. */
static void npc_event_lock(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(NPC_FIND_CODE) != NPC_FIND_INSTRUCTION ||
        psx_mod_read_word(NPC_WAIT_CODE) != NPC_WAIT_INSTRUCTION ||
        psx_mod_read_word(NPC_COUNT_CODE) != NPC_COUNT_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI - 0xB0u; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 6) != NPC_WAIT_STEP)
            continue;
        int16_t timer = (int16_t)psx_mod_read_half(o + 0x20);
        uint16_t event = psx_mod_read_half(o + 0xAC);
        uint32_t box = psx_mod_read_ptr(o + 0x90);
        if (timer <= 1 || timer > 200 || event == 0 || event >= 0x100 ||
            psx_mod_read_byte(EVENT_FLAGS + event) != 1 || (box >> 24) != 0x80u)
            continue;
        psx_mod_write_half(o + 0x20, 1);
    }
}

/* ---- Some Cheese Please (the mouse's house) ----
 * After his talk the mouse finds event 0x2F (call 8001E31C) and his scene
 * controller (object type 04/07) waits +8 = 330 frames in step 0x0A before
 * it frees Tomba. The wait is cut to its last frame. */
#define MOUSE_EVENT_CODE 0x800F7738u
#define MOUSE_EVENT_INSTRUCTION 0x2404002Fu /* addiu a0,zero,0x2F */
#define MOUSE_FIND_CODE 0x800F773Cu
#define MOUSE_FIND_INSTRUCTION 0x0C0078C7u  /* jal 8001E31C */
#define MOUSE_WAIT_CODE 0x800F7744u
#define MOUSE_WAIT_INSTRUCTION 0x2402014Au  /* addiu v0,zero,330 */
#define MOUSE_WAIT_STEP 0x0Au

/* Removes the stop of the scene with the mouse and the cheese. */
static void cheese_mouse_lock(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(MOUSE_EVENT_CODE) != MOUSE_EVENT_INSTRUCTION ||
        psx_mod_read_word(MOUSE_FIND_CODE) != MOUSE_FIND_INSTRUCTION ||
        psx_mod_read_word(MOUSE_WAIT_CODE) != MOUSE_WAIT_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
            psx_mod_read_byte(o + 3) != 0x07 || psx_mod_read_byte(o + 6) != MOUSE_WAIT_STEP)
            continue;
        if ((int16_t)psx_mod_read_half(o + 8) > 1)
            psx_mod_write_half(o + 8, 1);
        return;
    }
}

/* ---- Phoenix Mountain entrance: the Elder (area 3) ----
 * On first entry the scene controller (object type 04/0A, handler 8013133C)
 * locks Tomba and finds event 0x1D "A Stormy Pig Bag" (step 1, 200-frame
 * wait), then the Elder talks (steps 2-3), clears 0x1A "To Phoenix
 * Mountain..." (1000 AP) and waits 200 more frames (step 15) before it frees
 * Tomba - about 10 s. In step 2 the plugin clears 0x1A itself and moves the
 * controller to the last frame of step 15: the Stormy Pig Bag banner still
 * plays, no text, Tomba moves at once. */
#define ELDER_FIND_CODE 0x801313ACu
#define ELDER_FIND_INSTRUCTION 0x2404001Du  /* addiu a0,zero,0x1D */
#define ELDER_CLEAR_CODE 0x801314C4u
#define ELDER_CLEAR_INSTRUCTION 0x2404001Au /* addiu a0,zero,0x1A */
#define ELDER_END_CODE 0x801314D8u
#define ELDER_END_INSTRUCTION 0x2402000Fu   /* addiu v0,zero,15 */
#define ELDER_TALK_STEP 2u
#define ELDER_END_STEP 15u
#define EVENT_STORMY_PIG_BAG 0x8009C129u  /* event 0x1D */
#define EVENT_TO_PHOENIX 0x8009C126u      /* event 0x1A */
#define TO_PHOENIX_CLEAR_AP 1000u

/* Shortens the scene of the elder on Phoenix Mountain. */
static void phoenix_elder(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(ELDER_FIND_CODE) != ELDER_FIND_INSTRUCTION ||
        psx_mod_read_word(ELDER_CLEAR_CODE) != ELDER_CLEAR_INSTRUCTION ||
        psx_mod_read_word(ELDER_END_CODE) != ELDER_END_INSTRUCTION ||
        psx_mod_read_byte(EVENT_STORMY_PIG_BAG) == 0 ||
        psx_mod_read_byte(EVENT_TO_PHOENIX) != 1) /* the controller object is
                                                   * shared with other scenes */
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
            psx_mod_read_byte(o + 3) != 0x0A || psx_mod_read_byte(o + 6) != ELDER_TALK_STEP)
            continue;
        clear_event(EVENT_TO_PHOENIX, 0, TO_PHOENIX_CLEAR_AP);
        psx_mod_write_byte(o + 6, ELDER_END_STEP);
        psx_mod_write_half(o + 8, 1);
        return;
    }
}

/* ---- The Master of the Skies (area 3, the signpost on the windy slope) ----
 * The scene controller (object type 04/0A, the same slot the Elder's scene
 * uses) runs two handlers chosen by +5. Phase 0 (80131194): Tomba reaches
 * x 441 -> lock (step 0), the two birds (actors *8009E640 / *8009E644) walk
 * in (steps 1-3, script var 0x4B 1..4). Phase 1 (80131564): their talk,
 * step 7 finds event 0x23 when bird 0's text box (+0x90) reports closed
 * (+4 == 2), the banner wait (16), a sneeze and more talk (8-14), and step 15
 * frees Tomba once bird 1 has walked off (+1 == 0) - about 18 s locked.
 * Skip: at phase 0 step 1 var 0x4B = 4 and the controller goes straight to
 * phase 1 step 7 with bird 0's box pointing at a word that reads "closed":
 * the game finds the event itself ("!", banner, 500 AP). Then at step 16 it
 * goes to step 15 and both birds get the state they remove themselves with:
 * Tomba moves at once, no walk, no talk. */
#define MASTER_FIND_CODE 0x80131914u
#define MASTER_FIND_INSTRUCTION 0x24040023u   /* addiu a0,zero,0x23 */
#define MASTER_LOCK_CODE 0x80131248u
#define MASTER_LOCK_INSTRUCTION 0x240201B8u   /* addiu v0,zero,440 */
#define MASTER_FREE_CODE 0x80131BF0u
#define MASTER_FREE_INSTRUCTION 0x92220001u   /* lbu v0,1(s1) */
#define EVENT_MASTER_OF_SKIES 0x8009C12Fu     /* event 0x23 */
#define VAR_MASTER_BIRDS 0x8009C257u          /* script var 0x4B */
#define SCENE_ACTOR_0 0x8009E640u
#define SCENE_ACTOR_1 0x8009E644u
/* The "closed box" is a spare word of the controller itself (+0x24, always
 * 0 in this scene); expansion memory would change the savestate layout. */
#define MASTER_FAKE_BOX 0x20u

/* Walking-off state, and far to the right: +1 is "in range", which the game
 * keeps setting while the actor is near; out of range it frees it. */
static void actor_remove(uint32_t a) {
    if ((a >> 24) != 0x80u || psx_mod_read_byte(a) == 0)
        return;
    psx_mod_write_byte(a, 2);
    psx_mod_write_byte(a + 1, 0);
    psx_mod_write_byte(a + 5, 1);
    psx_mod_write_byte(a + 6, 2);
    psx_mod_write_half(a + 0x12, (uint16_t)(psx_mod_read_half(a + 0x12) + 1500u));
}

/* Shortens the scene of the Master of the Skies. */
static void master_of_skies(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(MASTER_FIND_CODE) != MASTER_FIND_INSTRUCTION ||
        psx_mod_read_word(MASTER_LOCK_CODE) != MASTER_LOCK_INSTRUCTION ||
        psx_mod_read_word(MASTER_FREE_CODE) != MASTER_FREE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
            psx_mod_read_byte(o + 3) != 0x0A)
            continue;
        uint8_t phase = psx_mod_read_byte(o + 5), step = psx_mod_read_byte(o + 6);
        if (phase == 0 && step == 1 && psx_mod_read_byte(EVENT_MASTER_OF_SKIES) == 0 &&
            psx_mod_read_byte(VAR_MASTER_BIRDS) == 0) {
            uint32_t bird = psx_mod_read_ptr(SCENE_ACTOR_0);
            if ((bird >> 24) != 0x80u)
                return;
            if (psx_mod_read_word(o + MASTER_FAKE_BOX + 4) != 0)
                return;
            psx_mod_write_byte(o + MASTER_FAKE_BOX + 4, 2);
            psx_mod_write_ptr(bird + 0x90, o + MASTER_FAKE_BOX);
            psx_mod_write_byte(VAR_MASTER_BIRDS, 4);
            psx_mod_write_byte(o + 5, 1);
            psx_mod_write_byte(o + 6, 7);
        } else if (phase == 1 && step == 16 && psx_mod_read_byte(VAR_MASTER_BIRDS) == 4 &&
                   psx_mod_read_byte(EVENT_MASTER_OF_SKIES) != 0) {
            psx_mod_write_byte(o + MASTER_FAKE_BOX + 4, 0);
            psx_mod_write_byte(o + 6, 15);
            actor_remove(psx_mod_read_ptr(SCENE_ACTOR_0));
            actor_remove(psx_mod_read_ptr(SCENE_ACTOR_1));
        }
        return;
    }
}

/* ---- The Fire Pig Bag (area 4, the cave with Charles' Pants) ----
 * Handler 801320D0, controller 04/0A again (+6 step, +8 timer), NPC = actor
 * *8009E640. Step 0 locks Tomba and finds event 0xAC (banner), step 1 waits
 * 300 frames, steps 10-15 are the NPC's text, step 16 waits for its box
 * (+0x90, +4 == 2 closed), gives item 0x8D (80029788, as the game does),
 * sets var 0x158 and waits 60 frames in step 25, which frees Tomba.
 * Skip: at step 1 the NPC's box points at a spare word of the controller that
 * reads "closed" and the controller goes to step 16; step 25's wait is cut. */
#define FIRE_FIND_CODE 0x8013213Cu
#define FIRE_FIND_INSTRUCTION 0x240400ACu     /* addiu a0,zero,0xAC */
#define FIRE_WAIT_CODE 0x80132184u
#define FIRE_WAIT_INSTRUCTION 0x2402012Cu     /* addiu v0,zero,300 */
#define FIRE_ITEM_CODE 0x80132458u
#define FIRE_ITEM_INSTRUCTION 0x2404008Du     /* addiu a0,zero,0x8D */
#define EVENT_FIRE_PIG_BAG 0x8009C1B8u        /* event 0xAC */
#define VAR_FIRE_PANTS 0x8009C364u            /* var 0x158: pants given */
#define FIRE_WAIT_STEP 1u
#define FIRE_GIVE_STEP 16u
#define FIRE_FREE_STEP 25u

/* Shortens the scene of the fire pig's bag. */
static void fire_pig_bag(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(FIRE_FIND_CODE) != FIRE_FIND_INSTRUCTION ||
        psx_mod_read_word(FIRE_WAIT_CODE) != FIRE_WAIT_INSTRUCTION ||
        psx_mod_read_word(FIRE_ITEM_CODE) != FIRE_ITEM_INSTRUCTION ||
        psx_mod_read_byte(EVENT_FIRE_PIG_BAG) != 1)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
            psx_mod_read_byte(o + 3) != 0x0A || psx_mod_read_byte(o + 5) != 0)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (step == FIRE_WAIT_STEP && psx_mod_read_byte(VAR_FIRE_PANTS) == 0) {
            uint32_t npc = psx_mod_read_ptr(SCENE_ACTOR_0);
            if ((npc >> 24) != 0x80u || psx_mod_read_word(o + MASTER_FAKE_BOX + 4) != 0)
                return;
            psx_mod_write_byte(o + MASTER_FAKE_BOX + 4, 2);
            psx_mod_write_ptr(npc + 0x90, o + MASTER_FAKE_BOX);
            psx_mod_write_byte(o + 6, FIRE_GIVE_STEP);
        } else if (step == FIRE_FREE_STEP && psx_mod_read_byte(VAR_FIRE_PANTS) != 0 &&
                   (int16_t)psx_mod_read_half(o + 8) > 1) {
            psx_mod_write_byte(o + MASTER_FAKE_BOX + 4, 0);
            psx_mod_write_half(o + 8, 1);
        }
        return;
    }
}

/* ---- The Haunted Pig Bag (the mansion bridge, first visit) ----
 * Controller 04/15, handler 8012E7C0 (step table 80115A34): step 1 locks
 * Tomba, step 2 finds event 0xAE (banner) and waits 200 frames in step 3,
 * step 15 frees him. The wait is cut: the banner plays on by itself. */
#define HAUNTED_FIND_CODE 0x8012E864u
#define HAUNTED_FIND_INSTRUCTION 0x240400AEu  /* addiu a0,zero,0xAE */
#define HAUNTED_WAIT_CODE 0x8012E880u
#define HAUNTED_WAIT_INSTRUCTION 0x240300C8u  /* addiu v1,zero,200 */
#define HAUNTED_TICK_CODE 0x8012E8A0u
#define HAUNTED_TICK_INSTRUCTION 0xA6020008u  /* sh v0,8(s0) */
#define EVENT_HAUNTED_PIG_BAG 0x8009C1BAu     /* event 0xAE */
#define HAUNTED_WAIT_STEP 3u

/* Shortens the scene of the bag of the haunted mansion's pig. */
static void haunted_pig_bag(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_byte(EVENT_HAUNTED_PIG_BAG) != 1 ||
        psx_mod_read_word(HAUNTED_FIND_CODE) != HAUNTED_FIND_INSTRUCTION ||
        psx_mod_read_word(HAUNTED_WAIT_CODE) != HAUNTED_WAIT_INSTRUCTION ||
        psx_mod_read_word(HAUNTED_TICK_CODE) != HAUNTED_TICK_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 0x04 &&
            psx_mod_read_byte(o + 3) == 0x15 && psx_mod_read_byte(o + 6) == HAUNTED_WAIT_STEP &&
            (int16_t)psx_mod_read_half(o + 8) > 1) {
            psx_mod_write_half(o + 8, 1);
            return;
        }
    }
}

/* ---- Charles, the monkey caught on the windy rock (area 3) ----
 * Actor type 0x37 (handler 8012C6F4 by phase +5). Hitting him: phase 1 step 0
 * opens text box 6 ("Thanks! This place is terrible...", var 0x5F = 2), step
 * 1 waits for it (+0x90, +4 == 2) and goes to phase 2, whose step 1 opens the
 * second box (6,6) and step 2, when it closes, frees Tomba and finds event
 * 0xAD "Charles' Pants" with a2 = 1: the banner routine (8001E924) then locks
 * Tomba (8009BCA7/AA) until the banner is gone, about 330 frames.
 * Skip: each box is marked closed the moment it opens (the monkey's own close
 * path runs), and the banner is told not to lock (a2 = 0 for event 0xAD only).
 * His later clear of event 0xAB (controller 80133004: phase 1 step 2 locks,
 * clears with banner, waits 300 frames in step 1) has that wait cut. */
#define CHARLES_TEXT_CODE 0x8012C7C8u
#define CHARLES_TEXT_INSTRUCTION 0xA022C26Bu   /* sb v0,var 0x5F */
#define CHARLES_FIND_CODE 0x8012C2C8u
#define CHARLES_FIND_INSTRUCTION 0x240400ADu   /* addiu a0,zero,0xAD */
#define CHARLES_BOX2_CODE 0x8012C264u
#define CHARLES_BOX2_INSTRUCTION 0x0C00C1EBu   /* jal 800307AC */
#define CHARLES_ACTOR_TYPE 0x37u
#define CHARLES_CLEAR_CODE 0x801330D0u
#define CHARLES_CLEAR_INSTRUCTION 0x240400ABu  /* addiu a0,zero,0xAB */
#define CHARLES_WAIT_CODE 0x801330CCu
#define CHARLES_WAIT_INSTRUCTION 0x2402012Cu   /* addiu v0,zero,300 */
#define CHARLES_TICK_CODE 0x801330B0u
#define CHARLES_TICK_INSTRUCTION 0xA6220008u   /* sh v0,8(s1) */
#define EVENT_CHARLES_PANTS 0x8009C1B9u        /* event 0xAD */
#define EVENT_CHARLES_CLEAR 0x8009C1B7u        /* event 0xAB */
#define BANNER_LOCK_TEST 0x8001E924u
#define BANNER_LOCK_INSTRUCTION 0x10C00023u    /* beq a2,zero (no lock) */
#define REG_A2 6
#define TOMBA_RIDE_FLAG 0x800A5436u /* tested by the banner end */
#define TOMBA_RIDE_MODE 0x800A5444u

/* Checks if the code of Charles's scenes is loaded. */
static int charles_code_loaded(void) {
    return psx_mod_read_word(CHARLES_TEXT_CODE) == CHARLES_TEXT_INSTRUCTION &&
           psx_mod_read_word(CHARLES_FIND_CODE) == CHARLES_FIND_INSTRUCTION &&
           psx_mod_read_word(CHARLES_BOX2_CODE) == CHARLES_BOX2_INSTRUCTION;
}

/* Shortens Charles's messages. */
static void charles_text(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        !charles_code_loaded())
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 2) != CHARLES_ACTOR_TYPE)
            continue;
        uint8_t phase = psx_mod_read_byte(o + 5), step = psx_mod_read_byte(o + 6);
        if (!((phase == 1 && step == 1) || (phase == 2 && step == 2)))
            continue;
        uint32_t box = psx_mod_read_ptr(o + 0x90);
        if ((box >> 24) != 0x80u || psx_mod_read_byte(box + 4) > 1)
            continue;
        psx_mod_write_byte(box + 4, 2);
    }
    if (psx_mod_read_byte(EVENT_CHARLES_CLEAR) != 0xFFu ||
        psx_mod_read_word(CHARLES_CLEAR_CODE) != CHARLES_CLEAR_INSTRUCTION ||
        psx_mod_read_word(CHARLES_WAIT_CODE) != CHARLES_WAIT_INSTRUCTION ||
        psx_mod_read_word(CHARLES_TICK_CODE) != CHARLES_TICK_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        int16_t t = (int16_t)psx_mod_read_half(o + 8);
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 0x04 &&
            psx_mod_read_byte(o + 5) == 1 && psx_mod_read_byte(o + 6) == 1 && t > 1 && t <= 300)
            psx_mod_write_half(o + 8, 1);
    }
}

/* Showing him the pants: phase 3 (8012C330, steps at 80116004): 0 text,
 * 1 wait, 2 clear event 0xAD, 3 wait 300, 4 text, 5 wait, 6 give the parasol
 * (item 0x14) and wait 80 in 7, 8 text, 9 wait, 10 free Tomba and run off.
 * The texts are stepped over and the waits cut. */
#define CHARLES_PANTS_PHASE 3u
#define CHARLES_PARASOL_CODE 0x8012C488u
#define CHARLES_PARASOL_INSTRUCTION 0x24040014u /* addiu a0,zero,0x14 */
#define CHARLES_CLEAR_PANTS_CODE 0x8012C3F4u
#define CHARLES_CLEAR_PANTS_INSTRUCTION 0x240400ADu

/* Shortens the scene of Charles's trousers. */
static void charles_pants(void) {
    if (!psx_mod_game_started() ||
        psx_mod_read_word(CHARLES_PARASOL_CODE) != CHARLES_PARASOL_INSTRUCTION ||
        psx_mod_read_word(CHARLES_CLEAR_PANTS_CODE) != CHARLES_CLEAR_PANTS_INSTRUCTION ||
        !charles_code_loaded())
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != CHARLES_ACTOR_TYPE ||
            psx_mod_read_byte(o + 5) != CHARLES_PANTS_PHASE)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (step == 0 || step == 4 || step == 8) {
            psx_mod_write_byte(o + 6, (uint8_t)(step + 2));
        } else if (step == 1 || step == 5 || step == 9) {
            uint32_t box = psx_mod_read_ptr(o + 0x90);
            if ((box >> 24) == 0x80u && psx_mod_read_byte(box + 4) < 2)
                psx_mod_write_byte(box + 4, 2);
        } else if ((step == 3 || step == 7) && (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        }
        return;
    }
}

/* Any event banner asked to hold Tomba shows without the hold: a2 1..3
 * (Charles' Pants, picking up a pig bag and the banner it chains to, ...)
 * also put Tomba in his event state; 4 holds him in whatever he is doing
 * (holding up the bomb in area 10). Either way the hold only ends with the
 * banner (8002DDE8). */
static void banner_lock(struct CPUState* cpu, uint32_t pc) {
    (void)pc;
    if (!s_skip_scenes || cpu->gpr[REG_A2] == 0)
        return;
    cpu->gpr[REG_A2] = 0;
    /* A caller may have put Tomba in his event state (5) itself and left it
     * to the banner's end to let him go (area 9 beach: the mansion pan, then
     * "A Familiar Looking Mansion" with a2 = 1). Without the hold nothing
     * would, so he is let go here as the banner end (8002DE34) would. Scenes
     * holding him with their own lock flags release him themselves. */
    if (psx_mod_read_byte(TOMBA_STATE) == 5 && !psx_mod_read_byte(CUTSCENE_FLAG_A7) &&
        !psx_mod_read_byte(CUTSCENE_FLAG_AA) &&
        (psx_mod_read_byte(TOMBA_RIDE_FLAG) == 0 || psx_mod_read_byte(TOMBA_RIDE_MODE) < 2)) {
        psx_mod_write_byte(TOMBA_STATE, 1);
        psx_mod_write_byte(TOMBA_STATE + 1, 0);
        psx_mod_write_byte(TOMBA_STATE + 2, 0);
        psx_mod_write_byte(TOMBA_STATE + 3, 0);
    }
}

/* ---- Dive lesson (Mermaid, area 8) ----
 * With "What's Underwater?" (event 0x99) found, the Mermaid (32/00, handler
 * 80128500) starts her dive lesson (mode 3) as soon as Tomba is in the
 * water: ~1360 frames of Tomba being swum to the Mighty Fish Food. Diving
 * is only possible once 0x99 is cleared (the lesson clears it, +2000). The
 * test that starts the lesson reads event 0x99 at 801285C8 and skips it when
 * it is 0 or cleared (FF). Here the lesson's clear is given at that moment
 * and the test reads cleared, so Tomba dives for the food himself. */
#define DIVE_LESSON_TEST 0x801285D8u
#define DIVE_LESSON_INSTRUCTION 0x10620003u /* beq v1,v0 (v0 = 0xFF) */
#define DIVE_LESSON_EVENT_LOAD 0x801285C8u
#define DIVE_LESSON_EVENT_LOAD_INSTRUCTION 0x9063C1A5u /* lbu v1,event 0x99 */
#define DIVE_LESSON_START 0x801285E0u
#define DIVE_LESSON_START_INSTRUCTION 0xA2020005u      /* sb v0,5(s0): mode 3 */
#define REG_V1 3
#define EVENT_WHATS_UNDERWATER 0x8009C1A5u /* event 0x99 */
#define DIVE_LESSON_AP 2000u

/* Skips the diving lesson. */
static void dive_lesson(struct CPUState* cpu, uint32_t pc) {
    (void)pc;
    if (s_skip_scenes &&
        psx_mod_read_word(DIVE_LESSON_EVENT_LOAD) == DIVE_LESSON_EVENT_LOAD_INSTRUCTION &&
        psx_mod_read_word(DIVE_LESSON_START) == DIVE_LESSON_START_INSTRUCTION &&
        (cpu->gpr[REG_V1] & 0xFF) != 0 && (cpu->gpr[REG_V1] & 0xFF) != EVENT_CLEARED) {
        psx_mod_write_byte(EVENT_WHATS_UNDERWATER, EVENT_CLEARED);
        add_ap(DIVE_LESSON_AP);
        cpu->gpr[REG_V1] = EVENT_CLEARED;
    }
}

/* The lesson ends by finding "Mighty Fish Food" (event 0x77, +1000) with
 * Tomba back beside the Mermaid; picking the food up himself (var 0x27E)
 * gets the same find. */
#define EVENT_MIGHTY_FISH_FOOD 0x8009C183u /* event 0x77 */
#define VAR_FISH_FOOD_TAKEN 0x8009C48Au    /* var 0x27E */
#define FISH_FOOD_AP 1000u

/* Finds the diving lesson in the loaded area. */
static void dive_lesson_find(void) {
    if (!psx_mod_game_started() ||
        psx_mod_read_word(DIVE_LESSON_EVENT_LOAD) != DIVE_LESSON_EVENT_LOAD_INSTRUCTION ||
        psx_mod_read_word(DIVE_LESSON_START) != DIVE_LESSON_START_INSTRUCTION ||
        psx_mod_read_word(DIVE_LESSON_TEST) != DIVE_LESSON_INSTRUCTION ||
        psx_mod_read_byte(EVENT_WHATS_UNDERWATER) != EVENT_CLEARED ||
        psx_mod_read_byte(VAR_FISH_FOOD_TAKEN) == 0 ||
        psx_mod_read_byte(EVENT_MIGHTY_FISH_FOOD) != 0)
        return;
    psx_mod_write_byte(EVENT_MIGHTY_FISH_FOOD, 1);
    add_ap(FISH_FOOD_AP);
}

/* ---- The Small Key ("Good thing you were around", area 4 cave) ----
 * The NPC (actor type 0x32, handler 801295CC, step table 8011577C) runs it:
 * 0 lock, 1 text box (2,0), 2 wait for the box (+0x90, +4 == 2) and walk off,
 * 3 walk left until gone (var 0x85 = 1 at x < 160, guard +0x6B), 4 walk Tomba
 * left a pixel a frame to x 160 and spawn the key (item 0x36), 5 wait 120
 * frames (+0x20), 15 free Tomba, var 0x89 = 1. Skip: the box reads closed at
 * once, the NPC is put far off-screen, Tomba is put at x 159 and the wait cut:
 * the key comes from the game's own spawn, Tomba moves at once. */
#define SMALL_KEY_GONE_CODE 0x801297ECu
#define SMALL_KEY_GONE_INSTRUCTION 0xA022C291u  /* sb v0,var 0x85 */
#define SMALL_KEY_ITEM_CODE 0x8012984Cu
#define SMALL_KEY_ITEM_INSTRUCTION 0x24040036u  /* addiu a0,zero,0x36 */
#define SMALL_KEY_DONE_CODE 0x801298D4u
#define SMALL_KEY_DONE_INSTRUCTION 0xA022C295u  /* sb v0,var 0x89 */
#define VAR_SMALL_KEY_NPC_GONE 0x8009C291u
#define VAR_SMALL_KEY_DONE 0x8009C295u
#define TOMBA_POSITION 0x800A53D8u              /* pointer; +2 = x */
#define SMALL_KEY_TOMBA_X 159

/* Shortens the scene of the small key. */
static void small_key(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_byte(VAR_SMALL_KEY_DONE) != 0 ||
        psx_mod_read_word(SMALL_KEY_GONE_CODE) != SMALL_KEY_GONE_INSTRUCTION ||
        psx_mod_read_word(SMALL_KEY_ITEM_CODE) != SMALL_KEY_ITEM_INSTRUCTION ||
        psx_mod_read_word(SMALL_KEY_DONE_CODE) != SMALL_KEY_DONE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 2) != 0x32 ||
            psx_mod_read_byte(o + 5) != 1)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (step == 2) {
            uint32_t box = psx_mod_read_ptr(o + 0x90);
            if ((box >> 24) == 0x80u && psx_mod_read_byte(box + 4) <= 1)
                psx_mod_write_byte(box + 4, 2);
        } else if (step == 3 && psx_mod_read_byte(o + 0x6B) == 0) {
            uint32_t pos = psx_mod_read_ptr(o + 0x40);
            if ((pos >> 24) != 0x80u)
                continue;
            psx_mod_write_half(pos + 2, (uint16_t)(psx_mod_read_half(pos + 2) - 1500u));
            psx_mod_write_byte(VAR_SMALL_KEY_NPC_GONE, 1);
            psx_mod_write_byte(o + 0x6B, 1);
        } else if (step == 4) {
            uint32_t pos = psx_mod_read_ptr(TOMBA_POSITION);
            if ((pos >> 24) == 0x80u && (int16_t)psx_mod_read_half(pos + 2) > SMALL_KEY_TOMBA_X)
                psx_mod_write_half(pos + 2, SMALL_KEY_TOMBA_X);
        } else if (step == 5 && (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        }
    }
}

/* ---- Painting of a Big Key (area 4, the keyhole room) ----
 * Using Large Key Panel k (items 0x2E..0x32) at the painting (8012E108) sets
 * var 0x80+k, takes the item and flies a piece into the painting with Tomba
 * locked. The painting is built from those vars when the room loads, and its
 * idle phase (8012E344) starts phase 2 (8012E3BC) once all five are set and
 * event 0x38 is not cleared: lock, clear 0x38 with banner, wait 200 frames,
 * free Tomba, give the Big Key (0x35). Here every panel held is put in as
 * soon as this area's code is loaded (so before the room is entered), and
 * the 200-frame wait is cut. Entering a room clears ROOM_EXITS_ON
 * (80017AE0) and only the end of Tomba's walk-in (80101188) sets it again,
 * so the completion is started only once exits are on: started during the
 * walk-in, its lock and release skip that end and the room can't be left.
 * Saves already stuck that way (Big Key held, Tomba free and unlocked in
 * the painting room, exits off for 30 frames) get exits back. */
#define BIG_KEY_EXIT_REPAIR_FRAMES 30
#define BIG_KEY_INSERT_CODE 0x8012E21Cu
#define BIG_KEY_INSERT_INSTRUCTION 0xA030C28Cu  /* sb s0,var 0x80(s2) */
#define BIG_KEY_CLEAR_CODE 0x8012E430u
#define BIG_KEY_CLEAR_INSTRUCTION 0x24040038u   /* addiu a0,zero,0x38 */
#define BIG_KEY_CHECK_CODE 0x8012E384u
#define BIG_KEY_CHECK_INSTRUCTION 0x9022C28Cu   /* lbu v0,var 0x80(at) */
#define VAR_BIG_KEY_PANELS 0x8009C28Cu          /* vars 0x80..0x84 */
#define ITEM_LARGE_KEY_PANEL_1 0x2Eu
#define ITEM_BIG_KEY 0x35u
#define EVENT_PAINTING_BIG_KEY 0x8009C144u      /* event 0x38 */
#define BIG_KEY_AREA 4u

static int s_big_key_exits_off;

/* Checks if the painting is in the room. */
static int painting_present(void) {
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4)
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 1) == 1 &&
            psx_mod_read_byte(o + 2) == 0x04 && psx_mod_read_byte(o + 3) == 0x14)
            return 1;
    return 0;
}

/* Turns the room's exits on again if the skipped scene left them off. */
static void big_key_exit_repair(void) {
    if (psx_mod_read_byte(ROOM_EXITS_ON) != 0 ||
        psx_mod_read_byte(EVENT_PAINTING_BIG_KEY) != EVENT_CLEARED ||
        psx_mod_read_byte(INV_AMOUNT + ITEM_BIG_KEY) == 0 ||
        psx_mod_read_byte(TOMBA_STATE) != TOMBA_FREE || psx_mod_read_byte(TOMBA_STATE + 1) != 0 ||
        psx_mod_read_byte(CUTSCENE_FLAG_A6) || psx_mod_read_byte(CUTSCENE_FLAG_A7) ||
        psx_mod_read_byte(CUTSCENE_FLAG_AA) || !painting_present()) {
        s_big_key_exits_off = 0;
        return;
    }
    if (++s_big_key_exits_off >= BIG_KEY_EXIT_REPAIR_FRAMES) {
        psx_mod_write_byte(ROOM_EXITS_ON, 1);
        s_big_key_exits_off = 0;
    }
}

/* Shortens the scene of the big key's panels. */
static void big_key_panels(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != BIG_KEY_AREA ||
        psx_mod_read_word(BIG_KEY_INSERT_CODE) != BIG_KEY_INSERT_INSTRUCTION ||
        psx_mod_read_word(BIG_KEY_CLEAR_CODE) != BIG_KEY_CLEAR_INSTRUCTION ||
        psx_mod_read_word(BIG_KEY_CHECK_CODE) != BIG_KEY_CHECK_INSTRUCTION) {
        s_big_key_exits_off = 0;
        return;
    }
    big_key_exit_repair();
    for (uint32_t k = 0; k < 5; ++k) {
        uint8_t item = (uint8_t)(ITEM_LARGE_KEY_PANEL_1 + k);
        if (psx_mod_read_byte(INV_AMOUNT + item) == 0 ||
            psx_mod_read_byte(VAR_BIG_KEY_PANELS + k) != 0)
            continue;
        psx_mod_write_byte(VAR_BIG_KEY_PANELS + k, 1);
        take_all(item);
    }
    /* All five in on entry: the painting (04/14) idles at phase 0 and only
     * checks after a real insert, so its completion phase is started here. */
    if (psx_mod_read_byte(EVENT_PAINTING_BIG_KEY) != EVENT_CLEARED) {
        if (psx_mod_read_byte(ROOM_EXITS_ON) == 0)
            return; /* still walking in */
        for (uint32_t k = 0; k < 5; ++k)
            if (psx_mod_read_byte(VAR_BIG_KEY_PANELS + k) == 0)
                return;
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4)
            if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 0x04 &&
                psx_mod_read_byte(o + 3) == 0x14 && psx_mod_read_byte(o + 5) == 0 &&
                psx_mod_read_byte(o + 6) == 0) {
                psx_mod_write_byte(o + 5, 2);
                return;
            }
        return;
    }
    if (
        psx_mod_read_byte(INV_AMOUNT + ITEM_BIG_KEY) != 0)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 0x04 &&
            psx_mod_read_byte(o + 5) == 2 && psx_mod_read_byte(o + 6) == 2 &&
            (int16_t)psx_mod_read_half(o + 8) > 1 && (int16_t)psx_mod_read_half(o + 8) <= 200)
            psx_mod_write_half(o + 8, 1);
    }
}

/* ---- The 1,000 Year Old Man (area 4, his room) ----
 * Actor type 0x35 runs a program like the 100 Year Old Man's: +0xB4 program,
 * +0xB6 step, step lists at 80130618[program], (op, arg) halves, one op a
 * frame, ops at 801157D0: 1 wait arg frames (+0x20), 5/6 open text arg and
 * 7 wait for its box, 8 find / 9 clear event arg, 10 clear event arg then
 * wait 300 frames, 17 lock Tomba, 18 free him, 20/21 walk to the chest and
 * back, 22 give the 1,000 Year Old Key (item 0x24). With the eggs broken
 * (program 4): "The 1,000 Year Old Man?" cleared, "Break the Magic Egg"
 * cleared, the key, "Red Hidden Powers" found and a 360-frame wait, about
 * 25 s locked. Here Tomba is free throughout, his text is stepped over, his
 * walks (op 20/21 mode 1 until +0x12 reaches 261 / drops below 176) are
 * snapped and their 60-frame pauses (+0x22, mode 2) cut, so the key and
 * "Red Hidden Powers" follow the "Break the Magic Egg" clear at once. In his
 * room banner letters hold 20 frames instead of 90-180, so the new title
 * flies in as the old one leaves. Events and key are the game's. */
#define YOM_PROGRAM_CODE 0x8012A848u
#define YOM_PROGRAM_INSTRUCTION 0x8C300618u   /* lw s0,0x0618(at) */
#define YOM_KEY_CODE 0x8012B140u
#define YOM_KEY_INSTRUCTION 0x24040024u       /* addiu a0,zero,0x24 */
#define YOM_CLEAR_CODE 0x8012AD10u
#define YOM_CLEAR_INSTRUCTION 0x0C0078C7u     /* jal 8001E31C */
#define YOM_PROGRAMS 0x80130618u
#define YOM_TYPE 0x35u

#define YOM_WALK_OUT_CODE 0x8012AF98u
#define YOM_WALK_OUT_INSTRUCTION 0x28420105u  /* slti v0,v0,261 */
#define YOM_WALK_BACK_CODE 0x8012B0D4u
#define YOM_WALK_BACK_INSTRUCTION 0x284200B0u /* slti v0,v0,176 */
#define YOM_PAUSE_CODE 0x8012B0F0u
#define YOM_PAUSE_INSTRUCTION 0x2402003Cu     /* addiu v0,zero,60 */

static int banner_letters_holding(void);

/* Event-title letters (layer-8 glyph pool) hold 90 frames in phases 3
 * (title) and 8 (CLEAR / points); trim to 20. */
static void shorten_banner_holds(void) {
    for (unsigned i = 0; i < 45; ++i) {
        uint32_t g = 0x800B0B88u + i * 0xD4u;
        if (psx_mod_read_byte(g) != 1 || psx_mod_read_byte(g + 2) != 1 ||
            psx_mod_read_half(g + 8) != 0x7D16u)
            continue;
        uint8_t phase = psx_mod_read_byte(g + 5);
        if ((phase == 3 || phase == 8) && (int16_t)psx_mod_read_half(g + 0x20) > 20)
            psx_mod_write_half(g + 0x20, 20);
    }
}

static int s_yom_exits_off;

/* Tomba is handed back the moment the man locks him (as op 18 does) and the
 * room's exits are off until the man is idle again, so the events and the
 * key cannot be walked away from. Waits are cut once no banner is showing,
 * so the banners still come one at a time. */
static void yom_free_tomba(void) {
    psx_mod_write_byte(0x800A539Cu, 1);
    psx_mod_write_byte(0x800A539Du, 0);
    psx_mod_write_byte(0x800A539Eu, 0);
    psx_mod_write_half(0x800A544Au, 0);
    psx_mod_write_byte(CUTSCENE_FLAG_A6, 0);
    psx_mod_write_byte(CUTSCENE_FLAG_A7, 0);
    psx_mod_write_byte(CUTSCENE_FLAG_AA, 0);
    if (!s_yom_exits_off && psx_mod_read_byte(ROOM_EXITS_ON) != 0) {
        psx_mod_write_byte(ROOM_EXITS_ON, 0);
        s_yom_exits_off = 1;
    }
}

/* ---- Event doors (key, sad, happy doors: object type 07/04) ----
 * Shared handler around 8011B140: when the door's event (+0xAC) is found or
 * cleared it locks Tomba and waits 300 frames (+0x20, down to -1), then
 * frees him and marks the door open (+0x6B), after which he walks in. The
 * wait is cut: he goes through as the banner shows. */
#define DOOR_CLEAR_WAIT_CODE 0x8011B1C8u
#define DOOR_CLEAR_WAIT_INSTRUCTION 0x2403012Cu /* addiu v1,zero,300 */
#define DOOR_CLEAR_CALL_CODE 0x8011B1D4u
#define DOOR_CLEAR_CALL_INSTRUCTION 0x0C0078C7u /* jal 8001E31C */
#define DOOR_TICK_CODE 0x8011B1ECu
#define DOOR_TICK_INSTRUCTION 0x2442FFFFu       /* addiu v0,v0,-1 */

/* Shortens the doors that open in a scene. */
static void event_doors(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(DOOR_CLEAR_WAIT_CODE) != DOOR_CLEAR_WAIT_INSTRUCTION ||
        psx_mod_read_word(DOOR_CLEAR_CALL_CODE) != DOOR_CLEAR_CALL_INSTRUCTION ||
        psx_mod_read_word(DOOR_TICK_CODE) != DOOR_TICK_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        /* Event triggers (07/xx: doors, and spots that want a smile, a laugh
         * or a cry) share one routine. Step 1 shows the "found" banner and
         * step 4 the "cleared" one; both lock Tomba, set a 300-frame wait and
         * move on to the countdown (step 2 or 5), whose end frees him (and
         * on the clear path opens the way in). */
        uint8_t step = psx_mod_read_byte(o + 7);
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != 0x07 || psx_mod_read_byte(o + 0x6B) != 0 ||
            (step != 2 && step != 5))
            continue;
        uint16_t event = psx_mod_read_half(o + 0xAC);
        int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
        if (event == 0 || event >= 0x100 || psx_mod_read_byte(EVENT_FLAGS + event) == 0 ||
            t <= 0 || t > 300)
            continue;
        psx_mod_write_half(o + 0x20, 0);
    }
}

/* Shortens the scenes of the 1,000 Year Old Man. */
static void thousand_year_old_man(void) {
    if (!psx_mod_game_started() ||
        psx_mod_read_word(YOM_PROGRAM_CODE) != YOM_PROGRAM_INSTRUCTION ||
        psx_mod_read_word(YOM_KEY_CODE) != YOM_KEY_INSTRUCTION ||
        psx_mod_read_word(YOM_CLEAR_CODE) != YOM_CLEAR_INSTRUCTION ||
        psx_mod_read_word(YOM_WALK_OUT_CODE) != YOM_WALK_OUT_INSTRUCTION ||
        psx_mod_read_word(YOM_WALK_BACK_CODE) != YOM_WALK_BACK_INSTRUCTION ||
        psx_mod_read_word(YOM_PAUSE_CODE) != YOM_PAUSE_INSTRUCTION) {
        s_yom_exits_off = 0;
        return;
    }
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != YOM_TYPE)
            continue;
        uint16_t program = psx_mod_read_half(o + 0xB4), step = psx_mod_read_half(o + 0xB6);
        if (program > 5 || step > 64)
            continue;
        uint32_t list = psx_mod_read_ptr(YOM_PROGRAMS + program * 4u);
        if ((list >> 24) != 0x80u)
            continue;
        int16_t op = (int16_t)psx_mod_read_half(list + step * 4u);
        int16_t next = (int16_t)psx_mod_read_half(list + step * 4u + 4u);
        shorten_banner_holds(); /* also after he goes idle: his banners */
        if (op == 2 || op == 3 || op == 4) { /* idle: waiting to be talked to */
            if (s_yom_exits_off) {
                psx_mod_write_byte(ROOM_EXITS_ON, 1);
                s_yom_exits_off = 0;
            }
            return;
        }
        if (psx_mod_read_byte(CUTSCENE_FLAG_A7) != 0)
            yom_free_tomba();
        uint8_t mode = psx_mod_read_byte(o + 5);
        if ((op == 20 || op == 21) && mode == 1) {
            int16_t x = (int16_t)psx_mod_read_half(o + 0x12);
            if (op == 20 && x < 261)
                psx_mod_write_half(o + 0x12, 261);
            else if (op == 21 && x >= 176)
                psx_mod_write_half(o + 0x12, 175);
        } else if ((op == 20 || op == 21) && mode == 2) {
            if ((int16_t)psx_mod_read_half(o + 0x22) > 1)
                psx_mod_write_half(o + 0x22, 1);
        } else if ((op == 5 || op == 6) && next == 7) {
            psx_mod_write_half(o + 0xB6, (uint16_t)(step + 2));
        } else if (op == 7) { /* a box opened before this saw it */
            uint32_t box = psx_mod_read_ptr(o + 0x90);
            if ((box >> 24) == 0x80u && psx_mod_read_byte(box + 4) < 2)
                psx_mod_write_byte(box + 4, 2);
        } else if (op == 10 && mode == 1) {
            /* clear, then 300 frames: the banner starts a little late */
            int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
            if (t > 1 && t < 240 && !banner_letters_holding())
                psx_mod_write_half(o + 0x20, 1);
        } else if (op == 1 && (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        }
        return;
    }
}

/* ---- Startup logos ----
 * The boot runs as task 0 (struct 801FD800: function +0x0C, state +0x48,
 * step +0x4A, timers +0x58/+0x5A). 800191E0 state 11 is "Sony Computer
 * Entertainment America Presents": steps 0..3 = fade in (+0x5A up to 128),
 * hold, fade out (+0x5A down to 0), then its own clean-up and the next load.
 * 80019844 (the title task) state 0 step 5 holds the Whoopee Camp logo for
 * +0x58 frames, then cleans up and loads the title. Both are cut to their
 * last frame; everything after runs as normal. */
#define BOOT_TASK 0x801FD800u
#define BOOT_LOGO_TASK 0x800191E0u
#define BOOT_SONY_STATE 11u
#define BOOT_SONY_FADE_OUT 3u
#define TITLE_TASK 0x80019844u
#define TITLE_WHOOPEE_STEP 5u

static int s_skip_logos = 1;

/* Skips the logos at the start. */
static void skip_logos(void) {
    uint32_t task = psx_mod_read_word(BOOT_TASK + 0x0C);
    uint16_t state = psx_mod_read_half(BOOT_TASK + 0x48);
    uint16_t step = psx_mod_read_half(BOOT_TASK + 0x4A);
    if (task == BOOT_LOGO_TASK && state == BOOT_SONY_STATE && step != BOOT_SONY_FADE_OUT) {
        psx_mod_write_half(BOOT_TASK + 0x4A, BOOT_SONY_FADE_OUT);
        psx_mod_write_half(BOOT_TASK + 0x5A, 1);
    } else if (task == TITLE_TASK && state == 0 && step == TITLE_WHOOPEE_STEP &&
               (int16_t)psx_mod_read_half(BOOT_TASK + 0x58) > 1) {
        psx_mod_write_half(BOOT_TASK + 0x58, 1);
    }
}

/* Door emotions: Up at a door that wants a laugh (Tomba state 3C) or a cry
 * (3B) plays a two-part animation, about 120 + 60 frames, before Tomba walks
 * in. The door's event is cleared as the emotion starts, so the wait is
 * pure animation: each countdown is cut to its last frame. A cut is made
 * only once the timer is seen counting down. */
#define EMOTE_LAUGH_CODE 0x800F0D88u
#define EMOTE_LAUGH_INSTRUCTION 0x2402003Cu /* addiu v0,zero,60 */
#define EMOTE_CRY_CODE 0x800F0D60u
#define EMOTE_CRY_INSTRUCTION 0x2402003Bu /* addiu v0,zero,59 */
#define TOMBA_TIMER 0x800A53B8u

static int16_t s_emote_timer;

/* Skips the player's gestures at the doors. */
static void door_emotes(void) {
    uint8_t state = psx_mod_read_byte(TOMBA_STATE + 1), sub = psx_mod_read_byte(TOMBA_STATE + 2);
    if (!psx_mod_game_started() || psx_mod_read_byte(TOMBA_STATE) != 1 ||
        (state != 0x3B && state != 0x3C) || (sub != 1 && sub != 2) ||
        psx_mod_read_word(EMOTE_LAUGH_CODE) != EMOTE_LAUGH_INSTRUCTION ||
        psx_mod_read_word(EMOTE_CRY_CODE) != EMOTE_CRY_INSTRUCTION) {
        s_emote_timer = 0;
        return;
    }
    int16_t t = (int16_t)psx_mod_read_half(TOMBA_TIMER);
    if (t > 1 && s_emote_timer > t) {
        psx_mod_write_half(TOMBA_TIMER, 1);
        t = 1;
    }
    s_emote_timer = t;
}

/* Pig capture: when the Pig Bag swallows an Evil Pig, object 3A/00 runs
 * phases 2..9 (bag spins up, hangs, slows, flies at the pig, holds, the area
 * is cleared at the end of 7, then 8 hands over to the area's state machine).
 * Phases 3 and 5 wait on a spin value (+0x80) to cross a threshold, 4/6/7/8
 * on a countdown (+0x20); each is moved to its last frame. Then the area
 * (800A38B8, mode at +5) locks Tomba, shows the area-clear banner (mode 4)
 * and holds it for 340 frames (mode 5, countdown at +0x48) before the
 * fade-out and warp; the hold is cut, so the warp starts at once. */
#define CAPTURE_TYPE 0x3Au
#define CAPTURE_SPIN_CODE 0x8011924Cu
#define CAPTURE_SPIN_INSTRUCTION 0x2402005Au /* addiu v0,zero,90 */
#define CAPTURE_HOLD_CODE 0x801195C8u
#define CAPTURE_HOLD_INSTRUCTION 0x2402003Cu /* addiu v0,zero,60 */
#define CAPTURE_CLEAR_CODE 0x801196D4u
#define CAPTURE_CLEAR_INSTRUCTION 0x84244F94u /* lh a0,0x4F94(at) */
#define CAPTURE_HANDOVER_CODE 0x80119798u
#define CAPTURE_HANDOVER_INSTRUCTION 0xA02238BDu /* sb v0,0x38BD(at) */
#define AREA_MODE 0x800A38BDu
#define AREA_CLEAR_HOLD_MODE 5u
#define AREA_CLEAR_HOLD 0x800A3900u /* area +0x48 */
#define AREA_CLEAR_SET_CODE 0x80115874u
#define AREA_CLEAR_SET_INSTRUCTION 0x24030154u /* addiu v1,zero,340 */
#define AREA_CLEAR_TICK_CODE 0x80115880u
#define AREA_CLEAR_TICK_INSTRUCTION 0x96020048u /* lhu v0,0x48(s0) */

/* Shortens the scene in which a pig is caught. */
static void pig_capture(void) {
    if (!psx_mod_game_started())
        return;
    if (psx_mod_read_word(CAPTURE_SPIN_CODE) == CAPTURE_SPIN_INSTRUCTION &&
        psx_mod_read_word(CAPTURE_HOLD_CODE) == CAPTURE_HOLD_INSTRUCTION &&
        psx_mod_read_word(CAPTURE_CLEAR_CODE) == CAPTURE_CLEAR_INSTRUCTION &&
        psx_mod_read_word(CAPTURE_HANDOVER_CODE) == CAPTURE_HANDOVER_INSTRUCTION) {
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
            if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 1) != 1 ||
                psx_mod_read_byte(o + 2) != CAPTURE_TYPE || psx_mod_read_byte(o + 3) != 0)
                continue; /* +7 is the bag variant (0..2 seen); phases run on +6 */
            uint8_t phase = psx_mod_read_byte(o + 6);
            int16_t spin = (int16_t)psx_mod_read_half(o + 0x80);
            int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
            if (phase == 3 && spin < 5376)
                psx_mod_write_half(o + 0x80, 5376); /* +64 crosses 5377 */
            else if (phase == 5 && spin >= 1088)
                psx_mod_write_half(o + 0x80, 1024); /* -64 drops under 1024 */
            else if ((phase == 4 || phase == 8) && t > 0)
                psx_mod_write_half(o + 0x20, 0);    /* ends on -1 */
            else if ((phase == 6 || phase == 7) && t > 1)
                psx_mod_write_half(o + 0x20, 1);    /* ends on 0 */
        }
    }
    if (psx_mod_read_byte(AREA_MODE) == AREA_CLEAR_HOLD_MODE &&
        psx_mod_read_word(AREA_CLEAR_SET_CODE) == AREA_CLEAR_SET_INSTRUCTION &&
        psx_mod_read_word(AREA_CLEAR_TICK_CODE) == AREA_CLEAR_TICK_INSTRUCTION &&
        (int16_t)psx_mod_read_half(AREA_CLEAR_HOLD) > 0)
        psx_mod_write_half(AREA_CLEAR_HOLD, 0); /* ends on -1 */
}

/* ---- Master of the Skies flight (area 3, after the Bunk Flower) ----
 * The bird (32/00, handler 80129010, phase table 80115770) puts Tomba in
 * its ride state (5/0x65) and runs a scripted flight: phases that wait on
 * +0x20 (120, 64, 100, 60 ...), event 0x23 cleared at phase 120, then a
 * 360-frame hold at 121 before the warp to area 10. While Tomba rides,
 * every wait is cut to its last frame; the flying phases stay as they are.
 * ---- Arrival in area 10 ----
 * Controller 04/1D (8012D6D8) locks Tomba (5/0x64), shows event 0xB7's
 * banner and waits 200 frames (+8) in phase 1; that wait is cut. */
#define BIRD_TYPE 0x32u
#define BIRD_RIDE_CODE 0x8012905Cu
#define BIRD_RIDE_INSTRUCTION 0x24020065u   /* addiu v0,zero,0x65 */
#define BIRD_EVENT_CODE 0x801290B0u
#define BIRD_EVENT_INSTRUCTION 0x9063C12Fu  /* lbu v1,event 0x23 */
#define BIRD_WAIT_CODE 0x801290D4u
#define BIRD_WAIT_INSTRUCTION 0x24020078u   /* addiu v0,zero,120 */
#define TOMBA_RIDE_STATE 0x65u
#define ARRIVAL_EVENT_CODE 0x8012D6F0u
#define ARRIVAL_EVENT_INSTRUCTION 0x240400B7u /* addiu a0,zero,0xB7 */
#define ARRIVAL_WAIT_CODE 0x8012D724u
#define ARRIVAL_WAIT_INSTRUCTION 0x240300C8u  /* addiu v1,zero,200 */

/* Shortens the flight with the Master of the Skies. */
static void master_of_skies_flight(void) {
    if (!psx_mod_game_started())
        return;
    if (psx_mod_read_byte(TOMBA_STATE) == 5 && psx_mod_read_byte(TOMBA_STATE + 1) == TOMBA_RIDE_STATE &&
        psx_mod_read_word(BIRD_RIDE_CODE) == BIRD_RIDE_INSTRUCTION &&
        psx_mod_read_word(BIRD_EVENT_CODE) == BIRD_EVENT_INSTRUCTION &&
        psx_mod_read_word(BIRD_WAIT_CODE) == BIRD_WAIT_INSTRUCTION) {
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
            /* +1 drops to 0 once the bird has flown off (phase 121) */
            if (!actor_live(o) || psx_mod_read_byte(o + 1) > 1 ||
                psx_mod_read_byte(o + 2) != BIRD_TYPE || psx_mod_read_byte(o + 3) != 0 ||
                psx_mod_read_byte(o + 4) != 1 || psx_mod_read_byte(o + 6) == 0)
                continue;
            if ((int16_t)psx_mod_read_half(o + 0x20) > 1)
                psx_mod_write_half(o + 0x20, 1);
        }
    }
    if (psx_mod_read_word(ARRIVAL_EVENT_CODE) == ARRIVAL_EVENT_INSTRUCTION &&
        psx_mod_read_word(ARRIVAL_WAIT_CODE) == ARRIVAL_WAIT_INSTRUCTION &&
        psx_mod_read_byte(CUTSCENE_FLAG_A6)) {
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
            if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != 0x04 ||
                psx_mod_read_byte(o + 3) != 0x1D || psx_mod_read_byte(o + 4) != 1 ||
                psx_mod_read_byte(o + 6) != 1)
                continue;
            int16_t t = (int16_t)psx_mod_read_half(o + 8);
            if (t > 1 && t <= 200)
                psx_mod_write_half(o + 8, 1);
        }
    }
}

/* ---- Swimming monkey (area 10, by the river) ----
 * Monkey 4D/00 (handler 8012668C, 22 phases at 80115610) locks Tomba
 * (5/0x64), swims out and back, throws him ashore (phases 7/8: a jump arc,
 * left alone), then talks (text 0x13, 0x14: open at 11/13, wait for the box
 * at 12/14), finds event 0x40 and waits 360 frames (15/16), talks (0x15 at
 * 17/18), gives item 0x9F and waits 80 (19/20), and frees Tomba (21). Every
 * countdown on +0x20 is cut and each text box is marked closed as it opens. */
#define SWIM_MONKEY_TYPE 0x4Du
#define MONKEY_EVENT_CODE 0x80126D9Cu
#define MONKEY_EVENT_INSTRUCTION 0x24040040u /* addiu a0,zero,0x40 */
#define MONKEY_WAIT_CODE 0x80126DB0u
#define MONKEY_WAIT_INSTRUCTION 0x24030168u  /* addiu v1,zero,360 */
#define MONKEY_ITEM_CODE 0x80126DE0u
#define MONKEY_ITEM_INSTRUCTION 0x2404009Fu  /* addiu a0,zero,0x9F */

/* Shortens the scene of the monkey that swims. */
static void swimming_monkey(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(MONKEY_EVENT_CODE) != MONKEY_EVENT_INSTRUCTION ||
        psx_mod_read_word(MONKEY_WAIT_CODE) != MONKEY_WAIT_INSTRUCTION ||
        psx_mod_read_word(MONKEY_ITEM_CODE) != MONKEY_ITEM_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != SWIM_MONKEY_TYPE || psx_mod_read_byte(o + 3) != 0)
            continue;
        uint8_t phase = psx_mod_read_byte(o + 6);
        if (phase == 12 || phase == 14 || phase == 18) {
            uint32_t box = psx_mod_read_ptr(o + 0x90);
            if ((box >> 24) == 0x80u && psx_mod_read_byte(box + 4) <= 1)
                psx_mod_write_byte(box + 4, 2);
        } else if (phase >= 2 && phase <= 20 && phase != 7 && phase != 8 &&
                   (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        }
    }
}

/* ---- NPC event waits (generic NPCs, type 32/xx) ----
 * After a talk that finds or clears an event, an NPC often holds Tomba
 * still on a plain countdown (+0x20) before its next line or before letting
 * him go. Each row names the overlay (two code signatures), the NPC's
 * subtype and script step, and the longest wait it sets; the wait is cut.
 *  - area 10 villagers (handler 801246CC, +6 = script position): after
 *    e.g. Find Charles (0x4E) step 120 waits 200 at 121, then 122 frees Tomba.
 *  - area 11 NPC 32/02 (801176F4): box closed -> find event 0x69, wait 360
 *    at step 2, then the next line.
 *  - area 17 section 2, after the bomb (801170F4): clear event 0x66, wait
 *    300 at step 1, then Tomba walks in through the blown door. */
typedef struct NpcWait {
    uint32_t code1, instruction1, code2, instruction2;
    int subtype; /* -1: any */
    uint8_t step;
    int16_t longest;
    int mode;    /* -1: any, else +5 must match */
} NpcWait;

static const NpcWait k_npc_waits[] = {
    { 0x80116718u, 0x24030168u /* addiu v1,zero,360 */, 0x801166FCu, 0x24040068u /* addiu a0,zero,0x68 */,
      0, 6, 360, -1 }, /* area 11 sec 1 NPC: finds 0x68 after a long talk, then 360 */
    { 0x80124CE4u, 0x240200C8u /* addiu v0,zero,200 */, 0x80124CECu, 0x24020079u /* addiu v0,zero,121 */,
      0, 121, 200, -1 },
    /* the same villagers: showing the Miner's Hat (step 91 text) clears
     * Find Charles (0x4E) at step 70, then waits 200 at step 71 */
    { 0x80124CE4u, 0x240200C8u, 0x80124CECu, 0x24020079u, 0, 71, 200, -1 },
    { 0x80117724u, 0x24030168u /* addiu v1,zero,360 */, 0x80117708u, 0x24040069u /* addiu a0,zero,0x69 */,
      2, 2, 360, -1 },
    { 0x80117124u, 0x24040066u /* addiu a0,zero,0x66 */, 0x80117170u, 0x2403012Cu /* addiu v1,zero,300 */,
      0, 1, 300, -1 },
    /* 10,000 Year Old Man (area 8): 300 after clearing 0x76 (step 4) and after
     * finding 0x7E (step 6) */
    { 0x80125D54u, 0x2403012Cu /* addiu v1,zero,300 */, 0x80125E1Cu, 0x2403012Cu /* addiu v1,zero,300 */,
      0, 4, 300, -1 },
    { 0x80125D54u, 0x2403012Cu, 0x80125E1Cu, 0x2403012Cu, 0, 6, 300, -1 },
    /* the same man's bead talk (mode 2): 300 after clearing 0x7E (step 2)
     * and after finding 0x9C (step 7) */
    { 0x8012535Cu, 0x2403012Cu, 0x801255F8u, 0x2403012Cu, 0, 2, 300, -1 },
    /* ... and 60 at step 5, after the 10,000 Year Old Key is given */
    { 0x8012535Cu, 0x2403012Cu, 0x801255F8u, 0x2403012Cu, 0, 5, 60, -1 },
    { 0x8012535Cu, 0x2403012Cu, 0x801255F8u, 0x2403012Cu, 0, 7, 300, -1 },
    /* Mermaid (area 8, Seashell Necklace): 300 after clearing 0x70 (step 4)
     * and after finding 0x99 (step 6) */
    { 0x801276DCu, 0x2403012Cu, 0x801277A4u, 0x2403012Cu, 0, 4, 300, -1 },
    { 0x801276DCu, 0x2403012Cu, 0x801277A4u, 0x2403012Cu, 0, 6, 300, -1 },
    /* Lumberjack Factory (area 11) / Y-Crossing (area 18, same overlay):
     * NPC 32/01 mode 1 finds I Need a Tear Bottle (0x41), 32/02 mode 7
     * finds What's Under the Forest? (0x4F), 32/00 mode 3 clears Food for
     * Fuel (0x68); each then waits 360 at step 3 */
    { 0x801170E0u, 0x24030168u, 0x801170C4u, 0x24040041u /* addiu a0,zero,0x41 */, 1, 3, 360, 1 },
    { 0x80118268u, 0x24030168u, 0x80118254u, 0x2404004Fu /* addiu a0,zero,0x4F */, 2, 3, 360, 7 },
    { 0x80116CD0u, 0x24030168u, 0x80116CC0u, 0x24040068u /* addiu a0,zero,0x68 */, 0, 3, 360, 3 },
    /* Phoenix Mountain (area 3) Masakarian NPC (handler 80129EAC): finding
     * What's a Funga? (0x24, 8012A214) and clearing it with the drum
     * (8012A38C) both go to step 120, which sets +0x20 = 200 and step 121;
     * 121 counts down, then 122 frees Tomba */
    { 0x8012A518u, 0x240200C8u /* addiu v0,zero,200 */, 0x8012A520u, 0x24020079u /* addiu v0,zero,121 */,
      -1, 121, 200, -1 },
};
#define NPC_TYPE 0x32u

/* Shortens the waits of the characters' events. */
static void npc_event_waits(void) {
    if (!psx_mod_game_started() ||
        (!psx_mod_read_byte(CUTSCENE_FLAG_A6) && !psx_mod_read_byte(CUTSCENE_FLAG_A7) &&
         !psx_mod_read_byte(CUTSCENE_FLAG_AA) && psx_mod_read_byte(TOMBA_STATE) != 5))
        return; /* some talks hold Tomba in state 5 with no flag */
    for (unsigned w = 0; w < sizeof k_npc_waits / sizeof *k_npc_waits; ++w) {
        const NpcWait* n = &k_npc_waits[w];
        if (psx_mod_read_word(n->code1) != n->instruction1 ||
            psx_mod_read_word(n->code2) != n->instruction2)
            continue;
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
            if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
                psx_mod_read_byte(o + 2) != NPC_TYPE ||
                (n->subtype >= 0 && psx_mod_read_byte(o + 3) != (uint8_t)n->subtype) ||
                psx_mod_read_byte(o + 6) != n->step ||
                (n->mode >= 0 && psx_mod_read_byte(o + 5) != (uint8_t)n->mode))
                continue;
            int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
            if (t > 1 && t <= n->longest)
                psx_mod_write_half(o + 0x20, 1);
        }
    }
}

/* ---- Food for Fuel (area 11): the driver leaving ----
 * After the clear, the lumberjack NPC (32/00, mode 3) waits for the pig cart
 * (six 1B parts; the lead part runs the scene) to roll in (var 8009C3EA = 1),
 * jumps on (step 7), sets the var to 4 and drives off: step 8 moves him
 * -0x18000 a frame for 60 frames (the lead part counts the same 60 in its
 * mode 5 and every part moves with him while the var is 4), then step 9 frees
 * Tomba. Here the drive is done at once: each mover gets the rest of its
 * distance and the timers are left at 1, so they are off screen next frame. */
#define FOOD_DRIVE_CODE 0x80116EB8u
#define FOOD_DRIVE_INSTRUCTION 0xA022C3EAu   /* sb v0,0xC3EA(at): var = 4 */
#define FOOD_JUMP_CODE 0x80116E68u
#define FOOD_JUMP_INSTRUCTION 0x2402FD80u    /* addiu v0,zero,-640 */
#define FOOD_CART_CODE 0x80115938u
#define FOOD_CART_INSTRUCTION 0xA602007Cu    /* sh v0,0x7C(s0) */
#define FOOD_SCENE_VAR 0x8009C3EAu
#define FOOD_DRIVE_STEP 8u
#define FOOD_DRIVE_SPEED 0x18000
#define FOOD_CART_TYPE 0x1Bu

/* Shortens the ride of the event about food for fuel. */
static void food_for_fuel_drive(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(FOOD_SCENE_VAR) != 4 ||
        psx_mod_read_word(FOOD_DRIVE_CODE) != FOOD_DRIVE_INSTRUCTION ||
        psx_mod_read_word(FOOD_JUMP_CODE) != FOOD_JUMP_INSTRUCTION ||
        psx_mod_read_word(FOOD_CART_CODE) != FOOD_CART_INSTRUCTION)
        return;
    uint32_t npc = 0;
    for (uint32_t o = 0x800A5970u; o < OBJECT_POOL_HI; o += 0xD4)
        if (actor_live(o) && psx_mod_read_byte(o + 1) == 1 && psx_mod_read_byte(o + 2) == NPC_TYPE &&
            psx_mod_read_byte(o + 3) == 0 && psx_mod_read_byte(o + 5) == 3 &&
            psx_mod_read_byte(o + 6) == FOOD_DRIVE_STEP) { npc = o; break; }
    if (!npc) return;
    int16_t t = (int16_t)psx_mod_read_half(npc + 0x20);
    if (t <= 1 || t > 60) return;
    int32_t k = t - 1, shift = -FOOD_DRIVE_SPEED * k;
    psx_mod_write_word(npc + 0x10, psx_mod_read_word(npc + 0x10) + (uint32_t)shift);
    psx_mod_write_half(npc + 0x20, 1);
    for (uint32_t o = 0x800A5970u; o < OBJECT_POOL_HI; o += 0xD4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 || psx_mod_read_byte(o + 2) != FOOD_CART_TYPE)
            continue;
        psx_mod_write_word(o + 0x10, psx_mod_read_word(o + 0x10) + (uint32_t)shift);
        if (psx_mod_read_byte(o + 5) == 5) { /* the lead part's own count */
            int16_t c = (int16_t)psx_mod_read_half(o + 0x20);
            if (c > 1) psx_mod_write_half(o + 0x20, (uint16_t)(c - k > 1 ? c - k : 1));
        }
    }
}

/* ---- Swimming lesson (area 10) ----
 * Giving the monkey the Banana Juice sets var 0x1D4 to 3; jumping into the
 * river then starts the lesson in river section 1 (var -> 4, ~630 frames
 * locked). The monkey (4D/00, mode +5 = 3, step +6) talks Tomba through it
 * (boxes at steps 3..12), step 13 clears "I can't swim" (event 8, +1000,
 * 8001E31C), step 14 waits 360 (+0x20) and then asks for area 10 section 0
 * entrance 3: Tomba is put back on the bank. Here the monkey goes from its
 * first step straight to 13 (any open box dismissed, as its steps do) and
 * the 360 wait is cut, so Tomba is back on the bank ~100 frames after the
 * jump with the lesson's clear. */
#define SWIM_LESSON_WAIT_CODE 0x801277B8u
#define SWIM_LESSON_WAIT_INSTRUCTION 0x24030168u  /* addiu v1,zero,360 */
#define SWIM_LESSON_EVENT_CODE 0x80127794u
#define SWIM_LESSON_EVENT_INSTRUCTION 0x24040008u /* addiu a0,zero,8 */
#define SWIM_LESSON_WARP_CODE 0x801277F4u
#define SWIM_LESSON_WARP_INSTRUCTION 0xA422C0FCu  /* sh v0,area target */
#define SWIM_LESSON_MODE 3u
#define SWIM_LESSON_CLEAR_STEP 13u
#define SWIM_LESSON_WAIT_STEP 14u

/* Skips the swimming lesson. */
static void skip_swim_lesson(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(CUTSCENE_FLAG_A7) == 0 ||
        psx_mod_read_word(SWIM_LESSON_WAIT_CODE) != SWIM_LESSON_WAIT_INSTRUCTION ||
        psx_mod_read_word(SWIM_LESSON_EVENT_CODE) != SWIM_LESSON_EVENT_INSTRUCTION ||
        psx_mod_read_word(SWIM_LESSON_WARP_CODE) != SWIM_LESSON_WARP_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != SWIM_MONKEY_TYPE || psx_mod_read_byte(o + 3) != 0 ||
            psx_mod_read_byte(o + 5) != SWIM_LESSON_MODE)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (step >= 2 && step < SWIM_LESSON_CLEAR_STEP) {
            uint32_t box = psx_mod_read_ptr(o + 0x90);
            if ((box >> 24) == 0x80u)
                psx_mod_write_byte(box + 4, 3);
            psx_mod_write_byte(o + 6, SWIM_LESSON_CLEAR_STEP);
        } else if (step == SWIM_LESSON_WAIT_STEP && (int16_t)psx_mod_read_half(o + 0x20) > 1) {
            psx_mod_write_half(o + 0x20, 1);
        }
    }
}

/* ---- Building entry scrolls (areas 16 and 17) ----
 * Walking into a tall building the first time (area 16: var 0x15C, area 17:
 * 0x15D) puts Tomba in 5/0x41 and the area state machine (800A38B8, mode at
 * +5) in mode 3: the camera (1F8000F2) scrolls 2 (area 17: 1) a frame down
 * to the area's +0x30, mode 4 waits 30 (+0x48), mode 5 waits 60 then loads
 * the next section. The camera is put at its target and both waits are
 * cut, so Tomba goes straight in. One row per area overlay. */
typedef struct EntryScroll {
    uint32_t scroll_code, scroll_instruction; /* addiu v0,v0,-step */
    uint32_t wait30_code, wait60_code, warp_code;
} EntryScroll;

static const EntryScroll k_entry_scrolls[] = {
    { 0x801154E0u, 0x2442FFFEu, 0x80115510u, 0x80115530u, 0x8011556Cu }, /* area 16 */
    { 0x8011579Cu, 0x2442FFFFu, 0x801157CCu, 0x801157ECu, 0x80115828u }, /* area 17 */
};
#define SCROLL_WAIT30_INSTRUCTION 0x2403001Eu /* addiu v1,zero,30 */
#define SCROLL_WAIT60_INSTRUCTION 0x2403003Cu /* addiu v1,zero,60 */
#define SCROLL_WARP_INSTRUCTION 0xA422C0FCu   /* sh v0,0xC0FC(at) */
#define AREA_STATE 0x800A38B8u
#define CAMERA_Y 0x1F8000F2u

/* Skips the camera movements on entering some rooms. */
static void entry_scrolls(void) {
    if (!psx_mod_game_started())
        return;
    for (unsigned k = 0; k < sizeof k_entry_scrolls / sizeof *k_entry_scrolls; ++k) {
        const EntryScroll* e = &k_entry_scrolls[k];
        if (psx_mod_read_word(e->scroll_code) != e->scroll_instruction ||
            psx_mod_read_word(e->wait30_code) != SCROLL_WAIT30_INSTRUCTION ||
            psx_mod_read_word(e->wait60_code) != SCROLL_WAIT60_INSTRUCTION ||
            psx_mod_read_word(e->warp_code) != SCROLL_WARP_INSTRUCTION)
            continue;
        uint8_t mode = psx_mod_read_byte(AREA_STATE + 5);
        if (mode == 3) {
            int16_t target = (int16_t)psx_mod_read_half(AREA_STATE + 0x30);
            if ((int16_t)psx_mod_read_half(CAMERA_Y) > target)
                psx_mod_write_half(CAMERA_Y, (uint16_t)target); /* the step passes it */
        } else if ((mode == 4 || mode == 5) && (int16_t)psx_mod_read_half(AREA_STATE + 0x48) > 0) {
            psx_mod_write_half(AREA_STATE + 0x48, 0); /* ends on -1 */
        }
        return;
    }
}

/* ---- Boat ride (area 9, after talking to the boatman) ----
 * Controller 36/00 (handler around 8011B0C0): mode 1 waits 60 (+0x22),
 * modes 2 and 3 move Tomba (and the boat with him) left by +0x7C << 8 a
 * frame (-128: half a pixel) until Tomba x < 730 and the boat x < 450, then
 * Tomba hops off. The wait is cut and the speed raised to 4 pixels. */
#define BOAT_TYPE 0x36u
#define BOAT_SPEED_CODE 0x8011B0E8u
#define BOAT_SPEED_INSTRUCTION 0x2402FF80u /* addiu v0,zero,-128 */
#define BOAT_ARRIVE_CODE 0x8011B1E0u
#define BOAT_ARRIVE_INSTRUCTION 0x284201C2u /* slti v0,v0,450 */
#define BOAT_FAST_SPEED (-1024)

/* Shortens the boat ride. */
static void boat_ride(void) {
    if (!psx_mod_game_started() || !psx_mod_read_byte(CUTSCENE_FLAG_A7) ||
        psx_mod_read_word(BOAT_SPEED_CODE) != BOAT_SPEED_INSTRUCTION ||
        psx_mod_read_word(BOAT_ARRIVE_CODE) != BOAT_ARRIVE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != BOAT_TYPE || psx_mod_read_byte(o + 3) != 0)
            continue;
        uint8_t mode = psx_mod_read_byte(o + 5);
        if (mode == 1 && (int16_t)psx_mod_read_half(o + 0x22) > 1)
            psx_mod_write_half(o + 0x22, 1);
        else if ((mode == 2 || mode == 3) && (int16_t)psx_mod_read_half(o + 0x7C) == -128)
            psx_mod_write_half(o + 0x7C, (uint16_t)BOAT_FAST_SPEED);
    }
}

/* ---- Mansion pan (area 9 beach, after the boat) ----
 * Walking left past x 200 with event 0x1C not found, the area state machine
 * (800A38B8, step at +6) puts Tomba in his event state; step 4 scrolls the
 * camera (1F8000E6) up 2 a frame to the mansion, step 5 waits 30 (+0x4A)
 * and scrolls back, then finds "A Familiar Looking Mansion" (0x1C) and lets
 * Tomba go (banner_lock). Step 4 goes straight to the end of step 5. */
#define MANSION_PAN_AREA 9u
#define MANSION_WAIT_CODE 0x80115BE8u
#define MANSION_WAIT_INSTRUCTION 0x2403001Eu  /* addiu v1,zero,30 */
#define MANSION_TOP_CODE 0x80115C24u
#define MANSION_TOP_INSTRUCTION 0x2863FEAAu   /* slti v1,v1,-342 */
#define MANSION_EVENT_CODE 0x80115C90u
#define MANSION_EVENT_INSTRUCTION 0x2404001Cu /* addiu a0,zero,0x1C */
#define CAMERA_PAN_Y 0x1F8000E6u

/* Skips the camera movement of the mansion. */
static void mansion_pan(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != MANSION_PAN_AREA ||
        psx_mod_read_byte(AREA_STATE + 6) != 4 ||
        psx_mod_read_word(MANSION_WAIT_CODE) != MANSION_WAIT_INSTRUCTION ||
        psx_mod_read_word(MANSION_TOP_CODE) != MANSION_TOP_INSTRUCTION ||
        psx_mod_read_word(MANSION_EVENT_CODE) != MANSION_EVENT_INSTRUCTION)
        return;
    psx_mod_write_half(CAMERA_PAN_Y, 0);
    psx_mod_write_half(AREA_STATE + 0x4A, 0);
    psx_mod_write_byte(AREA_STATE + 6, 5);
}

/* ---- Scene controllers (type 04 objects with a script) ----
 * Some scenes run from an invisible controller object 04/xx: script step at
 * +6, countdown at +8, Tomba locked (A7) meanwhile. The countdowns are cut;
 * movement and text keep their own pace (Hold X skips the text). One row per
 * overlay: two code signatures, the controller's subtype, its longest wait.
 *  - engine room (area 17 sec 5, after the bomb; handler 801181F0): Tomba
 *    runs to the wheel, two NPCs give events 0x4D/0x49 and find 0x76/0x96.
 *    ~1900 locked frames -> ~470.
 *  - Underwater Pig Bag found (area 5, 04/17): event 0x7B found on entering
 *    the screen, then a 200-frame wait with Tomba locked.
 *  - area-clear on entry (main code, handler 800EDE6C, 04/2D): entering an
 *    area whose clear is pending (8009BCA2, e.g. area 2 after leaving the
 *    village) clears its event (0x4F) and holds Tomba 200 frames. */
typedef struct SceneController {
    uint32_t code1, instruction1, code2, instruction2;
    uint8_t subtype;
    int16_t longest;
} SceneController;

static const SceneController k_scene_controllers[] = {
    { 0x8011830Cu, 0x24030014u /* addiu v1,zero,20 */, 0x801183F8u, 0x2403001Eu /* addiu v1,zero,30 */,
      0x37, 300 },
    { 0x8012DF68u, 0x240300C8u /* addiu v1,zero,200 */, 0x8012DF6Cu, 0xA6030008u /* sh v1,8(s0) */,
      0x17, 200 },
    { 0x800EDEC0u, 0x240200C8u /* addiu v0,zero,200 */, 0x800EDED4u, 0xA6020008u /* sh v0,8(s0) */,
      0x2D, 200 },
    /* area 17 sec 1: Rusty Door bomb blast (Tomba waits outside: shake 30, then 60 + 60) */
    { 0x801179E8u, 0x2402001Eu /* addiu v0,zero,30 */, 0x80117B08u, 0x2402003Cu /* addiu v0,zero,60 */,
      0x27, 60 },
};
#define SCENE_CONTROLLER_TYPE 0x04u

/* Shortens the scenes that a controller object runs. */
static void scene_controllers(void) {
    if (!psx_mod_game_started() || !psx_mod_read_byte(CUTSCENE_FLAG_A7))
        return;
    for (unsigned k = 0; k < sizeof k_scene_controllers / sizeof *k_scene_controllers; ++k) {
        const SceneController* c = &k_scene_controllers[k];
        if (psx_mod_read_word(c->code1) != c->instruction1 ||
            psx_mod_read_word(c->code2) != c->instruction2)
            continue;
        for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
            if (!actor_live(o) || psx_mod_read_byte(o + 2) != SCENE_CONTROLLER_TYPE ||
                psx_mod_read_byte(o + 3) != c->subtype)
                continue;
            int16_t t = (int16_t)psx_mod_read_half(o + 8);
            if (t > 1 && t <= c->longest)
                psx_mod_write_half(o + 8, 1);
        }
    }
}

/* ---- Leaving the village (area 1, walking left off the end) ----
 * Past x 1710 the area state machine (800A38B8) clears event 0x18, locks
 * Tomba and in mode 6 waits 340 frames (+0x4A) before walking him to x 1660;
 * mode 7 waits 60 more, fading out, then warps to area 2. Both waits are
 * cut; the walk and the warp are the game's. */
#define VILLAGE_EXIT_AREA 1u
#define VILLAGE_EXIT_EVENT_CODE 0x801165F0u
#define VILLAGE_EXIT_EVENT_INSTRUCTION 0x24040018u /* addiu a0,zero,0x18 */
#define VILLAGE_EXIT_WAIT_CODE 0x8011660Cu
#define VILLAGE_EXIT_WAIT_INSTRUCTION 0x24020154u  /* addiu v0,zero,340 */
#define VILLAGE_EXIT_FADE_CODE 0x80116684u
#define VILLAGE_EXIT_FADE_INSTRUCTION 0x2402003Cu  /* addiu v0,zero,60 */

/* Shortens the scene on leaving the village. */
static void village_exit(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(AREA) != VILLAGE_EXIT_AREA ||
        psx_mod_read_word(VILLAGE_EXIT_EVENT_CODE) != VILLAGE_EXIT_EVENT_INSTRUCTION ||
        psx_mod_read_word(VILLAGE_EXIT_WAIT_CODE) != VILLAGE_EXIT_WAIT_INSTRUCTION ||
        psx_mod_read_word(VILLAGE_EXIT_FADE_CODE) != VILLAGE_EXIT_FADE_INSTRUCTION)
        return;
    uint8_t mode = psx_mod_read_byte(AREA_STATE + 5);
    if ((mode == 6 || mode == 7) && (int16_t)psx_mod_read_half(AREA_STATE + 0x4A) > 1)
        psx_mod_write_half(AREA_STATE + 0x4A, 1);
}

/* ---- Stormy Pig Bag (area 3, Up at the keyhole door) ----
 * Tomba's item-show state 5/0B (area 3 overlay, steps at 800A539E, table
 * 801153CC): step 1 lifts the bag (+0x7C 180 -> 0 by 2), step 4 waits 60
 * (+0x20) and clears event 0x1D, step 5 waits 200 and finds 0x1E (the red
 * bag), step 2 waits 200, step 3 lowers the bag (+0x7C) and lets Tomba go.
 * Every wait is cut; the find waits until the clear banner has gone
 * (8009BCBC, set a frame or two after the clear) so both banners show.
 * Item 0x25 (+0x7A) only. */
#define TOMBA_OBJECT 0x800A5398u
#define STORMY_CLEAR_CODE 0x8011D3A0u
#define STORMY_CLEAR_INSTRUCTION 0x2404001Du /* addiu a0,zero,0x1D */
#define STORMY_FIND_CODE 0x8011D3D0u
#define STORMY_FIND_INSTRUCTION 0x2404001Eu  /* addiu a0,zero,0x1E */
#define STORMY_WAIT_CODE 0x8011D3E0u
#define STORMY_WAIT_INSTRUCTION 0x240200C8u  /* addiu v0,zero,200 */
#define STORMY_ITEM 0x25u
#define STORMY_TOMBA_STATE 0x0Bu
#define BANNER_SHOWING 0x8009BCBCu

/* Shortens the scene of the stormy pig's bag. */
static void stormy_pig_bag(void) {
    if (!psx_mod_game_started() || psx_mod_read_byte(TOMBA_STATE) != 5 ||
        psx_mod_read_byte(TOMBA_STATE + 1) != STORMY_TOMBA_STATE ||
        psx_mod_read_half(TOMBA_OBJECT + 0x7A) != STORMY_ITEM ||
        psx_mod_read_word(STORMY_CLEAR_CODE) != STORMY_CLEAR_INSTRUCTION ||
        psx_mod_read_word(STORMY_FIND_CODE) != STORMY_FIND_INSTRUCTION ||
        psx_mod_read_word(STORMY_WAIT_CODE) != STORMY_WAIT_INSTRUCTION)
        return;
    uint8_t step = psx_mod_read_byte(TOMBA_STATE + 2);
    int16_t lift = (int16_t)psx_mod_read_half(TOMBA_OBJECT + 0x7C);
    int16_t t = (int16_t)psx_mod_read_half(TOMBA_OBJECT + 0x20);
    if ((step == 1 || step == 3) && lift > 2)
        psx_mod_write_half(TOMBA_OBJECT + 0x7C, 2); /* step 1 needs exactly 0 */
    else if ((step == 2 || step == 4) && t > 1)
        psx_mod_write_half(TOMBA_OBJECT + 0x20, 1);
    else if (step == 5 && t > 1 && t <= 195 && !psx_mod_read_byte(BANNER_SHOWING))
        psx_mod_write_half(TOMBA_OBJECT + 0x20, 1);
}

/* ---- Villagers that give an event (type 0x45, main code 800ECAF4) ----
 * After the talk closes, the villager finds its event (+0xAC) with
 * 8001E220(ev, 0, 0), then in mode 1 step 3 holds Tomba for 200 frames
 * (+0x20) before letting him go (e.g. the Unbreakable Wire man in area 2).
 * The hold is cut once the event is found. */
#define VILLAGER_TYPE 0x45u
#define VILLAGER_HOLD_CODE 0x800ECCACu
#define VILLAGER_HOLD_INSTRUCTION 0x240200C8u /* addiu v0,zero,200 */
#define VILLAGER_TICK_CODE 0x800ECCB0u
#define VILLAGER_TICK_INSTRUCTION 0x96420020u /* lhu v0,0x20(s2) */
#define VILLAGER_FREE_CODE 0x800ECCD4u
#define VILLAGER_FREE_INSTRUCTION 0xA020BCAAu /* sb zero,BCAA */

/* Removes the stop of a villager's event. */
static void villager_event_hold(void) {
    if (!psx_mod_game_started() ||
        psx_mod_read_word(VILLAGER_HOLD_CODE) != VILLAGER_HOLD_INSTRUCTION ||
        psx_mod_read_word(VILLAGER_TICK_CODE) != VILLAGER_TICK_INSTRUCTION ||
        psx_mod_read_word(VILLAGER_FREE_CODE) != VILLAGER_FREE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI - 0xB0u; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != VILLAGER_TYPE || psx_mod_read_byte(o + 5) != 1 ||
            psx_mod_read_byte(o + 6) != 3)
            continue;
        uint16_t ev = psx_mod_read_half(o + 0xAC);
        int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
        if (ev < 0x100 && psx_mod_read_byte(EVENT_NEW_GAME + ev) != 0 && t > 1 && t <= 200)
            psx_mod_write_half(o + 0x20, 1);
    }
}

/* ---- Million Year Old Man (area 2 sec 4, Up at the door) ----
 * Actor type 0x4A runs a program (+0xB4 program, +0xB6 index into the
 * table at 8011BC10; ops dispatched via 80115294). Op 1 waits h[1] frames
 * on +0x20: two 360-frame waits, after "source of evil magic" (0x9C clear)
 * and after the Million Year Old Key (0x90 find); both are cut at once. The
 * game holds a found banner until the one before reaches its CLEAR, and in
 * this scene banner letters hold 20 frames instead of 90. Op 2 waits while
 * Tomba walks in from the door (5/0x64, 1 px a frame): he walks 5. */
#define MILLION_TYPE 0x4Au
#define MILLION_PROGRAMS 0x8011BC10u
#define MILLION_WAIT_LOAD_CODE 0x80117B5Cu
#define MILLION_WAIT_LOAD_INSTRUCTION 0x96020002u /* lhu v0,2(s0) */
#define MILLION_WAIT_TICK_CODE 0x80117B6Cu
#define MILLION_WAIT_TICK_INSTRUCTION 0xA6220020u /* sh v0,0x20(s1) */
#define MILLION_OP_TABLE_CODE 0x80117B3Cu
#define MILLION_OP_TABLE_INSTRUCTION 0x8C225294u  /* lw v0,0x5294(at) */

/* Any event-title letter still on screen (found or CLEAR banners): the
 * layer-8 glyph pool, 45 objects of 0xD4 from 800B0B88, +8 = 0x7D16. The
 * guard 8009BCBC covers found banners only. */
static int banner_letters_showing(void) {
    if (psx_mod_read_byte(BANNER_SHOWING))
        return 1;
    for (unsigned i = 0; i < 45; ++i) {
        uint32_t o = 0x800B0B88u + i * 0xD4u;
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 1 &&
            psx_mod_read_half(o + 8) == 0x7D16u)
            return 1;
    }
    return 0;
}

/* Like banner_letters_showing, but letters already flying out (phase 9)
 * no longer count: the next banner can start under them. */
static int banner_letters_holding(void) {
    for (unsigned i = 0; i < 45; ++i) {
        uint32_t o = 0x800B0B88u + i * 0xD4u;
        if (psx_mod_read_byte(o) == 1 && psx_mod_read_byte(o + 2) == 1 &&
            psx_mod_read_half(o + 8) == 0x7D16u && psx_mod_read_byte(o + 5) < 9)
            return 1;
    }
    return 0;
}


/* Shortens the scene of the 1,000,000 Year Old Man. */
static void million_year_old_man(void) {
    if (!psx_mod_game_started() ||
        psx_mod_read_word(MILLION_WAIT_LOAD_CODE) != MILLION_WAIT_LOAD_INSTRUCTION ||
        psx_mod_read_word(MILLION_WAIT_TICK_CODE) != MILLION_WAIT_TICK_INSTRUCTION ||
        psx_mod_read_word(MILLION_OP_TABLE_CODE) != MILLION_OP_TABLE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI - 0xB8u; o += 4) {
        if (!actor_live(o) || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != MILLION_TYPE || psx_mod_read_byte(o + 3) != 0)
            continue;
        uint16_t program = psx_mod_read_half(o + 0xB4), index = psx_mod_read_half(o + 0xB6);
        if (program > 8 || index > 64)
            continue;
        uint32_t base = psx_mod_read_ptr(MILLION_PROGRAMS + program * 4u);
        if ((base >> 24) != 0x80u)
            continue;
        shorten_banner_holds();
        uint16_t op = psx_mod_read_half(base + index * 4u);
        if (op == 2 && psx_mod_read_byte(TOMBA_STATE) == 5 &&
            psx_mod_read_byte(TOMBA_STATE + 1) == 0x64) {
            /* Tomba walks in from the door (5/0x64, 1 px a frame to ~185) */
            uint32_t pos = psx_mod_read_ptr(TOMBA_POSITION);
            if ((pos >> 24) == 0x80u) {
                int16_t x = (int16_t)psx_mod_read_half(pos + 2);
                if (x < 178)
                    psx_mod_write_half(pos + 2, (uint16_t)(x + 4));
            }
            continue;
        }
        if (op != 1)
            continue; /* not in a wait op */
        int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
        if (t > 1)
            psx_mod_write_half(o + 0x20, 1);
    }
}

/* ---- Black Pig Bag scene (area 2 sec 5, after the area 14 pigs) ----
 * Controller 04/23 (area 2 overlay, step +6) runs ~20 steps after Tomba
 * lands: clear 0x9F (step 3), clear 0x90 (step 4), the old man walks over,
 * pigs fly off, find 0xA0 (step 11), find 0x9D (step 20). Countdowns are on
 * +8 (step 6: +0xA; +8 there is an angle). Step 2 drops the bag 1 pixel
 * a frame; it falls 8. Steps that follow an event keep
 * their wait until the banner seen during it has gone (or 120 quiet frames)
 * so banners never overlap; every other wait, and the last one, is cut. */
#define BLACK_BAG_SUBTYPE 0x23u
#define BLACK_BAG_OBJECT 0x8009E660u
#define TOMBA_Y 0x800A53AEu
#define BLACK_BAG_EVENT_CODE 0x801198B0u
#define BLACK_BAG_EVENT_INSTRUCTION 0x2404009Fu /* addiu a0,zero,0x9F */
#define BLACK_BAG_WAIT_CODE 0x801198CCu
#define BLACK_BAG_WAIT_INSTRUCTION 0x2403015Eu  /* addiu v1,zero,350 */

static uint8_t s_black_bag_step = 0xFF;
static int s_black_bag_seen;
static int16_t s_black_bag_start;

/* Shortens the scene of the black bag. */
static void black_bag_scene(void) {
    if (!psx_mod_game_started() || !psx_mod_read_byte(CUTSCENE_FLAG_A7) ||
        psx_mod_read_word(BLACK_BAG_EVENT_CODE) != BLACK_BAG_EVENT_INSTRUCTION ||
        psx_mod_read_word(BLACK_BAG_WAIT_CODE) != BLACK_BAG_WAIT_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 2) != SCENE_CONTROLLER_TYPE ||
            psx_mod_read_byte(o + 3) != BLACK_BAG_SUBTYPE || psx_mod_read_byte(o + 4) != 1)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        if (psx_mod_read_byte(o + 5) == 2) {
            /* mode 2: back from the final area's warp (X at the old man):
             * clear 0x9D, walk to the door and go in. Every +8 countdown
             * is cut; the clear banner is lost to the room change. */
            int16_t w = (int16_t)psx_mod_read_half(o + 8);
            if (step < 21 && w > 1 && w <= 400) /* 21/22: walk in + fade */
                psx_mod_write_half(o + 8, 1);
            return;
        }
        if (psx_mod_read_byte(o + 5) != 1)
            return;
        /* banner letters (glyph pool, phase +6, timer +0x20) hold 90 frames
         * in phases 3 (title) and 8 (CLEAR / points): 20 in this scene */
        for (unsigned i = 0; i < 45; ++i) {
            uint32_t g = 0x800B0B88u + i * 0xD4u;
            if (psx_mod_read_byte(g) != 1 || psx_mod_read_byte(g + 2) != 1 ||
                psx_mod_read_half(g + 8) != 0x7D16u)
                continue;
            uint8_t phase = psx_mod_read_byte(g + 5);
            if ((phase == 3 || phase == 8) && (int16_t)psx_mod_read_half(g + 0x20) > 20)
                psx_mod_write_half(g + 0x20, 20);
        }
        if (step == 0 && psx_mod_read_byte(TOMBA_STATE) == 5 &&
            psx_mod_read_byte(TOMBA_STATE + 1) == 4) {
            /* Tomba drops in 2 a frame (5/04); 8 */
            uint32_t pos = psx_mod_read_ptr(TOMBA_POSITION);
            if ((pos >> 24) == 0x80u) {
                int16_t y = (int16_t)psx_mod_read_half(pos + 6);
                if (y < -300)
                    psx_mod_write_half(pos + 6, (uint16_t)(y + 6));
            }
        }
        uint32_t timer = o + (step == 6 ? 0xA : 8);
        int16_t t = (int16_t)psx_mod_read_half(timer);
        static const uint8_t counting[] = { 3, 4, 6, 8, 10, 11, 14, 16, 17, 20 };
        int counts = 0;
        for (unsigned k = 0; k < sizeof counting; ++k)
            counts |= counting[k] == step;
        if (step != s_black_bag_step) {
            s_black_bag_step = step;
            s_black_bag_seen = 0;
            s_black_bag_start = t;
        }
        if (step == 2) {
            /* the black bag (object at 8009E660) falls 1 a frame until it
             * is within 32 of Tomba's y (800A53AE); make it 8 */
            uint32_t bag = psx_mod_read_ptr(BLACK_BAG_OBJECT);
            if ((bag >> 24) == 0x80u && bag >= OBJECT_POOL_LO && bag < OBJECT_POOL_HI) {
                int16_t y = (int16_t)psx_mod_read_half(bag + 0x16);
                int16_t stop = (int16_t)psx_mod_read_half(TOMBA_Y) - 32;
                if (y < stop - 8)
                    psx_mod_write_half(bag + 0x16, (uint16_t)(y + 7));
            }
            return;
        }
        if (!counts || t <= 1 || t > 400)
            return;
        if (step == 3 || step == 4 || step == 11) {
            if (banner_letters_holding()) {
                s_black_bag_seen = 1;
                return;
            }
            if (!s_black_bag_seen && t > s_black_bag_start - 120)
                return;
        }
        psx_mod_write_half(timer, 1);
        return;
    }
}

/* ---- First-visit greeting (area 14 sec 7, after the old man's warp) ----
 * Actor 42/00 (handler 8011E560): step 0 locks Tomba and waits 60 (+0x20),
 * steps 2/3 show a text box that closes itself, step 4 waits 60 more and
 * lets him go. Both waits are cut (they end on -1). */
#define GREETING_TYPE 0x42u
#define GREETING_LOCK_CODE 0x8011E5B8u
#define GREETING_LOCK_INSTRUCTION 0x2402003Cu  /* addiu v0,zero,60 */
#define GREETING_WAIT_CODE 0x8011E720u
#define GREETING_WAIT_INSTRUCTION 0x2403003Cu  /* addiu v1,zero,60 */
#define GREETING_FREE_CODE 0x8011E758u
#define GREETING_FREE_INSTRUCTION 0xA020BCA7u  /* sb zero,BCA7 */

/* Shortens the greeting on entering an area. */
static void area_greeting(void) {
    if (!psx_mod_game_started() || !psx_mod_read_byte(CUTSCENE_FLAG_A7) ||
        psx_mod_read_word(GREETING_LOCK_CODE) != GREETING_LOCK_INSTRUCTION ||
        psx_mod_read_word(GREETING_WAIT_CODE) != GREETING_WAIT_INSTRUCTION ||
        psx_mod_read_word(GREETING_FREE_CODE) != GREETING_FREE_INSTRUCTION)
        return;
    for (uint32_t o = OBJECT_POOL_LO; o < OBJECT_POOL_HI; o += 4) {
        if (psx_mod_read_byte(o) != 1 || psx_mod_read_byte(o + 1) != 1 ||
            psx_mod_read_byte(o + 2) != GREETING_TYPE || psx_mod_read_byte(o + 3) != 0)
            continue;
        uint8_t step = psx_mod_read_byte(o + 6);
        int16_t t = (int16_t)psx_mod_read_half(o + 0x20);
        if ((step == 1 || step == 4) && t > 0 && t <= 60)
            psx_mod_write_half(o + 0x20, 0);
    }
}

/* ---- Event holds (found by scanning every area's code) ----
 * Many NPCs and scene objects find or clear an event (8001E220 / 8001E31C)
 * and then hold Tomba on a plain countdown (+0x20 = 180..480 frames) before
 * their next line or before letting him go. Each row is the load of that
 * countdown (addiu reg,zero,N) and the instruction that runs next (the
 * store, or the jump whose delay slot stores it): there the value is cut to
 * EVENT_HOLD_CUT frames while Tomba is held. The banners still play. */
typedef struct EventHold {
    uint32_t load_pc, load_word;  /* addiu reg,zero,N */
    uint32_t hook_pc, hook_word;  /* next instruction executed */
    uint8_t reg;
    uint8_t tested;   /* 1: played through, Tomba free after (move, attack, menu) */
    uint8_t unlocked; /* 1: the lock is set after the wait, so do not require it */
} EventHold;

static const EventHold k_event_holds[] = {
    { 0x800EF168u, 0x240200C8u, 0x800EF16Cu, 0x0803BC93u, 2, 1, 0 }, /* areas 5/8: Red Fortune Teller (event 0x2C) */
    { 0x800F1034u, 0x240200C8u, 0x800F1038u, 0xA6220020u, 2, 0, 0 }, /* areas 5/8 */
    { 0x800F3ED4u, 0x240200C8u, 0x800F3ED8u, 0xA6420020u, 2, 0, 0 }, /* areas 5/8 */
    { 0x800F543Cu, 0x240200C8u, 0x800F5444u, 0xA6220020u, 2, 0, 0 }, /* areas 5/8 */
    { 0x800F55FCu, 0x240200C8u, 0x800F5600u, 0xA6220020u, 2, 0, 0 }, /* areas 5/8: event 0x97 */
    { 0x80116C40u, 0x2402015Eu, 0x80116C44u, 0x08045C45u, 2, 0, 0 }, /* area 6: event 0x79 */
    { 0x80118DC8u, 0x240301E0u, 0x80118DCCu, 0xA6030020u, 3, 1, 0 }, /* areas 1/7: Flower Tower found (event 0xA4) */
    { 0x8011A098u, 0x2403012Cu, 0x8011A09Cu, 0xA6030020u, 3, 0, 0 }, /* area 3 */
    { 0x8011B774u, 0x24030168u, 0x8011B778u, 0xA6030020u, 3, 0, 0 }, /* area 9: event 0x10 */
    { 0x8011DDE8u, 0x24030168u, 0x8011DDECu, 0xA6030020u, 3, 0, 0 }, /* area 6: event 0x86 */
    { 0x801212C0u, 0x2403012Cu, 0x801212C4u, 0xA6030020u, 3, 1, 0 }, /* shared: event 0x10 */
    { 0x8012278Cu, 0x240300FAu, 0x80122790u, 0xA6030020u, 3, 0, 0 }, /* area 10 */
    { 0x80124B20u, 0x240200C8u, 0x80124B24u, 0xA2000069u, 2, 0, 0 }, /* area 10: event 0x4E */
    { 0x801258BCu, 0x2403012Cu, 0x801258C0u, 0x080496AEu, 3, 0, 0 }, /* area 10: event 0x7F */
    { 0x80125A00u, 0x2403012Cu, 0x80125A04u, 0x080496AEu, 3, 0, 0 }, /* area 10: event 0x7F */
    { 0x8012601Cu, 0x2402012Cu, 0x80126020u, 0x0804983Au, 2, 0, 0 }, /* area 10: event 0x74 */
    { 0x801273A0u, 0x24030168u, 0x801273A4u, 0xA6030020u, 3, 0, 0 }, /* area 10: event 0x40 */
    { 0x8012816Cu, 0x240200C8u, 0x80128170u, 0xA6020020u, 2, 0, 0 }, /* area 9: event 0x28 */
    { 0x801283B4u, 0x240300C8u, 0x801283B8u, 0xA6030020u, 3, 0, 0 }, /* area 4: event 0x77 */
    { 0x8012EBB0u, 0x240200C8u, 0x8012EBB4u, 0xA6020020u, 2, 0, 0 }, /* area 4: event 0x80 */
    { 0x8012F28Cu, 0x2402012Cu, 0x8012F290u, 0x0804BCFBu, 2, 1, 0 }, /* area 3: Troubled Thief talk + hand-in (event 0xBE) */
    { 0x80132A0Cu, 0x2402012Cu, 0x80132A10u, 0xA6220020u, 2, 0, 1 }, /* shared */
    { 0x80138940u, 0x240300B4u, 0x80138944u, 0x0804E299u, 3, 1, 0 }, /* areas 1/7: Broken Fountain fixed (event 0x1B) */
};
#define EVENT_HOLD_CUT 20u
static int s_holds_off; /* debug: "event_holds off" */
static int s_holds_all; /* debug: "event_holds all": untested rows too */
static unsigned s_hold_hits[sizeof k_event_holds / sizeof *k_event_holds]; /* debug */
static unsigned s_hold_cuts[sizeof k_event_holds / sizeof *k_event_holds];

/* Lets the player move in the places where a scene stops them. */
static void event_hold(struct CPUState* cpu, uint32_t pc) {
    if (!s_skip_scenes || s_holds_off)
        return;
    for (unsigned i = 0; i < sizeof k_event_holds / sizeof *k_event_holds; ++i) {
        const EventHold* h = &k_event_holds[i];
        if (h->hook_pc != pc || psx_mod_read_word(h->load_pc) != h->load_word)
            continue;
        if (!h->tested && !s_holds_all)
            return;
        if (cpu->gpr[h->reg] != (h->load_word & 0xFFFFu))
            return; /* reached another way: not this wait */
        s_hold_hits[i]++;
        if (!h->unlocked && !psx_mod_read_byte(CUTSCENE_FLAG_A6) && !psx_mod_read_byte(CUTSCENE_FLAG_A7) &&
            !psx_mod_read_byte(CUTSCENE_FLAG_AA) && psx_mod_read_byte(TOMBA_STATE) != 5)
            return; /* Tomba is free: nothing is held up */
        cpu->gpr[h->reg] = EVENT_HOLD_CUT;
        s_hold_cuts[i]++;
        return;
    }
}

/* debug: "event_holds" lists the rows that ran (hits/cuts). */
static int cmd_event_holds(const char* args, char* out, int cap) {
    if (args && strcmp(args, "off") == 0) s_holds_off = 1;
    if (args && strcmp(args, "on") == 0) s_holds_off = 0;
    if (args && strcmp(args, "all") == 0) s_holds_all = 1;
    int n = snprintf(out, (size_t)cap, "event_holds");
    for (unsigned i = 0; i < sizeof k_event_holds / sizeof *k_event_holds && n > 0 && n < cap - 24; ++i)
        if (s_hold_hits[i])
            n += snprintf(out + n, (size_t)(cap - n), " %08X:%u/%u", k_event_holds[i].load_pc,
                          s_hold_hits[i], s_hold_cuts[i]);
    return 0;
}

/* debug: "hold_probe on" records which object runs each hold's handler
 * (entry pc, prologue word), to find the scene for a test. */
typedef struct HoldProbe { uint32_t pc, word; } HoldProbe;
static const HoldProbe k_hold_probes[] = {
    { 0x800EED68u, 0x27BDFFC8u }, { 0x800F0EA4u, 0x27BDFFE0u }, { 0x800F3D3Cu, 0x27BDFFD8u },
    { 0x800F51D4u, 0x27BDFFD0u }, { 0x80116A00u, 0x27BDFFE0u }, { 0x80118BC4u, 0x27BDFFE8u },
    { 0x80119BC4u, 0x27BDFFE8u }, { 0x8011B65Cu, 0x27BDFFE8u }, { 0x8011D890u, 0x27BDFFC8u },
    { 0x80122650u, 0x27BDFFE8u }, { 0x801246CCu, 0x27BDFFD8u }, { 0x801257D4u, 0x27BDFFD8u },
    { 0x80125BF4u, 0x27BDFFD8u }, { 0x80127128u, 0x27BDFFE8u }, { 0x80127F8Cu, 0x27BDFFD0u },
    { 0x8012791Cu, 0x27BDFFD0u }, { 0x8012EA0Cu, 0x27BDFFD0u }, { 0x8012EFFCu, 0x27BDFFE8u },
    { 0x801327B8u, 0x27BDFFD0u }, { 0x801387A4u, 0x27BDFFE8u },
};
#define HOLD_PROBES (sizeof k_hold_probes / sizeof *k_hold_probes)
static int s_probe_on;
static uint32_t s_probe_obj[HOLD_PROBES][4];
static unsigned s_probe_hits[HOLD_PROBES];

/* Notes which code is stopping the player (tests). */
static void hold_probe(struct CPUState* cpu, uint32_t pc) {
    if (!s_probe_on)
        return;
    for (unsigned i = 0; i < HOLD_PROBES; ++i) {
        if (k_hold_probes[i].pc != pc)
            continue;
        uint32_t o = cpu->gpr[4];
        s_probe_hits[i]++;
        for (unsigned k = 0; k < 4; ++k) {
            if (s_probe_obj[i][k] == o) return;
            if (s_probe_obj[i][k] == 0) { s_probe_obj[i][k] = o; return; }
        }
        return;
    }
}

/* Command that turns hold_probe on or off. */
static int cmd_hold_probe(const char* args, char* out, int cap) {
    if (args && strcmp(args, "on") == 0) s_probe_on = 1;
    if (args && strcmp(args, "off") == 0) s_probe_on = 0;
    if (args && strcmp(args, "clear") == 0) {
        memset(s_probe_obj, 0, sizeof s_probe_obj);
        memset(s_probe_hits, 0, sizeof s_probe_hits);
    }
    int n = snprintf(out, (size_t)cap, "hold_probe");
    for (unsigned i = 0; i < HOLD_PROBES && n > 0 && n < cap - 64; ++i)
        if (s_probe_hits[i])
            n += snprintf(out + n, (size_t)(cap - n), " %08X:%u:%08X,%08X,%08X", k_hold_probes[i].pc,
                          s_probe_hits[i], s_probe_obj[i][0], s_probe_obj[i][1], s_probe_obj[i][2]);
    return 0;
}

/* Runs all the shortcuts on every frame. */
static void ft_vblank(void) {
    if (s_skip_logos)
        skip_logos();
    if (s_skip_scenes) {
        grant_clear_fog();
        skip_i_cant_swim();
        skip_branch_tips();
        skip_roof_man();
        skip_monkey_hop();
        skip_old_man();
        close_fog_box();
        dwarf_forest_locks();
        flower_tower_sparkles();
        skip_dwarf_gathering();
        lost_child_parent_leaves();
        pout_guard_lock();
        npc_event_lock();
        cheese_mouse_lock();
        phoenix_elder();
        master_of_skies();
        fire_pig_bag();
        haunted_pig_bag();
        charles_text();
        charles_pants();
        small_key();
        big_key_panels();
        thousand_year_old_man();
        event_doors();
        door_emotes();
        pig_capture();
        master_of_skies_flight();
        swimming_monkey();
        npc_event_waits();
        food_for_fuel_drive();
        skip_swim_lesson();
        entry_scrolls();
        scene_controllers();
        dive_lesson_find();
        boat_ride();
        mansion_pan();
        village_exit();
        stormy_pig_bag();
        villager_event_hold();
        million_year_old_man();
        black_bag_scene();
        area_greeting();
    }
}


/* ================================================================== port glue (FuzzynessUK, native port)
 * --fast-tomba turns the mod on (skip-event-pauses, skip-scenes and skip-fmvs on, like the recomp's defaults);
 * --fast-tomba-cutscenes [4|8|max] also shortens event-script sleeps while a cutscene holds Tomba (recomp option
 * fast-cutscenes, off by default).  The startup-logo skip is the port's own (--skip-intro).  The instruction hooks
 * are called from the game C (port/fixes.txt) with the values the recomp read from registers. */
int port_fast_tomba;

/* Chooses which shortcuts are on. */
void port_ft_configure(int on, int cutscenes, int speed)
{
    port_fast_tomba = on;
    s_skip_pauses = on;
    s_skip_scenes = on;
    s_skip_logos = 0;
    s_fast_sleeps = on && cutscenes;
    s_cutscene_speed = (uint32_t)speed;
}

/* Runs the shortcuts, when they are on. */
void port_ft_vblank(void) { if (port_fast_tomba) ft_vblank(); }

/* execCoreOpcode opLoop (op 0x11): value = the counter before its decrement */
int port_ft_dec_loop(int value, const void *script, const void *ctx)
{
    struct CPUState c;
    if (!port_fast_tomba) return value;
    memset(&c, 0, sizeof c);
    c.gpr[REG_V0] = (uint32_t)value;
    c.gpr[REG_A0] = port_retail_of(script);
    c.gpr[REG_A1] = port_retail_of(ctx);
    if (!c.gpr[REG_A0] || !c.gpr[REG_A1]) return value;
    dec_loop(&c, DEC_LOOP_DECREMENT);
    return (int)c.gpr[REG_V0];
}

/* tickAreaScript run(): before the sleep counter's increment */
void port_ft_sleep_tick(void) { if (port_fast_tomba) sleep_tick(0, SLEEP_TICK); }

/* spawnEventTitle: the banner's hold mode (0 = none) */
int port_ft_banner_lock(int state)
{
    struct CPUState c;
    if (!port_fast_tomba) return state;
    memset(&c, 0, sizeof c);
    c.gpr[REG_A2] = (uint32_t)state;
    banner_lock(&c, BANNER_LOCK_TEST);
    return (int)c.gpr[REG_A2];
}

/* stepMermaidTalk: event 0x99 as the lesson test reads it */
int port_ft_dive_lesson(int v)
{
    struct CPUState c;
    if (!port_fast_tomba) return v;
    memset(&c, 0, sizeof c);
    c.gpr[REG_V1] = (uint32_t)v & 0xFF;
    dive_lesson(&c, DIVE_LESSON_TEST);
    return (int)(c.gpr[REG_V1] & 0xFF);
}

/* an event hold's countdown as the game sets it (k_event_holds row of hook pc) */
int port_ft_event_hold(unsigned pc, int value)
{
    struct CPUState c;
    if (!port_fast_tomba) return value;
    for (unsigned i = 0; i < sizeof k_event_holds / sizeof *k_event_holds; ++i)
        if (k_event_holds[i].hook_pc == pc) {
            memset(&c, 0, sizeof c);
            c.gpr[k_event_holds[i].reg] = (uint32_t)value;
            event_hold(&c, pc);
            return (int)c.gpr[k_event_holds[i].reg];
        }
    return value;
}
