/* The recomp's mod API (psx_mod_*) for tombi_ap.dll: every call goes to the game's host table (tombi_ap.cpp). */
#ifndef TOMBI_AP_SHIM_H
#define TOMBI_AP_SHIM_H
#include <stdint.h>
#include <filesystem>

extern "C" {
uint8_t psx_mod_read_byte(uint32_t a);
void psx_mod_write_byte(uint32_t a, uint8_t v);
uint32_t psx_mod_read_word(uint32_t a);
int psx_mod_game_started(void);
}
/* code words are the port's compiled C: nothing to write (the TombaAP patches are C hooks) */
static inline void psx_mod_write_code_word(uint32_t, uint32_t) {}

uint32_t tombi_read_ptr(uint32_t a);
void tombi_write_ptr(uint32_t a, uint32_t retail);
/* Turns an offset in RAM into a console address. */
static inline uint32_t tombi_ram(uint32_t a) { return a < 0x00200000u ? (a | 0x80000000u) : a; }
/* Reads a pointer of the game's memory. */
static inline uint32_t rdp(uint32_t a) { return tombi_read_ptr(tombi_ram(a)); }
/* Writes a pointer in the game's memory. */
static inline void wrp(uint32_t a, uint32_t v) { tombi_write_ptr(tombi_ram(a), tombi_ram(v)); }

int tombi_host_patched(void);
void tombi_host_set_patched(void);
void tombi_host_fog(int on);
std::filesystem::path tombi_data_dir(void);
uint64_t tombi_ticks_ms(void);
#endif
