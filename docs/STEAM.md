# The Steam discs against the retail discs

"Tomba! Special Edition" on Steam (Limited Run Games, Carbon Engine emulator) ships three disc images in
`assets/data/`: `t_data_u.car` (ENG), `t_data_e.car` (FRE / ITA / GER / SPA / POR) and `t_data_j.car` (JPN). Each is a
plain raw 2352-byte image (docs/USA.md, "Steam"). This file lists, file by file, what each image changes against the
retail disc it was made from. Measured 2026-12-09 on the Steam files of the user's install; reproduce with

    python3 -I tools/isoext.py t_data_u.car STEAM_FS
    python3 -I tools/steam_diff.py RETAIL_FS STEAM_FS --list

No file is added or removed on any of the three images. Pictures of every change below were made from the discs and
are not in the repository (ship scripts, not pixels).

## Summary

| Steam image | Retail reference | Files changed | Limited Run changes | Other differences |
|---|---|---:|---|---|
| `t_data_u.car` | USA SCUS-94236 | 153 of 1085 | all 153 | none |
| `t_data_e.car` | PAL SCES-01330 **Rev 1** (no retail Rev 0 dump to compare with) | 998 of 2287 | 228 found by their kind | 770 Rev 0 / Rev 1 build differences (cannot be told apart) |
| `t_data_j.car` | USA SCUS-94236 (it is the USA build), text from JP SLPS-01144 | 207 of 1085 | the 153 files of `t_data_u` (122 palettes identical; the fonts Japanese) + 54 for the Japanese text | none |

What Limited Run changed is the same on every image: the PlayStation button glyphs (cross, circle, square, triangle,
L1, R1) became generic letters, and the colour of the square glyph became orange. Nothing else visible was found:
no level, sprite, model, sound or game-logic change. The USA executable is untouched; the PAL boot menu has a 4-byte
patch; the Japanese image has its own executable changes for the Japanese text.

## 1. Button glyphs in the dialogue fonts

The dialogue fonts (WFM3 banks: inside the area GAM files on USA, `AREAnn/MFNT*.WFM` on PAL) have four glyphs for the
face buttons. Steam replaces their bitmaps, in place, with letters in the same round frame. The two images use
different letters for the same retail glyph:

| Retail glyph | USA / JPN Steam | PAL Steam |
|---|---|---|
| cross (bottom) | B | A |
| circle (right) | A | B |
| square (left) | Y | X |
| triangle (top) | X | Y |

By position this is the Nintendo layout on the USA and Japanese images and the Xbox layout on the PAL image. How the
emulator maps a pad's real buttons was not checked.

- USA: 22 files, every dialogue bank that holds a button glyph (`AREA00/D003 D103 D203 D403 D505`, `AREA01/A008`,
  `AREA02/A003`, `AREA03/A005`, `AREA04/A007`, `AREA05/A003`, `AREA06/A002`, `AREA07/A008`, `AREA08/A003`,
  `AREA09/A003`, `AREA10/A003`, `AREA12/A007`, `AREA16/A003`, `AREA17/A003`, `AREA18/A003`, `AREA19/D008 D109 D208`).
  The training dialogues of the Village of All Beginnings (`AREA00/D*`) hold all four; the area banks hold cross and
  circle for the save prompt ("Save DATA? Yes cross No circle" becomes "Yes B No A"). Only the bitmaps change: the
  glyph numbers, sizes and dialogue words are the same.
- PAL: 85 files, the 17 dialogue fonts of each of the five Steam languages (`MFNTnnnF/G/I/P/S.WFM`). English (B),
  Dutch (H), Danish (D) and Swedish (W) fonts, which Steam does not offer, keep the PlayStation glyphs. 22 of the 85
  also differ in their text (Rev 0 against Rev 1, see section 5).
- JPN: the Japanese banks have letters too; checked on the save prompt, "はい→ A いいえ→ B" where the JP retail disc
  has triangle / cross, and an X glyph among the bank's unnamed glyphs.

## 2. L1 / R1 in the menu fonts

The 4 bpp font pages that hold the shoulder button labels next to the arrows have "L1 R1" redrawn:

- USA: "L R" in `SYSTEM/A000131.000`, `A00014.000`, `A00021.000`, `A00023.000` (the options, sub-screen and list font
  pages; one box of about 28 x 9 texels each).
- PAL: "LB RB" in `SYSTEM/A00300.000`, `A00501.000`, `A00600.000`, `A00700.000`, `A00800.GAM` and the per-language
  pages `A{2,3,4,6,7}0301.000`, `A{2,3,4,6,7}0601.000`, `A{2,3,4,6,7}0703.000` (20 files).

## 3. The square's colour: pink to orange

Colour `0x421F` (RGB 248, 128, 128) becomes `0x22DE` (240, 176, 64), and nothing else changes, in:

- every `AREAnn/CLUTnn.GAM` (121 files on USA and on PAL): one word in each of rows 16..24, entry 217, i.e. entry 9
  of the 16-colour palettes at VRAM (336, 496..504), the font palettes;
- `SYSTEM/A00005.000`: entry 9 of each of its nine 16-colour font palettes.

Entry 9 is the colour of the square glyph (7 cross blue, 8 triangle green, 10 circle red): the options page's button
row keeps its PlayStation shapes and only the square turns orange. In the new dialogue glyphs the Y letter uses that
entry, so the orange is probably meant for Y.

`AREA14/CLUT01.GAM` and `CLUT03.GAM` (Evil Pig areas) also have entries 6..15 of their last row (VRAM (304..319, 511))
changed from `0x8000` (opaque black) to `0` (transparent), on both images. No AREA14 file of the USA disc holds that
palette's CLUT word (0x7FD3); what draws with it, if anything, was not found.

## 4. Other changes on the USA image

- `AREA05/A003`, `AREA08/A003`, `AREA09/A003`, `AREA11/A002`, `AREA13/A004`, `AREA16/A003`, `AREA17/A003`,
  `AREA18/A003`, `AREA19/D008 D109 D208` (11 files): in the event-title bank, title 135, the unused placeholder of 22
  dots (notes/secrets.md: past the end of the title table), keeps 6 dots and the other 16 words become 0. Not visible
  in the game.
- `AREA00/D303`, `AREA13/D303`, `AREA14/A005`: the same data, compressed again (different GAM bytes).
- The image is 149 sectors shorter than the retail dump (the padding at the end); `SCUS_942.36` is byte-identical.

## 5. The PAL image: Rev 0 and the boot menu

`t_data_e.car` is SCES-01330 **Rev 0** (`EXE/MAIN0.EXE` sha1 `118459ce...`); the only retail dump here is Rev 1, so
the 998 changed files mix two things. The Limited Run kinds above account for 228 (122 palettes, 85 dialogue fonts,
20 font pages, the boot file). The other 770 are the Rev 0 build itself, which `tools/steam_diff.py` cannot tell
from a Steam edit: all nine `EXE/MAINn.EXE` (2048 bytes shorter), 675 `.BIN` files (area overlays, load lists,
`SYSTEM` overlays, texts) and 86 dialogue fonts whose text differs (Danish 17, Dutch 41, Swedish 19, English 4,
Italian 5). None of the fonts among them has a changed glyph bitmap (Dutch only reorders its glyphs); the `.BIN`
and `.EXE` files were not searched for Steam edits. A clean retail Rev 0 dump would
settle whether any of them hides a Steam edit as well.

`SCES_013.30` (the boot language menu): one instruction is replaced with a NOP, `sw $v0, -0xF9C($at)` at
0x80010FAC, which set the menu's idle counter (0x800AF064) to 1000 frames at start. The menu counts it down every
frame and acts when it passes 0 (`jal 0x80012104` with 1); without the store it starts at 0, so the menu presumably
goes on by itself on its first frame, letting the emulator's own language choice take over. Not run to confirm.

## 6. The "Japanese" image

`t_data_j.car` is not the Japanese disc. It is the USA build (USA file layout, `SYSTEM.CNF` boots `SCUS_942.36`)
with the Japanese script put in. Against the retail USA disc 207 files differ: the 153 Limited Run files of
`t_data_u.car` (identical palettes, fonts pages differently sized, see below) and the Japanese text:

- the 27 dialogue banks inside the area GAM files are WFM2 banks (the JP retail format: 12 px kanji, 10 px kana,
  voiced kana as two glyphs) instead of WFM3. They are new banks, not copies of the JP retail ones: of the 1572
  distinct texts, 1264 are word-for-word JP retail texts; most of the rest are JP retail texts with a `{BOX}` added
  (item names) or with the new A / B / X glyphs. `SYSTEM/DSPSUB.BIN` (two WFM2 banks, starting with 60948 and 27140
  bytes equal to the JP retail DSPSUB) and `DSPSUB3.BIN` (one WFM2 bank added) hold the sub-screen's Japanese text;
- `SYSTEM/A000131.000`, `A00014.000`, `A00021.000`, `A00023.000` are twice their USA size (Japanese menu fonts);
  `SYSTEM/A00003.GAM` (HUD page) bigger; `AREA00/A006.GAM`, `AREA19/A003.GAM`, `AREA08/INFO2.BIN` and
  `SYSTEM/INFO2.BIN` (6 bytes) changed;
- the load lists `SYS/LDAR*.BIN` / `LDSYS.BIN` (new file sizes);
- 12 area overlays (`X00 X01 X03 X04 X06 X09 X10 X11 X13 X14 X16 X17`, 26 copies in `SYSTEM/` and the areas) get 160
  bytes appended: the counting bytes 03, 04 .. A2 in all but X00, whose table has gaps (FF), so probably a table from
  the USA dialogue numbers to the Japanese bank's. Code changes: X04 passes message 9 / 13 where USA passes 10 / 14
  (three `li $a1`), X06 drops one call to `printInfoMessage`.

`SCUS_942.36` (same size; sha1 `4e6c2154`, 2130 bytes differ from the USA one):

- `FILE_LINKS` (0x800791A2..) and the tables after it up to 0x8007D2xx: the disc positions and sizes of the files
  that changed size;
- the pause / Select popup glyph tables at 0x8007EC95.. (Japanese words) and their placement in
  `func_8004F5A4_scus94236`: glyph width and step 8 -> 10 px (0x8004F7A0, 0x8004F7F4);
- the message box reader (`clearTalkPose`, the routine before `showMessageBox`): one text step reads 4 bytes instead of 2
  (0x8002FEB8) and the box's margins 8 / 6 become 7 / 10 (0x8002FF88, 0x8002FF90), for the taller Japanese lines.

So the Steam "Japanese" version plays the USA game (its content and fixes) with the JP retail script and new button
glyphs; the port's USA build reads its executable as an unknown version (docs/USA.md).

## 7. Patcher: Steam's Play button opens the port, with the Steam achievements

`tools/steam_patcher.py` (Windows release: `tomba-steam-patcher.exe`, built by `port2-exe.yml`) is a separate app,
run once. It finds the install through Steam's registry keys and `steamapps/libraryfolders.vdf` (or the folder the
player picks; `gamedef.xml` must name "Tomba! Special Edition") and:

- keeps Limited Run's `Tomba.exe` as `Tomba_LRG.exe` and writes the bridge as `Tomba.exe`;
- puts the port's launcher in `TombiPort/tombi-port.exe` (its settings, the extracted data and the port's memory
  cards live there too; saves default to `TombiPort/saves`), writes `TombiPort/steam_appid.txt` from the library's
  `appmanifest_*.acf` and lets the Users group write `TombiPort/` (`icacls`, when it had to run elevated);
- "Restore the original" puts `Tomba_LRG.exe` back as `Tomba.exe` (and deletes `TombiPort/` only if asked).

Options (written into the launcher's settings `TombiPort/tombi-port.json`, the rest of the file kept; read back
when the patcher opens again): widescreen (`aspect` `auto` / `tv`), the improved Spanish translation (`lang` 5 +
`patch_on`; only the European disc has Spanish), the redrawn graphics in the game's language (`gfx_redraws`, on by
default; off makes the launcher pass `--no-gfx-es`: NOW LOADING, LOAD / SAVE, TRY AGAIN stay English), "start the game directly" (`steam_direct`) and the button icons in the
texts (`prompts_style`: auto / playstation / xbox / nintendo). With `steam_direct` the bridge's `--steam` makes the
launcher start the selected game without showing its window (shown only while a disc is extracted the first time,
or when Play cannot start) and quit when the game closes; Ctrl held at start shows the launcher as usual.

Steam's "Verify integrity" or a game update brings Limited Run's `Tomba.exe` back; the patcher then shows "reverted",
and patching again keeps the new exe as `Tomba_LRG.exe`. It asks for elevation (UAC) only when it cannot write the
game folder. CLI for tests: `--status [DIR]`, `--patch DIR [--options wide,spanish,gfx,direct,prompts=xbox]`, `--restore DIR [--remove-port]`, `--payload DIR`;
`python3 tools/test_steam_patcher.py`.

The bridge (`port2/steam/tomba_bridge.c`, 64-bit, mingw-w64): Limited Run's exe is x86-64 and ships
`steam_api64.dll` (flat API, `ISteamUserStats` v012), which the i386 port cannot load, so the bridge owns the Steam
API and the port tells it what it unlocked:

1. Shift held at start, or `TombiPort/use_original` present, or no launcher: it runs `Tomba_LRG.exe` with the same
   arguments (the Carbon Engine menu, museum and extras) and exits with its code.
2. Started outside Steam (no `SteamAppId`): `SteamAPI_RestartAppIfNecessary(appid)` lets Steam start the game.
3. Otherwise `SteamAPI_Init` + `RequestCurrentStats`, then it starts the launcher with `--add-game` for each
   `assets/data/t_data_*.car` (the launcher adds, once and quietly, the ones it can play: today the USA image) and
   `TOMBI_STEAM_ACH=TombiPort\steam_achievements.txt`. The launcher and the game it starts run in a job object; the
   bridge waits until the job is empty (Steam shows the game as running until then).
   The bridge also passes `--steam-lang` with the game's language in Steam (Properties > General > Language,
   `ISteamApps::GetCurrentGameLanguage`), so the language is chosen as for any Steam game and not in Limited Run's
   menu (that menu is their compiled exe: not patched). The launcher picks the disc and language from it
   (`apply_steam_lang`): english the USA disc; french / german / italian / spanish / portuguese the PAL disc with
   `--lang` 1 / 2 / 3 / 5 / 6 (the improved Spanish and the redraws follow the launcher's settings for that
   language); a language with no playable disc in the library falls back to USA, then PAL in English. "PAL" is a
   Rev 1 disc when the library has one, else Steam's Rev 0 image (`t_data_e.car`, docs/REV0.md). On Rev 0 the
   improved Spanish (and the English cut-content lines) are not written into its data folder (the JSON is made
   against Rev 1's files): the launcher passes `--text-patch NAME.tombipatch.json` and tombi-pc loads the Rev 0
   compile `NAME_rev0.tpatch` beside it (`rev0_text_patch`; the Windows exe bundles those twins).
4. `port2/runtime/achievements.c` turns its achievements on when `TOMBI_STEAM_ACH` is set and writes its unlocked
   list there too (at start and on each unlock, so ones earned earlier in the port are sent as well). Every 250 ms
   the bridge reads it and, for each new id, `GetAchievement` (false until Steam's stats arrive: tried again later),
   `SetAchievement` when not yet unlocked, then `StoreStats`. It never clears one. Log: `TombiPort/steam_bridge.log`.

Port ids to Steam names (the 31 `ACH_*` strings in Limited Run's `Tomba.exe`; the port's `all`, the platinum, has no
Steam entry): the `MAP` table of `tomba_bridge.c`. The conditions are those of docs/ACHIEVEMENTS.md (branch `dev`):
not yet checked by playing. The achievement engine reads `panel_addrs.h` (PAL Rev 1, Rev 0, USA); JP has no
column yet, so it stays off there.

Tests (2026-12-09): `port2/steam/test_bridge.sh` runs the bridge under wine against a stand-in `steam_api64.dll` and
launcher (port2/steam/test/; CI job `steam-bridge`). The env path was checked on the i386 PAL build headless (event
flags poked: `fog` and `frog` written to the file); the wasm2c build gets no host environment (no Steam on Android)
and behaves as before. Rev 0 (2026-12-09): the launcher started as the bridge does (`--steam --steam-lang spanish
--add-game` Steam's Rev 0 image, offscreen) picked `SCES-01330 Rev 0` with `--lang 5 --text-patch`; that command ran
headless on the i386 and wasm2c Rev 0 builds (Spanish dialogue, 16:9); the env path wrote `fog` / `frog` on i386
Rev 0 and `--achievements` wrote `fog` on wasm2c Rev 0 (flags poked). Not run yet: the real Steam client, the patcher on Windows, the launcher started by the bridge.

## 8. PC launcher: Import from Steam

The PC launcher's library shows an "Import from Steam" card next to "Add game…" while the Steam install has a disc the
library lacks: `steam_patcher.find_installs` (Steam's registry keys and `libraryfolders.vdf`) finds `Tomba!`, and the
card queues `assets/data/t_data_u.car` (USA) and `t_data_e.car` (PAL Rev 0), read in place and extracted to
`data-scus94236` / `data-sces01330rev0` like any disc. `t_data_j.car` is left out (its executable is a version the port
does not have). Checked 2026-12-09 with the real images (headless): both identified, extracted, and the Rev 0 data boots;
`tools/test_port_launcher.py` test_import_from_steam. Not run on Windows with a real Steam install.
