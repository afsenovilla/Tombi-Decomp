/* Archipelago / Solo Randomizer: the game's side (the client itself is tombi_ap.dll / libtombi_ap.so, ap/).
 *
 * --archipelago and --solo-randomizer load the library at the first vblank and hand it the host table below.
 * Without either switch nothing here runs and every hook in port/fixes.txt sees port_ap_patched == 0 and
 * port_ap_fog == 0, so the game takes its own (vanilla) path.
 *
 * The TombaAP client patches the retail game's MIPS code in RAM; the port runs compiled C, so each of those patches
 * is a C hook here instead, switched on by the library (set_patched) once its session starts:
 *   addItemToInventory   -> port_ap_add_item: found items go to the stack at 0x8000B3F0/B400 for the client
 *   updateMainObjects    -> port_ap_cmd: the interface handler (SFX, stack pop, popup, music, door transitions)
 *   rewardVitalityMaxUp / rewardOneUp -> found items 0xFF / 0xFE
 *   rewardPants          -> picked up even with the Flash Pants owned
 *   printInfoMessage     -> no "Acquired!" after item popups (the client writes its own text)
 *   initGameConfig       -> port_ap_new_game: Clear the Fog cleared in a new game (port_ap_fog) */
#include "fuzzy_shim.h"
#include "../ap/src/tombi_ap.h"
#include <stdlib.h>

int port_ap_patched;      /* the hooks' switch: only the library sets it */
int port_ap_fog;          /* new games start with Clear the Fog cleared: only the library sets it */
static int ap_mode;       /* 0 off, 1 --archipelago, 2 --solo-randomizer, 3 --check-tracker alone */
static int ap_failed;
static const tombi_ap_api *ap_api;

/* runtime/fuzzy_mods.c */
extern int port_ap_active;
extern void port_warp_rules_apply(unsigned flags);

/* the option hooks' settings (the hook sites read them; all off until the library sets them) */
unsigned port_ap_bunk_flowers = 5;   /* Bunk Flowers the Phoenix needs (5: vanilla) */
unsigned port_ap_chicks = 4;         /* Chicks the 100 Year Old Man needs (4: vanilla) */
int port_ap_coconut_missing;         /* the Coconut Tree's Bomb stays while its check is missing */

/* Real pointer to an address of the game. */
static uint8_t *R(uint32_t a) { return (uint8_t *)port_ram_ptr(a); }
/* Reads a 32-bit little-endian number. */
static uint32_t rd32le(const uint8_t *p) { return (uint32_t)p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
/* Writes a 32-bit little-endian number. */
static void wr32le(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

/* ---------------------------------------------------------------------------------------------- the game's hooks */
#define STACK_SIZE 0x8000B3F0u
#define STACK 0x8000B400u
#define STACK_MAX 128u               /* 0x8000B400..0x8000B800 */
#define SFX_COMMAND 0x8000B140u
#define COMMAND 0x8000B141u
#define PARAM_A0 0x8000B142u
#define TRANSITIONS 0x8000AC00u

/* add_item.asm: each found item, with the camera and the area, on the stack the client reads */
int port_ap_add_item(unsigned id, unsigned qty)
{
    uint8_t *n = R(STACK_SIZE);
    while (qty-- && *n < STACK_MAX) {
        uint8_t *e = R(STACK + *n * 8u);
        memcpy(e, R(0x1F8000EEu), 2);    /* camera horizontal */
        memcpy(e + 2, R(0x1F8000F2u), 2); /* camera vertical */
        e[4] = (uint8_t)id;
        e[5] = *R(0x8009BCC8u);           /* area */
        e[6] = *R(0x8009BCCAu);           /* section */
        e[7] = 0;
        ++*n;
    }
    return 1;
}

/* interface.asm, once a frame from updateMainObjects: returns what the game must call (1 playSFX(*param),
   2 printInfoMessage(0, 0), 3 playJingle(*param) + MusicMute()), 0 when nothing is left */
int port_ap_cmd(int *param)
{
    uint8_t *sfx = R(SFX_COMMAND), *cmd = R(COMMAND);
    if (!port_ap_patched) return 0;
    if (*sfx) {
        *param = *sfx;
        *sfx = 0;
        return 1;
    }
    if (*cmd & 0x01) {   /* the client took the item at the top: the last one goes there */
        uint8_t *n = R(STACK_SIZE);
        if (*n) {
            --*n;
            memmove(R(STACK), R(STACK + *n * 8u), 8);
        }
        *cmd &= (uint8_t)~0x01;
    }
    if (*cmd & 0x02) {
        *cmd &= (uint8_t)~0x02;
        return 2;
    }
    if (*cmd & 0x04) *cmd &= (uint8_t)~0x04;   /* kill: the client never asks for it */
    if (*cmd & 0x08) {
        *cmd &= (uint8_t)~0x08;
        *param = *R(PARAM_A0);
        return 3;
    }
    if (*cmd & 0x10) {   /* door transitions: (retail address, new word) pairs up to 0xFFFFFFFF */
        for (uint32_t t = TRANSITIONS; t < 0x8000B000u; t += 8) {
            uint32_t target = rd32le(R(t)), v = rd32le(R(t + 4));
            uint8_t *p;
            if (target == 0xFFFFFFFFu) break;
            /* (the pairs come from a server's slot data: a word of the main RAM, whole, or nothing) */
            p = target >= 0x80010000u && target <= 0x801FFFFCu && !(target & 3) ? R(target) : 0;
            if (!p) continue;
            if ((v & 0xFF) == 0) v |= p[0];   /* keep the first byte */
            wr32le(p, v);
        }
        *cmd &= (uint8_t)~0x10;
    }
    return 0;
}

/* clear_the_fog.asm: initGameConfig, as a new game is made */
void port_ap_new_game(void)
{
    if (port_ap_fog) *R(0x8009C10Eu) = 0xFF;
}


/* ------------------------------------------------------------------------------------- the per-option hooks
   (the recomp's instruction hooks, as C the game calls: each gives the game's own value unless port_ap_patched) */
static unsigned rd8a(uint32_t a) { return *R(a); }
#define AP_ON port_ap_patched
#define EV(n) rd8a(0x8009C10Cu + (n))

/* tomba_green_pig.c: the Green pig's door while Lava Caves (0x22) is not cleared, fire out or not */
int port_ap_fire_mask(void) { return AP_ON && EV(0x22) != 0xFF ? 0 : 4; }

/* the same flags (8009C62B: one bit for each pig caught) as the Pig Gate reads them, 0x7F = every pig: the Green pig's
 * counts only once Lava Caves is cleared, not when open world put the fire out at the start */
int port_ap_pigs(int flags) { return AP_ON && EV(0x22) != 0xFF ? flags & ~4 : flags; }

/* tomba_chicks.c: a count of the required Chicks or more reads as 4 at the 100 Year Old Man */
int port_ap_chicks_count(int n)
{
    return AP_ON && port_ap_chicks < 4 && (unsigned)(n & 0xFF) >= port_ap_chicks ? 4 : n;
}

/* tomba_yan.c: Yan waits in the Trap Room while Take Out (0x97) is started and his Lunch Box held */
int port_ap_yan_waits(void) { return AP_ON && EV(0x97) == 0x01 && rd8a(0x8009C4A6u) != 0; }

/* tomba_bunk_flowers.c: the Bunk Flowers the Phoenix and the bird want */
int port_ap_bunk_needed(void) { return AP_ON && port_ap_bunk_flowers < 5 ? (int)port_ap_bunk_flowers : 5; }
/* the bird's "Bunk Flower used" test: Square beside it, free, with the count held, before the flight (0x23) */
int port_ap_bird_used(int used, void *bird)
{
    uint32_t b = port_retail_of(bird);
    int dx, dy;
    if (used || !AP_ON || port_ap_bunk_flowers >= 5 || !b) return used;
    if (EV(0x23) == 0xFF || rd8a(0x8009C44Eu) < port_ap_bunk_flowers || rd8a(0x800A539Cu) != 1 ||
        rd8a(0x8009BCA7u) != 0 || !(psx_mod_read_half(0x8009C9D8u) & 0x8000u))
        return 0;
    dx = (int16_t)psx_mod_read_half(b + 0x12) - (int16_t)psx_mod_read_half(0x800A53AAu);
    dy = (int16_t)psx_mod_read_half(b + 0x16) - (int16_t)psx_mod_read_half(0x800A53AEu);
    return dx >= -64 && dx <= 64 && dy >= -96 && dy <= 96;
}
/* fewer than 5 held: the flight takes none (removing 5 would wrap the count) */
int port_ap_bird_keeps(void) { return AP_ON && port_ap_bunk_flowers < 5 && rd8a(0x8009C44Eu) < 5; }

/* tomba_flower_tower.c: the dwarf who starts the Flower Tower talk stays while event 0xA4 is not cleared */
int port_ap_keep_tower_dwarf(void) { return AP_ON && rd8a(0x8009BCC8u) == 1 && EV(0xA4) != 0xFF; }
/* the rescue: the dwarves waited a second at chain step 4 with that dwarf gone (saves made before) */
static void flower_tower_vblank(void)
{
    static unsigned waited;
    int waiting = 0;
    if (!AP_ON || rd8a(0x8009BCC8u) != 1 || rd8a(0x8009C3E9u) != 4 || (rd8a(0x8009C62Bu) & 1) || EV(0xA4) == 0xFF) {
        waited = 0;
        return;
    }
    for (uint32_t i = 0; i < 200; ++i) {
        uint32_t o = 0x800A5970u + i * 0xD4u;
        unsigned live = rd8a(o), type;
        if (live < 1 || live > 7 || rd8a(o + 1) != 1) continue;
        type = rd8a(o + 2);
        if (type == 0x2D) { waited = 0; return; }
        if (type == 0x23 && rd8a(o + 5) == 5) waiting = 1;
    }
    if (!waiting) { waited = 0; return; }
    if (++waited >= 60) { *R(0x8009C3E9u) = 5; waited = 0; }
}

/* tomba_butterflies.c: the Leaf Butterfly roll keeps fewer bits (slot option leaf_butterfly_spawn_chance) */
unsigned port_ap_butterfly_mask(unsigned vanilla)
{
    int c = AP_ON && ap_api ? ap_api->butterfly_spawn_chance() : 0;
    unsigned m = c == 1 ? 3u : c == 2 ? 1u : c == 3 ? 0u : vanilla;
    return m < vanilla ? m : vanilla;
}

/* tomba_fog_scenes.c: outside the village a scene camera reads the fog as cleared (no exit 0 throw-out) */
int port_ap_fog_scene(void) { return AP_ON && rd8a(0x8009BCC8u) != 0; }

/* tomba_jungle.c: the Coconut Tree's Bomb stays while its check is missing (cleared reads as started) */
int port_ap_coconut_keep(void) { return AP_ON && port_ap_coconut_missing; }
/* A Hungry Monkey: the Animal Dash bit reads unset until the monkey's scene has taught it (stage 0x0B) */
int port_ap_monkey_dash_mask(void) { return AP_ON && rd8a(0x8009C225u) < 0x0B ? 0 : 0x40; }

/* tomba_masakari_swim.c: swimming learned before Charles' lesson (event 0x08 cleared, jungle stage not 4) */
int port_ap_swim_first(void) { return AP_ON && rd8a(0x8009BCC8u) == 10 && EV(0x08) == 0xFF && rd8a(0x8009C3E0u) != 4; }
/* Checks if Charles has to stay so that the player can learn to swim. */
int port_ap_charles_stays(void)
{
    return port_ap_swim_first() && (psx_mod_read_half(0x8009BCCAu) == 0 || rd8a(0x8009C3E0u) >= 2);
}
/* Stage of the river, when swimming comes first. */
int port_ap_river_stage(int stage) { return port_ap_swim_first() ? 4 : stage; }

/* tomba_baron_walk.c: Tomba's walk to Baron keeps the ground an NPC pushes back */
int port_ap_baron_walk(void *pos, int x)
{
    static void *s_pos;
    static int s_last, s_have;
    if (!AP_ON) return x;
    x = (int16_t)x;
    if (s_have && pos == s_pos && x <= s_last && s_last - x < 16) x = s_last + 1;
    s_pos = pos;
    s_last = x;
    s_have = 1;
    return x;
}

/* tomba_yom_fire.c: the 1,000 Year Old Man's first talk through the fire does not clear 0x0B; his key does */
int port_ap_yom_op(int op, int arg, int program)
{
    if (!AP_ON) return op;
    if (op == 10 && arg == 0x0B && EV(0x39) != 0xFF && (program & 0xFFFF) == 0) return 1;
    if (op == 22 && EV(0x0B) != 0xFF && EV(0x39) == 0xFF) *R(0x8009C10Cu + 0x0B) = 0xFF;
    return op;
}

/* ------------------------------------------------------------------------------------------------- host table */
static uint8_t h_read8(uint32_t a) { return psx_mod_read_byte(a); }
/* For the client: writes a byte of the game's memory. */
static void h_write8(uint32_t a, uint8_t v) { psx_mod_write_byte(a, v); }
/* For the client: reads a pointer of the game. */
static uint32_t h_read_ptr(uint32_t a) { return psx_mod_read_ptr(a); }
/* For the client: writes a pointer of the game. */
static void h_write_ptr(uint32_t a, uint32_t retail) { psx_mod_write_ptr(a, retail); }
static int h_game_started(void) { return 1; }   /* RAM is the game's from the first vblank on */
static void h_log(const char *line) { fprintf(stderr, "%s\n", line); fflush(stderr); }
/* For the client: checks if the game has been changed for the randomizer. */
static int h_patched(void) { return port_ap_patched; }
/* For the client: notes that the game has been changed for the randomizer. */
static void h_set_patched(void) { port_ap_patched = 1; }
/* For the client: turns on the start without fog. */
static void h_set_clear_fog(int on) { port_ap_fog = on != 0; }
/* For the client: rules of the Charity Wings. */
static void h_warp(unsigned flags) { port_warp_rules_apply(flags); }
/* For the client: how many Bunk Flowers the game asks for. */
static void h_bunk(unsigned n) { port_ap_bunk_flowers = n; }
/* For the client: how many chicks the 100 Year Old Man asks for. */
static void h_chicks(unsigned n) { port_ap_chicks = n; }
/* For the client: whether the coconut is missing. */
static void h_coconut(int missing) { port_ap_coconut_missing = missing; }
/* For the client: which sprite each pickup shows. */
static void h_sprites(const uint32_t *a, const uint8_t *m, const uint16_t *s, const uint8_t *v, unsigned n)
{
    extern void port_ap_sprites_set(const uint32_t *, const uint8_t *, const uint16_t *, const uint8_t *, unsigned);
    port_ap_sprites_set(a, m, s, v, n);   /* runtime/fuzzy_ap_sprites.c */
}

/* For the client: reads a file of the disc. */
static unsigned char *h_read_file(const char *path, unsigned *size) { return port_cd_read_named(path, size); }
/* For the client: frees a file that was read. */
static void h_free_file(void *p) { free(p); }

static const tombi_ap_host k_host = {
    TOMBI_AP_VERSION, h_read8, h_write8, h_read_ptr, h_write_ptr, h_game_started, h_log,
    h_patched, h_set_patched, h_set_clear_fog,
    h_warp, h_bunk, h_chicks, h_coconut, h_sprites,
    h_read_file, h_free_file,
};

/* --------------------------------------------------------------------------------------------------- loading */
#if defined(__wasm__) || defined(__3DS__)   /* Android / Switch / 3DS: no library there, the modes stay off (the mods
                                                of fuzzy_mods.c work) */
#define AP_LIB "tombi_ap"
#elif defined(_WIN32)
__declspec(dllimport) void *__stdcall LoadLibraryA(const char *);
__declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void *, char *, unsigned long);
#define AP_LIB "tombi_ap.dll"
#else
#include <dlfcn.h>
#include <unistd.h>
#define AP_LIB "libtombi_ap.so"
#endif

/* Opens the library of the Archipelago client. */
static void *ap_open(void)
{
#if defined(__wasm__) || defined(__3DS__)
    return 0;
#else
    char path[1024];
    size_t n;
#ifdef _WIN32
    n = GetModuleFileNameA(0, path, sizeof path - 32);
#else
    ssize_t r = readlink("/proc/self/exe", path, sizeof path - 32);
    n = r > 0 ? (size_t)r : 0;
#endif
    while (n && path[n - 1] != '/' && path[n - 1] != '\\') --n;
    strcpy(path + n, AP_LIB);
#ifdef _WIN32
    void *h = LoadLibraryA(path);
    return h ? GetProcAddress(h, TOMBI_AP_INIT) : 0;
#else
    void *h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    return h ? dlsym(h, TOMBI_AP_INIT) : 0;
#endif
#endif
}

/* at exit, before the libraries unload: Windows ends the client's network thread first, and the library's own
   clean-up then waited for it for ever (seen with no server to reach: the closed game's process stayed) */
#if !defined(__wasm__) && !defined(__3DS__)
/* Closes the connection at the end of the game. */
static void ap_stop(void)
{
    ap_api->stop();
}
#endif

/* Runs the Archipelago client on every frame. */
void port_ap_vblank(void)
{
    if (!ap_mode || ap_failed) return;
    if (!ap_api) {
        tombi_ap_init_fn init = (tombi_ap_init_fn)ap_open();
        ap_api = init ? init(&k_host, ap_mode == 1 ? "archipelago" : ap_mode == 2 ? "solo" : "tracker") : 0;
        if (!ap_api) {
            ap_failed = 1;
            fprintf(stderr, "archipelago: %s could not be loaded: %s off\n", AP_LIB,
                    ap_mode == 1 ? "Archipelago" : ap_mode == 2 ? "Solo Randomizer" : "the Check Tracker");
            return;
        }
#if !defined(__wasm__) && !defined(__3DS__)
        atexit(ap_stop);
#endif
    }
    ap_api->vblank();
    port_ap_active = ap_api->active();
    flower_tower_vblank();
}

/* for the option hooks and the tracker: the library's answers (vanilla values while it is not loaded) */
const tombi_ap_api *port_ap_api(void) { return ap_api; }

/* Reads the options of Archipelago. Returns 1 if the option was one of them. */
int port_ap_arg(const char *a)
{
    if (!strcmp(a, "--archipelago")) { ap_mode = 1; return 1; }
    if (!strcmp(a, "--solo-randomizer")) { if (ap_mode != 1) ap_mode = 2; return 1; }
    /* --check-tracker[=OPTIONS] (runtime/fuzzy_tracker.c): the library for its logic, alone if no other mode */
    if (!strncmp(a, "--check-tracker", 15) && (a[15] == 0 || a[15] == '=')) {
        extern void port_tracker_options(const char *);
        if (!ap_mode) ap_mode = 3;
        port_tracker_options(a[15] ? a + 16 : "");
        return 1;
    }
    return 0;
}
