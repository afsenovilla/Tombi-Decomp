# Achievements: conditions for the Special Edition's list

The engine is in the port (`port2/runtime/achievements.c`, see "Implemented" below), with an unlock pop-up (see "The pop-up
without Steam") and a screen with the list, opened from the Select menu (see "The achievements screen"). This is the map from the 32 trophies of Tomba! Special Edition (list read from a community tracker,
trophieshunter.com, 2026-12-05; not an official list) to the game state the port can read. Everything here comes from
reading the decompiled code and the disc's tables (2026-12-05); **no condition has been checked by playing yet**.

State used (PAL addresses; `port2/runtime/panel_addrs.h` has both versions):

- event flags `SCRIPT_FLAGS[id]` (0x8009CDA4 + id): 0 not started, 1..0xFE started, 0xFF completed;
- item quantities `GAME.item[id]` (0x8009D0A4 + id);
- red / green / blue exp level (0x8009CD98..9A), stored 0..9 (`rewardJewel.c` treats 9 as the top, the "level 10" of
  the screen: to confirm against the HUD);
- max vitality (0x8009C971): `increaseMaxHealth` stops at 8, or at 16 once `GAME + 0x71F` is set.

Confidence: **A** = the code shows the exact moment; **B** = the event's title matches, set by a script or object
table not read yet; **C** = a guess to confirm.

| # | Trophy | Condition | Source | Conf. |
|---|---|---|---|---|
| 1 | Ore! Tomba! (platinum; "Me! Tomba!" until 2026-12-18, renamed by the user) | all the others | derived | A |
| 2 | Blow Away The Thick Fog | event 2 "Clear the Fog" completed | `a00IntroEventScroll.c` | A |
| 3 | The 100 Year Old Wise Man | event 1 "The 100 Year Old Wise Man" completed (and item 6, the 100 Year Old Key; event 10 "Tale of the Evil Pigs" is the other candidate) | object AREA00:3 (table) | B |
| 4 | Beginner's Dwarf Language | event 13 completed | AREA15 script SCR0100.WSS | B |
| 5 | Frog Friend | event 3 "Take Me Home" completed | `updateFrog.c` | A |
| 6 | Seven Missing Dwarves | event 17 "Save the Dwarves" completed | AREA15 script 0210.WSS | B |
| 7 | LAUGH! | event 41 "Smile!" completed | area mechanisms (AREA03:1) | B |
| 8 | POUT! | event 42 "Cry Baby" completed | area mechanisms (AREA04:0) | B |
| 9 | Civilized World | event 73 "We Need Power..." completed | `x017/waterfallElderHintScene.c` | B |
| 10 | Ready, Set, Go! | event 181 completed | `x001/raceResult.c` | A |
| 11 | Rise (and Shine) of the Phoenix | event 35 "The Master of the Skies" completed | `x003/masterOfTheSkiesScene.c` | B |
| 12 | Animal Dash | the ability: `GAME.area00_eventControl & 0x40` (GAME + 0x24), set by `rewardAnimalDash` (Charles); was event 78 "Find Charles!", which did not unlock it in play (the user, 2026-12-12) | `rewardAnimalDash.c` | A |
| 13 | Be Like Water, My Friend | event 8 "I Can't Swim..." completed | `x010/swimTeacherFloatTalk.c` | A |
| 14 | Deep Blue | event 112 "The Mermaid's Necklace" completed (the same talk starts 153 "What's Underwater?") | `x004/mermaidDivingOfferTalk.c` | B |
| 15 | Gold Medal Champ | item 89 "Gold Medal" owned (event 135 "I Want a Gold Medal" is the event side) | item table | B |
| 16 | 5 Golden Items | event 127 "The 5 Golden Items" completed | `x010/powerFishCollectorTalk.c` | B |
| 17 | Shred Threads | items 24, 28, 29 owned (Dashing, Flash, Jumping Pants; Normal Pants 32 is the fourth) | item table | B |
| 18 | Math Lessons | items 67..76 all owned, or event 126 "The 10 Math Beads" completed (the beads are handed over) | `x010/tenThousandYearElderBeadsTalk.c` | B |
| 19 | Green Thumb | event 63 "The Pump Rocks" completed | `pumpRockSquash.c` | B |
| 20 | Fire Fighter | red exp level >= 9 (shown as 10) | `rewardJewel.c` | B |
| 21 | Wind Walker | green exp level >= 9 | `rewardJewel.c` | B |
| 22 | Water Dancer | blue exp level >= 9 | `rewardJewel.c` | B |
| 23 | Cat's Nine Lives | max vitality == 16 | `increaseMaxHealth.c` | B |
| 24 | Eventful Evening | the 130 ids of `SUBSCREEN_EVENT_ORDER` all 0xFF (what the pause menu counts) | D0SPSUB table | A |
| 25 | Capture The Fire Pig | event 34 "Lava Caves" completed (pig room 3) | `x014/updateSectionClearController.c` | A |
| 26 | Capture the Ghost Pig | event 54 "The Haunted Mansion" completed (room 6) | same | A |
| 27 | Capture the Mouse Pig | event 111 "Baccus Village" completed (room 1) | same; the pig by elimination | B |
| 28 | Capture the Storm Pig | event 30 "Phoenix Mountain" completed (room 0) | same; "the Stormy Evil Pig" speech | A |
| 29 | Capture the Water Pig | event 124 "Trick Village" completed (room 2) | same; the water speech | A |
| 30 | Capture the Forest Pig | event 80 "The 100 Flower Forest" completed (room 4) | same; the name by the cursed place | B |
| 31 | Capture the Jungle Pig | event 85 "The Deep Jungle Pig" completed (room 5) | same | B |
| 32 | Capture the Real Evil Pig | event 160 "The Real Evil Pig" completed (room 7) | same | A |

The pig rooms: `updateSectionClearController` (AREA14) completes `D_801256A8[section]` = 30, 111, 124, 34, 80, 85, 54,
160 when the pig is captured. The "... Pig Bag" events (29, 53, 123, 172, 174, 183, 168) complete when the bag is
found, not when the pig is caught, so they are not used.

All 25 events used are in the pause menu's 130, so every one is also visible to the player in the Events list.

## Checked against a save (2026-12-05)

The user's own save (one 6:21 h game, in the Mushroom Forest, read with `tools/tombi_save.py`; not in the repo) agrees
with the table wherever it can speak:

- pigs: events 30, 34 and 54 are completed and `GAME.purifiedAreas` is 14 = the boss bits 2, 4 and 8 of the gates of
  rooms 0, 3 and 6 (notes/names.md "Evil pig bag portal"), so "pig room event completed" and "area purified" are
  the same fact for Storm, Fire and Ghost; 80 is only started and 85, 111, 124, 160 are untouched;
- completed there, as expected that far into the game: 1, 2, 3, 8, 10, 13, 17, 35, 41, 42, 63, 73, 78, 112 (153
  too, so the dive talk closes both);
- event 126 is completed and no Math Bead (67..76) is left in the inventory: the "or event 126" of row 18 is needed;
- red exp level is 9 (green 4, blue 3): the stored range does reach 9;
- not done in that save, so nothing learnt: 181 (the race), 127, 135, Flash Pants, max vitality above 8.

This confirms the state, not the moment each one unlocks, and not the names given to the Mouse, Forest and Jungle
pigs.

## Implemented (2026-12-05): the engine only

`port2/runtime/achievements.c`, called once per vblank from `shims/gpu.c`: the table above as 32 entries (ids such as
`fog`, `pig_fire`, `all`), looked at while a game is on (`GAME.totalTimePlayed != 0`); a condition must hold for 30
looks in a row. **Without Steam they belong to the game being played (the user's wish, 2026-12-16: to start again
and earn them again):** a new game has none; loading a save (seen as the play time going back to 0 at the title or
jumping) takes quietly what that save already holds during the first 80 looks, and only what is earned after that
shows the pop-up; nothing is written to disk. Under Steam they are Steam's for good: the unlocked ones go to
`achievements.txt` next to the memory cards (`id unix-time` per line) and the bridge's file.
**On master it is off unless `--achievements` is given; the branch `dev`, where the user tries the feature, has it on (`--no-achievements` turns it off): the one line that differs is `port_ach_off`'s initial value. Since 2026-12-16 the work is on master: the user wants them on Android, where the launcher turns them on.** Off on the JP build (no address column in `panel_addrs.h`). For whoever shows
them: `port_ach_count / port_ach_id / port_ach_unlocked / port_ach_pop_fresh`.

Checked headless on `build/port2/tombi2` and `build/wasm/tombi2w` (PAL): poked flags, items and exp level unlock
and are written; a second run reads the file and adds only what is new; a real new game from the title (to the first
dialogue) unlocks nothing and writes no file. Not run: the USA build, a device. The debug area select itself sets
event 2, so it unlocks `fog` (a cheat path, like the pokes).

## The pop-up without Steam

Since 2026-12-17 (the user) it shows no "Achievement unlocked!": the name on top and the achievement's description
under it (`ach_toast.c` wraps it onto as many lines as the box holds; under Steam the description is Steam's "desc").; Android (2026-12-16)

The user wants the achievements on Android. The Android launcher has a switch "Achievements" on the Play page (PAL and
USA, on by default; the PC launcher the same under Play → Quick options since 2026-12-18; it passes `--achievements`, and `--ach-lang pl|hy` for a testing language). Where Steam is not
(TOMBI_STEAM_ACH unset: Android, the plain PC port with `--achievements`) every unlock shows the port's own pop-up of
`runtime/ach_toast.c` (the Steam style the user chose, 2026-12-13), with:

- the name: **Limited Run's official Steam name** (the user's choice, 2026-12-16), in `runtime/ach_names.inc`, read from
  the Steam community page of app 2851150 on 2026-12-16. Steam has them in English, French, German, Italian, Spanish
  and Portuguese; Dutch, Swedish, Danish and the testing languages get the English names, as on Steam. Four spelling
  slips of that page are fixed (fr "lambeaus", "Danceur", "neufs"; pt "LÍngua"). "all" has no Steam achievement: "Ore!
  Tomba!", the platinum trophy's name. The port's own achievements after it are translated in the same five languages
  (2026-12-18; Spanish names chosen with the user, place names of the improved translation: "Beicon vuelta y vuelta:
  ...", "Depósito en reserva", "Vestigios", "Como empecé"); the names the user picked (Tomba Club, Tombi / Tomba
  Express, Ore! Speed!) stay the same in every language. Under it the description (`runtime/ach_desc.inc`) in the game's
  language (one the Luckiest Guy font cannot draw falls back to English); no "Achievement unlocked!" title since
  2026-12-17;
- the icon: the pause menu's event icon from the player's disc (`panel_assets.c`), cropped to its texels and centred
  on a dark brown square. Achievements that are no event take the event icon of the same thing: Animal Dash 78
  (Charles), Gold Medal 135, Math Beads 126, red / green / blue exp 58 / 129 / 90 (the Hidden Power events), vitality
  87 (the fruit), all events 185 (the chest), all 175 (Tomba's face); the pants: item 28 (Flash Pants) out of its box;
- the sound (2026-12-16, chosen by the user among several): a short "tun-cu-TAN" played with the instruments of the
  ending theme's bank, `SOUND/SND_END.WVD` of the player's disc (program 0 bells: G5, D6, then a long G6; program 6
  pad: G3 B3 D4; program 4 bass: G2 D2 G2), rendered once at the first pop-up by `runtime/ach_sound.inc` the way
  `tools/audio.py render_song` plays a SEQ, plus a small reverb and the level (RMS) of Steam's achievement sound.
  Nothing is shipped. The C render equals the Python mock-up the user heard to 1 LSB. The port has no libm (math
  calls link to stubs that return 0), so the file has its own exp2 / sin / sqrt. `--toast-sound WAV` still wins.

The arm64 (wasm2c) build draws it in both presenters now (`port2/wasm/rt_wasm.c` exports `port_wasm_toast_overlay`,
`host_sdl.c` bridges it for `runtime/sdl.c`). Checked headless on the PC (2026-12-16): `build/port2/tombi2` (OpenGL,
English) and `build/wasm/tombi2w` (software: French; OpenGL: Spanish, German, Italian, Portuguese, Polish): poked
flags unlock eight in a row and each pop-up shows in turn with its name and icon. Not run: a device, the USA disc,
the 3DS (no icon there: its panel draws in a worker thread).

## The achievements screen (2026-12-17)

The user's request: see which achievements are unlocked and which are missing from the pause menu, in a menu like the
inventory, with information and progress. With the achievements on (the Android switch, `--achievements`, Steam) the
Select menu (Item / Event / Status / Map) gets a **5th entry** under Map, in the menu's own 8x16 font: "Achievements",
"Succès", "Erfolge", "Obiettivi", "Prestaties", "Logros", "Conquistas", "Prestationer", "Bedrifter" (USA too: its one
strip has no A, c or h, so, as the user asked on 2026-12-17, they are made as the PAL strips draw them: c = the e
without its bar and right side, h = the n with the d's stem run up, A drawn in the strip's palette indices after the
PAL capital; side by side with PAL's English menu they read the same); letters a language's strip lacks are built from the other strips at run time
(`runtime/launcher_exit.c` `port_am_select_list`; new builds: è / é = e with the Spanish í's mark, q = the p mirrored,
l = the ascender of the d). The USA build draws the menu in `func_8004F5A4_scus94236` (its own `port/fixes.txt` rule).
The frame grows 16 px down and as wide as the word, as for the Start menu's launcher entry. Cross on it opens the
screen (`port/fixes.txt` rules on `updatePauseMenu` / `drawPauseMenu`); Circle, Triangle, Select or Start closes it and
the Select menu is back with the cursor on the entry; the game sees no button while it is open (`shims/pad.c`
`port_am_pad`, the closing button is held back until released).

The screen (`runtime/ach_menu.c`) is drawn with the sub-screen's pieces from the disc (`runtime/panel_assets.c`:
stone, the wooden plank, the cream windows of the Status page, the game's 16 / 8 px fonts). Redesigned on 2026-12-17
at the user's request ("the achievements menu looks cheap as can be"): a trophy case instead of a list.

- the plank with the title and "N of M", and under it a gold gauge of the whole with the percentage;
- the case: every achievement as a tile with its picture (`runtime/ach_icons.c`; a dark margin between the picture
  and its frame, the user's request), in a gold bevelled frame once
  unlocked, in grey (Steam's locked look) in a wood frame with a padlock while locked, a thin gold bar along its foot
  for a count under way. The tiles are as big as the case allows with every row in view (20, 24 or 28 game pixels:
  20 at 4:3, 24 at 16:9, 28 at 32:9); when the rows do not fit (4:3, 4 columns) the case scrolls by whole rows,
  gliding, with bobbing arrows. D-pad in four directions (held: repeat), L1 / R1 a page;
- the plaque of the selected one: its picture at up to 64 game pixels (the tallest plaque of the language decides
  the size, so it does not jump: 40 in the improved Spanish at 4:3, 48 in English), in a gold or wood frame, the
  official name (16 px, wrapped, never cut), "Unlocked" with a tick or "Locked" with a padlock, Limited Run's
  description (`runtime/ach_desc.inc`, Steam community page of app 2851150 read 2026-12-17, slips fixed; Spanish
  written with the improved translation's place names) in the 8 px font set tight (the game's glyphs sit in wide
  boxes: each one is drawn from its first inked column, one pixel apart; '%' and ':' drawn), and at its foot either a
  gold bar with the count or the event that tells of it (`port_panel_event_title`) and its state.

Animations (counted in frames; the port has no libm: a sine table and an integer atan): a fade in, the tiles pop in
one diagonal after the other, the gold cursor glides from tile to tile and pulses, the selected picture lifts out of
its frame with a shadow, a glint crosses the unlocked tiles in turn, the plaque's picture bounces in and its bar fills
on every new selection, light rays turn behind an unlocked picture, sparkles twinkle on its frame, a glint runs along
the gauge. Pictures not made yet (the scenes are made in the background) show the event or item icon meanwhile.

Counts (`port_ach_progress`): pants (the Normal Pants and the three to find) of 4, Math Beads of 10 (10 once event 126
is done), exp level 1..10, max vitality of 16, completed events of 130, the others of 31. Event states: the event of
the condition (Gold Medal: 135, Math Beads: 126); Animal Dash shows none (event 78 is not its condition).

The canvas is in game pixels, the display's rows (256 PAL, 240 USA) and as wide as the picture's shape (320 at 4:3, up
to 1024 at 32:9; the content at most 560 wide in the middle, stone on both sides), drawn every vblank while open
(about 0.4 ms at 4:3 and 1.4 ms at 32:9 on the cloud container's i386 build, measured 2026-12-17) in two layers: the
game-pixel canvas doubled, and over it at the doubled size the pictures, the cursor and the light (so a 64 px picture
shows the 128 px art pixel for pixel). The presenters show it as an overlay over the whole picture (`port_am_overlay`:
`runtime/sdl.c`, `shims/gpu_gl.c`, the wasm2c host through `port_wasm_am_overlay`), scaled by a whole number with
nearest neighbour first (at most 9 MB). Tests: `--am-test FRAME[:SEL[:MASK[:WIDTH]]]` opens it (MASK, hex: the ones
shown unlocked, with made-up counts for the others), `--am-dump DIR` writes every frame as a PPM. Not on the 3DS nor the JP build. The fonts of Swedish and
Danish lack x / W / w, which the English names they show need: `panel_assets.c` now fills the glyphs still missing
from the English fonts (the second-screen panel too).

Checked (2026-12-17) headless on the PC with window dumps: `build/port2/tombi2` in the nine languages and the improved
Spanish (4:3, software), 16:9 and 32:9 (OpenGL), and `build/wasm/tombi2w` (software and OpenGL, Spanish and German):
the entry, the screen, scrolling to the last row, closing back to the menu; the USA disc on
`build/port2-scus94236/tombi2` and `build/wasm-usa/tombi2w` ("Achievements" since 2026-12-17, the screen in English). Not run: a device.
The redesign (2026-12-17): `--am-dump` frames of `build/port2/tombi2` and `build/wasm/tombi2w` byte-identical (PAL
improved Spanish, USA on `build/port2-scus94236` / `build/wasm-usa`), the nine languages at 4:3, 16:9 and 32:9 (software,
`--am-test` widths), OpenGL with a window dump (the fade in), the real path (Select menu, Cross, moving, Circle back to
the menu). Not run: a device.

## The icons (2026-12-17)

The user's request: every achievement has its own picture, recreating Steam's icon (Limited Run's, 256 x 256) as
closely as possible instead of the event icons; the platinum "Ore! Tomba!" (ours, not on Steam) gets its own.
`runtime/ach_icons.c` builds a 128 x 128 picture per achievement at run time, from the disc (nothing of Steam's or of
the game's is shipped): `port_ach_art(i)`, used by the achievements screen (28 px in the list, 52 px in the window,
in grey while locked, `port_ach_art_draw`) and by the pop-up (in colour).

Measured on Steam's icons: the game's sprite scaled with nearest neighbour (pigs about 3.3x, the event / item / exp
pictures about 7.6x), a black shadow about 10 px to the right (256-px units), no outline; the laugh is mirrored. Each
entry of the `ICON` table has the scale, the place and the shadow fitted on Steam's icon.

- Sprites of `SPR` files (the pigs, the pants, Tomba): `runtime/ach_icon_parts.inc`, made by
  `tools/ach_icon_table.py` (after `tools/extract_sprites.py ... --only sprites,animations`): for every part of the
  frame only the file, offset and stride of its texels and of its CLUT, as the game loads them into VRAM (the tool
  rebuilds the VRAM context with `tools/vram.py`); `--check` redraws the frames and compares them with the
  extractor's (pixel-exact). The USA disc's names (A00003.GAM, A005.000) are mapped in `disc_name`.
- Tomba's faces (laugh, pout) and the platinum: frames of `AREA00/A004.000` (Tomba's big animation set), decoded from
  their RLE; the pants' colours come from the second CLUT row, as the game does.
- Event and item icons, the exp level pictures and the HUD's vitality fruit at 16: drawn with the panel's pieces.
- The pink background with the disc's own title logo (PAL `SYSTEM/A00202.000` + `A00203.000` placed by the sprite list
  of `O0PTSUB0.BIN`; USA `A00012/A00013` + `OPTSUB00.BIN`: TOMBI! or TOMBA!, the TM removed, reduced and tilted
  10 degrees) and hearts is drawn by code (the user, 2026-12-17: the logo, not a font); the platinum has it in silver
  with a gold ring and Tomba flexing (WPP frame 188).
- Tomba Club (#33, port only, list index 32 after the platinum; secret; record bit 20, the user's rule of 2026-12-18:
  the three quarters that took the place of the cut Village of Civilization towns (docs/CIVILIZATION.md) visited in
  that save, the Factory AREA11, Stonetown AREA16 and Iron Town AREA17 (record byte 7 bits 4-6, set in play once
  GAME.fade is 0), then back at the Y Crossing, area 0x12 section 1, once GAME.fade is 0 and Tomba has landed so it
  does not pop over NOW LOADING (until then it was the Y Crossing alone, `K_ROOM`); description "Where's Village of
  Civilisation?", the user's words; its pop-up is the port's under Steam too): black and gold, rays, gold frame, and Tomba
  dabbing: the fan picture the user sent (2026-12-17, "replicate this"), read back at its own pixel size into the
  `DAB` table of `runtime/ach_icons.c` as indices into Tomba's palette (colours from the disc's AREA00/CLUT01, pants
  from its row 1). Two tries that rebuilt the pose by turning pieces of frame 143 (RotSprite) were rejected: the
  turned head smears.
- The port's own after the club (#34-49): only the game's own graphics, read from the disc (the user, 2026-12-17: the
  stopwatches, gauge, wings and drops drawn by code did not look like the game, smooth or as pixel art). Speedruns:
  the time as hours'minutes (3'00 bronze, 2'00, 1'15 gold on the club's black and gold) in the gogocar race's timer
  digits (AREA06 list01 spr33 frames 16-27) over Tomba dashing; Ten-Second Bacon: the pig of its capture achievement
  and 10" in the same digits; Running on Fumes (v5): a scene (`ach_scenes.c`, number 38, after Gold Medal Champ: the
  same race at its finish, Tomba on the gogocar just before the goal gate, picture when his x reaches 0xE08, with the
  game's own HUD and its nearly empty gauge; the user: the finish line, the moment BEFORE crossing it). The USA picture
  is 224 rows: a crop that would pass its last row is moved up (`save`). When Pigs Fly (v4):
  three of the Lava Caves' winged fork pigs (the user: "uno de los cerdos voladores de la cueva"); By the Numbers: the
  ten Math Beads in a circle (the user: no number in the middle); Can't Touch This (v5, the user's pick): Tomba's
  electric-shock frame, his skeleton showing (WPP 339; animation 80, set only for hurt reason 3, which nothing gives:
  never shown), with no palette of its own, so drawn white as the user asked with the disc's grey row AREA02/CLUT01
  words 32..47; Overflowing: the three exp balls at 10, 68 px and spaced (the user: only those; their colours are the
  disc's, the same as Steam's Fire Fighter / Wind Walker / Water Dancer icons). The achievements screen shows the
  secret ones (`port_ach_secret`: Tomba Club, Ore! Speed!, Leftovers) locked in near black instead of grey (the user).
  The winged fork pig (AREA03 list03 spr35 frames 8 and 12): the extractor's VRAM guess for that table is wrong
  (tpage offset 5), so `tools/ach_icon_table.py` resolves it on the records a run of the Lava Caves shows (a
  PORT_VRAM_RAW dump): SYSTEM/A02600.000 at VRAM (64, 0) (USA: SYSTEM/A00077.000, same bytes), palette
  AREA03/CLUT03.GAM at (128, 480).
- Under Steam, `runtime/steam_win32.c` asks Steam for each achievement's icon (GetAchievementIcon + ISteamUtils) and
  `port_ach_art_steam` uses it instead of ours (not run on Steam yet).
- Differences left: Steam's vitality ring has more teeth than the HUD fruit; Steam's Math Bead is redrawn rounder.
- The scene icons (Steam's are screenshots of the game) are made by the game itself: `runtime/ach_scenes.c`.
  `--ach-scenes-make [DIR]` starts the game from the debug area select, warps to each scene's room like the debug
  menu (next area / section / spawn, main task mode 7), sets the flags the moment needs, plays the moves (pad script
  relative to the room's start), waits and crops the frame (bilinear to 128 px) into `scene_NN.rgba` (NN = the
  achievement's number above), then the done marker and exit. Table `SCENES_BUILT_IN` (the `set` field: event / GCD / GV2
  bytes, `@N` delayed, Tomba's place `X=`/`Y=` held `H=` frames, GAME bytes `G`/`B`, objects moved away `Otype.sub`,
  a capture on Tomba's x / y `C=`/`V=`). Each scene depends on the state left by the ones before it: keep the order,
  add new ones at the end, and check the whole run (`-v -v` also writes `frame_NN.rgb`). `TOMBI_ACH_SCENES` replaces the
  table to try places (`ACH/AREA/SEC/SPAWN/WAIT/PAD[/SET];...`). The pictures go to `--cache-dir`/ach_scenes, else
  the save folder's `ach_scenes`; `port_ach_art` reads them (and looks again every few seconds until they are there).
  Started automatically: on the PC (Windows, Linux) a game with the achievements on and no done marker starts the same
  program again with `--ach-scenes-make` in the background, low priority (a few seconds); on Android the launcher runs
  it once headless before the game (`LauncherActivity.makeAchScenes`). Since 2026-12-18 (the user's ask) Android also
  deletes and makes them again each time the "Achievements" switch is turned on (`remakeAchScenes`), and
  `TombiActivity` covers the run with "Generating the achievements, please wait…" (`ach_scenes_make`); the PC
  launcher does the same behind a wait dialog (`App.remake_ach_scenes`, its Achievements switch); the Steam
  patcher makes them in its pre-generation step at every patch (one run per disc, the old folder deleted first;
  `steam_patcher.py pregen_jobs`). The marker is now `done_7` (2026-12-18: pictures made wrongly before are made
  again). The run ignores `--dualshock` (with it the D-pad moves became a run on the stick: Tomba ran out of the Dwarf
  Elder's Hut, the dwarf language picture was the NOW LOADING screen and the Civilized World scene was lost), and a
  picture is only written in the scene's room in play (Green Thumb, 19, added 2026-12-18 before the races); otherwise the scene is played again (3 tries, then skipped).
  Achievement screen: a missing picture's event icon is clipped to its tile and drawn 2x on the plaque when 3x does
  not fit; the port's own achievements (after the platinum, `port_ach_own`; the platinum is shown as is) are darker than Steam's while locked
  and their description reads "???" until Square (the user, 2026-12-18; nothing on screen says so, on purpose).
  Made (2026-12-17): fog (2: Tomba on the roof by the fog, the villager moved away), wise man (3), dwarf language (4),
  frog (5), civilized world (9), ready set go (10: the start, cropped under the racer's "Get set...go!" bubble so no
  language's words stay in it; Steam's "Ready?" with the arrow is the
  rematch, not reproduced), phoenix (11: the nest, wings spread, the purified sky), gold medal (15: the cart leaving the
  cliff over the sea), golden items (16), green thumb (19, 2026-12-18). Seven dwarves (6) is no scene: the seven rescued dwarves (AIP frame
  `dwarf`, AREA02 list02 spr37 frame 65, red scarves, facing front), three behind and four in front (`dwarves_art`;
  the user, 2026-12-18, after the village scene could not be had). Scene keys added then: `Z=` (Tomba's z) and
  `A=area.sec` (hex: the room the picture is checked in, when the moves walk to another).

`--ach-icons-dump DIR` writes every sprite (`spr_NN.rgba`) and picture (`art_NN.rgba`: u16 w, u16 h, RGBA) and exits.
Checked (2026-12-17): the dumps of `build/port2/tombi2`, `build/wasm/tombi2w` (PAL) and `build/port2-scus94236/tombi2`,
`build/wasm-usa/tombi2w` (USA) are byte for byte the same; the screen and the pop-up headless on the PC (software,
Spanish). Not run: a device, Steam.

## The port's own moments (2026-12-17)

The user's ideas, numbered after Tomba Club (list index 33..49, `K_REC`): each is a moment, not a state of the game,
so what has happened is kept in the save itself (`runtime/ach_record.inc`). Names: the user's; the speedruns' picked by the user
(2026-12-17): Tombi Express (Tomba Express on the USA / JP discs, `ACH_HERO_EXPRESS`), Pink Blur, Ore! Speed!.

| # | Name | Condition (looked at once per vblank) |
|---|---|---|
| 34-36 | speedruns | the Real Evil Pig captured (event 160 turns 0xFF) with the GAME clock under 3 h / 2 h / 1 h 15 (clock = vblanks: PAL 50, USA 60 a second); 36 is meant to be secret |
| 37 | Running on Fumes | Motocross Course (area 6): the gogocar (`GVARS.p4c`) passes the end of its path (`animTimer` from <= 0xC0 to > 0xC0, `updateMotocrossRaceStarter`'s win, `GVARS.b42` != 1) with fuel (+0xD0, 0x80 at the start, the HUD gauge) 1..6 |
| 38-45 | Ten-Second Bacon: Lava Caves, Haunted Mansion, Baccus Village, Phoenix Mountain, Trick Village, 100 Flower Forest, Deep Jungle, Real Evil Pig | in the pigs' area 0x0E, read from the pig object (`GVARS.p48`): the clock starts when evilPigBossIntroTalk ends (`b04` 0 / `step` 1 to `b04` 1, the frame Tomba can move) and stops when the bag takes the pig (`b04` 2 / `step` 4, bossRoomPlatformCaptureBoss); missed throws do not restart it, a new try of the room does; unlocked when the section's event turns 0xFF if that took <= 10 s and the vitality never dropped (nor `hurtState` set) in between. Up to 0.9.15a it was timed on `GVARS.b3f`, which every throw sets and Tomba's landing clears: it came however long the fight was |
| 46 | Can't Touch This | event 160 turns 0xFF and the save never lost vitality (any drop, a pit too, or `hurtState`) |
| 47 | When Pigs Fly | Lava Caves (3:2): 10 entries into player step 0xE (a bite; PLAYER + 5, `TObj.step`: until 0.9.15a the byte read was + 6, the state, so it could never come) in a row; any ground step (0, 1, 3, 0x10, 0x13, 0x1C, 0x3D) or a hit ends the chain; the user: "probemos con 10" |
| 48 | By the Numbers | the Math Beads (items 67..76) got in their order 1..10 |
| 49 | Overflowing | the three exp levels at 10 while the Sacred Fish (item 0x84) has never been in use in that save (`GCD.bcffb`, + 0x2FB) |
| 50 | Leftovers (secret) | both unused plaques looked at, in any order: the "2" of the Dwarf Forest and the "5" of the Haunted Mansion (below) |
| 51 | For Whom the Bell Tolls | the four old men's bells (items 5, 0x7C, 0x97, 0x98) each rung from the menu in that save (below) |
| 52 | Signs? What Signs? | event 160 turns 0xFF and the game never wrote that save (below) |
| 53 | Just As I Started | event 160 turns 0xFF and no weapon, pants or umbrella was ever chosen in the menu in that save (below) |
| 54 | Get a Life | the HUD shows 50 lives (GAME.playerLives 51) (below) |
| 55 | Proof of Friendship | events 1, 7, 14 and 103 completed (0xFF) (below) |

**Leftovers** (the user's idea and name, 2026-12-17; secret; record bit 16). Since 2026-12-18 (the user) both plaques
are needed, in any order (record flags RF_PLAQUE2 / RF_PLAQUE5 in rec[4], `port_ach_plaque_read`): the "5" plaque of
the Haunted Mansion (GAME area 4 / 0x0C, sections 0-1, x 985..1090, read from the foot of the slope) behaves the same,
hooked on the f1 branch of `src/updateStaticDecorModel.c` (port/fixes.txt), its close-up moving up-right (mx +3, my
-3). Description: "Look at the two plaques that were left behind." (es "Mira las dos placas olvidadas.", the user). The graffiti plaque with the Maya "2"
(AREA01 sections 1 and 3, layer 4 type 0x13 at (4110, -399, 48), just left of the way into the Dwarf Village) could be
examined in PrePre Vol. 9 (docs/CUT_CONTENT.md, "PrePre Vol. 9: the "2" rock can be examined"); retail reduced the type
to the draw-only `updateStaticDecorModel`. `runtime/leftovers.c` brings it back (port/fixes.txt calls `port_rock_tick`
from that handler's idle state, in the game loop): standing in front of it (player x 4093..4112, landed, normal state,
no fade), Up without Left / Right pops the big "?" bubble over Tomba (`spawnItemPickupObject(1)`: the pool icon 0x0D
with b0c 1, which retail never spawns; it plays its own sound), and the plaque comes forward as in the demo's code: 10
frames, z -24 and scale +0x199 a frame (twice the size) through `drawObjectModelRotScaled` (b0a 0x13), x -6 (to the
left: the demo's side comes from an object not identified) and y -3 a frame (clear of Tomba and his "?"); held until a
face button, then 10 frames back. Tomba reads it as he reads a sign: at the press he turns his back with the game's own
sign turn (`playerIdleAnimUpdate`, Up at a sign = contact 4: `SETANIM_IF(0x24)`, through `ObjSetAnimFromTable` /
`AnimJump`), and stays in the state `playerStepIdle` gives a sign's check press (b04 5, step 0x61, `GAME_PLAYER_MODE`
2, `D_8009C93F` / `D_8009C942` 1) until the plaque is back, then the state the sign's handler restores (1, 0, 0; the
user, 2026-12-17: "Tombi se tiene que girar ... como cuando lee un cartel"). While it is up the pad is taken (`port_rock_pad`, shims/pad.c; let go if the plaque's
tick stops, the room left). The demo left a copy of the plaque on the cliff; here the plaque itself moves (Tomba stands
in front of the empty spot). It works with the achievements off too (non-JP builds). The icon is a scene of the
close-up (`ach_scenes.c` 51, before the races: their Right is still held when they end). Checked (PAL and USA
headless): the "?", the turn, the close-up, the button, the return; the unlock and pop-up in a GL window run of the
scene with `TOMBI_ACH_SCENES_ACH=1` (a test aid: one `TOMBI_ACH_SCENES` scene played with the window, the renderer and
the achievements as asked, e.g. for videos). Not checked: the device.

**For Whom the Bell Tolls** (the user's idea, name picked 2026-12-17; record bit 17). The menu's use handler (D0SPSUB
`subScreenUseItem` and D0SPSUB3 `subScreenUseItem`, USA `subScreenUseItem` in both; port/fixes.txt) calls `port_ach_item_used`
where it sets `GVARS_USE_ITEM_ID`: record byte 7 keeps one bit per bell, and the fourth one earns it. A save made
before it has no bells marked. The icon is the four bells' own item icons, two by two, without their box
(`SRC_ITEMCELL`: rows 2..13, columns 3..13 of the cell, the box's fill colour taken out; the bells' dark outlines are
other colours). Not checked: a bell rung in a played game (the hook is in the generated sources of all four builds).

**Signs? What Signs?** (the user's idea, name picked 2026-12-17; record bit 18). Record flag 8 is set when the game
writes the save (`port_ach_card_write`, before the copy), for a game taken from a save read and for a save of unknown
past; event 160 turning 0xFF without it earns it. Its icon is a scene of the Dwarf Village's save signpost
(`ach_scenes.c` 53). Not checked: a game played to the end.

**Just As I Started** (the user's idea "como empecé", name picked 2026-12-18; record bit 19; description "Beat the game
without changing your equipment."). Record flag 32 is set when the menu's item handler (both `subScreenUseItem` and
`subScreenUseItem`, hook `port_ach_item_chosen` before the handler acts) is given a weapon (0x15-0x17 boomerangs, 0x21
Grapple, 0x22 GrappleJack), pants (0x18 Dashing, 0x1C Flash, 0x1D Jumping) or the umbrella (0x14; the user: not needed
to finish); the Blackjack (0x1B) and the Normal Pants (0x20) are what a game starts with and do not count; the Sacred
Fish lends pants for a while and is not equipment. A save of unknown past has the flag set. Icon: the Normal Pants and
the Blackjack item icons without their box (`SRC_STARTED`). Not checked: a game played to the end, an item equipped in
a played game (the hook is in the generated sources of all four builds).

**Get a Life** (the user's idea and name, 2026-12-18; record bit 21; "Have 50 lives."). Earned when the HUD shows 50
lives (`GAME.playerLives` 51: `drawHudLives` shows the value minus one). Most that can be had, from the PAL disc's data
(not played): 3 at the start, 28 1UPs (subtype 16 of the layer 5 items, the only one with `rewardOneUp` in
`REWARD_HANDLER_BY_SUBTYPE`: 2 placed, in AREA00 s2 and AREA09 s0, and 26 in 16 chests through each area overlay's
`ITEM_DROP_ENTRIES` / `ITEM_DROP_LISTS`, in AREA01, 03, 09 and 10), and +3 at each of the 9 AP steps of `D_8007C290`
(30,000 to 10,000,000): 58, i.e. 57 on the HUD; the game caps it at 99. Enemy drops were not checked. Icon: the HUD's
lives with 50 in it, the HUD's own digits (`SRC_LIVES`).

**Proof of Friendship** (the user, 2026-12-19, from RetroAchievements' "You'll need these for the sequel", with a name
and description of the port's own; `K_FRIENDS`, a state, not in the record). Earned when the four events Tomba! 2
reads from a Tomba! 1 save are completed: 1 The 100 Year Old Wise Man, 7 Hide and Go Seek (Yan), 14 A Lost Child and
103 The Cute Witch (Mizuno). Tomba! 2 reads them in its Mini Temple, after "Nishiki Bird Servants", and opens four
extra events with those characters (fan sources: GameFAQs Q&A 525169 and Tomba! 2's trivia page; its MAIN.EXE has
"Proof of friendship" items from the four, docs/wiki/PrePre8-Tomba2-Links.md, hence the name). Description "Make
friends with Yan, the Cute Witch, the 100 Year Old Wise Man and the lost child." (es "Hazte amigo de Yan, la bruja
mona, el sabio centenario y el niño perdido.", the improved translation's names). Icon: the four events' pause-menu
icons (the characters' faces) two by two (`SRC_FRIENDS`). Checked (PAL headless, i386 and arm64 code on the PC): the
four events poked to 0xFF unlock it, the pop-up in a GL window, the screen; the icon byte-identical on both. Not
played.

The Sacred Fish (D0SPSUB `subScreenUseItem` case 0x84) sets the three exp to 10 and the animal dash bit while it is
used and puts the real values back after: the Steam ones (exp_red/green/blue, animal_dash) now ignore those values.

The record: 12 bytes at save + 0xB88 ("TPA" 1, flags hit / fish used / bead order broken, next bead, game overs,
earned bits). The game writes 0xC00 bytes per save but copies only 0x988 (GAME) back, and its XOR at 0xBFF covers
0x200..0xBFE: `shims/card.c` hands every whole Tombi! save written to `port_ach_card_write` (record in, checksum made
again) and every one read to `port_ach_card_read` (remembered with its GAME clock, save + 0x208). When the clock jumps
(a save loaded) the record read with that clock is taken; a new game (no such read, clock under a minute) starts a
clean one; a save without a record has an unknown past (hit, fish and bead order taken as broken). The game-over count
(main task mode 3, `transitionToGameOver`) is kept (unused: the user renamed the platinum "Ore! Tomba!" instead, 2026-12-18).
Checked (2026-12-17, PAL headless): pokes for the beads in order / out of order, the exp with and without the fish,
event 160 with a clean save, a hit, 2.5 h on the clock; a card with a record loaded from the title's load screen
("the save's"); the write and read back in a small harness (checksum right). The Bacon timer's start seen in 0E:3.
Not checked by playing: the race, the bites in the Lava Caves, a Bacon fight to the end, a real save written by the
game, a game over (a forced death gives TRY AGAIN, not GAME OVER).

Ten-Second Bacon and When Pigs Fly put right (2026-12-23, the user got a Bacon in a longer fight). Fights in 0E:3 driven
by pokes: the pig and Tomba put in the states playerStep48Area14 leaves them in at a throw, the bag's own code does the
catch. One missed throw, caught at 14.54 s: the old build unlocked it, the new one does not; caught at 8.14 s: unlocked;
at 8.14 s with a hit: not. The fight's start seen in the eight rooms, and again after TRY AGAIN. The log says
"Evil Pig N: the fight starts" / "caught after S s". Not checked by playing with a pad, nor on a device. A Bacon earned
wrongly before stays in its save (the record cannot tell it apart).

## Decided with the user (2026-12-05)

- (Replaced on 2026-12-17 by the Select menu's 5th entry, the user's request: see "The achievements screen".) In the
  game the list was to live inside the Events screen: a second leaf under "View" swapping the list. A fifth tab was dropped: the four 64-px tabs fill the 4:3 width in
  every language, and "Achievements" / "Trophies" do not fit a tab or a one-line leaf ("Awards" does; the leaf takes
  two lines, "Achieve / ments"). The word is drawn on the leaf per language.
- Storage: none without Steam since 2026-12-16 (they come from the save being played, so no "reset progress" is
  needed); under Steam, `achievements.txt`.
- Still to choose: one line per achievement or name + description (five per page), the unlock notice, the names.

## Open

- Confirm the B / C rows by playing or with a finished save (a memory card of a completed game would settle the
  state rows at once; the "moment" is only checked by playing).
- (Settled: no file without Steam, the port's own pop-up, the list in the Select menu's 5th entry.)
- Icons: see "The icons" (the 11 scene icons are still the event / item icons).
