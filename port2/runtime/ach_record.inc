/* ach_record.inc (included by achievements.c): what a save remembers for the achievements that are moments rather
 * than states of the game (K_REC: the speedruns, Running on Fumes, Ten-Second Bacon, Can't Touch This, When Pigs Fly,
 * By the Numbers, Overflowing).
 *
 * Where: in the save itself.  The game writes 0xC00 bytes per save (memCardWriteFile, one write) and on load checks
 * the XOR of 0x200..0xBFE against the byte at 0xBFF, then copies only 0x988 bytes (GAME) from 0x200.  So 0xB88..0xBFE
 * is zero, read by nobody and under the checksum: the record goes at 0xB88 and the checksum is made again
 * (shims/card.c calls port_ach_card_write / port_ach_card_read for every whole Tombi! save written or read).
 *
 * Which save is being played: the card reads are remembered with their GAME clock (save + 0x208 = GAME + 8); when the
 * clock jumps (a save loaded) the record of the read with that clock is taken.  A new game (clock under a minute,
 * no such read) starts a clean record.  A save made without it (older port, console, another emulator) has an
 * unknown past: hit, fish used and bead order broken are taken as true, so those three cannot be earned in it.
 *
 * Record (12 bytes): "TPA" 1, flags (1 hit, 2 Sacred Fish used, 4 bead order broken, 8 saved, 16 rewound, 32 other equipment, 64 / 128 the
 * "2" / "5" plaque read), next bead 0..10, game overs
 * (255 = unknown or more), the bells rung (bit 0 the 100 Year Old Bell, 1 the 1000, 2 the 10000, 3 the Million: was
 * 0 before; bits 4-6 the Factory / Stonetown / Iron Town visited, Tomba Club), earned (u32 little endian: bit = list[].a of K_REC). */
#define REC_OFF 0xB88
#define REC_LEN 12
#define RF_HIT 1
#define RF_FISH 2
#define RF_BEADS 4
#define RF_SAVED 8   /* the game wrote this save (Signs? What Signs?: none may be made) */
#define RF_REWOUND 16   /* the rewind action was used in this game (rewind.c): the moments below cannot be earned */
#define RF_EQUIP 32  /* a weapon, pants or umbrella other than what a game starts with chosen (Just As I Started) */
#define RF_PLAQUE2 64    /* the "2" graffiti plaque of the Dwarf Forest read (Leftovers) */
#define RF_PLAQUE5 128   /* the "5" plaque of the Haunted Mansion read (Leftovers: both) */
/* the K_REC bits a rewind takes away (Alberto, 2026-12-18: the speedruns, the no-hit ones and the like): the speedruns
   (0..2), Running on Fumes (3), Ten-Second Bacon (4..11), Can't Touch This (12), When Pigs Fly (13), By the Numbers
   (14), Overflowing (15), Signs? What Signs? (18) and Just As I Started (19).  Leftovers (16) and For Whom the Bell Tolls (17) stay. */
#define REWIND_BLOCKS 0xCFFFFu
#define GV8(o) G8(PV_GVARS_LANDED - 0xA + (o))          /* GVARS + o (include/gvars.h) */
#define FISH() G8(PV_GCD_EXPLEV - 0x98 + 0x2FB)         /* GCD.bcffb: the Sacred Fish in use (D0SPSUB item 0x84) */
#define RATE (PORT_VERSION_PAL50 ? 50u : 60u)           /* GAME clock ticks a second (one a frame) */

static unsigned char rec[REC_LEN];
static int rec_ready;   /* rec is this game's */
static struct { unsigned t; unsigned char r[REC_LEN]; } seen[16];
static int nseen;

/* The achievements earned in this save, one bit each. */
static unsigned rec_earned(void) { return rec[8] | rec[9] << 8 | rec[10] << 16 | (unsigned)rec[11] << 24; }
/* How many beads the save's record has counted. */
static int rec_beads(void) { return rec[4] & RF_BEADS ? 0 : rec[5]; }
/* Notes an achievement in the save's record, unless the player went back in time. */
static void rec_earn(int bit) {
    if ((rec[4] & RF_REWOUND) && (REWIND_BLOCKS >> bit & 1)) return;
    unsigned e = rec_earned() | 1u << bit;
    rec[8] = (unsigned char)e, rec[9] = (unsigned char)(e >> 8), rec[10] = (unsigned char)(e >> 16), rec[11] = (unsigned char)(e >> 24);
}
/* Starts an empty record. "unknown" is for a save made before the records. */
static void rec_clean(int unknown) {
    memset(rec, 0, sizeof rec);
    rec[0] = 'T', rec[1] = 'P', rec[2] = 'A', rec[3] = 1;
    if (unknown) rec[4] = RF_HIT | RF_FISH | RF_BEADS | RF_SAVED | RF_EQUIP, rec[6] = 255;
}
/* Checks if a save holds a record. */
static int rec_valid(const unsigned char *r) { return r[0] == 'T' && r[1] == 'P' && r[2] == 'A' && r[3] == 1; }

/* shims/card.c: a whole Tombi! save (0xC00 bytes at s) was read / is being written */
void port_ach_card_read(const unsigned char *s) {
    int k = nseen++ % 16;
    seen[k].t = s[0x208] | s[0x209] << 8 | s[0x20A] << 16 | (unsigned)s[0x20B] << 24;
    if (rec_valid(s + REC_OFF)) memcpy(seen[k].r, s + REC_OFF, REC_LEN);
    else memset(seen[k].r, 0, REC_LEN);
}
/* Adds the record to a save that is about to be written. */
void port_ach_card_write(unsigned char *s) {
    unsigned char x = 0;
    if (!rec_ready || PORT_VERSION_JP) return;
    rec[4] |= RF_SAVED;   /* (before the copy: a save loaded later has been saved) */
    memcpy(s + REC_OFF, rec, REC_LEN);
    for (int i = 0x200; i < 0xBFF; i++) x ^= s[i];
    s[0xBFF] = x;
}

/* D0SPSUB3 subScreenUseItem (port/fixes.txt): an item used from the menu (or the panel's item tab) */
/* the menu's item handler (both overlays, port/fixes.txt), every item chosen: the boomerangs, the Grapple, the
   GrappleJack and the Dashing / Flash / Jumping Pants are equipped there (the Blackjack 0x1B and the Normal Pants 0x20
   are what a game starts with) */
void port_ach_item_chosen(int item) {
    if (!rec_ready) return;
    if ((item >= 0x15 && item <= 0x18) || item == 0x1C || item == 0x1D || item == 0x21 || item == 0x22 || item == 0x14) rec[4] |= RF_EQUIP;   /* 0x14: the umbrella (not needed to finish) */
}
/* Notes that the player has used one of the items that count. */
void port_ach_item_used(int item) {
    int b = item == 5 ? 1 : item == 0x7C ? 2 : item == 0x97 ? 4 : item == 0x98 ? 8 : 0;
    if (!b || !rec_ready) return;
    rec[7] |= (unsigned char)b;
    if ((rec[7] & 15) == 15) rec_earn(17);
}

/* the moments, looked at once per vblank */
static const unsigned char PIG_EV[8] = { 30, 111, 124, 34, 80, 85, 54, 160 };   /* the pigs' room sections 0..7 (x014 D_801256A8) */
static const unsigned char PIG_BIT[8] = { 7, 6, 8, 4, 9, 10, 5, 11 };            /* storm mouse water fire forest jungle ghost real */
static struct {
    unsigned last_t;
    unsigned char health, hurt, step, done160, pigdone, talk, qty[10], over, fish;
    unsigned short bike_at;
    unsigned bacon_start, bacon_stop;   /* the GAME clock when Tomba could move / when the bag took the pig (0: none) */
    int bacon_hit, chain;
} m;
/* Looks at the state of the game for the things that the record keeps. */
static void rec_look(unsigned t, int fresh) {
    unsigned area = G8(PV_GAME_AREA), sec = G8(PV_GAME_SECTION);
    unsigned char health = G8(PV_GAME_HEALTH), hurt = GV8(0x08), step = G8(PV_PLAYER_SUBSTATE);   /* (+5, the game's TObj.step; PV_PLAYER_STEP is +6, its state) */
    const unsigned short *task = (const unsigned short *)((const unsigned char *)port_hiram + 0x48);
    int hit = !fresh && (health < m.health || (hurt && !m.hurt));
    if (!fresh) {
        if (hit) rec[4] |= RF_HIT;
        if (FISH()) rec[4] |= RF_FISH;
        /* game over (transitionToGameOver: the main task's mode 3) */
        if (task[0] == 1 && task[1] == 3 && !m.over && rec[6] < 255) rec[6]++;
        /* Tomba Club: the three quarters that took the place of the cut Village of Civilization towns visited (the
           Factory AREA11, Stonetown AREA16, Iron Town AREA17), then back at the Y Crossing (18:1), fade-in over */
        if (task[0] == 1 && !G8(PV_GAME_FADE)) {
            rec[7] |= area == 0x0B ? 0x10 : area == 0x10 ? 0x20 : area == 0x11 ? 0x40 : 0;
            if (area == 0x12 && sec == 1 && G8(PV_GVARS_LANDED) && (rec[7] & 0x70) == 0x70) rec_earn(20);
        }
        /* Get a Life: 50 on the HUD's lives (drawHudLives shows GAME.playerLives - 1) */
        if (G8(PV_GAME_LIVES) >= 51) rec_earn(21);
        /* the Real Evil Pig captured: the speedruns and Can't Touch This */
        if (DONE(160) && !m.done160) {
            if (t < 3 * 3600 * RATE) rec_earn(0);
            if (t < 2 * 3600 * RATE) rec_earn(1);
            if (t < 75 * 60 * RATE) rec_earn(2);
            if (!(rec[4] & RF_HIT)) rec_earn(12);
            if (!(rec[4] & RF_SAVED)) rec_earn(18);
            if (!(rec[4] & RF_EQUIP)) rec_earn(19);
        }
        /* the Math Beads (items 67..76 = beads 1..10), each one new must be the next */
        for (int k = 0; k < 10; k++)
            if (QTY(67 + k) && !m.qty[k] && !(rec[4] & RF_BEADS)) {
                if (k == rec[5]) {
                    if (++rec[5] == 10) rec_earn(14);
                } else rec[4] |= RF_BEADS;
            }
        /* the three exp at 10 for real */
        if (!(rec[4] & RF_FISH) && !FISH() && G8(PV_GCD_EXPLEV) >= 9 && G8(PV_GCD_EXPLEV + 1) >= 9 && G8(PV_GCD_EXPLEV + 2) >= 9)
            rec_earn(15);
    }
    /* Ten-Second Bacon: the Evil Pigs' rooms (area 0x0E), read from the pig itself (GVARS.p48; TObj +4 b04, +5 step).
       b04 0 / step 1 is evilPigBossIntroTalk: when it ends (b04 1) it also lets Tomba go, the clock starts.  b04 2 /
       step 4 is the pig taken by the bag (bossRoomPlatformCaptureBoss): the clock stops; the section's event turns
       done later (updateSectionClearController step 4).  Not GVARS.b3f: every throw sets it and Tomba's landing clears
       it (playerStepVerticalJump), so a clock on it began again at each throw, the last one too, and the
       achievement came however long the fight was (Alberto, 2026-12-23). */
    unsigned char talk = 0;
    if (area == 0x0E && sec < 8 && !fresh) {
        const unsigned char *pig = *(unsigned char **)PORT_M0(PV_GVARS_LANDED - 0xA + 0x18);
        if (pig && port_is_ram_ptr(pig)) {
            talk = pig[4] == 0 && pig[5] == 1;
            if (talk) m.bacon_start = m.bacon_stop = 0;   /* (the room again: TRY AGAIN) */
            if (m.talk && pig[4] == 1) {
                m.bacon_start = t, m.bacon_stop = 0, m.bacon_hit = 0;
                port_printf("[achievements] Evil Pig %u: the fight starts (clock %u)\n", sec, t);
            }
            if (m.bacon_start && !m.bacon_stop && pig[4] == 2 && pig[5] == 4) {
                m.bacon_stop = t;
                port_printf("[achievements] Evil Pig %u: caught after %u.%02u s%s\n", sec, (t - m.bacon_start) / RATE,
                            (t - m.bacon_start) % RATE * 100 / RATE, m.bacon_hit || hit ? ", hit" : "");
            }
        }
        if (hit && !m.bacon_stop) m.bacon_hit = 1;
        if (DONE(PIG_EV[sec]) && !m.pigdone && m.bacon_start && m.bacon_stop && !m.bacon_hit &&
            m.bacon_stop - m.bacon_start <= 10 * RATE)
            rec_earn(PIG_BIT[sec]);
    } else m.bacon_start = m.bacon_stop = 0;
    m.pigdone = area == 0x0E && sec < 8 && DONE(PIG_EV[sec]);
    /* When Pigs Fly: the Lava Caves (3:2); a bite on a pig in the air is player step 0xE (playerStepBitten); any
       step on the ground or a hit ends the chain */
    if (area == 3 && sec == 2 && !fresh) {
        if (step == 0xE && m.step != 0xE && ++m.chain >= 10) rec_earn(13);
        if (step == 0 || step == 1 || step == 3 || step == 0x10 || step == 0x13 || step == 0x1C || step == 0x3D || hit)
            m.chain = 0;
    } else m.chain = 0;
    /* Running on Fumes: the Motocross Course (area 6): the gogocar (GVARS.p4c) passes the end of its path
       (animTimer over 0xC0: updateMotocrossRaceStarter's win) with fuel (+0xD0, from 0x80) at 6 or less */
    {
        unsigned char *bike = area == 6 ? *(unsigned char **)PORT_M0(PV_GVARS_LANDED - 0xA + 0x1C) : 0;
        unsigned short at = 0;
        if (bike && port_is_ram_ptr(bike)) {
            at = *(unsigned short *)(bike + 0x2C);
            short fuel = *(short *)(bike + 0xD0);
            if (!fresh && at > 0xC0 && m.bike_at > 0xA0 && m.bike_at <= 0xC0 && GV8(0x12) != 1 && fuel > 0 && fuel <= 6)
                rec_earn(3);
        }
        m.bike_at = at;
    }
    m.health = health, m.hurt = hurt, m.step = step, m.talk = talk, m.done160 = DONE(160), m.over = task[1] == 3;
    for (int k = 0; k < 10; k++) m.qty[k] = QTY(67 + k);
}
/* Keeps the record up to date with the game's clock. */
static void rec_tick(unsigned t) {
    if (!t || t < m.last_t || t > m.last_t + 25) rec_ready = 0;   /* (the title, or another save loaded) */
    m.last_t = t;
    if (!t) return;
    if (!rec_ready) {
        int k, found = -1;
        for (k = 0; k < 16 && k < nseen; k++) {   /* the newest read first */
            int j = (nseen - 1 - k) % 16;
            if (t >= seen[j].t && t <= seen[j].t + 100) {
                found = j;
                break;
            }
        }
        if (found >= 0 && rec_valid(seen[found].r)) memcpy(rec, seen[found].r, REC_LEN), rec[4] |= RF_SAVED;   /* (a
                                                                                    loaded game was saved) */
        else rec_clean(found >= 0 || t > 60 * RATE);
        rec_ready = 1;
        port_printf("[achievements] save record: %s (clock %u)\n",
                    found >= 0 && rec_valid(seen[found].r) ? "the save's" : found >= 0 || t > 60 * RATE ? "unknown past" : "new game", t);
        memset(&m, 0, sizeof m);
        m.last_t = t;
        rec_look(t, 1);   /* (what holds now is the save's, not new) */
        return;
    }
    rec_look(t, 0);
}

/* the rewind action (runtime/rewind.c): about to go back.  The save's record keeps it (a save written later says so) */
void port_ach_rewound(void) {
    if (!rec_ready || PORT_VERSION_JP) return;
    if (!(rec[4] & RF_REWOUND)) port_printf("[achievements] rewound: the speedrun / no-hit moments are closed in this game\n");
    rec[4] |= RF_REWOUND;
}
/* ... and a state was put back: the clock is the state's, the moments look again from here */
static void rec_restored(unsigned t) {
    if (!rec_ready) return;
    memset(&m, 0, sizeof m);
    m.last_t = t;
    if (t) rec_look(t, 1);
}
