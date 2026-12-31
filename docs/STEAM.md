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

The port recognises these letters (`port2/shims/prompts.c` `steam_letter`: the round frame and the letter's own font
colour, A 10, B 8, X 7, Y 9) and draws the `--prompts` style over them, as over the PlayStation glyphs. Before
2026-12-23 it did not, so with the Steam patcher the dialogues kept Limited Run's letters whatever the patcher's
"Button icons" said. Checked on the PAL Rev 0 image only; the USA letters are assumed to be the same bitmaps in the
Nintendo layout (not checked: the USA Steam image is not in the cloud). The square is pink as on the disc: the port
undoes Limited Run's palette edit (section 3).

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

The port puts the pink back whenever a font palette is uploaded to VRAM (`port2/shims/gpu.c` `steam_square_colour`, known
by the entries around it), since it draws the button glyphs itself.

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

### The Japanese image's load list (2026-12-24)

Limited Run updated the size of a grown file in `FILE_LINKS` and in the first load list record that names it, not in
the others. The reads use `FILE_LINKS` (cdLoadTask), so most stale records are harmless: the area overlays' (X11, X16,
X17 in `LDAR11/16/17`, the X files in `LDSYS`) are the last record of their list. One is not: the Map page's list in
`SYS/LDSYS.BIN` (words 191..226: `A00023-25.000`, `DSPCLUT.TIM`, `DSPSUB.BIN`, `SUBMAP.WMD`) gives DSPSUB the USA size
0x28F9C instead of 0x3C8C0, and `queueLoadList` places the next record at the overlay base + that size, so the map
model (`SUBMAP.WMD`, 43064 bytes) lands at DSPSUB + 0x28F9C, on the Japanese WFM2 bank Limited Run appended there.
Steam forum (2026-04): in Japanese, "the whole UI bugs out" for good after the quest that restores power (event 73,
Iron Castle engine room, 17:5). That this record is that bug is NOT shown: the real Japanese executable in
`tools/psxemu` plays the event 73 scene, its movie (skipped there) and the dialogue that follows without a fault, and
the Map page could not be opened in that test save.

The hook corrects it in Limited Run's emulator, which reads the image with `fopen` + `fread` (`cdriso.c`; Tomba.exe
imports both): `fread` on `t_data_j.car` is watched, and where a read holds the record's 16 bytes as Limited Run made
them (file offset 0xD79EB78: LBA 96128 + 24 + word 216), the size becomes 0x3C8C0. The `.car` is not changed.
`fix_jp_lists=0` in `steam_hook.ini` turns it off. `test_hook.sh` checks it on a stand-in image; not run in the real
Tomba.exe (its Play does not run in Wine) nor on Steam.

So the Steam "Japanese" version plays the USA game (its content and fixes) with the JP retail script and new button
glyphs; the port's USA build reads its executable as an unknown version (docs/USA.md).

## 7. Patcher: the port plays in place of Limited Run's emulator, from Limited Run's menu

What the user asked for (2026-12-09): Steam's Play button opens Limited Run's Tomba.exe and its menu as always; when a
game is started from that menu, the native port runs instead of Limited Run's emulator, full screen, 4x, widescreen,
with only the options chosen in the patcher, and the Steam achievements still unlock. Limited Run's exe and the disc
images (`.car`) are not changed. (A first version replaced Tomba.exe with a bridge that opened the port's launcher;
the user rejected it and it was removed. The patcher undoes it where it finds it.)

How Limited Run's exe works (static reading of Tomba.exe, 2026-12-09): one x64 process, PCSX-ReARMed linked in
(builtin GPU / SPU plugins, HLE BIOS), SDL2 + OpenGL, `steam_api64.dll` (SteamAPI_Init, its own achievement code over
the emulated RAM). The menu's start of a game loads a per-language PCSX save state, `assets/game/t_start_{u,es,fr,de,
it,po,jp}.stt` (`STv4 PCSX v1.9`), on the image that gamedef.xml names for that language. No ASLR (image base
0x140000000), imports `_wfopen` / `fopen` / `CreateFileW` / `SDL_RWFromFile`.

**The hook** (`port2/steam/lrg_hook.c` + `version.def`, built as `version.dll`): Limited Run's SDL2.dll imports
version.dll, which is not a KnownDLL, so Windows loads the one in the game folder. It forwards every export to the
system's version.dll, and inside Tomba.exe (only there) it redirects those file-opening imports in memory to watch
the paths. When the menu opens `t_start_<lang>.stt`, it:

1. reads `TombiPort/steam_hook.ini` (the patcher's options);
2. hides Limited Run's window and pauses its SDL audio;
3. starts `TombiPort/tombi-pc-usa.exe` on `assets/data/t_data_u.car` (u) or `TombiPort/tombi-pc-rev0.exe` on
   `t_data_e.car` with `--lang` 1 / 2 / 3 / 5 / 6 (fr / de / it / es / po): `--window --fullscreen --renderer gl
   --skip-intro --internal-res N --aspect auto|4:3 [--fps auto] [--prompts S] [--no-gfx-es] [--lrg-videos DIR --lrg-no-fix [--lrg-fixed TombiPort\videos]] [--subtitles] [--text-patch
   patches/es_mejorada.tombipatch.json]` (Rev 0 loads `es_mejorada_rev0.tpatch` beside it), `--save-dir
   <Saved Games>\Limited Run Games\Tomba\TombiPort\{usa,rev0}` (see "Saves and Steam Cloud" below) `--cache-dir
   TombiPort/saves/{usa,rev0}`, `--music-pak assets\ost.pak` when Limited Run's own music switch is on "Remastered"
   (see "Remastered music" below), output to `TombiPort/tombi-port.log`, in a kill-on-close job;
4. while the port runs, passes the ids it writes to `TombiPort/steam_achievements.txt` (`TOMBI_STEAM_ACH`,
   port2/runtime/achievements.c) to Steam through the `steam_api64.dll` Tomba.exe already initialised (flat API,
   ISteamUserStats v012), with Limited Run's names (the `MAP` table; never clears one);
5. when the port closes, closes Tomba.exe.

**Steam overlay** (2026-12-11, the user: only Discord's overlay showed over the port, so no Steam pop-up for an
unlocked achievement). Steam puts its overlay (`GameOverlayRenderer64.dll`) into the 64-bit Tomba.exe it starts, not
into the 32-bit port, so the overlay drew in Limited Run's hidden window only. The hook now takes the folder of the
`GameOverlayRenderer64.dll` loaded in Tomba.exe (only there when the player has the overlay on) and passes the 32-bit
`GameOverlayRenderer.dll` of that folder as `TOMBI_STEAM_OVERLAY`; the Windows port loads it at start, before SDL makes
its window and GL context (`port_steam_overlay`, runtime/host_win32.c), with Steam's `SteamGameId` / `SteamAppId`
inherited from Tomba.exe. Logged in both logs (`Steam overlay: ...`). `steam_overlay=0` in `steam_hook.ini` turns it
off. The user confirmed on real Steam (2026-12-12): Shift+Tab opens Steam's overlay over the port.

**Achievement pop-ups** (2026-12-12): with the overlay in the port, achievements set from Tomba.exe reached Steam but
showed no pop-up (Steam draws it in the overlay of the process that set it: Tomba.exe's, hidden). So the port sets
them itself (runtime/steam_win32.c): the hook passes the 32-bit `steamclient.dll` beside the `steamclient64.dll`
Limited Run's `steam_api64.dll` loaded (`TOMBI_STEAM_CLIENT`); the port loads it on a thread of its own, opens a pipe
to Steam with the inherited `SteamAppId` (ISteamClient `SteamClient018`, ISteamUserStats v012, `__thiscall` vtable
slots as in the Steamworks headers; Steam Achievement Manager talks to Steam the same way) and sets every id of the
`TOMBI_STEAM_ACH` list with Limited Run's name (`port2/steam/ach_names.h`, shared with the hook). The user's choice:
only the port unlocks them, so a missing pop-up is seen rather than covered by an unlock from Tomba.exe; nothing is
lost if the port cannot (it hands its whole list over again at every start). `hook_achievements=1` in
`steam_hook.ini` makes the hook set them too, as before. Logs: `[steam] ...` in tombi-port.log,
"Steam achievements: ..." in steam_hook.log. The port's line waits 15 s before its first unlock (`TOMBI_STEAM_WAIT_MS`,
0 in the test): on 2026-12-12 an unlock handed over in the first second, before the window, reached Steam with no
pop-up. (Its first version used `__attribute__((constructor))`, which never runs in the port: shims/psyq.c has its own
`__main`; both start-up calls are now made from main(). Steam itself puts its overlay into the port.) Stand-in test in `test_hook.sh` (mock steamclient with the same slots).
On real Steam (2026-12-12/13) the port's unlocks reached Steam, still with no pop-up: Steam shows it only in the
overlay of the process it started (Tomba.exe, hidden), whichever process sets the achievement.

**The port's own pop-up** (2026-12-13, runtime/ach_toast.c; the user picked the style from mock-ups): for every
achievement the port's line has just set, runtime/steam_win32.c asks Steam for its name in Steam's language for the
game (ISteamUserStats `GetAchievementDisplayAttribute(name, "name")`, slot 12; Steam has all 31 translated) and its
icon (`GetAchievementIcon`, slot 11, then ISteamUtils `SteamUtils009` `GetImageSize` / `GetImageRGBA`, slots 5 / 6),
and the title "Achievement unlocked!" in that language (ISteamApps v008 `GetCurrentGameLanguage`, slot 4). The port
draws Limited Run's style (yellow box, dark brown edge, Luckiest Guy) at 70 % of the 1080p design, at the top centre
of the picture, dropping in with a small bounce, 4 s, one after another; names too long for a line go on two. It
plays Steam's own sound, `<Steam>\steamui\sounds\deck_ui_achievement_toast.wav` (read on the player's PC; mixed by
shims/sound.c `port_sound_effect`). Nothing of the names, icons or sound is in the repo or the patcher. Patcher
option "Show achievements when you unlock them" (ini `achievement_popup=`, on by default; off: `--no-achievement-popup`),
with an info button saying why. Drawn by both presenters (runtime/sdl.c, shims/gpu_gl.c; the wasm2c builds too since
2026-12-16, for Android: docs/ACHIEVEMENTS.md "The pop-up without Steam"). Test: `--toast-test FRAME:TITLE|NAME[|ICON.rgba]` and `--toast-sound WAV`.

**Saves and Steam Cloud** (2026-12-10, from the Steam forum's save threads). Steam Cloud keeps this game's files
under `<Saved Games>\Limited Run Games\Tomba\` (Steam's ufs settings of app 2851150, read from
api.steamcmd.net: root `WinSavedGames`, pattern `*`, recursive, at most 50 files, 97 MB). The hook asks Windows for
the Saved Games folder (`SHGetKnownFolderPath`, FOLDERID_SavedGames) and gives the port
`...\Tomba\TombiPort\{usa,rev0}` as `--save-dir`: the memory card `tombi_mc0.mcd` and `achievements.txt` go to the
player's Steam account and survive an uninstall. The widescreen cache (27 files per disc, over the 50-file limit
with Limited Run's own saves) stays in the game folder through `--cache-dir TombiPort\saves\{usa,rev0}`, which is
also where the patcher's pre-generation writes it. A card and achievement list of the game folder (before this
change) are moved over once, when the cloud folder has none yet (logged). No Saved Games folder: the game folder,
as before. `test_hook.sh` checks the arguments and the move (Wine's own Saved Games folder).

The Japanese start state, Shift held at that moment, `TombiPort/use_original`, `mode=log` in the ini or a missing
binary leave Limited Run's emulator running. `TombiPort/steam_hook.log` lists every file the exe opens (with
`mode=log` it only logs: the way to read a new Limited Run build).

**Antivirus false positives** (Kaspersky `HEUR:Trojan.Win32.Generic` reported on 0.9.10, 2026-12-14): since 0.9.11
the patcher is a PyInstaller folder (the exe + `_internal/`, with the payload as plain files in `_internal/payload/`)
zipped at the top of the release zip, not a one-file exe that unpacks programs and DLLs into `%TEMP%` and runs them
(the "dropper" pattern heuristics flag); the exe (`--version-file`) and `version.dll` (`port2/steam/version.rc`,
`hook_ver.h` from `VERSION`) carry version resources that say what they are. The bootloader is built from source
(already so for the launcher). The code stays unsigned (the owner's choice). A remaining detection is reported to the
vendor as a false positive (Kaspersky: opentip.kaspersky.com).

**The patcher** (`tools/steam_patcher.py`, CI artifact `tomba-steam-patcher`; its window in the language Windows is in: English, Spanish, French, German, Italian, Portuguese, Dutch, Swedish, Danish, Russian or Japanese, texts in `tools/steam_patcher_text.py`, `TOMBA_PATCHER_LANG` to try one): finds the install
(Steam registry + libraryfolders.vdf), copies the payload's `TombiPort/` (game binaries + SDL2.dll, the improved
Spanish JSON and its Rev 0 compile) and writes `steam_hook.ini` (aspect, internal_res 1-4, 6 or 8, spanish, gfx, videos
hd|subs|disc, fix_videos, prompts, crt, aa, texture_filter, fps auto|off, shader, shader_preset, shader_params), then
`version.dll` last.  The Shaders tab (`ShadersTab`, as the PC launcher's, docs/PORT.md "RetroArch shaders") downloads
libretro's GLSL pack into `TombiPort/shaders/glsl` and draws its previews with the patched port from the Steam `.car`;
the choice's preset (relative to TombiPort) and parameter values go to `shader_preset=` / `shader_params=NAME=VALUE;...`,
which the hook turns into `--shader "<TombiPort>\PRESET"` and `--shader-param` (a path outside TombiPort, a missing file or a
parameter that is not NAME=NUMBER is left out and logged); favourites and per-preset values in `TombiPort/shader_settings.json`. `vsync=0`: `--vsync off` (default 1); `square_pixels=1`: `--pixels square` (default 0); `fps=auto` (the
default, also when an older patcher's ini has no `fps=` line) passes `--fps auto`: the European games step 50 times a
second, and shown one picture per step on a 60 Hz screen every fifth picture stays up twice, a jerk five times a
second (the Steam forum's "stuttering", 2026-12-18); the in-between pictures are interpolated instead (docs/PORT.md
"High frame rates"; off when the screen is not faster than the game, so the USA game on a 60 Hz screen is as before). With HD movies and "Fix the English typo in the cutscene"
(a check box shown under the movies option when HD is picked, on by default; the user, 2026-12-11), it then makes
`TombiPort/videos/new_100_us.ogv` with the port's `--fix-lrg-video` (as `.part`, renamed when whole) and sets
`fix_videos=1`: the hook's file hooks (`fixed_video`) open that copy whenever Tomba.exe opens
`...videos\<name>.ogv` and a copy of that name exists, and the port gets `--lrg-fixed` (also with Shift, in Limited Run's emulator). The port never fixes the movie at run
time from Steam (`--lrg-no-fix`): unticked, Limited Run's movie plays as it is. Limited Run's
`assets/videos` is never written. It refuses a `version.dll` that is not its own (another mod). Restore deletes its
`version.dll` (TombiPort/ only when asked: it holds the port's memory cards). Steam's file check leaves extra files
alone, so a patch survives it. The port's saves are not in `TombiPort/` but in Steam Cloud's folder (above). Window (user's choices, 2026-12-10): "Redrawn graphics" shows the five languages as flags drawn
with shapes, no Skip on the progress bar, no "delete the port's folder" option (`--restore --remove-port` stays on the
command line), and the Android app's pig nose as icon (`tools/icons/steam_patcher.ico`, made from the Android
launcher foreground; exe, window and taskbar through its own AppUserModelID).

**Language** (ini `language=`, read by the hook's `forced_for`; the patcher's own Force language option, 2026-12-10,
was removed the same day at the user's request once Limited Run's menu had the extra entries below; the patcher keeps
the value the menu wrote): `auto` (default) keeps what Limited Run's menu
started; `us` runs the USA disc; `en fr de it nl es pt sv da` run the European disc with `--lang 0`-`8`, whatever the
menu started (the Japanese start too). The European `t_data_e.car` holds all nine PAL languages (MAIN0-8.EXE) where
Limited Run's menu offers five; English, Dutch, Swedish and Danish checked headless on it (Rev 0, i386: boot, new game,
the first dialogue). `port2/steam/test_hook.sh` covers Swedish, European English and USA from the Japanese start.
`ru` (2026-12-24, the user) is the Russian fan translation: the European disc's English (`--lang 0`) with
`--text-patch patches/ru_test_rev0.tpatch --gfx-recipe patches/ru_test_rev0.tbtr --gfx-loc` (both files in the
patcher's payload, `port2-exe.yml`; docs/PORT.md "Testing languages"). Without the files the menu's own game runs. The
European disc because Steam's image of it is the Rev 0 the patch is made for; Steam's USA image differs from ours in
153 files.

**Limited Run's language menu, five more entries** (user's request 2026-12-10: "cleanly, in Limited Run's menu"; Russian
2026-12-24).
`version.dll` extends the menu in memory (`menu_extend` in `port2/steam/lrg_hook.c`): after Japanese come English
(Europe), Dutch, Swedish, Danish and Russian, in blue, named in the menu's language (`EXT_NAME`, from loc_*.txt order); the list
stays seven rows high (the box is a stretched picture: not made taller) and scrolls, with Limited Run's title-menu
arrows (`title-arrow_up` / `title-arrow_down`, texture getter 0x140a31720, sprite 0x140a4da50) right of it when more
entries lie above or below. Picking one writes `language=en/nl/sv/da/ru` to steam_hook.ini (the same setting as the
patcher's Force language; the menu opens on it next time); Limited Run's menus keep their language (English for English
(Europe)). Picking one of Limited Run's own writes `language=auto`; Esc changes nothing. Tomba.exe addresses (base
0x140000000, no ASLR): list draw 0x1409ff0a0 (called at 0x140a69966), input 0x140a014a0 (Down limit 0x140a01913 /
0x140a0191c, Right 0x140a018bb, Enter 0x140a016ba / 0x140a016f7 store the cursor to +0x64 / +0x10), open 0x140a01a10
(called at 0x140a62fc6), loc lookup 0x1409d1ce0, text 0x140a6edb0 (9 args), dialog object 0x143a63c18 (+0xc cursor,
+0x64 result read by the owner at 0x140a63001). Every patched byte is compared first; another Tomba.exe build is left
alone (logged). Checked in Wine with the real Tomba.exe and a stand-in steam_api64 (menu, scrolling, saving, reopening,
Spanish and Japanese menus); Play cannot be checked in Wine (Limited Run's own game start closes there, also without
the DLL), the ini-to-port path is test_hook.sh's.

**Widescreen pictures made on the player's PC** (2026-12-10, the user's request: everything ready before the first
play). After patching, the patcher shows a progress bar while it makes every room's widescreen strips once
(`steam_patcher.pregenerate`): one headless run of the installed port per room of `ROOMS[]` in
`port2/runtime/ws_backdrop.c` (27 rooms, `WS_ROOMS`; a test keeps the two lists equal) and per Steam disc present
(Rev 0 on `t_data_e.car`, USA on `t_data_u.car`), entered through the debug area select, a few at a time. The runs
write the port's own cache (`TombiPort/saves/{rev0,usa}/ws_cache/`, docs/PORT.md "Widescreen strips cache"), the
folder the hook's `--save-dir` names, with the key the game run will look for: `--aspect auto --display-size WxH` of
the main screen (what `--aspect auto` reads full screen) and `--ws-as-gl` (the strips as the OpenGL renderer the hook
asks for makes them, while the run itself draws nothing). Nothing is shipped: the pictures come from the player's
`.car`, and a room whose key no longer matches (another screen shape, another port build, a changed disc) is simply
made again when entered, as before. 4:3 makes none. `--pregen DIR` redoes them alone; `--patch` makes them unless
`--no-pregen`. Checked 2026-12-10 (Rev 0, 16:9): the 27 files of the headless `--ws-as-gl` runs are byte-identical to
those of real OpenGL runs (64-bit build under xvfb), a GL run took them from disk without making them again, and
the i386 build's files differ from the 64-bit ones only in the build stamp of the key; through the patcher on Linux
the 27 rooms took 16 s (i386, 4 at a time). Not run on Windows yet. Patching also removes what earlier versions left
in TombiPort/ (extracted `data-*` folders, the launcher's settings and card art, the bridge's log, test patches);
saves and logs stay.

Tests: `port2/steam/test_hook.sh` (CI job `steam-hook`, wine + xvfb) runs the hook with a stand-in Tomba.exe, port and
steam_api64.dll: version.dll calls still work, Spanish starts the Rev 0 port with the ini's options while the
window is hidden, achievements reach "Steam" (one already unlocked not set again), Tomba.exe closes with the port,
English starts the USA port, Japanese / use_original / mode=log keep Limited Run's emulator, Steam's (stand-in)
overlay in Tomba.exe makes the port load the one beside it (with the real host_win32.c start-up code), and with a
stand-in steamclient the port (real steam_win32.c) unlocks the achievements and the hook sets none (it does with
`hook_achievements=1`).
`tools/test_steam_patcher.py` covers the patcher. Not run yet with the real Tomba.exe: which of the opens the menu
does at game start (`.stt` by `_wfopen` or another path), how Limited Run's window and sound react, and the
achievements on real Steam.

**Remastered music** (2026-12-10, the user: "the port should be able to use the remastered music, some will prefer
it"). Limited Run's remastered soundtrack is `assets/ost.pak`: a plain zip (deflate) of 49 WAVs, 16-bit stereo 48 kHz,
named `01_TitleScreen.wav` ... `49_Event_Clear.wav` (225 MB). Tomba.exe plays them from tables of song names per
area and section (a function at 0x1400045C0 picks the table by area, 0x14000B4B0 fills them; LRG's own switch
`$m_originalmusic` / `$m_remasteredmusic`). Picking by area and section is why the Steam forum hears the purified
mansion's 1000 year old man room's song go on after leaving it. The port does not do that: it replaces the game's
own music sequences (`port2/shims/sound_remaster.inc`, docs/PORT.md "Remastered music"), so a song starts and stops
where the game starts and stops its sequence. 36 sequences have a song (every area's, the title, the options, the
ending). The other 13 WAVs belong to no sequence file of the disc: by their names, the movies' music (Prologue,
Blow Away the Mist, King of the Sky, Stormy Mountain, Million Tower...; Limited Run plays its own movies,
`assets/videos/new_*.ogv`) and the event-clear jingle. Not played by the port: the movies and jingles keep the disc's
sound. The choice is Limited Run's own
switch (its Options menu, "Original music" / "Remastered music"; the user, 2026-12-10: chosen there, not in the
patcher): the hook reads it live from Tomba.exe 1.0.x, the byte at +0x2F8 of the settings object whose pointer is at
0x143A63A48 (the menu's 0x140a7326d: `cmp byte [rax+0x2f8], 0` picks `$m_originalmusic` when 0, else
`$m_remasteredmusic`), and on another exe the same value saved as `currentOSTOverride="true|false"` in
`<Saved Games>\Limited Run Games\Tomba\carbon.cfg`. "Remastered" and the game folder's `assets\ost.pak` there:
`--music-pak`. (A patcher checkbox of the first version, dda6069, was removed; an old `music=` ini line is ignored.)

## 8. PC launcher: Import from Steam

The PC launcher's library shows an "Import from Steam" card next to "Add game…" while the Steam install has a disc the
library lacks: `steam_patcher.find_installs` (Steam's registry keys and `libraryfolders.vdf`) finds `Tomba!`, and the
card queues `assets/data/t_data_u.car` (USA) and `t_data_e.car` (PAL Rev 0), read in place and extracted to
`data-scus94236` / `data-sces01330rev0` like any disc. `t_data_j.car` is left out (its executable is a version the port
does not have). Checked 2026-12-09 with the real images (headless): both identified, extracted, and the Rev 0 data boots;
`tools/test_port_launcher.py` test_import_from_steam. Not run on Windows with a real Steam install.
