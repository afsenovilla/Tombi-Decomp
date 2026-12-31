"""Copies the Tomba! Recomp's Archipelago client and Solo Randomizer into port2/ap/src for tombi_ap.dll, with the
changes the native port needs (written as replacements so a newer recomp copy can be brought in again):

- mod_plugins.h / recomp_launcher.h / ImGui / SDL go: the memory calls come from the game's host table (tombi_ap.cpp)
- the TombaAP MIPS patches become the game's C hooks: patched() / set_patched() / set_clear_fog() of the host
- pointer words the client reads or writes go through read_ptr / write_ptr (the port keeps native pointers in RAM)
- the launcher panels go (the Python launcher has its own page); the Solo Randomizer's activation and vblank are
  called by tombi_ap.cpp

usage: python port_ap.py RECOMP_SRC_MODS OUT_DIR
"""
import os
import re
import shutil
import sys

SRC, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)


def read(name):
    """Reads a source file of the recomp."""
    return open(os.path.join(SRC, name), encoding="utf-8").read()


def write(name, text):
    """Writes an output file."""
    open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n").write(text)


def rep(text, old, new, count=1, name=""):
    """Replaces a text that must appear exactly count times; stops otherwise."""
    n = text.count(old)
    if n != count:
        sys.exit("port_ap: %s: %r found %d times, expected %d" % (name, old[:70], n, count))
    return text.replace(old, new)


for f in ["tomba_archipelago_client.h", "tomba_archipelago_game.h", "tomba_archipelago_json.h",
          "tomba_archipelago_data.inc", "tomba_offline_rando_data.inc"]:
    shutil.copy(os.path.join(SRC, f), os.path.join(OUT, f))

# ---- client: APCpp's header from its own include path
t = read("tomba_archipelago_client.cpp")
t = rep(t, '#include "../../lib/APCpp/Archipelago.h"', '#include "Archipelago.h"', name="client")
write("tomba_archipelago_client.cpp", t)

# ---- game
N = "game"
t = read("tomba_archipelago_game.cpp")
t = rep(t, 'extern "C" {\n#include "mod_plugins.h"\n', '#include "tombi_ap_shim.h"\nextern "C" {\n', name=N)
# pointer words
t = rep(t, "uint32_t sections_array = rd32(0x07C54C + s.area * 4u);",
        "uint32_t sections_array = rdp(0x07C54C + s.area * 4u);", name=N)
t = rep(t, "uint32_t entrances_array = rd32(sections_array + s.section * 4u);",
        "uint32_t entrances_array = rdp(sections_array + s.section * 4u);", name=N)
t = rep(t, "wfm_address = rd32(WFM_POPUP_PTR) & 0x0FFFFFFFu;", "wfm_address = rdp(WFM_POPUP_PTR) & 0x0FFFFFFFu;", name=N)
t = rep(t, "if ((rd32(WFM_POPUP_PTR) & 0x0FFFFFFFu) != borrowed_wfm",
        "if ((rdp(WFM_POPUP_PTR) & 0x0FFFFFFFu) != borrowed_wfm", name=N)
t = rep(t, """        uint32_t pointer = rd32(CHARACTER_SLOTS_ADDRESSES);
        wr32(CHARACTER_SLOTS_ADDRESSES, pointer + (uint32_t)char_count * 4u);""",
        """        uint32_t pointer = rdp(CHARACTER_SLOTS_ADDRESSES);
        wrp(CHARACTER_SLOTS_ADDRESSES, pointer + (uint32_t)char_count * 4u);""", name=N)
t = rep(t, "entities.push_back(rd32(pointer + (uint32_t)i * 4u));",
        "entities.push_back(rdp(pointer + (uint32_t)i * 4u));", name=N)
t = rep(t, "uint32_t handler_base = rd32(EVENT_CHAR_HANDLER_ARRAY_ADDRESS);",
        "uint32_t handler_base = rdp(EVENT_CHAR_HANDLER_ARRAY_ADDRESS);", name=N)
t = rep(t, """                wrblock(address, d);
                target_x += LETTER_WIDTH;""",
        """                wrblock(address, d);
                // the port's object pointers are native
                wrp(address + 0x40, address + 0x10);
                wrp(address + 0x44, address + 0x18);
                wrp(address + 0xA0, handler);
                target_x += LETTER_WIDTH;""", name=N)
# the patcher: the game's C hooks (runtime/fuzzy_ap.c) instead of MIPS written into RAM
t = rep(t, """    bool is_patched_or_unloaded() {
        bool main_hook_patched = rd32(A::PATCH_INTERFACE_HOOK) != HANDLER_HOOK_ORIGINAL;
        // This one loads last, so patching before it would be overwritten
        bool vitality_hook_patched = rd32(A::PATCH_RAISE_VITALITY) != RAISE_VITALITY_ORIGINAL;
        return main_hook_patched && vitality_hook_patched;
    }
    bool is_patched() { return rd32(A::PATCH_INTERFACE_HOOK) == HANDLER_HOOK; }
    bool patcher_patch_game() {
        if (is_patched_or_unloaded()) return false;
        log("Patching custom methods...");""",
        """    bool is_patched_or_unloaded() { return tombi_host_patched() != 0; }
    bool is_patched() { return tombi_host_patched() != 0; }
    bool patcher_patch_game() {
        if (is_patched_or_unloaded()) return false;
        log("Patching custom methods...");
        tombi_host_set_patched();
        log("Game patched");
        return true;""", name=N)
t = rep(t, """    void patch_clear_the_fog() {
        write_code(""", """    void patch_clear_the_fog() {
        tombi_host_fog(1);
        return;
        write_code(""", name=N)
write("tomba_archipelago_game.cpp", t)

# ---- Solo Randomizer
N = "offline"
t = read("tomba_offline_rando.cpp")
t = rep(t, """extern "C" {
#include "mod_plugins.h"
#include "recomp_launcher.h"
}
#include "imgui.h"

#include <SDL3/SDL.h>
""", """#include "tombi_ap_shim.h"
#include <chrono>
""", name=N)
t = rep(t, """    const char* base = SDL_GetBasePath();
    return base ? std::filesystem::path(base) : std::filesystem::path();""",
        """    return tombi_data_dir();""", name=N)
t = rep(t, "uint64_t t0 = SDL_GetTicks();", "uint64_t t0 = tombi_ticks_ms();", name=N)
t = rep(t, "std::to_string(SDL_GetTicks() - t0)", "std::to_string(tombi_ticks_ms() - t0)", name=N)
# the fog patch is the game's hook (set_clear_fog / the solo flag)
t = rep(t, """void capture_fog_original() {""", """void capture_fog_original() {
    return;   // tombi: the new-game hook, see set_fog_patch""", name=N)
t = rep(t, """void set_fog_patch(bool on) {""", """void set_fog_patch(bool on) {
    tombi_host_fog(on);
    return;""", name=N)
# the launcher window: gone (the Python launcher's Randomizer page writes solo_randomizer.ini)
a = t.index("// ---- the launcher's Solo Randomizer window ----")
b = t.index("}   // namespace\n\nPSX_MOD_CONSTRUCTOR(tomba_register_offline_rando_plugin)")
t = t[:a] + t[b:]
a = t.index("PSX_MOD_CONSTRUCTOR(tomba_register_offline_rando_plugin)")
b = t.index("#endif   // TOR_STANDALONE_TEST", a)
t = t[:a] + """/* tombi_ap.cpp: the Solo Randomizer's start and vblank */
void tombi_solo_activate(void) { offline_activate(); }
void tombi_solo_vblank(void) { offline_vblank(); }

""" + t[b:]
write("tomba_offline_rando.cpp", t)
print("port_ap: ok")
