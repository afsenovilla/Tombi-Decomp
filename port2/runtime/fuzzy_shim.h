/* The Tomba Recomp mod API (psx_mod_*) on the native port's RAM, so the recomp mods run with few changes.
 * Addresses are retail (0x80xxxxxx / 0x1F80xxxx). Words that hold pointers are native pointers in the port
 * (data image + relocated overlay data): read them with psx_mod_read_ptr (native -> retail) and write them
 * with psx_mod_write_ptr (retail -> native). Code words stay raw, so signature checks work unchanged. */
#ifndef FUZZY_SHIM_H
#define FUZZY_SHIM_H
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "port_runtime.h"

extern int port_in_game;
/* Reads a byte of the game's memory. */
static inline uint8_t psx_mod_read_byte(uint32_t a) { uint8_t *p = port_ram_ptr(a); return p ? *p : 0; }
/* Reads a 16-bit value of the game's memory. */
static inline uint16_t psx_mod_read_half(uint32_t a) { uint8_t *p = port_ram_ptr(a); return p ? (uint16_t)(p[0] | p[1] << 8) : 0; }
/* Reads a 32-bit value of the game's memory. */
static inline uint32_t psx_mod_read_word(uint32_t a) { uint8_t *p = port_ram_ptr(a); return p ? (uint32_t)p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24 : 0; }
/* Writes a byte of the game's memory. */
static inline void psx_mod_write_byte(uint32_t a, uint8_t v) { uint8_t *p = port_ram_ptr(a); if (p) *p = v; }
/* Writes a 16-bit value of the game's memory. */
static inline void psx_mod_write_half(uint32_t a, uint16_t v) { uint8_t *p = port_ram_ptr(a); if (p) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); } }
/* Writes a 32-bit value of the game's memory. */
static inline void psx_mod_write_word(uint32_t a, uint32_t v) { uint8_t *p = port_ram_ptr(a); if (p) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); } }
/* a native pointer into RAM / the scratchpad -> its retail address (0 for anything else) */
static inline uint32_t port_retail_of(const void *q)
{
    const uint8_t *b = q;
    if (b >= (const uint8_t *)port_ram && b < (const uint8_t *)port_ram + 0x200000) return 0x80000000u + (uint32_t)(b - (const uint8_t *)port_ram);
    if (b >= (const uint8_t *)port_scratch && b < (const uint8_t *)port_scratch + 0x400) return 0x1F800000u + (uint32_t)(b - (const uint8_t *)port_scratch);
    return 0;
}
/* a pointer-holding word: retail if it already is one (raw data), else the native pointer turned retail */
static inline uint32_t psx_mod_read_ptr(uint32_t a)
{
    uint32_t v = psx_mod_read_word(a);
    if ((v >> 24) == 0x80u || (v >> 20) == 0x1F8u) return v;
    return v ? port_retail_of((const void *)(uintptr_t)v) : 0;
}
/* Writes a pointer of the game, given by its original address. */
static inline void psx_mod_write_ptr(uint32_t a, uint32_t retail)
{
    void *n = retail ? port_ram_ptr(retail) : 0;
    psx_mod_write_word(a, (uint32_t)(uintptr_t)n);
}
/* Checks if a game is in progress. */
static inline int psx_mod_game_started(void) { return port_in_game; }

/* the few registers the recomp's instruction hooks read or write */
struct CPUState { uint32_t gpr[32]; };
#endif
