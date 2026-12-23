# FuzzynessUK's mods for the native port

Gameplay mods ported from my [Tomba! Recomp](https://github.com/FuzzynessUK/TombaRecomp) edition to the
native port. They follow the port's own conventions: the game C is only changed through `port/fixes.txt`
(USA sections for now, since all the research was done on SCUS-94236), each mod is a command-line switch
of the game binary, and the launcher shows it as a tick on *Patches and mods* (`tools/port_mods.py`).

| Mod | Switch | What it does |
|---|---|---|
| Hold X to skip text | `--hold-skip-text` | While Cross is held, text boxes turn their pages by themselves. Only the message box sees the held button; Tomba and the menus read the untouched pad words. |
| Instant text | `--instant-text` | Every page of a message box is drawn in full on the frame it opens; Cross still turns the page. |
| Warp anywhere | `--warp-anywhere` | Charity Wings and Baron also work in the Underground Prison and the Haunted Mansion's rooms; the evil pig rooms (area 14) refuse instead. |

## Where the changes are

- `port2/runtime/fuzzy_mods.c` (new): the switches, the helpers the message box calls, and
  `port_fuzzy_vblank()` (per-vblank work: Warp Anywhere patches the item menu's Charity Wings / Baron rule
  lists while the menu is open).
- `port/fixes.txt`: one `@version usa` block for `src/func_8002FA24_scus94236.c` (the message box asks
  `port_text_press` / `port_text_cross`; with no switch they return exactly the retail test).
- `port2/runtime/main.c`: `port_fuzzy_arg()` in the option loop.
- `port2/shims/psyq.c`: one call to `port_fuzzy_vblank()` in `port_vblank`, after the `--poke` writes.
- `tools/port_mods.py`: the three ticks (English text, portable so the USA build shows them).

With none of the switches given the game behaves exactly as before.

## Tested

Headless USA build (`--headless --skip-movies`, scripted pad):
- Hold X: the opening speech holding Cross is over by vblank 1600 (retail: stuck on the first page).
- Warp anywhere: Charity Wings from the item menu in area 4 section 4 opens the destination list (retail:
  "Can't use this here."); area 14 section 1 still refuses.
- `tools/test_port_launcher.py`: 24 tests OK.

## Planned

Fast Tomba (shorter cutscenes and waits), the Archipelago client (native, APCpp) with the check tracker,
and the solo randomizer (a Randomizer / Archipelago page in the launcher).
