# Status and open tasks (hand-off between Claude Code sessions)

Update this file whenever something lands or a task is decided. Newest first.

## Since v0.8.0

- **dimx's reports on 0.9.20 (Steam forum and chat, 2027-01-02); on master, not released.**
  Fixed: the Russian pause / Select menu on PAL Rev 0 (the Steam game; `_rev0.tbtr` only, docs/REV0.md); NOW LOADING in Russian is ИДЁТ ЗАГРУЗКА; 4:3 and 1:1 were
  the same picture with the zoom out on, and "Square pixels" changed both; a controller that is not the first of SDL's list, or that SDL
  has no names for (docs/PORT.md "Which controller"; GitHub issue 9, still to be confirmed with the real pad); the launcher shows VSync off and
  greyed with Unlimited, which never waits for the display.
  Explained, nothing changed: PAL's 256 lines on a 4:3 TV make everything a little wider than the USA game's 224 (the real consoles do), its title screen
  draws 240 of them, and the same 64 extra rows look like a stronger zoom because the picture already has 32 more.
  Open: "above 60 the game still shows 60 fps": the in-between frames are only drawn when one fits before the next step, so a busy scene stays at the
  game's rate and a still one runs free (the same pattern here with OpenGL on the processor). His log (`[port] fps:` lines: replay ms, vblanks without a blend) would
  tell if it is his card's time.  Wishes: 5:4 and 16:10, a fifth zoom level on the USA game.
  Run: i386 PAL, USA, Rev 0; the arm64 code on the PC (PAL, USA: same frames, controllers); simulated controllers; the launcher's tests.
  Not run: Windows, a real DirectInput pad, a device, the arm64 code of Rev 0.
- **The island of the Japanese map (2027-01-02, the user: "quizá haya un mapa o algo que los junte"; "Mira si hay nuevos puntos de guardado en esa demo también").**
  JP retail's world map has the pig's head island of the Look and See?! movies, which the western picture lacks, and every version keeps its map point (41) without roads: very likely the Remote
  Island of the demos' lists. `tools/unused_map.py` draws both maps; entry `remote-island`. The demos have no save sign that retail lacks. docs/CUT_CONTENT.md.
- **Lost places of the demos' menus, with their origin (2027-01-02, the user: "Añade más info sobre esos nombres de los lugares perdidos, de donde vienen, el nombre
  original en el idioma original…").**  `tools/demo_places.py` (100 names: Japanese, reading, meaning, retail name, offsets) feeds three entries of rooms.html: the lost ones, the
  event titles that name them, and the whole list; picture drawn with the demo's own font.  No pointer of the demos reaches the lost names.  docs/CUT_CONTENT.md
  "Places planned in September 1997".
- **Full review of the unused content site (2027-01-01, the user: "Folkin dijo que algunas cosas de la web de contenido recortado están mal.
  Revisa todo bien").**  Removed: the painted hut, the monkey "Santa" (both are in the finished games).  Rewritten: A Big Puddle?, the man of Ol' Pond, Yan,
  the Hungry Monkey, the early rooms, the PrePre 8 script and titles, the notice board (it can be read: only CONGRATULATIONS is cut), the thief's wire, Yan's lunch,
  the D5 hints, the Taikenban lines and the prototype's texts.  New: the prototype page with screenshots of both games (`tools/unused_shots.py`, pictures in
  build/unused_shots, never committed), the places planned in September 1997 (`lost-places`) and the disc-by-disc history of the three towns.
  Lists and lessons: docs/CUT_CONTENT.md, the last two sections; docs/BETA_980203.md "Played next to the USA game".
  Open: `--cut-content` still moves the notice board's sign, which is not needed; nobody asked to change it.
- **The functions of the common game that had no name or an unclear purpose (2027-01-01, the user chose "Solo las del juego común": the
  functions every version shares); on master.**  The 7 unnamed ones have a name and the 50 whose comment said that a part was not certain
  (46 counted before, one by mistake, and 5 more whose comment broke the line there) say what they are, in every copy.  Found by reading the code and the
  room tables and by looking at the objects in the PAL port.  20 more function names (and 3 tables) were wrong or said nothing and are changed: the "villager NPC
  walk path / spring motion" are the **pump rocks** (`updatePumpRock`, event 63), the "ground debris piece" a **leaf butterfly**
  (`spawnLeafButterfly`), `updateStackedRocks`, `updateSwingingChandelier`, `updateCrossingBoat`, the area 4 biting plant (same names as its
  area 0 twin)...  Old and new names: end of `notes/names.md`.
  Still unknown, and their comments say so: `updatePoolType66Object` and `updateL2Type20Object` (nothing creates them).
  Not looked at: the about 1,330 functions without a name that only exist in other versions (JP, demos, betas); the user has not asked for them.
  Run: the PAL, USA and JP matching builds (every sha1 OK); old against new, same frames: PAL i386 in 18 rooms and arm64 (wasm2c) in 6, USA i386
  in 14 and arm64 in 6, the Japanese i386 port up to frame 3000; an item used from the second-screen panel on PAL and USA, i386 and arm64
  (`panel_items.inc` named the item handler by address: a stub after the rename, seen by comparing `gen/stubs.c`).  Not run: a device, the
  port of Rev 0, the JP demos and betas as whole builds.
- **Address names replaced by the real ones wherever the name is known (2026-12-31, the user: "Ok" to "Cambiar las direcciones por
  su nombre donde ya se conoce"); on master.**  About 9,500 names in 3,680 files of `src/` (functions and data), with
  `port/fixes.txt` and the shims that quote them.  Convention and traps: docs/DECOMP.md "Comments".  Left by address: in the PAL code
  7 functions without a name of their own and 46 whose comment said that part of the purpose was not certain (both done since, see above); and
  about 4,000 data addresses.
  Run: the PAL, USA and JP matching builds (every sha1 OK); the i386 and arm64 (wasm2c) ports of PAL and USA, headless,
  old against new: same frames in 12 areas from the debug select (area 11 crashes there before and after), same `--movie`
  frames and `-v -v -v` trace; the tools' tests. Not run: a device, the JP demos and betas as whole builds. Found on the way:
  `psyq.c` used three names by address that the USA build then took for empty stubs (now ThreadCreate, SoundStopAll,
  GRABBED_OBJECT). After such a rename compare `gen/stubs.c` of every port build with the old one.
  The Japanese i386 port too, old against new: same frames for 4150 (title, new game, opening).  Two definitions had got another
  function's name in their Japanese branch (`updateL5Type09Item`, `playerStepRopeSwing`): a `func_` definition there has the
  version's own address, so it takes the name of its file.  Not run: the port of Rev 0
- **dimx's four points on 0.9.17 (Steam forum, 2026-12-26; done 2026-12-31); on master, released in v0.9.20.**
  Scenery that vanished at a section change in wide / zoomed-out frames (`runtime/ws_scenery.c`, docs/PORT.md "Scenery across a section
  change"); the HD movies fill the height and keep their shape at 1:1; the 224-line picture's 4:3 is 4:3 (was 10:7, the same as 1:1); a
  VSync setting (`--vsync off`, PC launcher and Steam patcher, on by default; Android has none: its compositor always waits).
  Wide frames of the 224-line picture have a TV's pixels now, like PAL's (they were square), and a setting for square pixels
  (`--pixels square`; PC launcher, Android, Steam patcher; off): the coordinator session's choice, the user may still overrule it.
  Run: i386 PAL, USA and Rev 0 (the Steam disc's version) and the arm64 code on the PC (PAL, USA): the village crossing at 4:3, 16:9,
  zoom 4 and square pixels gives the same frames on both; PAL at 4:3 the same as before; 22 rooms of the USA game at 16:9; HD movies soft and
  OpenGL, full screen and window; the Steam hook under wine; launcher and patcher tests.  Japanese, i386: the crossing at 16:9 and zoom 4.  Not run: a device, the
  APK (its launcher rendered on the PC), Windows itself, real Steam, the arm64 code of Rev 0.
- **Japanese disc: the save and load screens work (2026-12-31, found while reading the Japanese place names); on master, released in v0.9.20.**
  In every JP build of the port the blocks of the save list were drawn out of place, and the list was always empty: nothing could be loaded.
  Two names the C uses had no address and became stubs: `ROWS_` (a top-level `.set NAME, D_800F2A82-2`; now `filter_src` of
  `port/tools/gen_port.py`) and the BIOS file calls format / firstfile / nextfile / erase, which the JP card screens call by address
  (`JP_BU` in `port2/tools/gen2.py`).  Run: JP, i386 and the arm64 code on the PC: save, overwrite, LOAD from the title; i386: a save in the 121
  rooms.  PAL and USA are not touched (both changes only match JP files).  Not run: a device, 3DS, Switch, Windows itself.
- **Place names of the save screen (2026-12-31, the user); page <https://afsenovilla.github.io/Tombi-Decomp/unusedsaves/>**, made by
  `tools/save_names_page.py`, not linked from the site.  Findings: docs/CUT_CONTENT.md "Place names of the save list".

- **Index of all the unused content (2026-12-31, the user: "Tienes que indexar todo el contenido sin uso en algún tipo de wiki o HTML
  en el repo que se pueda abrir y consultar"); on master.**  `docs/unused/index.html`, static pages that open from disk, by type, with search.
  Text: `tools/unused_wiki_data.py` (one `E(...)` per entry), pages: `python3 tools/unused_wiki.py` (never edit the HTML by hand); functions:
  `tools/unused_functions.py` (582 without a live reference); pictures and WAVs: `tools/unused_gfx.py` from the reader's disc into `docs/unused/img/`
  (git-ignored; only coordinates in `docs/unused/tables/`).  New finds: docs/CUT_CONTENT.md "Found while building the index".  Checked in Chromium from
  `file://`, with and without pictures, desktop and phone width.
  Structure since 2027-01-01 (the user: "le faltan secciones y estar mejor estructurada"): the menu is `NAV` in blocks; cut stories are `STORIES` (links to entries of every page), `ELSEWHERE`
  links entries of other pages, versions come from docs/BUILDS.md; movies, early rooms and demo samples from `tools/unused_media.py` (needs ffmpeg). `sprites.html` only forwards old addresses.
  Public copy (the user, 2026-12-31: "monta una web como la de las salas de guardado"): https://afsenovilla.github.io/Tombi-Decomp/unusedcontent/,
  `python3 tools/unused_wiki.py --site DIR/unusedcontent`, with the pictures, GIFs and sounds (the user's decision the same day; on gh-pages only) and no mention of the port (his rule),
  not linked from the players' site; keep the folder when the site is rebuilt (AGENT_GUIDE section 7).  Every sprite set that moves has its GIF, with
  the disc's own scripts where they exist: the towns' residents, PrePre 8's bird, the JP demo's overhead Tomba (his glide too, script 0x800119FC).
- **Every function has an English comment that says what it is for (2026-12-31, the user: "Comenta el código explicando para
  que sirve cada función, en inglés, y hazlo lo más legible que puedas sin romperlo"); on master.**  The game (`src/`), the port,
  Android, 3DS, Switch, Steam and the tools; third-party code excepted.  The Spanish comments that were left are in English.  Where the purpose is not clear
  from the code, the comment says so.  Convention for new code: docs/DECOMP.md "Comments".  Run: the PAL and USA matching builds (all OK);
  the PAL i386 port has the same .text and .data as before; same frames as before on i386 and on the arm64 code on
  the PC (PAL, 2400 frames), and the USA game gives the same frames on both; the 12 `tools/test_*.py`; tokens of every C, Java and
  C++ file and the AST of every Python file equal to the base.  Not run: the JP matching build, the APK, 3DS and Switch builds, a device.
- **The stats after the ending in the game's language (2026-12-27, the user: "Las estadísticas post créditos nunca se
  tradujeron, igual va siendo hora"); on master, released in v0.9.19.**  They were in English on every disc.  Now in the eight other
  PAL languages, Polish, Armenian and Russian (texts by us, not read by a native speaker); "AP" stays.  docs/PORT.md "Stats
  after the ending in the game's language", with how to reach the screen headless.  Run:
  i386 and the arm64 code on the PC, PAL (12 languages) and USA (English + the three testing languages), same pictures; Rev 0
  on i386, the same pictures as Rev 1; 16:9 and 32:9; OpenGL 3x.  Not run: a device, consoles, the ending
  reached in play.
- **PAL Rev 0: the text patches load on an original disc too (2026-12-27, the user's photo of the load screen: "Veo que la
  rev0 se ha pasado por el forro algunas adaptaciones y mejoras"); on master, released in v0.9.19.**  The `_rev0` patches were made
  from Steam's image, which Limited Run edited, and refused any other Rev 0 disc: the improved Spanish, the testing languages and
  their graphics, the English cut lines and the Portuguese mansion fix were all missing there.  docs/REV0.md "The
  original disc"; `tools/rev0_orig.py` rebuilds such a disc for tests.  Run: i386, 96 rooms, menus, title and first talk equal
  to Rev 1's frame by frame; arm64 code on the PC.  Not run: a device, a real dump of the original disc.
- **One switch for all of Tombi! 2's 3D models in both launchers (2026-12-27, the user: "Mete todos los modelos 3D en un mismo
  botón"); on master, released in v0.9.18c.**  Setting `models3d` in place of the Tomba's, the pigs' and the birds' switches; on after an update
  when any of the three was.  The port's options stay three.  docs/PORT.md "Tombi! 2's 3D Tomba", Launchers.  Texts in the 12 languages
  and in `tools/site_build.py` (the website went out with v0.9.18c).  Run: test_port_launcher.py, RenderTest's Tombi! 2 disc
  test with the EU disc (old switches, old folder, button, picking the disc), both pages looked at in Spanish.  Not run: a device.
- **The Old Tree Hill's parrot in 3D with `--birds3d` too (2026-12-27); on master, released in v0.9.18c (the user: "Dale dale"
  to the video).**  Tombi! 2's own parrot, mesh unchanged, in the first game's colours and movements; same switch in both launchers (its texts
  now name the birds and the parrot in the 12 languages); needs BIN/A07.BIN of the disc, so the models have to be updated once with the
  launcher's button, and until then only the parrot stays a sprite.  docs/PORT.md "Tombi! 2's 3D Kokka bird".  Also looked at: the spiky
  lizard of Phoenix Mountain (layer 2 type 0x28) has no model in the second game, whose Needlegator is another animal (the user: leave it in 2D).
  Run: i386 with the PAL, USA and Japanese games in 10:2, and with the USA, EU and ES discs of Tombi! 2 (same pictures); the red bird's 83 pictures and
  the blue one's 77 as before; OpenGL 4x; test_port_launcher.py; RenderTest's Tombi! 2 disc test; the Android arm64
  code on the PC gives the same pictures as i386 (parrot and blue bird).  Not run: a device, consoles,
  16:9 and `--fps`, the perched parrot in play (its drawings only one by one).
- **The Haunted Mansion's blue Kokka bird in 3D with `--birds3d` too (2026-12-27, the user: "Más enemigos", "Ok dale"
  to the video); on master, released in v0.9.18c.**  Tombi! 2's own blue bird, mesh unchanged, in the first game's colours
  and movements; same option and switches, same files of the disc.  docs/PORT.md "Tombi! 2's 3D Kokka bird".  Colours measured on
  the screen against the sprite ("hay que ajustar colores"): for this bird the vertex light is flatter, or its chest is brown and its beak
  yellow.  Run (PAL, i386): 4:0 to 4:3, flying, looking on, diving, bitten, jumped with and thrown,
  perched, preening, startled, taking off; the red bird's 83 pictures in 0:1 and the mansion without the option as before; the USA and Japanese games in 4:1;
  Tombi! 2's USA, EU and ES discs give the same pictures.  The Android arm64 code on the PC gives the i386 build's 77 pictures
  in 4:1.  Not run: a device, consoles, 16:9 and `--fps` with this bird.
- **Zoom out: every event and cutscene looked at with level 4 (2026-12-27, the user: "Que le falta al zoom out para salir de
  experimental?"); on master, released in v0.9.18c.**  Fixed: Trick Village's whirl vanished in view; the lava
  cave's ceiling and the flower room's canopy and pillars ended in a straight cut with Tomba at the top; the Haunted
  Mansion's side rooms stood in a black frame while the camera tilts (Up held; a thin wedge without the zoom too).  The
  option's text (PC and Android, 12 languages) now says that a few rooms show black bars.  docs/PORT.md "Zoom out".  Run: i386 and arm64 code,
  PAL + USA (the four fixes, same frames), zoom off the same as before in 8 rooms (PAL), OpenGL in two rooms.  Not run: a device, JP.
  No longer experimental (the user, the same day: "Pues quitamos lo de experimental y lo hacemos una feature entonces?"): the
  label is gone from both launchers in every language and from the website's texts in `tools/site_build.py`.  The website goes out with
  the next version, not before (a site built from master carries it).  These fixes have not been seen on a device yet.
- **Website: the winged pig in the 3D viewer, and Tomba's original drawing turning beside his model (2026-12-27, the user: "Mete el cerdo
  volador también", "Si se pudieran rotar aunque fuera de mentira sería guay aunque sea tombi"); published on gh-pages.**
  The pig: Still is the lava caves' hover with the body fixed and only the wings moving slowly; Moving is the game's flight (lean 650, a beat of 24 frames).  He
  rejected an invented flight (bobbing, leaning, wide wing beats): copy what the pigs do in the cave.
  `tools/site_models.py` (`wings`, `wings-fly`, `tomba-2d`), `site/site.js`.  Only Tomba has the original beside him.  Run: a copy of the published site,
  Chromium at 1280 and 390 px.  Not run: a real phone, Safari, Firefox.
- **Website: the standing Tomba of the 3D viewer looked as if sitting (2026-12-27, the user: "El modelo quieto de tombi tiene una postura
  rara en la web", "Está como sentado o algo"); published on gh-pages.**  It was the port's drawing 0, fitted to the sprite from
  the side.  Now Tombi! 2's own standing pose, as its run already is, with the shoulders and arms a little lower ("Bájale un poco los hombros"; `tools/site_models.py` / `.c`).  The game is not touched.  Run: the four trousers on a copy of
  the published site, Chromium at 1280 and 390 px.
- **Website: Tomba runs as in Tombi! 2, English pages say Tomba!, zoom out slider (2026-12-27, the user: "Tombi en movimiento es súper
  ortopédico", "cuando cambias el idioma de la web el logo debería cambiar a Tomba y los textos también", "molaría meter el zoom out");
  on gh-pages.**  Movement sheets have 16 steps instead of 8.  Before & after, `#zoomout`: ten rooms (the Village first, the two pre-rendered ones last: the user) from no zoom to level 4.  How they
  are made: docs/AGENT_GUIDE.md section 7.  Run: Chromium at 1280 and as a 390 px phone.  Not run: a real phone, Safari, Firefox.
- **The Windows / Linux and Android builds in CI take 35 to 63 % of the time they took (2026-12-27, the user: "Que cojones tarda tanto? Casi una hora para una
  release? No usas caché o que?").**  One job per game version, all at once, and one cache of each matching build for the exe, the APK and
  Switch (they never shared it before).  Times and layout: docs/AGENT_GUIDE.md section 5.  Checked against v0.9.18b's builds: the
  eight Android game libraries, the four Windows and the four Linux programs have the same code, only the build's date and commit change.
- **Website: Tombi! 2's 3D models can be turned with a finger (2026-12-27, the user: "No sé si puedes meter un algo para ver los modelos 3D
  en la propia web"); published on gh-pages.**  Features, `#models3d`: Tomba with the four trousers, the pig and the Kokka bird, still and
  moving, "Update 3D models", and one moment of the cave 4:5 with sprites and with models (also on the home page).  Pictures from every
  side, no mesh or texture.  `tools/site_models.py` / `.c`, docs/AGENT_GUIDE.md section 7.  Run: Chromium at 1280 and as a 390 px phone
  with touch (turning, scrolling the page over it).  Not run: a real phone, Safari, Firefox.
- **The Japanese game always closed in the 100 Year Old Man's Hut (found 2026-12-27 while checking 0.9.18b); fixed,
  released in v0.9.18b.**  The port's generator had no Japanese address for the names of the 13 game files the JP matching link keeps as
  asm, `updateHoodedOldMan` among them.  docs/JP.md "Native port".  The generated USA and Rev 0 sources do not change, PAL is made another
  way.  Run (JP): the hut's first scene, 59 rooms entered from the debug select (i386; the five more tried that close are DOOR_ROOMS); the arm64 code on the PC gives the
  same pictures as i386 in the hut and in the first village.  Not played: Charles' scene, the
  weapons, the treasure chest and the pole of the same list; a device, Windows.
- **The 3D Tomba rides the bike of the Motocross Course (2026-12-27, the user asked for it); on master (the user:
  "Así va bien"), released in v0.9.18c.**  Twenty drawings of their own, each with its fitted pose (370-389 of `tomba3d_poses.inc`);
  docs/PORT.md "On the bike of the Motocross Course".  Run: the race from the talk to past the first fall (PAL, i386 = the arm64 code on the PC in 449 of 450
  pictures, the other one a loading screen; OpenGL 3x); the USA game from the talk to the goal (i386 = arm64 code on the PC, 450
  of 450 pictures); the Japanese game to about 15 s of race (i386).  Not run: a device, Windows, the arm64 code of the JP game; `--fps` started but nearly no blended picture (OpenGL by software is too slow here).
- **The 3D Tomba wears the trousers put on (2026-12-27, the user on the released version: "tombi tiene siempre el pantalón verde
  aunque realmente lleve otro equipado"); released in v0.9.18b (the user: "Perfecto palante").**  He was painted once, green.  Now the model takes its colours from the
  sprite's two palettes, live: the four trousers, and his hair (or all of him) when the game changes it.  docs/PORT.md "The trousers
  and his hair".  Run: PAL, the four put on from the panel's Items tab with the game's own function, i386 = arm64 code on the PC
  (278 of 278 pictures, software renderer); OpenGL 3x with the Flash Pants looked at; USA and Japanese games (i386), two pairs each.
  The hair and the grey body by poking the palettes.  Not run: a device, Windows.
- **Entering the 100 Year Old Man's Hut from another area closed the game (2026-12-27, the user on v0.9.18a, Retroid Pocket Nova: "El juego se
  ha colgado"); fixed, released in v0.9.18b.**  From his log: SIGSEGV in `port_model_seams`, 12 frames after AREA00 came in.  The function (new in
  0.9.18, joins between polygons; runs with an internal resolution above 1, or with a wide frame / the camera zoomed out) read the
  room's model in a room that has none, through the last room's pointer.  It returns now when the room lists no block (docs/PORT.md "Joins that
  do not close").  Run (area transition from 1:4 to each of the 39 rooms of areas 0-3, 9, 10, at 4x with his zoom options): the build before closes in 0:3 only, i386 and
  arm64 code on the PC alike; now all 39 load in both, and in i386 also from 10:0 at 16:9 zoomed out.  USA, i386 and arm64 code: 0:3.  Not run: a device,
  the OpenGL renderer, the JP and Rev 0 builds.
- **The 3D models made Android crawl (2026-12-26, the user on 0.9.18, Retroid Pocket Nova, 4x + crt-royale: "el juego va a pedales");
  released in v0.9.18a.**  From his log: 60 pictures a second on the title, 21-28 in play with `--tomba3d --pigs3d`.  Every model read VRAM back from
  the GPU and rewrote it twice, in the middle of the picture.  On OpenGL each model now has a small texture of its own and nothing is read back
  (docs/PORT.md "Tombi! 2's 3D Tomba").  Also: the `hd_` / `--dump-presents` pictures were black on OpenGL ES.  Run (PAL, OpenGL ES on
  the PC): the same pictures as with the old way in 0:1, 3:2 and 4:5, 1x, 2x, 4x with zoom out, 16:9 and `--fps 100`; the arm64 code on the PC, the same as i386 in 0:1 and
  4:5, and the USA game's arm64 code looked at in the same two rooms; the software renderer as before.  With the 3D Kokka bird merged (0:1, also
  its palette is no longer read back): as with the old way, i386 = arm64 code.  The models' own work costs that code about 1 ms a picture here (3:4, software renderer).  Not run: a device
  (the gain there is not measured), Windows.
- **The Wobbly Wharf barrel is there again also after it has rolled into the water (2026-12-26, the user's save: "Where the
  barrel rolls..." started and never cleared); released in v0.9.18a.**  The port's own rule of 2026-12-10 (a broken barrel
  comes back) stopped once the barrel was in the water: broken once, rolled in later, and the room left before diving to it,
  the barrel was gone and the event could not be cleared.  Its area bit now always reads as clear (`port/fixes.txt`,
  `testAreaFlagBit`), so saves in that state are cleared by diving to the barrel at the wall.  Run with the user's save: without the
  rule no barrel, with it the event clears (PAL, i386 and arm64 code on the PC); USA, i386 and
  arm64 code: the flags poked and Tomba moved to the barrel, the event clears.  Not run: a device.  A save alone can be
  put right for older versions by clearing bit 6 of GAME + 0x54 and redoing the checksum.
- **The last Evil Pig's fight stopped for half a minute at a time (2026-12-26, the user, Retroid Pocket Nova, 0.9.16a, Spanish:
  "Según ha empezado el combate se ha quedado colgado", "Dura como 30 segundos"); fixed, released in v0.9.18a.**  Every
  language but English, 0.9.15c to 0.9.18: the fix of `La Torre de flores` (`same_word_moved`, `port2/runtime/lang.c`)
  took `0x80080000`, the end entry of an animation script, for a pointer, so the script never ended and lasted up to
  16383 frames.  416 scripts per language, over the area and system overlays, the attack pose of all eight Evil Pigs
  among them; the last one stops time (Tomba held, `GVARS.b3e`) until that pose ends.  docs/PORT.md "Languages", step 2.
  Run (debug select, all events done, about 3000 frames of each fight): before, Spanish, the time stop never ended in 1600
  frames (i386) or took 605 (arm64 code on the PC); after, 99 frames in every language tried (Spanish, Italian, Swedish), as
  in English and as the disc's own code in tools/psxemu.  The eight fights in Spanish: the same boss trace in i386 and the
  arm64 code.  Rev 0 (i386 and arm64 code): the last fight, 99 frames.  `La Torre de flores` still right.  Not run: a device,
  the fight played to its end, the other 400 scripts one by one.
- **The Small Strange Room without its black bars on a 4:3 screen with the aspect on Auto (2026-12-27, the user's
  handheld is 1280x960); on master, released in v0.9.19.**  docs/PORT.md "The Small Strange Room".  Run: PAL i386 and arm64
  code on the PC, the pig gate scene's first part at 4:3 Auto, with the zoom out set up but off, and with it on; the
  picture's own rows as at `--aspect 4:3`, which keeps the bars.  OpenGL in the room; USA (i386, arm64 code) as before.
  Not run: a device, Rev 0 and the other PAL languages.
- **The Small Strange Room without its black bars in wide / zoom out (2026-12-26, the user: "Dale", then "Perfe");
  released in v0.9.18a.**  docs/PORT.md "The Small Strange Room".  Run: PAL and
  USA, i386 and arm64 code on the PC (same pictures), 16:9, 32:9 (PAL), 64 rows, OpenGL at 16:9; 4:3 as before, 12 other rooms as before.
  The pig gate scene (first part, PAL i386) goes on frame by frame as at 4:3, at 16:9 and with 64 rows.  Not run: a device.  The house with the wall and Baccus Pier keep the bottom bar (the picture's edge cuts bushes / the pier).
- **es_mejorada: the last Evil Pig has one name, "el verdadero Cerdiablo", and the Small Strange Room's scene is rewritten
  (2026-12-26, the user: "El último cerdiablo es referido como el cerdiablo real o el cerdiablo supremo", "Revisa la versión
  japonesa e inglesa", "Este diálogo está mal, debería referirse a los cerdiablos en plural"); released in v0.9.18a.**  The
  Japanese says 本当の魔ブタ in the event and in every dialogue; the English "The Real Evil Pig" in the event and "ultimate" in the
  dialogues.  Event title and list, dialogues AREA02 / AREA19 MFNT020S 446-454 and 459, AREA14 MFNT140S 215-226, the friends'
  answers (405, MFNT190S 404, AREA18 222), the port's achievement texts.  The port's name of the achievement too ("Captura al verdadero Cerdiablo",
  the user the same day; Steam's official one is "Captura al Cerdiablo Real").  The website's Spanish achievements page is made from `ach_desc.inc`: it changes when the site is next built.
  To see the scene headless: debug select 2:5 with `8009D2C3=7F` poked at every few frames of 1405-1420 (the room loads at 1418; the
  seven pigs bagged); with `8009CFF7=6` and `8009CE41=1` too, the scene with the seven friends, up to the last fight.  Run (PAL): both scenes and
  the boss's talk in i386, the first scene (320 of 320 frames) and the talk the same in the arm64 code on the PC (the fight after it
  is not the same from run to run in i386 either); the achievements screen in i386.  The Rev 0 patch is compiled, not run; not run: a device, Windows.
- **The Small Strange Room's save sign stood too low (2026-12-26, the user: "tiene el cartel de guardado demasiado bajo")
  released in v0.9.18a.**  It is the European disc's own: its placement record has y 4, the American disc's y -20, and of all the
  signs of the game it is the only one that differs.  The port puts it at the American height (port/fixes.txt,
  `updateL4Type1AObject`).  Two more things in the same room, only with `--zoom-out`: the bottom black bar is kept over what goes
  on under the picture (the post showed over it; `hl_zoom`, also the house with the wall and Baccus Pier), and the pig figures not yet brought
  are parked higher (their feet showed at the top from 48 rows on).  The USA build now also parks them, and Baron with `--widescreen`
  (its spawn function is another file, so the PAL rules never reached it).  Run: PAL and USA, i386 and the arm64 code on the PC,
  4:3, 16:9 and zoom out; the sign is read in all of them, and reaches the save list on PAL.  12 other picture rooms at 16:9 + 64 rows give the same frame as before.
  Not run: a device, Rev 0, the FR/DE/IT/NL and Japanese discs, the pig gate scene itself.
- **The weapons with the 3D Tomba (2026-12-26, the user: "Sigue con las armas si"); made on the branch `claude/project-thread-hv247e`,
  released in v0.9.18, off by default (the user: "Lo veo ok").**  docs/PORT.md "Weapons" under "Tombi! 2's 3D Tomba": Grapple and GrappleJack with the second
  game's models and a cord; the flail stays the first game's sprite (the user: "Si en el 2 el mangual es un modelo 2D dejemos el
  modelo 2D del 1. El resto están bien como estaban").  Poses for the attack drawings (before, he stood still while attacking), taken at once,
  without the usual blend.  **The Japanese game numbers Tomba's drawings otherwise: the 3D Tomba had wrong poses there until
  then; fixed with a table.**  Run: PAL i386 thrown ahead, in the air, to the left, diagonally and held spinning (software, OpenGL 4x); the
  Japanese game (attacks, compared with its sprite); the USA game; the arm64 code on the PC (as i386 but for at most 13 points in 30 of 423
  pictures); without the option 402 pictures as before.  Not run: swinging on the Grapple, a device, Windows.
- **"Update 3D models" in both launchers (2026-12-27, the user: "No se han sustituido los pájaros", "No lo volví a seleccionar no", "Yo metería un
  botón de actualizar modelos 3D o algo"); released in v0.9.18b.**  He had not picked the Tombi! 2 disc again after updating, so
  BIN/A04.BIN was missing and the bird's option was left out without a word.  docs/PORT.md "Tombi! 2's 3D Kokka bird".  Run: the Android
  launcher through render.py (test tomba3d: old folder, button with and without the image, switch), the PC launcher's 28 tests.  The game itself is
  unchanged; looked at again: 0:0's bird (PAL i386 = the arm64 code on the PC, 21 of 21 pictures), and the arm64 code on OpenGL ES in 0:1.
  tools/objects.py: the game has three of these birds, 0:0, 0:1 and 0:2.  Not run: a device (that Android keeps the permission
  to the image after a restart), Windows.  Known, test hook only: `tombi2w --window --dump-audio` traps.
- **Tombi! 2's 3D Kokka bird in the place of the first game's: `--birds3d TOMBI2_DISC` (2026-12-26, the user: "Sustituye también los kokka
  birds, que he visto que en el dos también salen"); off by default, a third switch in both launchers; on master since
  2026-12-26 after the user's look at the video ("Adelante"), released in v0.9.18a.**  docs/PORT.md "Tombi! 2's 3D Kokka bird".  Run: PAL i386 in 0:1 and 0:2 (seated, taking off,
  hovering, swooping, carrying Tomba, bitten, jumped with and thrown; software and OpenGL 4x; with the 3D Tomba and pigs, 16:9,
  `--fps 100`); the arm64 code on the PC draws the same as i386 (117 of 117 pictures); the USA and Japanese games (i386) in 0:1 and 0:2; without the option, and with
  `--pigs3d` alone, 162 pictures of 0:1 as before; the PC launcher's tests, and the Android launcher through render.py with the USA disc.
  Posed only on the bench, not seen in play: stunned (10, 11), preening (15-18), crying (19-21).  The 3DS image is 24.7 MB of its 26 (CI) and starts in
  Azahar, without the option.  Not run: a device, Windows, the option on 3DS / Switch, 0:0's bird, the EU / ES discs.
- **Tombi! 2's 3D pigs in the place of the first game's generic pigs: `--pigs3d TOMBI2_DISC` (2026-12-26, the user: "Intenta
  adaptar el Modelo 3D de los cerdiablos para inyectarlos en el 1, cambiando sus colores a los que tienen en el 1", meaning the
  generic pigs of every level); on master with `--tomba3d` since
  2026-12-26 (the user: "Déjalo en main y ya saldrá con la release de turno"), off by default, released in v0.9.18.**  docs/PORT.md "Tombi! 2's 3D pigs".  Run (PAL): i386 headless in 0:0, 0:1, 0:4, 1:0, 3:0, 3:2,
  3:4, 4:5, 4:6, 4:11 and 6:0 (the pigs were looked at in 0:1, 3:2, 3:4, 4:5, 4:6 and 6:0), with `--tomba3d`, 16:9, OpenGL 3x and
  `--fps 100`; the arm64 code on the PC draws the same frames as i386 in 0:1, 3:2, 4:5 and 6:0; without the option 291 frames of three
  rooms are the same as before.  The fork is drawn only for the frames whose sprite has one (the user asked): the pigs met in the
  first forest have none.  The USA and
  Japanese games (i386): 0:1, 3:0 and 4:5.  Tombi! 2's EU and ES discs give the same frames as the USA one (4:5).  A switch in both
  launchers, next to the 3D Tomba's: PC offscreen and Android through render.py, with the Spanish disc.  Not run: a device,
  Windows.  **Second look the same day:** a version reshaped after the sprite (commit
  e10f37b) was turned down; the user kept the second game's own mesh in the first game's colours, with the vest open and no dark line round the
  eyes; then as tall as the sprite, with the crouching poses redone and
  creeping laid down drawing by drawing (`CREEP`, both ways compared with the sprite at game speed;
  the user: "eso está perfecto"), and the lying drawings too (`LIE`; before, the pig stood on its arms).  The crawl of the
  first pig of the game (0:0, frames 102-105) was first posed as a pig lying still; it now drags itself, one hand and the other side's
  foot at a time.  The user
  passed the crawl ("es correcta") and asked for rounder eyes: painted anew without the frowning lid, the mesh as it was.  The fork is held as in the sprite.  Run after it: PAL i386 and arm64 on the PC, the same frames in play in 0:0 (51,
  the crawl), 0:1 (107), 3:2 (61) and 4:5 (49); without the option 97 frames of 3:4 as before on both; the USA and Japanese games
  (i386: looked at in 0:1 and 4:5).  The `PORT_PIG_*` research switches do nothing in the arm64 build (port2/wasm/host.c passes only PWD
  to the program), so poses are compared there in play only; not run again: `--fps 100`,
  16:9, the EU / ES discs, the launchers;
  the user passed the pigs ("Lo doy por bueno").  **Both models together (2026-12-26):** the 3D Tomba's branch (e5ac69f) merged here.  From the gameplay
  videos: the ridden winged pig (WINGS 26-29) lies on its belly with the fork under it, and Tomba's two biting drawings (72, 73) bend down to the
  pig's neck (the user: "Cuando muerde, la cabeza tiene que estar más abajo").  Run with both: PAL i386 and arm64 on the PC (the same frames in 0:0, 0:1,
  3:2 and 4:5), OpenGL 4x, the USA and Japanese games (i386, looked at in 0:1 and 4:5).  A pig seen from behind (MOUNT 78-80, TOWN 12-14: yaw < 0)
  now has its ears up, as in the sprite, and less of the model's dark back: a 20 s run through 3:4, i386 = arm64 on the PC, 104 of 104 frames, and
  as before without the options (the USA and Japanese games, i386, run again after it in 0:1, 3:0 and 4:5).  Not run: a device, Windows.  No loose APK: it ships in a release, in
  the Mods tab, when the user says so.
- **Frame-by-frame review of the 3D models (2026-12-26, the user: "Prepárame una comparativa de esas de frame by frame y busca errores"):**
  the Phoenix Mountain run (3:4) against the sprites, 256 pairs.  Fixed, on master at the user's yes (2026-12-26):
  Tomba 2-4 frames behind, seen face on while turning, 59 drawings without a pose; the pigs' shut eyes in the air, heads that did not look about, fork
  on the wrong side, legs together in the jump out of the hole, turning after the bite.  Left as they are: the pig is slimmer and its fork wider (the second
  game's meshes, the user's choice), Tomba's hips lower than the sprite's on the pig (the bite he approved).
  **The winged pigs (2026-12-26, the same review in the Lava Caves, 3:2; on master at the user's yes):** the ridden and the thrown pig
  (WINGS 26-29) looked up with its eyes shut, because the last two frames ran on into the lines of another pose; it now has lines of its own in
  `LIE` (`L_DIVE`, `L_FALL`), head down, eyes open in frame 29.  The wings can be seen face on (`wings()`).  In frames 15, 18, 21 and 22 the pig was
  pink: the first part of those sprites is a wing, which has another palette.
  Then (the user: "Los cerdos de las cuevas sí que llevan un contorno negro en los ojos"): the line round the eyes, black for the winged pigs only
  (`RING`), their snout purple, and the wing no longer across the eye when ridden.
  Then ("Los ojos cuando los cierran deberían tener fondo blanco"): the eyes shut in pain and asleep are white as in the sprites, on the pink
  pigs too: the open eye's picture under a second palette (`PAIN_CLUT`) and a picture of its own beside it (`DOZE_CLUT`).  Run again after it:
  i386 = arm64 on the PC (3:2, 4:5, 0:0), without the options as before, the USA and Japanese games.
  Run: a 20 s run through 3:2, i386 = arm64 on the PC, 101 of 101 frames; the other pigs as before (51 frames of 3:4); the USA and Japanese
  games (i386) in 3:2 (the Japanese one without a ride), 0:1, 3:0 and 4:5.  Not run: a device, Windows.
  Run: PAL i386 = the arm64 code on the PC, 105/105 frames of the whole run and 198/198 in 0:0, 0:1, 3:2, 4:5; option off as before, 39/39; USA and JP i386 in
  0:1, 3:0, 4:5 looked at.  Not run: a device.
- **Tombi! 2's 3D Tomba in the first game: `--tomba3d TOMBI2_DISC` (2026-12-26, the user: "Inyecta el Tombi del 2 en el 1
  a ver que sale", then "Sigue", "Quítale la coleta", "Edita los colores y el aspecto para asemejarlo al del 1"); on master since 2026-12-26, off by default, released in v0.9.18.**
  docs/PORT.md "Tombi! 2's 3D Tomba".  The user approved the model's look and movement on 2026-12-26.  Each of 344 drawings has its own pose, eyes and mouth, fitted by
  `tools/tomba3d_fit`; a switch and the Tombi! 2 disc's row in
  both launchers.  Run (PAL): i386 and the arm64 code on the PC, eight areas headless, OpenGL 3x and soft, Tombi! 2's USA / EU /
  ES discs (same frames), without the option the same 406 frames as before; both launchers with a real disc (PC offscreen,
  Android through render.py).  With `--fps 100` the model is blended (OpenGL), and
  widescreen 16:9 was looked at.  Its look (no ponytail or armlet, the sprite's
  colours) is `restyle()`, its face `draw_face()`.  Waiting for the user's yes to the
  model before a video of the game or an APK (his choice); with the fitted poses only the PAL i386 and arm64-on-PC runs were made.  Differs from the
  sprite: the hair does not stand on end in the fright, no skeleton in the shock.  Not run: a device, Windows.  Open: top-down towns keep the
  sprite; no wings on the model.
- **Forest of 100 Flowers: joins between the balloons and a vertical crack (2026-12-25, seen while making the 1.0 video:
  OpenGL, 5x, 32:9); released in v0.9.18.**  Two causes, two files: the parts of turned sprites
  (`runtime/sprite_seams.c`) and the room model's own joins (`runtime/model_seams.c`); docs/PORT.md "Joins of the turned
  sprites" and "Joins that do not close".  Nothing changes at 4:3 with internal resolution 1.  Not run: a device, JP.
- **Hari's 1080p shaders and slang presets (2026-12-25, the user: "Estaría bien usar estos shaders también"); released
  in v0.9.17.**  The port reads RetroArch's `.slangp` presets (docs/PORT.md "Slang presets and Hari's 1080p shaders"); the PC launcher,
  the Android launcher and the Steam patcher download Hari's pack with a button of its own (83 presets, four of them
  among the recommended ones, with previews).  Run: all 83 through the GL ES library on the PC, 11 compared with
  RetroArch 1.18, four in the game (PAL, i386), one on the title screen in the arm64 code on the PC and in both USA builds; 81 of the earlier GLSL presets draw the same
  as before.  Not run: a device (how fast it is there is not known: 13 passes and more), Windows, real Steam.
- **Steam: yellow square button, black borders in full screen (2026-12-25, Steam forum, dimx, on 0.9.16); released in v0.9.17.**  (1) Limited
  Run's font palettes have the square's pink turned orange (docs/STEAM.md section 3): `steam_square_colour` (gpu.c)
  puts the pink back at the upload.  The square and the triangle the port draws over Limited Run's letters (FR / DE /
  IT / ES / PT) now have the game's own shape.  (2) `port_window_fit` kept the integer scale when the borders were under
  1/16 of the picture: PAL's 256 lines x 4 = 1816x1024 on a 1920x1080 screen (USA's 240 lines were filled already).
  Full screen (`--fullscreen`, F11) now always fills, and a rest under 1/200 (2-3 columns) is stretched over.  (3) A
  chosen `--prompts` style with no controller connected drew blank discs in a window: the default places are used.
  Checked: Rev 0 Steam image, English = retail PAL pixel for pixel on the four run hints, French square and cross too
  (circle: 2 rim pixels); full screen 1920x1080 under Xvfb + openbox, soft, GL and wasm2c.  Not checked: Windows / real
  Steam, a device, the USA and Japanese Steam images.
  Xvfb runs that hang at "stub: close" wait for dbus: set `DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent`; without a
  window manager (openbox) `--fullscreen` stays at the window's size.

- **Improved Spanish: four places have one name everywhere (2026-12-25, the user: "the same in all of them"); released
  in v0.9.17.**  Bosque de los Enanos, Ciudad de los Enanos, Bosque de las 100 flores and Bosque de las setas, in the dialogues,
  the Map screen, the warp list, the save list, the save signs, the second screen and the launchers' save import
  (`save_import.py`, `SaveImport.java`); the map also says "Cabaña del Enano Mayor".  Run headless: Map, load screen and panel
  (i386), Map of the Dwarf Village on the arm64 code on the PC (same frame).  Not run: the warp list, the Mushroom
  Forest's save sign, Rev 0 (its `.tpatch` is rebuilt), the Android launcher, a device.
- **Improved Spanish: "Bosque enano" is "Bosque de los Enanos" (2026-12-25, the user, a photo of the purified Dwarf
  Village); released in v0.9.17.**  13 dialogues; the photo's line now reads "¡El Bosque de los Enanos / vuelve a ser como
  antes!" in a two-line box (as French, Italian and German have there; `check_text_patch.py` accepts the tallest box
  another language gives the same dialogue).  `es_mejorada.tpatch` and `_rev0.tpatch` rebuilt; the Spanish patch had not
  compiled since the Russian texts (1926cab): `menu_text._pal_room` now counts the padding byte of the title's palettes.  With it the
  previous Spanish and the Russian PAL patches come out byte for byte as they were.  Run headless: that dialogue, i386
  and the arm64 code on the PC (same frame); the other dialogues as previews only.  Not run: Rev 0, a device.
  Recipe: select 13:0 with 8009CDB1, CDB5, CDB2, CE4C, CDF4 = FF and CEDC = 1 poked at 1300 and 1450, talk to the dwarf
  who walks right of the cart.
- **RetroArch shaders: the picture flickered with the camera zoomed out (2026-12-25, the user, crt-royale-pal-r57shell); fixed,
  released in v0.9.17.**  crt-royale took the taller picture of zoom levels 3 and 4 (304 / 320 lines) for an interlaced one and drew half of its
  lines per frame.  `sh_no_interlace` (docs/PORT.md "RetroArch shaders").  Run in the Village of All Beginnings, PAL, OpenGL: the i386
  build at levels 3, 4 and off (off: same picture as before), the arm64 code on the PC
  (OpenGL ES) at level 4; six other presets at level 4 do not flicker.
  Not run: a device, Windows, USA.
- **"Tombi! Rewilded" / "Tomba! Rewilded" as the title screen's logo: `--rewilded-logo` (2026-12-26, the user: "meter el
  logo nuevo como experimental en la pantalla de press start"); on master, experimental, off by default, released in v0.9.18.**
  `port2/runtime/rewilded.c` (docs/PORT.md "Rewilded logo"), a switch in both launchers, in one section with the 3D models
  (PC *Mods*, Android *Extras*, whose rows are now in titled sections: `section()` in `LauncherActivity.java`).  "Rewilded" is at the 70 % size, a little closer to the name,
  as the user picked on 2026-12-26; another drawing: `tools/rewilded_logo.py TOMBI.svg TOMBA.svg`.  Armenian and Russian keep
  their own logo; the load / save screens and the Japanese discs are as they were.  Run on the PC: PAL and
  USA, i386 and the arm64 code (same frames), 4:3 and 16:9; PAL at 60 Hz (NTSC picture); OpenGL 4x (PAL i386 and arm64
  code, USA i386); Options and back, load screen, new game (same frames as without it after the title); both launchers
  offscreen.  Not run: a device, Windows, Rev 0.
- **Armenian: Դոմպի on the PAL discs, Դոմպա on the USA one, in the title logo and the texts (2026-12-26, the user); not
  released (v0.9.17 says Դոնպի everywhere).**  `tools/gfx_preview/logo_hy.py`, `"usaWords"` of the Armenian JSON
  (docs/PORT.md "The Armenian title logo").  Run headless on the PC, title and load screen: PAL and USA in the i386 build
  and the arm64 code (same frames), Rev 0 in the i386 build.  The Japanese disc has no testing languages.  Not run: a
  device, Windows, the save screen in the game.
- **Armenian: the title logo ԴՈՆՊԻ! and the name Դոնպի in the texts (2026-12-25, the user, after an Armenian reader's
  answer); released in v0.9.17.**  `tools/gfx_preview/logo_hy.py` (docs/PORT.md "The Armenian title logo"): Press Start screen and
  the load / save backgrounds, PAL Rev 1, Rev 0 and USA; the name changed in all 40 places of the Armenian patch.  Run
  headless on the PC, title and load screen: PAL and USA in the i386 build and the arm64 code (same frames), Rev 0 in the
  i386 build.  The save screen's background was only looked at as the generator's picture.  The Armenian intro dub is as it
  was.  Not run: a device, Windows.
- **Frame rate drop in the top-down rooms with the camera zoomed out (2026-12-24, the user, a photo of Baccus Lake);
  fixed, released in v0.9.16a.**  On OpenGL every strip of map past the 4:3 frame was uploaded into VRAM in the middle of the
  frame (15 uploads a frame there); the map is now a texture of its own (docs/PORT.md "Top-down map").  Old and new way
  give the same frames in the seven top-down rooms (four of them on USA): i386 and the arm64 code on
  the PC (OpenGL ES), standing and walking, 4:3 / 16:9 / 32:9, 1x and 4x, `--fps 100`.  The new objects of 72b291c do not
  add a draw call in Baccus Village or the lake.  The fps gain is not measured: no phone GPU here.  Not run: a device, Windows, JP.
- **Hang when Baron appears on the Wobbly Wharf's bridge, widescreen only (2026-12-24, the user, reported before and
  never reproduced); fixed, released in v0.9.16a.**  On any frame wider than 4:3 Baron jumped past the end of the room's ground,
  fell for ever, and the script never gave Tomba back.  `port_ws_actor_fell` (docs/PORT.md "A scripted actor that jumps
  out of the wide picture"); control comes back when it does on 4:3 (`port_ws_script_visible`).  The scene was run headless at 4:3 and on wide frames,
  zoom action on and off: PAL, Rev 0 (the user's save and options) and USA, each in the i386 build and the arm64 code on
  the PC; the Japanese i386 build at 4:3 and 21:9; ten other rooms (PAL i386, 21:9) end with the same RAM as before.  Not
  run: a device, Windows, the Japanese arm64 code.
- **Zoom out: what the rooms lacked above and at the sides (2026-12-24, the user's three screenshots: the hut entrance and
  the Forest of 100 Flowers); released in v0.9.16a.**  The game's Y culls and model block choice follow the zoomed frame; extra
  holly at the hut entrance's right end and round balloon clumps over the canopies' flat tops (docs/PORT.md "Scenery past
  the 4:3 frame", `runtime/ws_fill.c`).  PAL and USA, i386 = arm64 code on the PC; not run: OpenGL, a device, JP.
- **Zoom out, second round (2026-12-25, the user: "a big piece is missing at the right in 100 Flowers", "keep looking for
  things to fix"); released in v0.9.16a.**  Both ends of the 3D rooms looked at with the zoom at 32:9 and what was missing filled:
  100 Flowers (right end, main room's tops, a flat pink patch), Stormy Mountain's cliff, Lava Caves' flames, the
  Haunted Mansion (west side, and over the walls of its 3D rooms), the Phoenix's tower, two Evil Pig rooms; then, at
  32:9, the Trick Room's black strip and the sky at the back of the 100 Flowers main room.  List and
  code: docs/PORT.md "Scenery past the 4:3 frame".  4:3 frames equal to the build before.  OpenGL seen in 7 rooms.  Not run: a device, JP.
- **Zoom out, fourth pass (2026-12-25, the user: "one more pass in case something is left"); released in v0.9.17.**
  Masakari River and Jungle, Stormy Mountain 2, Wobbly Wharf's far end and the sides of the Evil Pig rooms with the camera
  high (docs/PORT.md "Scenery past the 4:3 frame", fourth pass).
  The arm64 code on the PC = i386 frame by frame in the 14 rooms touched, PAL and USA; 4:3 equal to the build before.
  OpenGL seen in 5 rooms.  Not run: a device, JP.
  Then the rock, blue, lava and haunted mansion pig caves' sides made again as solid rock (the user saw a
  repeated pattern, and rejected a mirror image; ws_pigs.c `build_wall`): same checks, OpenGL seen in the four.
- **Japanese Steam image: a stale load list size, corrected by the hook (2026-12-24, the Steam forum's "Japanese
  unbeatable" report); released in v0.9.16a.**  In `t_data_j.car` the Map page's list in `SYS/LDSYS.BIN` keeps DSPSUB's USA
  size, so the map model is placed on the Japanese font Limited Run appended to DSPSUB.  The hook fixes the size in what
  Limited Run's emulator reads (`fix_jp_lists`, default on; docs/STEAM.md "The Japanese image's load list").  Not
  shown to be the forum's bug (the event 73 scene runs clean in `tools/psxemu` with the real Japanese executable);
  checked with `test_hook.sh` only, not in the real Tomba.exe or on Steam.
- **Russian on Steam (2026-12-24, the user: "is Russian missing from the Steam patcher?"); released in v0.9.16a.**  Limited Run's
  language menu has a fifth extra entry, Russian (`language=ru`: the European disc + `patches/ru_test_rev0.*`), and the
  patcher's window has Russian texts (docs/STEAM.md section 7 "Language").  Checked: the real Tomba.exe in Wine (the
  entry, scrolling, choosing it, reopening on it, the Japanese menu), `test_hook.sh`, the port headless on Steam's
  European disc image with the hook's language arguments (title, loading, first dialogue), the patcher's four tabs in Russian.
  Not run: real Steam, Windows.  The patcher's Russian texts are ours, not read by a Russian speaker.
- **Fuzzyness's mods, randomizer, check tracker and Archipelago client (2026-12-24, the user: everything in; PC only;
  released in v0.9.16 on the user's order).**  Tomba! (USA) only.  `FUZZY_MODS.md` has the pieces, the build and the fixes made
  while merging; credits in the Randomizer page and THIRD_PARTY_NOTICES.md.  The library (`port2/ap/build.sh win|linux`)
  goes into the Windows and Linux bundles; the arm64 / Switch code is built without it (`__wasm__`), and
  `--solo-randomizer` only prints that it is off there.  Fixed: the Pig Gate opened with a seventh flag the randomizer had
  not given; butterflies already in the cage stopped counting; data from the server is checked before it is written.
  Run headless: two games exchanging items on a local MultiServer; a solo seed whose spoiler log is the launcher's; the
  four mods; the Windows exe under Wine, solo and online; the tracker in a window (GL and software); 150 frames of PAL
  and 150 of USA with everything off, the same as before the merge, in the i386 build and in the arm64 code on the PC.
  Later the same day: the closed game's process stayed on Windows when no server answered (`stop` in `tombi_ap.h`, called
  at exit; Wine: 15 s runs end after 15 s); the 3DS build is without the library too (`__3DS__`).
  Not run: a real controller for press-to-bind, Windows itself, a server on the internet, a whole seed.
- **The launchers' new look: the game's Select menu (2026-12-24, the user picked it among three, with Luckiest Guy).**
  Plank tabs, cream windows on pink, stone behind, a plank bar with Tombi's face (laughs when ready, angry on an error)
  and the leaf Play button.  No game picture is shipped: `tools/launcher_skin.py` cuts them from the player's disc
  (PAL, Rev 0, USA; the Japanese menu has only the faces and the window) into `library/<serial>/skin`, and draws its own
  set until there is a disc.  PC: `tools/launcher_look.py` + the frame in `tools/port_launcher.py`; one theme (light /
  dark are gone); the launcher's language is in the bar, updates and experimental in the Launcher card of the Play page;
  a new page only needs `PAGES`, `nav.<name>` (and `nt.<name>` when that is long for a tab).  Seen offscreen: every page in
  the 11 languages at 860x600, Spanish at 1010x720 and at 150 %.  Not run: Windows, a real screen.
  **Russian** is the 12th launcher language on both (`tools/port_launcher_ru_lang.py`: every text; `res/values-ru`): written
  by us with the place and item names of the Russian translation, not read by a Russian speaker yet.  The title font is
  `TombiPortTitle.ttf` = Luckiest Guy + 66 Russian letters (`tools/title_font.py` makes it).  The save editor
  has Russian too.  The other nine languages have every text of both launchers since 2026-12-24
  (`tools/port_launcher_fx_lang.py`: the newer texts; written by us, not read by native speakers); a new text needs all
  12 languages.  Save editor: no cut texts at 1160x680 (the minimum) and up in the 12 languages (long labels wrap, the title and the
  "unsaved" words give way).  Android: the touch editor and the "back to the launcher?" question use the launcher's language.
  The own set is drawn by `tools/launcher_art.py` (numpy, Pillow; packed into `launcher_drawn.py` and `SkinDrawn.java`).
  Android: `Skin.java` (the same pieces: `RenderTest.skin` prints the PC's checksums; into the game's folder `skin/`,
  with the title screen for the selected game's gold frame) and `LauncherActivity.LauncherView`: the tabs (`drawTabs`,
  L1 / R1 or a touch) replace the icon rail, the focus is a wooden slat with gold letters or a gold line; dialogs and the
  touch controls' editor too.  A new page needs `pages` in `build()`, `railName`, `pageTitle` and `buildPage`; the tabs
  shrink to fit.  Seen in `port2/android/render/render.py` renders (the app's own code): every page in the 11 languages
  at 1920x1080, Spanish and Armenian at 1240x1080, Spanish at 2400x1080, keys and touch.  Not run: a device.
- **Russian, a testing language in both launchers (2026-12-24, the user; a Steam forum player asked for it).**  The 2011
  fan translation by ExclusivE, with its own dialogue letters and the ТОМБА! logo on the title and behind the load / save
  screens (docs/PORT.md "Testing languages", credits in THIRD_PARTY_NOTICES.md).  `patches/ru_test*` for PAL, Rev 0 and
  USA.  Seen headless on the PC: title, options, load / save, the opening talk with pad and keyboard icons, event titles,
  Select screens, pause, item pop-ups, one room of most areas (PAL i386); the arm64 code on the PC gives the same frames
  as i386 (PAL, USA); Rev 0 i386.  Also: with keyboard icons a dialogue keeps its own glyph of a character its bank
  has twice (`kb_text.c`; Polish and Armenian frames unchanged), and `tools/tpatch_build.py` is much faster (`pl_test.tpatch`
  rebuilt byte for byte the same).
  Not run: a device, Windows, the whole game; the Switch menu does not offer it (`port2/nx/build.py` TEXT, `menu.c`).
  Since the same day every name and menu word is the team's own, in full (the user: do not shorten them, make them
  fit): `docs/PORT.md` "Testing languages" says how.  Ours are only the port's own entries («Закрыть игру», the button hints).
  Also: four map places that stayed in English in Russian, Polish and Armenian (Baccus Village, Lava Caves, Leaf Slider,
  Trick Village), and on USA the name of an event not started yet (a string of spaces) showed another name's end in Russian.
  Not reviewed by a Russian speaker.
- **The title screen's sides broken in widescreen (2026-12-23); fixed.**  With the arguments both launchers always pass
  (`--zoom-out 64 --zoom-start off`) the landscape's generated margins were black above and showed the sky below, on
  the i386 PAL and USA builds; in v0.9.15, v0.9.15a and v0.9.15b.  `ws_title_bg` (`port2/shims/gpu.c`) wrote them at the
  frame's VRAM rows, not at the wide plane's (`WSS`, 128 rows up once `--zoom-out` is given).  Every check until then had used `--aspect` alone.
  Checked headless, title at 16:9 and 21:9 (PAL also 32:9): the same picture with those arguments as with `--aspect`
  alone, PAL and USA i386 and the arm64 code on the PC (PAL 16:9 / 32:9, USA 16:9); PAL play at 4:3 and 32:9 unchanged.
  Not run: a device, Windows, OpenGL, Rev 0.
- **"Widescreen stretches the game a bit" (2026-12-23, a Discord player): measured, it does not.**  Same frame at 4:3
  and 16:9, zoom out off and on: the 4:3 picture is inside the wide one texel for texel (under 0.5 % of its pixels differ,
  what moves at the edges), the HUD and the menus keep their size, and `port_window_fit` gives the same pixel shape at every
  aspect (1.000 for the 224-line USA picture, 1.066 for PAL's 256 lines).

- **Music noise after leaving the Dwarf Village, the village song twice on the way back (2026-12-23, a Discord player);
  fixed.**  Widescreen only: the extra NOW LOADING tiles did not fit in the game's packet list and wrote over the sound
  variables behind it (docs/PORT.md, "NOW LOADING's packets").  Every loading at 32:9; at 16:9 the ones that leave a
  top-down map.  Reproduced before the fix on i386 PAL, Rev 0 and the arm64 code on the PC (Dwarf Elder's Hut, event 17,
  village exit, back).  After: the song's number stays valid and no old copy is
  left open at 16:9 and 32:9 on i386 (PAL, Rev 0, USA) and the arm64 code on the PC (PAL, USA; same pictures as i386).
  Not run: a device, the JP build (its loading screen has no wide tiles).

- **The game closed in the 100 year old man's movie with the fast forward held (2026-12-23, the user's Windows log:
  `FATAL: --fps: out of memory`); fixed.**  Any movie, and long stretches of play, with `--fps` above the game's rate:
  the turbo presents plainly and never called `hfr_vblank`, but the recording for the interpolated presents stayed on, so
  one record took every picture (215 KB each) until a 32-bit process had no room.  `hfr_pause` (`port2/shims/hfr.inc`)
  now stops it while the action is held.  Checked headless with the action held: the crash with the memory limited, before /
  after, i386; the 16 movie ids on PAL i386 (133 to 192 MB before, 100 MB at most after, as in play); movie 3 with the arm64
  code on the PC (342 MB before, 90 after), USA (i386 and arm64 code) and an OpenGL window (Xvfb); the presents after
  letting go are those of a run without it, i386 = arm64 code.  Not run: Windows, a device, Rev 0, `--lrg-videos`.

- **Ten-Second Bacon came however long the fight was (the user, 2026-12-23); fixed.** The clock was on `GVARS.b3f`, which
  every throw of the pig sets and Tomba's landing clears, so it began again at each throw, the last one included. It now
  reads the pig object: from the end of the intro talk to the bag taking the pig. When Pigs Fly read the wrong player
  byte and could never be earned; fixed too (`runtime/ach_record.inc`, docs/ACHIEVEMENTS.md). Checked by pokes, not played.
- **"La Torre de flores" was drawn `LaT orrede flore` (2026-12-23, the user's photo).**  Not the text nor the patch:
  `--lang` kept the English title's letter places when the English and the language's overlay hold the same pointer
  word for two different lists (`same_word_moved` in `port2/runtime/lang.c`; docs/PORT.md "Languages").  Compared
  over every overlay of the nine languages: 14 titles of Spanish (164, 173, 189), Portuguese (178, 179), Swedish (15,
  21, 124, 159, 161) and Danish (87, 145, 172, 187), and two pointers of Danish D8SPSUB2.  Swedish 15 and 161 crashed
  the game.  Checked headless, before / after of the 14 titles: i386 and the arm64 code on the PC (same pictures); after only on Rev 0 (i386).  Not run: a device.

- **The Psychic Fish talk rewritten, and its name back to "Pez potencia" (2026-12-23, the user: the text after getting
  the fish "is written very oddly"; "better go back to the earlier name").**  Improved Spanish only: MFNT100S #272
  (the 10,000 Year Old Man's advice) has new wording after the English and Japanese texts, same eight pages; #273 says
  "¿Habrá algún otro pez raro por ahí...?" (the user: "por ahí", not "aquí").  The name is the disc's again in the item list, the "Guardas el" message, the talks and the panel
  (`panel_givers_mej` row removed); glossary updated, `es_mejorada.tpatch` and `_rev0.tpatch` rebuilt.
  Checked headless: the whole trade in the 10000 Year Old Man's house, i386 and the arm64 code on the PC (same
  pictures), and the item in the panel; `tpatch_check` 0 mismatches.  Not run: Rev 0, a device.

- **Steam patcher: button icons in the dialogues stayed Limited Run's letters (2026-12-23, Steam forum, dimx).**  Steam's
  images draw A B X Y letters in place of the PS glyphs of the dialogue fonts (docs/STEAM.md section 1), so the
  port's prompts.c, which finds the PS glyphs by hash, never replaced them and `--prompts` did nothing in the
  dialogues.  `steam_letter` recognises the letters (frame + letter colour; Xbox layout on PAL Rev 0, Nintendo on
  USA / JPN).  Checked headless on the Rev 0 Steam image (French, AREA00 hints 4:5 / 4:4): PlayStation, Xbox,
  Nintendo styles drawn; i386 = wasm2c frame for frame; retail PAL unchanged.  Not checked: the USA Steam image (not
  in the cloud), Windows / real Steam.

- **Tombi hung too low from the stacked rocks at the start (2026-12-23, the user on Android; "the translation patch
  breaks it?").**  Not the patch: the 64-bit code only (Android arm64, Switch), in every language.  A call through an
  `unsigned char` prototype to a function that takes an int passed the unextended value (docs/PORT.md, "64-bit builds:
  wasm2c", point 5).  Fix in `port2/wasm/apply_aliases.py`: call arguments keep `signext` / `zeroext` (316 of direct
  calls reach a wider parameter).  Checked headless: Village stack, PAL, English and improved Spanish: arm64 code on
  the PC = i386 = the original in tools/psxemu (20 units under the top stone's y, 46 before); Tombi's state after a
  scripted run equal to i386 in 15 rooms; USA: the same stack, arm64 code = i386, same pictures.  Not run: a device, a Switch.

- **Release 0.9.15 (2026-12-23, the user: "toca actualización"; published on his go).**  VERSION,
  notes/releases/0.9.15.md, and the Nintendo Switch build in release.yml as `tombi-port-<ver>-switch-experimental.zip`
  (the user: "marked as experimental, a zip, with a readme with instructions"; `port2/nx/README.txt`).  Found then: the
  3DS zips of 0.9.11 to 0.9.14a were the newest green 3ds.yml build and not 0.9.5's, as their notes say (sizes 7.0 to
  7.3 MB against 5.4 MB; the `n3ds_run` input had been left empty).  Its default is now 0.9.5's run (47561941365).
  Checked on the CI artifacts of 507a282 (code of 17ac1b3): the Linux programs of the four discs run headless (go-kart course drawn on
  Rev 1, Rev 0 and USA), the APK is 0.9.15 with the real `area6ScriptOp` in every library, the Switch zip holds its
  four .nro and README; i386 = arm64 code on the PC in 14 runs each of PAL and USA.  The website for it is built with
  `site_shots.py --only ach,patcher` and the launcher pages; pushed to gh-pages after the release.

- **Show collision only appeared while fast forward (R2) was held (2026-12-22, the user).**  With `--fps` above 50 the
  overlay was drawn at the vblank into the frame the game was about to flip away from, and it also turned the
  interpolation off; the fast forward uses plain presents, so it showed there.  Now every present draws it, moved back
  with the interpolated picture (docs/PORT.md "Collision view"); the debug menu goes the same way.
  Found then: with `--zoom-out` the lines sat 64 rows too high.  He would take R3 if it needed a button: it does not.
  Checked headless at `--fps 120`, Village, walking
  and scrolling: software and OpenGL (2x), 16:9, zoom out on and off, PAL and USA, i386 and the arm64 code on the PC
  (same pictures in both); without the option the presents are unchanged.  Not run: a device, nor the debug menu open
  with `--fps`.

- **Go-kart race drew no course in the CI builds (2026-12-22, the user on a Retroid Pocket Nova, 0.9.14a).**  The
  APK (and the exes, the Switch .nro: every CI build of PAL Rev 1) had a stub for `X006_area6ScriptOp`
  (src/x006/a06AddModelsBySection.c), the function that adds the course's models: sky and sprites only.  Cause: CI
  restores build/full from its cache and skips tools/build_full.py, so the git-ignored config/symbol_addrs_*.txt that
  build_full writes (tools/gen_symbols.py) were missing; the name `area6ScriptOp` is in no csv and the file's
  `// FUNC` line is past the 300 bytes gen_port's area_syms reads.  Local builds always had the files, so nothing
  reproduced here.  Fix: port/tools/gen_port.py runs gen_symbols.py when the files are missing (gen sources then
  identical to a build with them).  Checked headless with the files deleted: i386 and wasm2c 6:0 draw the course, no
  stub.  Lesson: a device-only bug, look for `stub:` in the device log first and compare with the CI artifact.

- **JP port crashed entering the Lava Caves (2026-12-22, found while answering a Discord question on the Rain
  Essence).**  `port2/tools/gen2.py` took the animation-list pointer of four JP item descriptors (one in the USA game,
  item 5, the 100 Year Old Bell; none in PAL) for a function and wrote a dispatch thunk over it (docs/JP.md, "Native
  port").  Now always data.  Checked headless: JP i386 and arm64 code on the PC (Lava Caves: dialogue, item menu, item
  used), USA rooms 0:0, 1:0, 1:3, 3:2 (i386 and arm64 code), PAL data image unchanged.  Not run: a device.  The question's
  answer (no code links the item to the HONOO2 movie, in any version) is row 1c of docs/CIVILIZATION.md.

- **Title screen: the landscape drawn wide (2026-12-22, the user: "widen the press start screen's background picture
  so it shows on widescreen").**  The margins of the title were black on every wide ratio.  `runtime/title_wide.inc`
  (made by `tools/title_wide.py`, coordinates only) continues the landscape 267 columns per side from its own pixels;
  on by default, `--title-bg off` turns it off, `--title-bg FILE` still wins (docs/PORT.md "Title background").
  Checked headless at frame 1000 of the title: PAL i386 = PAL arm64 code on the PC byte for byte at 16:9, 21:9, 32:9
  and 5:3; USA i386 at the same four (16:9 and 32:9 looked at) and the USA arm64 code byte for byte the same as USA i386; `--title-bg
  off` and `--title-bg FILE` at 16:9; the GL renderer at 16:9 (PAL i386).  Not run: a
  device, Windows, Rev 0 and the other discs (another landscape hash keeps the black margins), `--early-title`.
  The user: the mountains repeat along the horizon; the two margin copies of the small far mountain are gone (32:9 only; same checks at 32:9).  The user accepted it ("así se queda, a master").

- **Nintendo Switch build (2026-12-22, the user: "a Switch version").**  `port2/nx/` + `switch.yml`: `tombi.nro`, the
  arm64 wasm2c code with devkitA64 / libnx, a menu of its own (the Android launcher's look and texts, ten languages),
  its own sound output and memory (docs/PORT.md "Nintendo Switch").  Every disc the Android app plays (the user, same day:
  "part of the MVP"): PAL Rev 1 and Rev 0, USA, Japanese, one `.nro` each, chosen by the disc.  Checked in the Ryubing emulator:
  menu by buttons and touch, title, opening movie, first Village (talking, walking, attacking) at 16:9 in improved
  Spanish, sound recorded from the emulator's output, save, load, items menu, closing the game, docked <-> handheld
  while playing, the achievement pictures' run (its first four), a start with 380 MB of heap.  **Not run on a
  console**: speed, vibration, the program starting itself again (after the achievement pictures, "Close game") and a
  real start over the album.  Open: his test on a console.  In release.yml since 0.9.15, as experimental.
  Common code touched: host.c opens a file for reading only when only reading is asked.

- **First dialogue cut at the left edge on 21:9 (2026-12-23, a player's Android screenshot via the user; Polish).**
  Not the translation: every language had it.  With the *Zoom out* option off, both launchers pass `--zoom-out 64
  --zoom-start off`, and `port_ws_cull` then keeps the zoom's pad (190 at 21:9, the screen shows 120).
  `runtime/ws_exits.c` took that pad for the view limits, the balloons and the moved exits: in the view-limit rooms the
  camera stopped too far in (Tomba could stand half outside the picture), balloons went past the screen's edge, on
  either side, and at 16:9 the moved exits fired 53 columns past the visible edge.  It now counts from the pad on the
  screen (`screen_pad`), and `held` keeps Tomba in place while the camera moves to its new limit when the zoom action
  is pressed.  Checked headless: a new game (talk, walk left and right) at 16:9 / 21:9 / 32:9 with the
  zoom off = the frames without `--zoom-out`, and with the zoom on = the frames before the fix; Polish, Armenian,
  Spanish and English; the moved-exit sweep with the zoom off = without it; a balloon pushed to the right edge by pokes;
  the zoom pressed at the Village's left end.  PAL i386 = arm64 code on the PC, USA i386 and arm64 code (new game).
  Not run: a device, OpenGL, Rev 0.
- **Item pop-up "Obtienes Campana de un millón de años" ran out of its box (2026-12-22, the user; improved Spanish).**
  Verb + name is 296 px, so the box needs 312, but `port_fit_box` (src/printInfoMessage.c) refused anything over 304
  and left the narrow table width.  The limit is now 312, the widest dialogue box (4 px from each edge of the 4:3
  picture), and agrees with `POPUP_TEXT_MAX` (runtime/msg_fixes.c), which already let 296 px of text through.  The
  text is unchanged.  Every item name of the improved Spanish, Polish and Armenian patches measured: "obtained" pop-ups
  of exactly 296 px (the Armenian "10,000 year old man's letter" too) are the ones the old limit missed.  The USA
  copy (`port_fit_box_usa`, port/fixes.txt) had the same limit: same change.  Checked headless at 4:3 in the Million
  Year Old Man's room: PAL (Spanish, before / after) and USA (that Armenian letter), i386 and arm64 code on the PC.
  Not run: a device.
- **32:9: the game stopped after the fog-clearing movie (2026-12-21, a tester's report via the user; Rev 0, 5120x1440).**
  The widescreen view limit of the Village held the camera's scripted pan short of its end, and the fog event
  waited for ever (Tomba could not move; fine at 4:3 and 21:9).  The limit is now off in windows under 400 units (event
  pans; docs/PORT.md "Widescreen view limits").  Checked headless with the event forced by pokes: PAL i386 / arm64 code on
  the PC, Rev 0 i386 / arm64 and USA arm64 end the sequence alike at 4:3 and 32:9 (PAL also 21:9); the 8 view-limit rooms walked at 32:9 give
  byte-identical frames before / after.  Not run: a device, Windows, Tomba walking after the event (the poke shortcut
  leaves him frozen at 4:3 too).  The same tester's "sound effects cut out" is not reproduced (first Village stretch:
  no effect is cut by another at 4:3 or 32:9); asked the user for where.
- **USA widescreen clamps and exits (2026-12-21, Steam forum report by dimx: "on 21:9 and 32:9 when you start the
  game Tomba teleports to the right and can't walk left").**  The USA build has its own copies of the camera clamps
  (`cameraModeHandler6`, `updateCameraFollow`, `cameraClampAroundTarget` `_scus94236`) and of tryStartItemInteraction
  (`func_80029BD8_scus94236`), which never got the widescreen exit / view-limit fixes: at a width where the Village's
  view limit is on (pad > 120, e.g. 32:9) a new game put Tomba at x 201 instead of 64 and he could not walk left, and
  the moved exits of the 12 `ws` rooms fired at their 4:3 place on every width.  Steam's English is the USA image, so
  every English Steam player had it.  port/fixes.txt now patches the USA copies; `tools/ws_exit_sweep.py --version usa`.
  Checked: new game at 32:9 = PAL's positions (USA i386 and wasm2c, last frame identical), USA exit sweep at 32:9 =
  PAL's (the 16:9 / 21:9 rows differ by the USA's own pad, 240 lines: 39 at 16:9), PAL sweep unchanged.  Not run:
  Steam on Windows, a device.
- **Polish testing language, reviewers' batch of 2026-12-19 (reported on Android).**  (1) Equipping says "<item> w
  użyciu!": dialogue 1 of the popup bank may now split at a line break like dialogue 2 (text before the break, the
  name, the rest after; `port_popup_split_idx`, src/printInfoMessage*.c, src/drawInfoMessageText.c).  (2) The "Clear!"
  banner "ZALICZONE!" had a letter covered on the USA disc: its mover (src/func_8002DEC4_scus94236.c) approaches the
  banner slot at 1/8 a frame for 16 frames (PAL 1/4), so letters of a long free-form title stopped up to 17 px short;
  banner letters of a port layout (flag 0x4000 from `port_title_layout`) keep flying until they arrive.  English
  titles are untouched (frames identical).  (3) The 100 year old man's movie with a dubbed voice (`--movie-audio`,
  `<key>_intro.wav`) shows the dub's own cues (`SUB_DUBS` in runtime/movie_subs_text.inc; Polish and Armenian written from
  the dubs, Armenian in Noto Sans Armenian Black), not the disc's English ones.  (4) "Music duplicated in the Dwarf Village save menu": not
  reproduced (PAL and USA, save screen opened with `--menu`, audio identical to English); details asked.  Checked
  headless on PAL, Rev 0 and USA i386 and the arm64 code on the PC; not on a device.
- **Proof of Friendship (2026-12-19, the user, from a RetroAchievements one with its own name and text).**  The 55th
  achievement: the four events Tomba! 2 reads from a Tomba! 1 save (The 100 Year Old Wise Man, Hide and Go Seek, A
  Lost Child, The Cute Witch); icon = their four pause-menu icons (docs/ACHIEVEMENTS.md).  Checked headless by pokes,
  PAL i386 and arm64 code on the PC (icon identical); the pop-up in a GL window.  Not run: the USA disc, a device; the
  website's achievements page still lists 54 until the site is rebuilt.
- **RetroArch shaders in the Steam patcher (2026-12-18, the user: "¿por qué el parcheador no tiene los filtros de
  RetroArch?").**  New fourth tab "Shaders", as the PC launcher's (tools/shader_presets.py): download of libretro's
  GLSL pack into `TombiPort/shaders/glsl` (after patching), the recommended picks and the favourites as tiles with
  previews of the player's own game (Village of All Beginnings drawn from the Steam `.car`: Rev 0 at 960 x 768, else
  USA at 960 x 720), every preset in a list, the parameters as sliders (`TombiPort/shader_settings.json`: favourites and
  per-preset values).  Patch writes `shader=`, `shader_preset=` (relative to TombiPort) and `shader_params=` to
  `steam_hook.ini`; the hook passes `--shader` / `--shader-param` (paths and values checked).  Texts in the patcher's
  ten languages.  The window grows while the tab is shown.  Checked: patcher tests, hook under wine (test_hook.sh),
  the tab rendered offscreen with real previews from the USA disc as `t_data_u.car` (USA i386 build), and the USA build
  run with the hook's arguments in a GL window (shader drawn).  Not run: Windows, the Rev 0 preview still.
- **Leftovers needs both plaques; Seven Missing Dwarves icon (2026-12-18, the user).**  Leftovers: the "2" plaque of
  the Dwarf Forest and the "5" plaque of the Haunted Mansion, any order (docs/ACHIEVEMENTS.md). Seven dwarves: seven
  rescued dwarves from the disc instead of a scene. Checked: icons, menu and scene run byte-identical on i386 and
  wasm2c; plaque reads tested on i386 only (the env-driven test does not run on the wasm build).
- **Achievement scene pictures made wrongly with the DualShock option (2026-12-18, the user's report).**  With
  `--dualshock` the scene run's D-pad became the stick: Tomba ran out of the Dwarf Elder's Hut, so Beginner's Dwarf
  Language got the NOW LOADING screen and Civilized World had no picture.  The run now ignores `--dualshock`, writes a
  picture only in the scene's room in play, and the marker is `done_7` (all made again).  Android remakes them when
  the Achievements switch is turned on (black screen with "Generating the achievements, please wait…"); the Steam
  patcher makes them in its pre-generation at every patch.  Achievement screen: event icons of missing pictures stay
  inside their tile; the port's own ones are darker while locked and their description is "???" until Square.
  Checked headless: PAL i386 and arm64 code on the PC (scenes and screen frames byte-identical), patcher tests.  Not
  run: the Android Java (compiled by CI only), the patcher on Windows, the USA disc.  Green Thumb (19) has its scene
  now (Old Tree Hill: Tomba landing on the pump rock under the Tree of Knowledge, the parrot and the strawberry);
  still an event icon: Seven Missing Dwarves (6).  The platinum is not one of the "own" ones (the user: not secret).
- **Website brought up to date (2026-12-18, the user: "ten la web actualizada").**  New page `achievements.html`: the
  54 achievements read from `runtime/ach_names.inc` / `ach_desc.inc` at build time, in three tabs the user named
  (Steam 31, Speedrun 11, New (secret) 12); the new ones and the secret ones stay hidden ("???", black picture) until
  the visitor reveals them after a spoiler warning (one or all; `site.js`).  Pictures: `site_shots.py --only ach`
  (the port's own art, the screen, the pop-up through an OpenGL window), `patcher` (the Steam patcher, offscreen), the
  PC launcher's Filters page, zoom out at the Iron Castle entrance.  Texts added: filters and shaders, zoom out, fast
  loading, port actions on L2 / R2 (controls page), touch controls, the Steam patcher's new options.  The PC launcher
  gets the **Achievements** switch the Android one has (Play → Quick options, on by default, `--achievements`; PAL,
  Rev 0 and USA, `game_library` feature `ach`).  Fixed: the Spanish description "Termína" of Signs? What Signs?.
  Not redone: the Android launcher's pictures (`--android`, needs Java / Maven).

- **`--fast-load` broke the title screen on the i386 build (found by the 0.9.13 release check, 2026-12-18).**  A
  boot with `--skip-movies --fast-load` loaded the title's whole queue in one vblank; the game reuses a read buffer that
  another task empties a vblank later, so the title's pictures and the message box borders came out garbled (the arm64
  code happened to be clean).  Now one file a vblank (still about 100 vblanks sooner a room).  Checked headless: the
  release check's repro on PAL i386 = arm64 code on the PC, USA and Rev 0 boots, the 96 PAL rooms with `--skip-movies`.
- **Just As I Started and Tomba Club's requirement (2026-12-18, the user's ideas).**  Just As I Started: the game
  beaten without changing weapon, pants or umbrella (hook on both item handlers).  Tomba Club now asks for the three
  quarters that replaced the cut Civilization towns (Factory, Stonetown, Iron Town) and then the Y Crossing.  The
  Ready, Set, Go! scene is cropped under the race's speech bubble.  The platinum is renamed "Ore! Tomba!"; a rewind also closes Just As I Started.  Get a Life: 50 lives on the HUD.  Checked by pokes headless; not played through.
- **Steam forum bugs of the Special Edition (2026-12-18, the user's screenshots of the forum): fast loading and smooth
  50 Hz.**  `--fast-load` (docs/PORT.md "Fast loading"): the loader task's steps in one vblank, no NOW LOADING screen;
  a room is in 84-166 vblanks sooner (PAL, USA, Rev 0 debug-select sweeps of 96 rooms, same pictures; PAL arm64 code
  on the PC = i386; edge exits lead to the same rooms).  Off by default (the user, 2026-12-18) in the PC launcher (Graphics, speed card), the
  Android launcher (Graphics, "Carga rápida") and the Steam patcher (Game tab; ini `fast_load=`).  The Steam patcher
  also gets "Frame rate" (ini `fps=auto|off`, default auto = `--fps auto`): the European games' 50 steps a second on
  a 60 Hz screen jerked every fifth picture.  Checked: hook under wine (test_hook.sh), patcher and launcher tests.
  Not run: Windows / real Steam, the Android build (Java not compiled here; CI), a device.  Left as they are, being
  Limited Run's emulator only: the D-pad after rewinding (the port has no rewind yet: another thread adds it), movies
  playing twice in the European versions (the port starts each of the 25 movie ids once, checked headless).  Open:
  the Japanese Steam image's corrupted screen after the Village of Civilization power quest (the patcher leaves
  Japanese to Limited Run's emulator; needs `t_data_j.car` from the user's PC to study).
- **Rewind (2026-12-18, the user: "añade eso como feature igual que pusimos acelerar").**  A third port action,
  `rewind`: held, the game goes back in time one vblank per vblank (silent), as in Limited Run's edition but without
  its bug (there the d-pad stops answering after a rewind).  Optional: unbound by default (the user), bound in both
  launchers' "Port actions"; unbound, the launchers pass `--rewind-mb 0` (no history kept); `--rewind-mb N` (64 MB default, 0 = off).  The game's state (RAM, task stacks,
  VRAM, GPU / GTE / SPU / sequencer / CD / BIOS state) is compared each vblank and the changes kept in a ring
  (`runtime/rewind.c`, docs/PORT.md "Rewind").  The user's rule: once rewound, that game cannot earn the speedruns,
  no-hit and similar achievements (record flag kept in the save).  Checked headless i386 (software and OpenGL, 4:3 and
  16:9, across a section change and back into a room load), the arm64 code on the PC and the USA build (i386 and arm64).  Not
  run: Android device, Windows, the remastered music (`--music-pak`) across a song change.
- **Android button mapping screen was empty (bad merge 2026-12-16, in 0.9.12).**  A merge left a doubled
  `else if (screen == PADMAP)` in `LauncherActivity.build()`, so the list of buttons never got its rows; fixed with
  the rewind work (render test `RenderTest.padmap`).
- **For Whom the Bell Tolls and Signs? What Signs? (2026-12-17, the user's ideas): two more achievements.**  The four
  old men's bells rung from the menu (hook in both item use handlers), and the game beaten without ever saving (record
  flag set when the game writes the save).  Icons: the bells' item icons; a scene of a save signpost.  The Leftovers
  plaque now makes Tomba turn his back as at a sign (the game's own turn and reading state).
- **Leftovers (2026-12-17, secret achievement): the "2" plaque of the Dwarf Forest can be read again.**  Up in front of
  it pops the unused big "?" bubble and brings the plaque up close, as in PrePre Vol. 9 (`runtime/leftovers.c`,
  port/fixes.txt hook in `updateStaticDecorModel`; docs/ACHIEVEMENTS.md "The port's own moments").  Its icon is a scene
  of the close-up.  Checked headless (PAL, USA); the unlock in a played game and the device were not.
- **Lava Caves: the winged fork pigs never turned at a wall (port bug, found 2026-12-17).**  `wingedForkPigCheckWall`
  (X003) was linked to a stub returning 0 on PAL (i386 and arm64): its callers `wingedForkPigFlyAcross.c` and
  `wingedForkPigGrabbedB.c` hold a JP-only `static` copy of it, and gen_port took that for a file-local helper, so the
  PAL call was not renamed `X003_...`.  gen_port now looks for file-local helpers in the version's own branches only
  (`strip_versions`).  The stub list has no game function left on PAL.  Checked headless in the purified Lava Caves (PAL
  i386: frames differ from frame 2160 on, the pig turns at the wall).  USA was not affected (its own generator path).
- **Polish: Blackjack is "Korbacz" (the user's reviewers, 2026-12-16).** Was "Kiścień" (name, item lists, description,
  the mirror dialogue "z Hakiem i Korbaczem"); GrappleJack, a blend of the two names, followed: "Hakorbacz" (was
  "Hakiścień"; "o Hakorbaczu", "Oto Hakorbacz!"). Glossary and pl_descriptions.json updated, the three .tpatch rebuilt.
  Checked headless (item list, Mushroom Forest): PAL i386 = wasm2c, Rev 0 and USA i386. Not run on a device.
- **Select menu highlight bar too wide after the Start menu (the user's report on Android, Spanish PAL, 2026-12-16).**
  `port_lx_bar` (port2/runtime/launcher_exit.c) widened every bar to the Start menu's 4th entry (back to the launcher),
  whose span stayed set after that menu closed, so the Select menu's bar ran past its box.  It now counts only while
  the 4-entry list is drawn (`port_lx_dy`).  Checked headless (Start then Select, PAL Spanish, `--launcher-exit`): i386
  and the arm64 code on the PC (same frames).  The USA menu has its own code and never had it.  Not run: a device.
- **Port actions on L2 / R2 (2026-12-17, the user: "dar la opción a todo desde el launcher al mapear botones").**  The
  game never reads L2 / R2; two port actions are bound like the PS1 buttons in both launchers' button mapping:
  `zoom` (a press turns the zoom out on / off; with the launcher's option off, level 4 set up and started off) and
  `turbo` (fast forward while held, 3x).  Defaults: triggers / L2 R2 keys, keyboard A / E, touch L2 / R2.
  docs/PORT.md "Port actions".  Checked headless i386 + arm64 code on the PC (same frames; toggles, turbo pacing),
  xvfb window keyboard test, PC launcher tests.  Not run: Android build / device, real controller triggers, Windows.
  Also proposed, not done: quick save / load and a view / filter cycle as further actions.
- **Zoom out, experimental (the user asked for more picture above, "alejar cámara", 2026-12-16).**  `--zoom-out
  ROWS[:BELOW]`: rows of picture above (below) the frame and the frame wider in proportion, so the screen stays filled
  and the camera looks further away; HUD to the new corners; PC launcher (Picture card) and Android launcher (Image
  page): off / 1..4 = 16..64 rows.  The user chose level 4 for AREA00 and AREA01; the pre-rendered picture rooms
  not drawn yet and the Trick Room keep the plain frame (bars above and below).  The top-down maps (Baccus Village,
  Baccus Lake, Dwarf Village, purified Dwarf Village, Hidden Village) zoom out too since 2026-12-17 (the user: "en
  Ciudad Baco la visión está limitada"; docs/PORT.md "Zoom out", "Top-down maps").  docs/PORT.md "Zoom out".  Off: frames
  byte-identical to before (5 rooms, 4:3 and 16:9).  Checked headless: i386 software and OpenGL (Xvfb window), the
  arm64 code on the PC (same frames).  Not run: a device, Windows, the USA build, camera heights other than the
  rooms' start points.  Study that led to it (portrait / square screens): project files `vertical_extend/`.
  Picture rooms, one by one with the user (docs/PORT.md "Zoom out", "Picture rooms with the rows drawn"): the Iron
  Castle entrance (17:1) and the Clock Tower entrance (16:4) are on (rows above, the sky over the tower's roof for
  the camera's pan, 16 rows drawn under each picture; the user's OK, 2026-12-16).  The Singing Rock beach (6:1: sky, the arch's top,
  sand) and the Clock Tower bell room (16:5: sky, pillars, chain, the bell's body, floor) are on too (the user's
  "todo bien", 2026-12-16).  The Lake beach (9:1) and the Mansion clock room (9:2: vault above, floor and wall feet below; the chandeliers' chains are left ending at their pivots, the user's word) are on too (the user's "todo ok", 2026-12-16), and the Lake beach's left strip now meets the island's picture at 32:9. The Iron Castle side halls (17:3, 17:4: gold ribs continued as their arcs, plain wall over the windows, the user's option B, 2026-12-16) are on. The Iron Castle engine room (17:5), the Witch's hut (18:2) and the two Lake Mansion stairs (9:4, 9:5: wall quilted over and under, stair continued by its steps) are on (the user, 2026-12-16: every finished room goes on, he reviews while playing); the cave with the brick tower (11:2: ceiling rock and floor quilted) and the Mansion treasure hall (9:3: walls, beams and floor by a homothety about the vanishing point, the back wall and the chandelier's rod straight up) the Lumberjack Factory (11:1: sky above, sand below) and the Small Strange Room (2:5: rows above only; the pig and the grey pig figure that waited over the door in those rows are parked higher with the option, the user's word) are on too, and so is Baccus Pier (8:1, 8:3: the canopy quilted above with the sun and its rays; the water below keeps the bar) and Baccus Village's Central Park, the house with the wall (5:1, 5:3: overcast sky, the conifers' tips closed, the roof continued four courses of tiles to a ridge; the bushes below keep the bar) and the Mermaid's rock (6:2: the sky's tone carried on, the cloud the game cuts flat closed; the rocks below keep the bar). Left with bars after trying: the gears rooms (16:3, 16:6) and the Iron Castle main room (17:2) - the picture does not hold what is above them. Not started: 2:1 / 19:1.
  The Singing Rock rooms now have their strips at 32:9 too (they
  were plain blue there).
- **RetroArch shaders (the user, 2026-12-16): `--shader PRESET.glslp`, `--shader-param`, `--shader-preview`.**  Loads
  libretro's GLSL presets (multi-pass, LUTs, parameters, history), docs/PORT.md "RetroArch shaders".  Tested under Xvfb
  with 9 presets on i386, arm64 code and GL ES.  PC launcher: download, curated tiles with previews of the user's own
  game, every preset, parameter sliders (Filters page).  Android launcher (Filters page): download, curated picks,
  every preset by folder, parameter rows (Shaders.java), previews drawn in the launcher on GL ES (libtombishader.so,
  2026-12-17; the still made once by a headless run of the game).  Not run: a device, Windows.
- **Graphics options (the user asked for CRT filters, anti-aliasing and texture filtering, 2026-12-16).**  `--crt
  scanlines|aperture|tv`, `--aa fxaa|ssaa`, `--texture-filter bilinear|3d` (OpenGL only; off = frames identical to
  before), in the PC launcher, the Steam patcher and the Android launcher (which also gets the internal resolution);
  the launchers show them on their own *Filters* page (the user, 2026-12-16).
  The OpenGL renderer now starts on GL ES (Android fell back to software before).  docs/PORT.md "Graphics options".
  Checked under Xvfb: i386 and the arm64 code on the PC, desktop GL and GL ES.  Not run: a device, Windows.  Next
  (asked the same day): RetroArch shader presets downloaded from the launcher, with preview, parameters and a curated
  list.
- **The port's own card after the ending movie's credits (the user asked to be in the credits, 2026-12-16).**  After
  "Developed by: WHOOPEE CAMP Co., Ltd." the port shows one more card, "Decompilation & PC / Android port" /
  "Alberto F. Senovilla", in the same layout and lettering size as that card (Comic Neue Bold, measured per disc),
  5.3 s with fades, then the game goes on; not shown when the movie is skipped; no movie file touched (docs/PORT.md
  "End credits card").  Also fixed in `port2/wasm/apply_aliases.py`: symbol renames no longer rewrite bytes inside
  string constants (the embedded font's "@h" became "@SfxPlay2" and the arm64 build failed).  Checked headless with
  `--movie 1200:20`: PAL and USA, i386 and the arm64 code on the PC (same frames), 16:9, GL at 4x.  Not run: a
  device, the ending reached by playing (only through `--movie`), the FR/DE/IT/NL and Rev 0 discs.
- **Points star centred on the number (2026-12-15, the user: "the number is not centred").**  The yellow star behind
  the points (500 for an apple, ...) is a 40-texel texture whose art covers texels 0..34 only, so in the original game
  the number sits ~2 px right of the star (6 px of star on the left, 2 on the right for 500).  `port/fixes.txt`
  (`drawObjectMultiPartSprite3D`, the only drawer of that star) moves the star right by 1/16 of its quad width, the
  grow animation included.  Checked headless on PAL (AREA00, a temporary trigger of `awardAPByArea`, not committed)
  with 500 / 5000 / 50000: 4 / 3 / 6 px of star on each side; i386 and the arm64 code on the PC give the same frames;
  USA (i386 and arm64 code) the same.  Not run: the GL renderer, a device.
- **Stonetown / Iron Castle / Y Crossing sides at 32:9 (the user approved them, 2026-12-15).**  Clock Tower
  entrance (16:4): trees of several shapes instead of sky; bell room (16:5): a drawn landscape instead of the
  repeated quilting; Iron Castle left / right / engine rooms (17:3, 17:4, 17:5) and the gears rooms (16:3, 16:6):
  walls no longer blocky where the strip magnifies the picture; Y Crossing (18:1): each wall turns at its near end
  and runs along the path to the frame's edge in its own wall's texture, and the new floor's light varies.  Also the
  Hidden Village's right join at 32:9 (a vertical tone step) is fixed.  Checked headless on PAL, i386 and the arm64
  code on the PC, same frames at 4:3 / 16:9 / 21:9 / 32:9.  Not run: the USA build, the GL renderer, a device; the
  Clock Tower entrance at other camera heights was not looked at.  docs/PORT.md has the method per room.  Still
  open from the same sheet: Iron Castle entrance (17:1), main room (17:2), Witch's Hut (18:2) were not commented.
- **Clock Tower entrance (16:4) and Iron Castle engine room (17:5) at wide ratios, second pass (the user: "no
  worse than what was there, ok to both", 2026-12-15).**  Entrance: the strips' trees stand on the ground, trunk
  and foot are one piece as on the picture's trees and every base differs a little; the shadow by the left join
  ends as a point.  Engine room: the side walls are drawn at the strip's resolution (no magnified, repeated
  blocks, no smeared bolts).  `WS_GEN_VERSION` 9; docs/PORT.md.  Checked headless on PAL, i386 = arm64 code on the
  PC at the four ratios, 4:3 unchanged.  Not run: USA, GL, a device; other camera heights of the entrance.
- **Gears rooms (16:3, 16:6) at 32:9: the wheels' new parts (the user accepted them, 2026-12-15).**  The right
  wheel has its next tooth and spoke; the left wheel's new teeth are shaped as the picture's (their side face by a
  fixed depth offset: turned with the tooth it showed as an odd shadow on the third tooth); the rim's dark underline
  is eased (dashes on the inner edge); the rim's shadow on the top of the left wheel's spokes is a band along the rim
  as in the picture (it ended in a vertical cut at the join).  Checked headless on PAL, i386 and the arm64 code on
  the PC, same frames at 4:3 / 16:9 / 21:9 / 32:9 in both rooms.  Not run: USA, GL, a device.  Not fixed: the
  original's doubled dark sliver on the right wheel's cut tooth (docs/PORT.md).
- **Iron Castle main room (17:2) at wide ratios: sharper end walls (the user accepted them for now, 2026-12-15:
  "can still be polished").**  Sharper read along the wall, no CLUT rounding, level edges drawn as lines
  (`ws_backdrop_ironmain.inc`, `WS_GEN_VERSION` 4; docs/PORT.md).  Checked headless on PAL, i386 = arm64 code on the
  PC at the four ratios.  Not run: USA, GL, a device.  Iron Castle entrance (17:1): see the next item.
- **Iron Castle entrance (17:1) at wide ratios: copper ribs beside the castle instead of the plain dome (the user
  approved them, 2026-12-15).**  `ic_ribs` in `ws_backdrop_castle.inc`, `WS_GEN_VERSION` 10; docs/PORT.md.  Checked
  headless on PAL, i386 = arm64 code on the PC at the four ratios (4:3 unchanged, 16:9 changes).  Not run: USA, GL, a
  device.  The user wants the flat field left as it is (a sketch with far mountains was rejected).  Same day, closed
  by the user: chains with sag and a clean cut-out, the left chain's shadow on the picture's line, the castle's cloud
  closed at both joins, and the release's soft clouds kept after five other styles were rejected (`WS_GEN_VERSION` 20;
  docs/PORT.md).  Same checks, same builds not run.
- **Witch's Hut (18:2) at 16:9 / 21:9 / 32:9: the hut goes on behind the rafters (the user approved the drawing,
  2026-12-15).**  Shelves with the picture's own things, baskets, a clay chimney with a ledge on the right
  (`ws_backdrop_kitchen_tab.inc`: picture coordinates and tones, no pixels; `kt_fix` redraws 399 texels of the
  picture's top-right corner while the strips are shown; `WS_GEN_VERSION` 3).  Checked headless on PAL, i386 and
  the arm64 code on the PC, same frames at 4:3 / 16:9 / 21:9 / 32:9, also from the strip cache; 4:3 unchanged.  Not
  run: USA (another picture hash would keep the old strips), GL, a device.  The sketches and the scripts that
  composed and encoded the drawing are in the project files (widescreen_32x9/civilization/room11_proto/), not in
  the repository.
- **Dwarf Village top-down map, right side: the balloons in front of the fence (2026-12-24, the user's screenshot).**
  The last post of the right fence (drawn for the wide margin) covered two blue balloons; now they stand in front of
  it.  The balloons the right edge cuts (blue by the post, white at the bottom) had a 4-row step on screen, because the
  game draws them again as cut-outs moved (2, -4): the margin now follows the cut-outs.  Only the right margin from
  picture row 363 down changed.  Checked headless on PAL at 21:9 and 32:9 with the launchers' zoom arguments, i386 and the
  arm64 code on the PC (same frames); 4:3 unchanged.  Not run: USA, GL, a device.
  With Tombi pushed into the corner by that fence, three pixels of his shadow showed on the blue balloon (the cut-out ends
  at the picture's edge): the shadow now ends there too (`port_ws_shadow_end`, hook in drawObject; this room only).
- **Purified Dwarf Village top-down map at 21:9 / 32:9 (the user approved the drawing, 2026-12-15).**
  `ws_topdown_dwarf_purified.inc` (212 columns per side, fourth table of `TGL_TABS`, picked by the picture's hash:
  same size as the autumn picture): cherry crowns closing the clearing; the picture's two stretched leftmost
  columns are redrawn (`ins`, also written into the picture in RAM).  Checked headless on PAL through the debug
  select (13:0), i386 and the arm64 code on the PC, same frames at 4:3 / 16:9 / 21:9 / 32:9; margins equal the
  drawing; the other three tables unchanged at 32:9.  Not run: the USA build, the GL renderer, a device, and a
  real save with the village purified (the debug select shows two blue balloons of the autumn village at the
  bottom, cut at the picture's edge: believed to come from the select's story state, not verified).  Scripts:
  project files `widescreen_32x9/dwarf_village_purified/proto/`.
- **Dwarf Village top-down map at 21:9 / 32:9 (first version, 2026-12-15; the user: "not right yet, we will come
  back to it, leave it on main for now").**  `ws_topdown_dwarf.inc` (212 columns per side, third table of `TGL_TABS`,
  words `len << 19 | sy << 9 | sx`): a wall of balloon trees, the cut balloons finished as spheres, the right fence
  ended at a post.  Checked headless on PAL, i386 and the arm64 code on the PC, at 4:3 / 16:9 / 21:9 / 32:9; the
  margins equal the drawing (5-bit colour).  Not run: the USA build, the GL renderer, a device.  **Open:** the user
  is not satisfied with the joins yet (top-left balloons, bottom-right white balloon).  Scripts and the drawing:
  project files `widescreen_32x9/dwarf_village/proto/`.
- **Hidden Village top-down map at 32:9 (the user chose the drawing, 2026-12-14; for the next release).**  Frames
  wider than 21:9 (more than the 90 generated columns) now take 236 drawn columns per side from
  `port2/runtime/ws_topdown_village.inc` (coordinate runs, no pixels; `TGL_TABS` in `ws_topdown_gen.inc`); 16:9 and
  21:9 keep the generated margins (asked the user whether the drawing should replace them: open).  Checked headless,
  software renderer, PAL: i386 = arm64 code pixel for pixel at 4:3, 16:9, 21:9, 32:9; 32:9 margins equal the chosen
  drawing; the Baccus Lake frames unchanged.  USA, OpenGL and a device not run.  Drawing scripts: project files
  `widescreen_32x9/hidden_village_v5/proto/` (`quilt.py`, `enc.py`).
  Website: both maps added to the ultrawide slider (`uw-lake`, `uw-hidden` in tools/site_shots.py; published by
  copying only the two pages and pictures into gh-pages, because the Android launcher pictures were not rebuilt).

- **Baccus Lake top-down map at 21:9 / 32:9 (the user approved the drawing, 2026-12-14; for the next release).**
  The lake map (AREA08 s0 / s2) had black bands beside it on frames wider than 16:9; it now gets up to 160 drawn
  columns per side (water, the three cut trees completed, their reflections).  `port2/runtime/ws_topdown_lake.inc`
  (run table of map coordinates, no pixels) + `tgl_extend` in `ws_topdown_gen.inc` (`TG_TABLE`); docs/PORT.md
  "Top-down map margins".  Checked headless, software renderer, PAL: i386 and arm64 code (same pixels) at 4:3, 16:9
  (no margin code runs), 21:9 and 32:9; the 32:9 margins equal the approved drawing pixel for pixel.  The USA picture
  is byte-identical (checked on the disc), the USA build was not run; OpenGL and a device not run.  The drawing
  scripts are in the project files (`widescreen_32x9/v5/proto/`), not in the repository.  Next: the Hidden Village
  (AREA19 s2) needs ~145 columns per side at 32:9 (its quilted margins stop at 90).

- **Widescreen view limits (the user, 2026-12-14; 32:9 monitor tester).**  In rooms whose drawing ends short of a
  very wide frame, the view camera stops so the wide frame's edge is where the 16:9 frame's edge was at the room's
  limit (4:3 where the 16:9 strip is not all drawn: the user's rule); Tomba walks as far as before.  `VIEW` in
  `port2/runtime/ws_exits.c` + `port_ws_view_clamp` at the end of `updateCameraScroll` (port/fixes.txt); docs/PORT.md
  "Widescreen view limits".  Rooms (only on frames wider than what the room draws, so 16:9 is untouched): Village
  left (> 21:9), Forest hut entrance right, Forest of 100 Flowers right, Charity Square right (4:3 edge), Stormy
  Mountain left, Lava Caves left (also 21:9), Phoenix Nest right, Trick Village both states right (4:3 edge, also
  21:9).  Checked headless i386 + arm64 (same pixels), USA Lava Caves / Village.  Open: many more rooms (the 32:9
  survey list in project memory); the Forest hut entrance needs extra leaves drawn on the right (blue sky shows at
  16:9 too, the user 2026-12-14); 3D-camera rooms (Village paths, Pig Island, the Mermaid race), Evil Pig rooms,
  the 16-column strips and Masakari River are not fixed by this.

- **Internal resolution 6x and 8x (the user, 2026-12-12; for the next release).** `--internal-res` now takes 1..8
  (gpu_backend.h `PORT_MAX_INTERNAL_RES`); the PC launcher's Graphics tab and the Steam patcher offer 1, 2, 3, 4, 6, 8
  (6x = 1440 lines for 1440p, 8x = 1920 for 4K; the patcher's default stays 4x), the Steam hook passes them on.  The
  Android launcher has no internal resolution choice (unchanged).  At start the GL backend allocates the staging
  buffers and, above 4x, probes the VRAM + wide targets together; out of memory drops 8 -> 6 -> 4 (log
  `[gpu] OpenGL: out of memory, internal resolution 6x`), and a `--fps` copy that does not fit turns the in-between
  frames off instead of drawing from an empty target.  Fixed on the way: the `hd_*.png` dump buffers and the wide
  plane's clearing row were sized for 4x at most.  Checked headless with OpenGL (llvmpipe, AREA00 16:9, frames
  1200/2400): i386 1x / 6x / 8x and wasm2c 1x / 4x / 6x / 8x, wasm2c = i386 pixel for pixel (1x readback and hd
  dumps); 8x with `--fps 100` presents; the 8x -> 6x drop under `ulimit -v`.  1x identical to before.  The Steam hook
  (mingw) was not built here.  Not run on a real GPU or device.
- **Keyboard button icons (the user, 2026-12-12; for the next release).** Playing with the keyboard, the icons showed
  the PlayStation shapes or the controller's letters, not the keys. New style `--prompts keyboard`: every button icon
  (hints, options, config, save / load, title) is a key cap with the key bound to that button (X D Z S by default,
  the layout's own letters, arrows / Return / Space / Shift as symbols). Auto on the PC now picks it with no
  controller and switches between keyboard and controller by whichever was pressed last. PC launcher and Steam
  patcher offer it. docs/PORT.md "Keyboard". Also fixed on the way: `port2/wasm/build.py` did not rebuild a file when
  a header next to it changed (gpu.c kept the old `PORT_CLUT_ROWS`, the keys came out in the wrong colours). Checked
  headless: PAL i386 = wasm2c, USA i386 = wasm2c. Not checked: a real controller switching, the GL renderer, a device.
  2026-12-13 second round with the user (docs/PORT.md "Keyboard keys, second round"): keys in the game's disc style
  at 13 px, wide keys with the whole name (ENTER, CTRL, SPACE...), "button" -> "key" in English / Spanish,
  "block" -> "save" on the memory card screens, Caps Lock not bindable, Start fixed on Return. 2026-12-13 later: the other PAL
  languages (FR, DE, IT, NL, PT, SV, DA) done too (key names, title / options / memory card words, dialogue rules in
  `kb_text.c`; docs/PORT.md), and the testing languages Polish / Armenian (PAL and USA; on USA with the PAL line spacing,
  Armenian keys 1 px higher). Checked headless PAL / USA i386 + wasm2c; not checked on a device.

- **Polish item pop-up "Zdobyto <item>!" (the user's reviewers, 2026-12-12; for the next release).** The reviewers
  wanted the verb first, capitalised, and the "!" after the name. Port: an item popup whose "obtained" text (dialogue
  2 of the MFNT bank) has a line break with glyphs after it is split there, the first part drawn before the item name
  and the rest after it (`port_popup_split` / `port_popup_part`, port2/runtime/msg_fixes.c; hooks under PORT2 in
  src/printInfoMessage.c, src/printInfoMessage_scus94236.c and src/drawInfoMessageText.c). No disc bank has such a
  dialogue 2 (checked over every MFNT of PAL Rev 1 and Rev 0), the improved Spanish ends its verb at the break, so
  only a text patch that asks for it changes. Polish dialogue 2 is now "Zdobyto {NL}!"; check_text_patch accepts the
  break there. Checked headless (Mushroom Forest, Blue Powder): PAL i386 = wasm2c frame for frame, Rev 0 i386, USA
  i386 = wasm2c; English USA, Italian and the improved Spanish popups unchanged. Not run on a device.
- **Polish wording from the user's reviewers (2026-12-11; for the next release).** Item pop-up "... zdobyto!" (small
  z, was "Zdobyto!"), "Used the" prefix "Użyto ..." (was "W użyciu ..."), options text speed "SZYBKI" (was "SZYBKO";
  "WOLNO" unchanged), the pause menu's quit entry "Koniec gry" / "Koniec gry?" (was "Zamknij grę"; the reviewers'
  "End game", the USA build's English word for that entry). The Polish pause strip gained "K" and "o" (31 of 32
  cells: appended, the old codes unchanged), so the `.tbtr` of PAL, Rev 0 and USA were rebuilt with the `.tpatch`.
  Glossary updated. Also fixed, seen on the way: on the USA disc the testing languages' pause questions had no "?"
  ("Wyjdź z gry", "Zamknij grę"): `tools/gfx_preview/usa_tbtx.py` took it from the sub-screens' list font, which has
  none; it now copies the English strip's own "?" (UV table of SCUS_942.36); `pl_test_usa.tbtr` and `hy_test_usa.tbtr`
  rebuilt (Armenian: only that cell changed). Checked headless (Mushroom Forest, AREA09 s6: Blue Powder pop-up, used from the item screen;
  pause with `--launcher-exit`; title -> options): PAL i386 = wasm2c frame for frame; Rev 0 and USA i386. Not run on a
  device.
- **Steam overlay over the port (the user, 2026-12-11).** Only Discord's overlay showed on Steam, so unlocked
  achievements had no pop-up: Steam's overlay was in the hidden 64-bit Tomba.exe, not in the 32-bit port. The hook
  passes Steam's 32-bit `GameOverlayRenderer.dll` (`TOMBI_STEAM_OVERLAY`) and the Windows port loads it at start
  (docs/STEAM.md section 7 "Steam overlay"). Confirmed by the user on real Steam (Shift+Tab). Pop-ups still missing
  (set from the hidden Tomba.exe), so since 2026-12-12 the port sets the achievements itself through Steam's 32-bit
  steamclient.dll (runtime/steam_win32.c, "Achievement pop-ups"). Steam still showed no pop-up (it draws it only in
  Tomba.exe's hidden window), so since 2026-12-13 the port draws its own (runtime/ach_toast.c, docs/STEAM.md "The
  port's own pop-up"): Steam's name, icon and language, Steam's sound, patcher option on by default. Tested: i386
  soft + GL windows (xvfb), wasm2c GL, Wine stand-ins; not yet on real Steam.
- **Limited Run's HD movies (the user, 2026-12-11).** `--lrg-videos <Steam game>\assets\videos` shows Tomba!
  Special Edition's 1080p movies in place of the disc's picture (libtheora; the game keeps the disc's stream, timing
  and sound), black bands above and below, and "Kuma Pigs" drawn again as "Koma Pigs" at run time in the English
  100 year old man movie. Steam hook: always; PC launcher: quick option when a Steam install is found. docs/PORT.md
  "Limited Run's HD movies". Tested: i386 GL window (xvfb), English 100 year old man movie. Not tested: the other
  movies in the game, Windows, real Steam, Android (no Steam files there; the flag works, no launcher option).
- **Movie subtitles (the user, 2026-12-11).** `--subtitles` draws subtitles over the 100 year old man's movie (the
  only spoken one) in Limited Run's font, Luckiest Guy (embedded, Apache 2.0), cues written from each PAL language's
  voice track and USA (English cues), with the game's names (Koma Pigs: Limited Run's burnt-in English says "Kuma").
  docs/PORT.md "Movie subtitles". Options: PC launcher quick option and Android toggle (off by default), Steam patcher
  checkbox (on by default, ini `subtitles=`). Tested: i386 soft + GL windows (xvfb) PAL English, wasm2c headless.
  Not tested: Windows, Android device, real Steam, other languages on a real run (rendered in a harness only).
- **Remastered music from Steam (the user, 2026-12-10).** `--music-pak <Steam game>\assets\ost.pak` plays Limited
  Run's remastered songs in place of the game's 36 music sequences (`port2/shims/sound_remaster.inc`, table by
  `tools/remaster_music.py`; docs/PORT.md "Remastered music", docs/STEAM.md section 7). On Steam it follows Limited Run's own
  music switch (Options menu; the hook reads it live from Tomba.exe, else carbon.cfg's currentOSTOverride: the
  user's choice, not a patcher checkbox); the PC launcher has a quick option (off by default, shown when a Steam
  install is found). The game picks the songs, so the purified mansion's 1000 year old man room
  no longer keeps its song after leaving it (Limited Run's emulator does, Steam forum). Checked headless: PAL i386 and
  wasm2c (identical audio dumps, new game 12000 frames, 12 areas from the debug select, the room exit), USA and Rev 0
  i386 (the room exit); test_hook.sh in Wine; launcher tests. Not heard by a person yet; not on Windows with real
  Steam. Open: Android (no option yet), Limited Run's own music switch (its options file not read), the movies'
  remastered music (LRG's `assets/videos/new_*.ogv`, Theora/Vorbis).

- **Steam forum review; the port's saves in Steam Cloud (the user, 2026-12-10).** Every thread of the Steam
  discussions of Tomba! Special Edition was read and each report checked against the port (list: the user's doc
  "Tomba! Special Edition: Steam discussion bugs vs the port"). Most are Limited Run's emulator or its remastered
  audio / videos, which the patched game does not run. Fixed: the patcher's port kept its memory card in the game
  folder, outside Steam Cloud and lost on uninstall; the hook now passes `--save-dir <Saved Games>\Limited Run
  Games\Tomba\TombiPort\{usa,rev0}` (the folder Steam Cloud syncs for app 2851150) and the new port option
  `--cache-dir TombiPort\saves\{usa,rev0}` for the widescreen cache (27 files per disc would pass Steam Cloud's
  50-file limit); old cards are moved once (docs/STEAM.md section 7). Checked: test_hook.sh in Wine (arguments, the
  move), `--cache-dir` headless on i386 and wasm2c (PAL). Not run on Windows with real Steam. The user's Steam guides
  still say `TombiPort\saves` (texts in project files `steam_guide/`).
  Then fixed from the same review (all versions unless said; the user's rule: what is wrong is fixed, retail or not):
  - English "What? Your heading back home already?" (AREA00 / AREA13 MFNT001B #109; PAL Rev 1, Rev 0 and the USA
    bank inside D303.GAM have the same words) -> "You're heading", box 152 -> 168: `port2/runtime/msg_fixes.c`, hooked
    in `openMessageBox` (`port/fixes.txt`), swaps the box's word pointer when the whole stream matches.
  - Italian / French item pop-up: the "obtained" word was feminine for every item (" Presa", " Reçue!"); the pop-up
    now puts a neutral verb first, "Ottieni <item>" / "Tu obtiens <item>" ("Obtiens" when the line would not fit,
    the name alone when even that does not), letters found in the bank by the sha1 of their 8-px glyphs
    (`msg_fixes.c`, `src/printInfoMessage.c`, `src/drawInfoMessageText.c` PORT2 blocks). Also for every language: a
    {NL} inside an item name is drawn as a space ("dai10.000" -> "dai 10.000"), and a verb-first text patch whose
    verb + name would pass the 320-pixel screen shows the name alone (es_mejorada "Carta del Anciano de 10.000 años").
  - Wobbly Wharf barrel (AREA01 s2, event 0xB4, the 130-event achievement; the user's decision 2026-12-10: it comes
    back, always): breaking it sets area bit 6 of AREA01, which `spawnSectionObjectsAlt` tests; `testAreaFlagBit`
    now reads that bit as clear while GCD.bceb0 is 0 (the barrel has not rolled into the water), so the room has it
    again on the next visit, old saves included (`port/fixes.txt`).
  - Rev 0 Portuguese Haunted Mansion text (docs/REV0_DIFF.md): `port2/runtime/rev0_text.c` rebuilds AREA04/AREA12
    MFNT040P.WFM at start (message 41 split without the translator note, the bell's name) and serves it in the file's
    own sectors (`port_tpatch_add`), unless a text patch already provides the file.
  Checked headless: PAL i386 (renders of the four pop-up cases, the English box with injected words, barrel spawn
  with bit 6 set, with and without the rule), Rev 0 i386 (pop-ups IT / FR / PT, the Portuguese file rebuilt, barrel),
  USA i386 (pop-up unchanged; the USA bank has the same English words); wasm2c PAL, Rev 0 and USA: the same pop-ups
  as i386, the Portuguese file rebuilt, the barrel spawned with bit 6 set (RAM equal but for the flag), a 6000-frame
  new game. Not run on a device.
- **Title menu text centred in every language (the user, 2026-12-10, after 0.9.7).** The carousel word (NEW GAME / LOAD GAME / OPTIONS) sat off centre in 7 of the 9 PAL languages (the retail lists place words by leading spaces) and the arrows covered letters: `port_title_relayout` (`port2/runtime/main.c`) moves each word by whole cells so it rests in the middle of the flat front window (half cell: `port_title_dx`), arrows 8 px from the word's own span, a neighbour's flat tail or side glyph under an arrow is not drawn while the carousel rests; the rotation is unchanged in shape. The PRESS (START) line is centred on its width (FR / IT ran off the right edge). Also fixed: on **Rev 0** the carousel showed no word at all in French, German, Italian, Portuguese, Swedish and Danish (`port_lang_item(TITLE_MENU_GLYPHS)` was 6 bytes early; the list is now `TITLE_STRINGS[2]`), which also affected the Steam patcher's Rev 0 play. Checked headless: PAL 9 languages i386 = wasm2c, Rev 0 9 languages = PAL rows (i386; wasm2c FR/IT/PT), USA i386 = wasm2c, `--launcher-exit --title-debug`, es_mejorada, pl_test. Not run on a device. Japanese title (own code) not touched.
- **Other menus checked for off-centre text (the user, 2026-12-10).** Rendered in the 9 PAL languages: options, screen adjust, controls, memory card (load), pause, Select menu, item sub-screen. Off centre: only the options and screen adjust titles (left at the English x: OPTIONEN, ALTERNATIV, INDSTILLING, BILDSCHIRMANPASSUNG...); they are now centred on their width in every language (the `--lang 5` rule of `optionsDrawLabel`, now for all). Then fixed too (the user: what looks wrong is fixed, retail or not): the options green box fits its word (`port_opt_box`), the memory card LOAD / SAVE plate stays 8 px from the left edge (CARREGAR), the screen adjust rows have their colons in one column clear of the numbers (`port_adj_layout`), and the stray '|' of the Dutch memory card message 14 ("Geen opgeslagen |Tombi") is not drawn. Checked headless: PAL i386 = wasm2c, Rev 0 i386 = wasm2c = PAL, USA i386 = wasm2c.
- **Polish: the item pop-up says "Zdobyto!" (the user's Polish reviewers, 2026-12-10; for the next release).** "Acquired!" was "Zdobycz!" ("loot"); now "Zdobyto!" in all 22 copies (`patches/pl_test.tombipatch.json`, glossary), capital kept as before (the user: leave it). The PAL, Rev 0 and USA `.tpatch` rebuilt (the `.tbtr` do not depend on it). "Blackjack" was already "Kiścień" everywhere (name, list, description, the mirror dialogue): no change. Checked headless, Mushroom Forest (AREA09 s6, the "Blue Powder" pop-up): PAL i386 and wasm2c identical, Rev 0 i386, USA i386. Then fixed (the user: "it should always fit the text"): on the USA disc the pop-up box kept the width of the English names (a table of the executable), so the Polish "...Zdobyto!" spilled out of it. The USA build now fits the box to the laid-out glyphs like PAL's `port_fit_box` (`port/fixes.txt`, `@version usa`): widen always, shrink only with `--gfx-loc`. Checked headless, same room: USA i386 and wasm2c identical (Polish fits, Armenian fits, English frame unchanged). Not run on a device.
- **What changed between PAL Rev 0 and Rev 1 (the user's question, 2026-12-09).** docs/REV0_DIFF.md,
  `tools/rev0_diff.py`. Code: 22 functions gained `GetGraphType()` checks (no effect on retail consoles), 13 libpad
  functions are another library build, the memory card list shows 00..14 like the save names, Dutch MAIN4 got its own
  item pop-up width. Text: Portuguese Haunted Mansion messages were off by one from one item on in Rev 0 (a translator
  note joined two messages), Italian / Dutch / Danish / Swedish / English wording and box fixes. Nothing in gameplay.
- **PAL Rev 0 as a version target (the user's request, 2026-12-09: the Steam "Tomba! Special Edition" European image
  `t_data_e.car` is SCES-01330 Rev 0; "it has to work 1:1 with v1").** docs/REV0.md. All 26 programs link
  byte-identical (99.60 % of code in C). The port (`-DPORT_VERSION=rev0`, `build/port2-sces01331r0`, wasm2c
  `--version sces01331r0`) has every PAL feature: languages, improved Spanish and testing languages (through
  `patches/NAME_rev0.tpatch/.tbtr`, picked automatically), widescreen, panel, launcher exit, 60 Hz, NTSC picture,
  debug menu, achievements, cut content and the rebuilt towns; PC headless frame dumps equal PAL Rev 1's (docs/REV0.md
  "State" lists what was compared). PC launcher and Android list Rev 0 as its own game ("SCES-01330 Rev 0",
  `tombi-pc-rev0`, `libtombi_rev0.so`, `saves_rev0`); CI builds them when the `GAME_FILES_URL_REV0` secret exists.
  Steam USA image: runs on the USA build as is (docs/USA.md "Steam"). The Mansion slab that was missing on Rev 0 (and
  USA) was a gen_port argument-forwarding bug, fixed (docs/REV0.md "State"). Not run on a device. The `_rev0` patches must
  be rebuilt when a patch JSON changes.
- **Android: on-screen touch controls (the user's request, 2026-12-09).** `port2/android/.../TouchPad.java`, Java only
  (no native change): docs/PORT.md "Touch controls". Checked: compiles against SDL 2.30.11's Java, Robolectric renders
  at 2400x1080 and 1920x1080 over a real game frame, with fingers sent through onTouchEvent (held bits 0xc830 as
  expected). Not run on a device. The user chose style 0 (grey discs, PlayStation symbol colours, cross d-pad) on
  2026-12-09; the other three stay in the code for renders only (no launcher row).
  Then (the user): d-pad and face buttons raised to 56 % of the height, Select / Start under their shoulder pairs on the
  bottom edge, the other buttons of a kind fade while one is held, size option and a drag editor in the launcher.
- **Achievements screen (the user's request, 2026-12-17).** The Select menu gets a 5th entry under Map ("Logros",
  "Achievements"... in every language) when the achievements are on; it opens a screen in the sub-screen's look with
  every achievement (icon, official name, state or count), the selected one's official description, its event and a
  progress bar (`runtime/ach_menu.c`; docs/ACHIEVEMENTS.md "The achievements screen"). Checked headless with window
  dumps on i386 (nine languages, 4:3 / 16:9 / 32:9, soft and GL) and wasm2c (soft and GL); not on a device.
  Redesigned the same day (the user: "looks cheap"): a trophy case of picture tiles (gold frame / grey with a padlock,
  small progress bars), a plaque with the big picture, rays, name, description and bar, a gauge of the whole, and
  animations (pop-in, gliding pulsing cursor, glints, bounce, bar fill). `--am-test` / `--am-dump` for headless
  checks; i386 and wasm2c frames identical (PAL and USA); not run on a device.
- **Achievement icons (the user's request, 2026-12-17).** Each achievement has its own picture recreating Steam's
  icon, built at run time from the disc (sprites by file / offset table, `runtime/ach_icons.c`,
  `tools/ach_icon_table.py`), on a pink background with the disc's title logo; the platinum in silver. Under Steam,
  Steam's own icons. The scene icons are made by the game itself (`runtime/ach_scenes.c`, `--ach-scenes-make`, run
  in the background on the PC and by the Android launcher): 9 of 11 done; open: seven dwarves (6) and green thumb
  (19). The port's own: #33 "Tomba Club" (Y Crossing, Tomba dabbing), and the user's ideas #34-49 (2026-12-17):
  speedruns (< 3 h, < 2 h, secret < 1 h 15; names not confirmed), Running on Fumes, Ten-Second Bacon (one per pig),
  Can't Touch This, When Pigs Fly, By the Numbers, Overflowing (no Sacred Fish), their icons made only of the disc's
  graphics; what happened is kept in the save's unused tail (`runtime/ach_record.inc`, docs/ACHIEVEMENTS.md "The
  port's own moments"). The Sacred Fish no longer unlocks the exp / animal dash ones. Checked by pokes headless and
  a record loaded from a card; not played through (race, bites, a Bacon fight, a game save), not on a device.
  The platinum is "Ore! Tomba!" (renamed by the user, 2026-12-18; the Game Over count is kept, unused).
  docs/ACHIEVEMENTS.md "The icons".
- **16 px comma (2026-12-17, the user's rule: fix what looks wrong).** The disc's comma read as a full stop; redrawn
  with a tail in the message boxes, the panel and the achievements screen (docs/PORT.md "The 16 px comma").
- **Achievements on Android (the user's request, 2026-12-16).** Android launcher switch "Achievements" (Play page,
  on by default, 11 UI languages); without Steam every unlock shows the port's own pop-up with Limited Run's official
  Steam name in the game's language and the event icon from the disc (`runtime/ach_names.inc`, `achievements.c`;
  docs/ACHIEVEMENTS.md "The pop-up without Steam"). The wasm2c build draws it in software too. Checked on PC headless
  (i386 GL, wasm2c soft + GL, seven languages); not on a device, not USA. The list inside the game: the Select menu's
  5th entry (2026-12-17, below). Since
  2026-12-16 (the user's wish) they belong to the save being played without Steam: nothing on disk, a loaded save's
  ones are taken quietly, a new game earns them again (checked headless i386 + wasm2c). Sound (2026-12-16, the user's pick): a "tun-cu-TAN" made at run time from the ending
  theme's bank on the disc (`runtime/ach_sound.inc`), heard in the i386 and wasm2c audio dumps; not on a device.
- **Achievements (the user's request, 2026-12-05): engine in, nothing shown yet.** Based on the 32 trophies of
  Tomba! Special Edition; `docs/ACHIEVEMENTS.md` has each condition, its source and confidence, the check against the
  user's save, what is implemented and what was decided. `port2/runtime/achievements.c` detects them (off on JP);
  only under Steam does it write `achievements.txt` next to the memory cards. Master has them off unless `--achievements`
  (the Android launcher passes it by default since 2026-12-16, when the user asked for them on Android; the old
  branch `dev`, which differed only in that default, is not used any more). Checked headless on the
  i386 and wasm2c builds (PAL); not on USA, not on a device. The list in the game: the Select menu's 5th entry
  (2026-12-17, above; it replaced the 2026-12-05 plan of a leaf in the Events screen).
- **Polish: the dubbed intro movie (the user's request, 2026-12-04).** New `--movie-audio NAME=FILE.wav`
  (`port2/shims/psyq.c`, `port_sound_xa_pcm` in `sound.c`; docs/PORT.md "Testing languages"): a movie plays a WAV
  (16-bit PCM or IMA ADPCM) in place of its XA audio, sector for sector, so the picture and the game's CD volume are
  as before. `patches/pl_intro.wav` (named `pl_test.intro.wav` until 2026-12-15: the user wants no "test" in it) is the user's Polish dub of the old man's intro (`100_B.STR`, made with
  ElevenLabs from the English track; voice over the movie's music, IMA ADPCM 37800 Hz stereo, 1.2 MB). It is the one
  audio file in the repository: the user decided to ship it with the background music (2026-12-04) instead of a
  voice-only file. Both launchers pass it with the Polish testing language (PC `test_lang_intro`, Android
  `introArgs`); the exe and APK workflows bundle it. Since 2026-12-15 also on USA (`100US=`) and PAL Rev 0 (`100_B=`):
  the English audio of `100_B.STR` (Rev 1), Rev 0's `100_B.STR` and USA's `100US.STR` is the same samples (correlation
  1.0, no offset, 31.2 s; Rev 0's `100_B.STR` and USA's `100US.STR` even have the same file data), so the one WAV fits. Checked on PC only, headless (i386 and the
  wasm2c build): the dumped audio matches the file over the whole movie, no underrun, nothing else changes. Not
  listened to by Claude (no ears) and not run on a device.
  2026-12-15: the user found the voice hard to hear over the music (ElevenLabs' mix had the music about 2 dB under
  the voice; the English original has it about 5 dB under). Both dubs, Polish and the new Armenian one
  (`patches/hy_intro.wav`, the user's ElevenLabs export), were remixed outside the repo: voice and music split with
  Demucs (htdemucs_ft, two stems), music 9 dB under the voice and ducked 5 dB more while the voice speaks, loudness
  matched to the English track, limiter at -0.4 dBFS; the user listened and approved both. The scripts and the MP4
  previews are in the project files (dubbing/), not in the repo. The exe workflow lists each WAV (`--add-data`, two
  lines): add a new language's file there.
  Measured while looking for a voice-free music bed (not used): the eight non-English tracks of `100_?.STR` carry the
  same music at fixed offsets from one another (D 0, F -15, G +3, H -6, I -9, P -15, S +809, W +6 samples at 37800 Hz)
  and the English one drifts against them by about 1.15 samples per second.
- **Website: "Before and after" page (the user's request, 2026-12-01; replaces `graphics.html`).**
  `improvements.html`, both languages: four pre-rendered rooms at 16:9 with `--ws-backdrop off` and with the
  generated strips (Dwarf Village in blossom, Baccus Pier, the treasure hall, Small Strange Room); the item message's
  word order ("Campana centenaria Ganada" -> "Obtienes Campana centenaria", the patch's `verbFirst`; Spanish only for
  now, the user: the other languages will follow); then the Spanish graphics. The item message is shot by giving
  item 5 through the debug menu; new `PORT_DEBUG_QUIET` (runtime/debugmenu.c) hides the menu's status line for such
  captures (no effect without the variable; i386 rebuilt, the wasm2c build not rebuilt).
- **Website: "Two screens" page in the menu (the user's request, 2026-12-01).** `second-screen.html`, both
  languages: the game frame over the panel as on a dual-screen handheld, what the panel does (events, event page,
  track / hide, items, status, finger scrolling), how to turn it on (Android first, 3DS, the PC switch), the event
  page and the items tab (`tools/site_shots.py` runs `panel`, `panel-detail`, `panel-items`). The menu has 11 / 12
  entries: to keep one row, "Nintendo 3DS" is "3DS" and the Spanish "Antes y después" is "Mejoras".
  The panel pictures show the Status tab first (the user: not only the events); it is shot with every event
  unlocked, so "Next goal" reads "Nothing in progress" and the place line's "..." cut (open bug) is not in it.
  The redrawn Spanish sprites are shown as sprites, old -> new (the user: no screenshots for these): `run_assets`
  reads them from the raw VRAM (`--dump-vram` + `PORT_VRAM_RAW`) with their palette; VUELVE A INTENTARLO comes from
  `tools/gfx_es` (it is only in VRAM on the game over screen). The Tools page was removed (the user).
- **Android launcher: text 15 % larger (the user's choice among 100 / 115 / 130 / 145 %, 2026-12-04).**
  `LauncherActivity.LauncherView.TS = 1.15f` multiplies every text size (`text()`, the `tp` sizes, the row chips);
  nothing else is scaled. So that nothing leaves its box: the Play page's cards are 500 wide and up to 124 tall, the
  flags shrink until they end inside the card, a long status and the "Add game" formats take a second line
  (`wrapLeft`), and a row label that would shrink below 4/5 goes on two lines when that comes out larger
  (`drawLabel`; a word is never broken). Seen: Robolectric renders at 2400x1080 and 1920x1080 in Spanish, German,
  Polish and Armenian, `render.py` tests render / taps / addFlow / migrateAndKeys green. Not seen on a device.
- **Website: launchers page and button icons (the user's requests, 2026-12-01).** `launchers.html` (in the menu):
  the PC launcher (grabbed offscreen), the Android launcher (the app's own code through
  `port2/android/render/render.py`: `site_shots.py --android`, slow, needs Java + Maven + network) and the 3DS start
  screen (`PORT_LAUNCHER_PREVIEW`), each with real pictures. `controls.html#buttons`: the button prompts of the load
  screen in six `--prompts` styles and what "Customise buttons" does. The "What's new" page was removed (the user:
  it adds nothing); site.js still moves the download buttons to the latest release.
  The Japanese game is supported (the user, 2026-12-01): the site and the README list SLPS-01144 on PC and
  Android, and the Android launcher is drawn with its card "ready" (`render.py --jp IMAGE --jp-ready`, new: the
  render test's library had the Japanese game without data, so its card read "no disc image" in red).
- **Website: a box to try the Select menu's lettering (the user, 2026-12-01).** `improvements.html#graphics`: free
  text shown in Tombi Plank and Tombi Leaf, the two fonts `tools/subscreen_font.py` builds from the disc's letters of
  all nine languages plus our own (`site_shots.py` run `fonts`, needs fontTools; the .ttf files are on gh-pages
  only, like the pictures). No made-up game screens on the site (the user rejected a menu render with invented
  labels): show what the game or the port really shows.
- **The panel's map tab (the user, 2026-12-01).** It is gone on the 3DS and he is thinking of removing it on the Thor
  too ("it is drawn as you appear on the map and sometimes you appear from above: useless"); its zoom buttons should
  not carry L1 / R1. Not decided, nothing changed in the panel. The website and the README no longer mention or show
  the map (the panel picture is the Events tab's Completed list); the tab still shows in the panel's tab row.
- **Website: translation and Spanish graphics comparisons (the user's requests, 2026-12-01).** Both use the game's
  own screens, not the panel (the user: the panel says nothing to most players). `translation.html`, Spanish only
  (the user: it makes no sense in English; a page with an empty title in `PAGES` is skipped for that language): the
  first dialogue line, the load screen, the Select menu and page 10 of the event list, disc vs port, plus a before /
  after table of 15 names read from the patch at build time with the reason for each. `graphics.html`, both
  languages: the graphics `shims/gfx_es.c` redraws (NOW LOADING -> CARGANDO, LOAD -> CARGAR, the Select menu's
  "Elmto." tab and "Usar elmto" button), each with `--no-gfx-es` on the left and the same text on both sides. Not
  pictured: GUARDAR and VUELVE A INTENTARLO (a save point and a game over need play; zeroing lives and vitality by
  poke does not kill Tomba). Recipes in `tools/site_shots.py` (runs `tr-*`, `gfx-*`: the title's new game = pad
  `1000:start:3`, its load screen = `1000:right:3,1050:cross:3`, the Select menu = `select` at 1700, events page N =
  N - 1 presses of R1). Checked: links, renders at 1280 and 390 px, the menu on one row in both languages.
- **The panel's map tab (the user, 2026-12-01).** It is gone on the 3DS and he is thinking of removing it on the Thor
  too ("it is drawn as you appear on the map and sometimes you appear from above: useless"); its zoom buttons should
  not carry L1 / R1. Not decided, nothing changed in the panel. The website and the README no longer mention or show
  the map (the panel picture is the Events tab's Completed list); the tab still shows in the panel's tab row.
- **Website: translation comparison page (the user's request, 2026-12-01).** `translation.html` (Spanish only, the user's decision: no
  English page or menu entry; a page with an empty title in `PAGES` is skipped for that language): the panel's event list and first weapon with the disc's Spanish text and with the improved translation
  side by side (`tools/site_shots.py` runs `tr-*`), a before / after table of 15 names read from the patch at build
  time with the reason for each, and the patch's counts. Checked: links, renders at 1280 and 390 px, the menu on one
  row in both languages. The "why" notes for events 104 / 132 / 167 come from the 2026-11-24 review entry below.
- **README split (2026-12-01).** README.md is now the players' page (website link, downloads per system, what the
  port adds, the 3DS section, the decomp.dev shields; 128 lines, was 584). Everything else moved unchanged to
  docs/DECOMP.md (per-part progress blocks, versions, build, matching, target files, tools, releases), links made
  relative to docs/. `tools/progress.py` and `tools/progress_jp.py` now write their blocks there; `jp-sweep.yml` adds
  the file. Checked: every relative link of both files exists; both generators ran here on the new file (PAL and JP;
  the USA report is not built in this container). Not run: the jp-sweep and report workflows.
- **Players' website (2026-12-01; the user's goal: a project as polished as GSRecomp and its site).** Static site in
  English and Spanish (es/), look "A / jungle" chosen by the user out of three mockups: home, getting started,
  features (each option with its launcher path), controls, Nintendo 3DS, translation & tools, what's new (release
  notes read from the GitHub API), FAQ, decompilation. Sources in master: `site/site.css`, `site/site.js`, the texts
  in `tools/site_build.py`; the pictures are made from the disc by `tools/site_shots.py` (game frames through the
  debug select, the panel, the PC launcher grabbed offscreen) and exist only on the `gh-pages` branch (the user's
  decision: the one exception to "no screenshots in the repo"). docs/AGENT_GUIDE.md section 7 has how to rebuild and
  publish. Checked: every local link and picture (`site_build.py --check`), all 18 pages rendered in Chromium at 1280
  px with no script errors, no horizontal overflow at 390 px, the release notes and download links filled from the
  live API. Not checked: on a real phone. Release notes: `tools/release_notes.py` now prints sections (Nintendo 3DS, Second screen, Android,
  Widescreen, Translation and text, Launcher, Cut content and mods, Fixes, Other changes), without "[skip ci]",
  "Readability:", merges or workflow-only lines (checked on v0.7.2..v0.8.0; the lines are still commit subjects: a
  few hand-written sentences on top of each release would read better). Open: GitHub Pages must be switched by the
  user to the `gh-pages` branch (it served a Jekyll page of master's README on 2026-12-01), and the repo's
  description / topics / website link. Spanish captions of
  four gallery places use the debug-select names (Aldea de los Enanos en flor, Embarcadero Baco, Bosque de Setas,
  Castillo de Hierro): to confirm with the user against the improved translation.

## Since v0.7.2 (not released)

- PrePre 9 / Hyper 12 text sweep (2026-11-28, docs/PREPRE8_EVENTS.md "PrePre 9 and Hyper 12: full text sweep"): every
  file of both discs (GAMs unpacked) scanned for WFM, MFNT, glyph tables + u16 strings, u16 glyph strings, 0xFFFE
  clusters and Shift-JIS. No description or hint bank on either disc. New: both keep PrePre 8's u16 glyph format for
  a sub-screen name bank in `DSPSUB*.BIN` (PrePre 9 +0x7094, Hyper +0x4444: 99 event titles in an order of their own,
  59 items, 100 places and the dwarf language levels; strings end 0xFFFD 0xFFFF 0xFFFF), so the earlier "no sub-screen name table" (2026-11-04,
  below) and "DSPSUB.BIN holds no text block" came from WFM-only checks. Two PrePre 9 lines added as "Pure 9
  dialogue" (18, 68).
- PrePre 8 event descriptions and wiki (2026-11-28): docs/PREPRE8_EVENTS.md has a "Description (source)" column
  (Pure 8 dialogue 18, Dengeki D5 14, JP demo 1, Pure 9 dialogue 1, retail EN 82, JP hint translated 4, none 49;
  PrePre 8, PrePre 9 and Hyper 12 have no hint bank). `python3 tools/prepre8_wiki.py --check` builds docs/wiki/PrePre8-*.md from it (index,
  19 area pages with a section per event, Tomba! 2 / candies / Civilization pages) and checks the links.
- PrePre 8 event areas audited (2026-11-27, docs/PREPRE8_EVENTS.md): every title's area now carries a level and a
  one-line argument (87 evidence, 19 strong, 16 weak = list position, 47 unknown / title clusters); 78 in retail / 91
  cut. Measured: the list is grouped by area but not sorted (51% of neighbouring matched titles share the area, 14%
  shuffled; a title between two of one area is in it 16 times in 21); the JP per-area title tables are about 3/4 per
  area (the Civilization ones copy the forest list). The snow area / sky group are now title clusters, not areas;
  Tomba! 2 "likely" links are "theme only". Poster of all 169 events and chart: scratch only, not in the repo.
- PrePre 8 event titles by area (2026-11-27, docs/PREPRE8_EVENTS.md): 169 titles (not 167), retail id = PrePre 8
  index - 1 over the whole list, 85 in retail / 84 cut (superseded by the audit above), the proto
  Civilization run, Tomba! 2 matches checked on the T2 USA disc, every candy (Blue / Green / Black have use effects
  but are never given; Gold is Mizuno's). `tools/prepre8_text.py` reads 12 more kanji. Cross-checked with Folkin's list.
- Spanish event titles reviewed against the Japanese ones (2026-11-24): event 132 "Al primer síntoma..." (was "Coge
  dos de estos", a literal "Take two of these"; the JP hint cuts off a cold-medicine advert line), 104 "¿Qué come un
  motor?" (was "¿Comida por gasoil?"; JP "what is feed-fuel?"), 167 "Un cerdito de bolsillo" (was "Gas de flor de
  melocotón"; JP: the shrunken Koma pig).  Each in the 19 CFNT999S title copies and in the sub-screen event list
  (eventNames of D5SPSUB / D5SPSUB3).  Left as they are by the user: event 3 "Llévame a casa" (JP frog pun), event 32
  "Trompetasminiatura" (a cut event no player sees).
- **3DS (branch claude/wizardly-heisenberg-5fllxj, merged 2026-11-24).**  Old 3DS at 5:3 / 60 Hz: the GTE's
  perspective division in single precision with one correction step (exact over every pair; 2-3 ms a frame less on an
  Old 3DS), the screen products in one SMULL, RTPT straight into the FIFOs (`tools/gte_arm_test.c` in qemu: identical
  registers).  The start screen's buffers on the heap (a CPU write to VRAM crashed a console).  Two null-pointer
  sites that faulted every frame now read / write the page-0 image directly (`port/fixes.txt`: chainedPartPlaceChild
  in Forest: hut entrance, playerCheckPerchLanding): at 60-120 faults a second each kernel exception dispatch
  eventually stopped an Old 3DS in a kernel crash (three times in the hut entrance; fixed and checked on the console).
  An Old 3DS gets no widescreen extensions (ws_heap.c).  The fps line names the room; a function-profile build
  (`PERFIL-tombi-3ds-lenta`) and `3ds-old.yml` (Azahar as an Old 3DS) for diagnosis; docs/AGENT_GUIDE.md section 6.
- Panel: the vitality fruit's 1 showed as "01" (its texture cell took the 0's right half); fixed on every platform.

- **The second-screen panel in French, German, Italian, Dutch, Portuguese, Swedish and Danish (2026-11-23).**  Its
  own words (tabs, labels, planks, messages: 103 pairs) were English for every language but Spanish; now
  `tools/panel_lang.py` holds them in the seven other languages of the PAL disc and writes
  `port2/runtime/panel_lang.inc`, which `T()` reads by the pair's text (English and Spanish unchanged at the call
  sites).  Plank labels that do not fit (long words on the 3DS's 320 x 240 panel) drop to the 8 px font instead of
  overflowing, a back plank whose word is too long no longer breaks it mid-word, and the 3DS's shared Sort / Equip
  row is split by the words' widths.  "Who" (the character that gives an event) has names only in English and
  Spanish, so the other languages show the hint.  Checked on PC headless (i386): every tab and the event / item
  pages in the nine languages at 1240 x 1080 and 320 x 240; English and Spanish panels identical to before.  Not
  checked: the devices.  Known, older and in English too: on the 320 x 240 panel the room line of an event's
  "Where" box can run over the box's lower edge.

- **Readability pass over the port's C code (2026-11-22).**  port2/runtime and port2/shims (80 files): one
  statement per line, lines within 120 columns, cryptic local names renamed (locals, parameters, statics only), short comments above unclear functions; data tables and
  generated files untouched.  Form only: `tools/same_code.py` proves it (C tokens equal apart from layout, comments
  and safe renames; i386 objects equal), and the whole i386 binary is byte-identical to the base apart from the build
  stamp; the wasm2c build and a mingw syntax check pass; 3DS-only code is format-only (token check + the 3DS CI
  build).

- **No more hitch when entering a room with widescreen picture strips (2026-11-22, docs/PORT.md "Widescreen strips
  cache").**  Since f5451af every visit made the strips again (up to 2 s on a PC in the Dwarf Village in blossom, a
  visible freeze on the Thor).  Now (1) the slowest generators are 3-10 times faster with the same output bytes (the
  quilters `vb_quilt` / `rq_quilt` / `tw_quilt`: exclusion map, reflected rows, a running count of excluded texels
  per row, target texels listed once per block instead of per candidate); (2) `runtime/ws_cache.c` keeps every
  finished result (build()'s strips with AREA17 s5's `en_ov` and AREA11 s1's `lf_fix`, tw / mm / im / ic / ck /
  lake / island takes) in memory (8 results, 8 MB, LRU) and on disk (`ws_cache/` next to the memory cards, one file
  per path, room, width and renderer flag; head + checksum, written to a temporary file and moved over), keyed by
  the picture's hash, the width, the renderer flag, the mirror mode, `WS_GEN_VERSION` and ws_backdrop.c's build
  stamp.  `--ws-cache off|mem|on`, `--no-ws-cache`.  PC (i386, one core, time of the strips at the room's entry,
  before -> made now -> from the cache, 16:9 / 21:9): Dwarf Village in blossom AREA19 s1 1993 -> 166 -> 0 ms / 3063
  -> 269 -> 0, the brick wall with the staircase AREA09 s5 1756 -> 202 / 2678 -> 319, the cave with the brick tower
  AREA11 s2 621 -> 100 / 1039 -> 146, Dwarf Village AREA02 s1 408 -> 163 / 577 -> 216, the rock wall with the stair
  AREA09 s4 367 -> 138 / 525 -> 196, the green tower AREA16 s4 363 -> 335 / 531 -> 475, the Underground Prison
  AREA02 s2 188 -> 135, the treasure hall AREA09 s3 135 -> 39, the mermaid AREA06 s2 117 (unchanged), the clock
  room AREA09 s2 99 (unchanged); from the cache 0-3 ms everywhere.  Cache files: 47 KB per 16:9 strip (108 KB at
  21:9), the green tower 143 / 323 KB, the mermaid's four phases 190 / 430 KB.  The 3DS: five of the six `N3DS_OFF` rooms are on again
  (expected first visit ever on an Old 3DS some 3-13 s, then from the SD card); the green tower stays off for its
  10.8 MB.  Checked on the PC: frames byte-identical to the build before in all 27 strip rooms at 16:9 and 21:9 with
  the cache cold, warm from disk (a new process), off, and A -> AREA02 s5 -> A through the debug menu (memory, and
  `--ws-cache mem`), walking both ways (which also reaches the island, AREA11 s1 and the lake); a truncated, flipped,
  random or empty cache file is ignored and replaced; 21:9 after 16:9 in the same folder makes its own file; the GL
  renderer (xvfb) gets its own files (AREA09 s3, AREA06 s2, AREA19 s1: GL and software frames each identical to the
  build before); the wasm2c build (9 rooms at 16:9 walking, 3 at 21:9 A -> B -> A: frames identical to the wasm2c build before, the cache files written through WASI).  Not run on the Thor or a 3DS.

- **Smaller program image (all platforms, for the 3DS's 26 MB limit).** Three tables the 3DS never uses are no longer
  in the image: the OpenGL renderer's vertex / op buffers (`shims/gpu_gl.c`, 3.5 MB, allocated by `gl_start`), the
  RGB frame buffer of window presents and dumps (`shims/gpu.c` `frame_rgb`, 1.5 MB, allocated on first use) and the
  top-down strips' VRAM save rows (`runtime/ws_topdown.c` `Slot.save`, 1.3 MB, allocated the first time the VRAM path
  needs them; the pica path never does). About 6.3 MB less bss than after f5451af (estimated 3dsx ~25.8 MB -> ~19.5
  MB; not measured: no devkitARM here, Docker Hub refused the pull with 429). Checked on the PC: frames identical
  before / after on the software renderer (village 16:9, AREA05 s0 16:9, AREA19 s2 21:9) and on GL under xvfb (16:9),
  and the wasm2c build matches i386 in AREA05 s0.

- **The widescreen generators' tables on the heap, only while a room uses them; the 3DS gets them back (2026-11-22,
  docs/PORT.md "Widescreen tables on the heap").** `runtime/ws_heap.c`: the picture strips (ws_backdrop*.c/.inc, 239
  tables), the Evil Pig rooms, room3d, trick, floor3d and the Hidden Village's top-down margins keep their work
  tables as heap pointers, asked for by each entry point (`ws_need_*` lists, checked by `tools/ws_heap_check.py`) and
  freed when the call that made them returns (work) or when GAME area / section changes (what later frames read),
  with every cache key reset so a room builds again on the way back.  bss: ws_backdrop.c 39.0 MB -> 48 KB, pigs 409 ->
  1.4 KB, room3d 272 -> 4 KB, trick 257 -> 4.5 KB, floor3d 155 -> 3.6 KB, ws_topdown 4.1 -> 1.66 MB (its 1.35 MB
  slot cache stays).  Largest room: the green tower (AREA16 s4) 10.8 MB while its strips are made.  The 3DS stubs
  are gone; on the 3DS six rooms whose strips take 0.4-2 s on a PC stay off (`N3DS_OFF`, ws_backdrop.c: an Old 3DS
  would freeze 10 s to a minute there), and out of memory turns the room's extensions off (a log line).  Expected
  3DS image ~25.8 MB (+0.56 MB of code from clang armv6k objects; limit 26 MB, last build 25.26 MB): not built
  (no devkitPro here) and not run on the console.  PC: frames byte-identical to before (i386 and wasm2c) in every
  room with strips / pigs / room3d / trick / floor3d / margins at 4:3, 16:9, 21:9, with sweeps to both ends, room
  A -> B -> A through the debug menu's warp, and with the new tables filled with garbage (PORT_WS_HEAP_POISON=1).

## In v0.7.2 (released 2026-11-18, after v0.7.2-fix)

- **v0.7.1's code with a 3DS that fits (image 25.3 MB; not yet run on the device).** The 3DS image of v0.7.1 was 28.7 MB, 2.9 MB over the
  build that runs (run 43647748843, 26.0 MB): the new widescreen modules from master. On the 3DS these are now inert:
  ws_topdown_gen.inc's margins (Hidden Village; 2.4 MB of tables; the Dwarf Village trim stays), ws_pigs.c,
  ws_room3d.c, ws_trick.c, ws_floor3d.c (1.1 MB). check_3dsx.py's limit is now 26 MB.
  (Done since v0.7.2: the tables on the heap, the 3DS has them again.)

## In v0.7.2-fix (released 2026-11-18)

- v0.7.1's PC / Android (they always worked) with the 3DS files of the Actions build the user runs (3ds.yml run
  43647748843, branch commit 2409c2b2, image 26.0 MB), published through release.yml's `n3ds_run` input. (Master
  was briefly put back to v0.6.1's code by mistake, 80047b39; the next commit restored v0.7.1's.)

## In v0.7.1 (released 2026-11-18)

- **3DS title did not start (v0.7.0, both models; the user's crash dump: "loader", undefined instruction after
  `0xE0E01BF5` = OS / invalid address).** The 3dsx image had grown to 66 MB of code + data + bss (v0.6.x-era 3DS
  builds: ~26 MB): the widescreen picture-strip generators of runtime/ws_backdrop.c keep 35 MB of static work tables.
  On the 3DS ws_backdrop.c is now inert (no picture strips; every other widescreen part stays), and
  port2/n3ds/check_3dsx.py fails the build above 32 MB. Emulators (Azahar in CI) start the oversized title anyway, so
  CI could not see it. v0.7.1 image: 28.7 MB (+2.7 MB over the last build the user ran well: ~1.3 MB less linear
  memory, so the Old 3DS may again get only 32 128-slots in Mushroom Forest; check its log). To do: the generators'
  tables on the heap only while a room's strips are made (then the 3DS can have them, if the time they take at a
  room's start is acceptable there).

## In v0.7.0 (released 2026-11-18)


- **Nintendo 3DS: an official platform (2026-11-18, for v0.7.0).** The 3DS port (branch
  `claude/wizardly-heisenberg-5fllxj`, merged) ships in the release: `tombi-port-<ver>-3ds.3dsx` / `-3ds.cia` from
  `.github/workflows/3ds.yml` (release.yml collects the newest green `tombi-3ds` artifact of master). What it has: the
  pica renderer (citro3d), the touch panel on the bottom screen (`--hud-bottom`), the start screen in the look of the
  game's OPTIONS (graphics, music and cursor sound read from the disc), 4:3 / wide 5:3 (every widescreen patch of the
  PC, approved rooms on: checked on the PC with `--renderer pica --widescreen 5:3` against the software renderer) /
  experimental stereoscopic 3D, the improved Spanish translation. Wide is no longer labelled experimental on the 3DS
  start screen (3D still is); the start screen keeps 4:3 as the default. Details in "In progress / open" below (the
  3DS entry) and docs/PORT.md "Nintendo 3DS".

**Widescreen is officially supported (the user, 2026-12-16 Madrid; done for 0.9.11).**  "experimental" dropped from the PC launcher's picture options in every language (`a.w16` / `a.w21` / `a.w32` / `a.auto`), the `--widescreen` comment in `port2/runtime/main.c` and docs/PORT.md "Widescreen".  The PC launcher's default picture is now **auto** (a settings file without `aspect`); a saved choice, 4:3 (`tv`) included, is kept.  The Android app already defaulted to auto and never said experimental; the Steam patcher's default was already auto.  The settings page was not redesigned (the user asked for it in this release without choosing a layout).  The 3DS start screen keeps 4:3 as its default.

## In v0.6.1

- Widescreen fixes from the user's device feedback (2026-11-17; all checked on the PC, headless, soft renderer,
  i386; not on the device or GL):
  - **Dwarf Village (AREA02 s1), back lane**: Tomba walked on air at the roof's height left of the hut and the hatch
    to the Underground Prison did not take him. The hatch exit is back at its 4:3 place and the ground goes on left of
    it (`LEDGE` in `runtime/ws_exits.c`, docs/PORT.md "Widescreen exits"). Tested by dropping Tomba on the back lane
    in the left strip (position pokes) and walking right: lands at Y -88, falls into the pit, room 2:2.
  - **Iron Castle engine room (AREA17 s5)**: the strips' pipes are drawn in front of the actors, as the picture's own
    front pieces are (`en_ov`, `port_ws_backdrop_over`, `ws_backdrop_over` in shims/gpu.c); the copper pipe's turn in
    the right strip lost its two copied riveted rings (`EN_RINGS`). Checked: the mask (tinted) at 16:9 / 21:9, frames
    with and without the layer equal where no actor stands. Not seen with an actor crossing the edge (the exits fire
    before Tomba gets there in a headless run): to check on the device.
  - **Lumberjack Factory (AREA11 s1)**: the black line in the right jamb is gone (the picture's last two columns keep
    the broken rock's texels; done again when the game draws the open door: `lf_fix`, `port_ws_backdrop_fix`), the
    strip's jamb ends at the door's foot. 4:3 frame unchanged.
  - **Brick staircase (AREA09 s5)**, report "Tomba hops going downhill": walking down is a straight diagonal, the
    same frame by frame at 4:3 and 16:9 (CVLOG); the port changes nothing in that room's collision. In the video
    Tomba is dashing; not compared with the original game yet (tools/psxemu).
  - **Baccus Village notice board (`--cut-content`)**: read from the ledge by the board, not from the ground under
    it (`port_cc_sign`: the sign at depth 117). Checked with Tomba placed on the ledge by position pokes (depth 90
    and 144: the text opens; on the ground: nothing); climbing up there in play not checked.
  - **Iron Castle's entrance (AREA17 s1)**: the strips are v0.6.0's (the user's choice, 2026-11-17: the versions
    tried that day were discarded, do not bring them back). Still open from his feedback: the joins, the thin left
    chain's hollow copies, the left clouds.
  - **Lake's beach (AREA09 s1)**: the picture's left end is extended too (the boat scene shows it: the camera goes
    past `LK_X1`); `lk_take` lays either strip or both. Checked with the camera forced to the boat scene's position
    (`--poke-every 1:1F800176:VAL:2`, x = 1024 - VAL), not in the scene itself. Weak: at 21:9 / 32:9 with both
    strips laid, rows 0-19 of the left strip are one blue step off the game's clear colour (it would need the clear
    colour from `ws_fill`); at 32:9 a seam 128 columns left of the picture where the island's mosaic starts.
  - **Forest of 100 Flowers, right entrance (AREA01 s1), the stone house with the cave door**: the rock wall goes on
    to the right on a wide frame, with the platform and the fence under it (`ROOMS` `props_only` + `PROPS` rows in
    `runtime/ws_edge.c`, docs/PORT.md "Room ends"; the rock is part of the area model). 4:3 identical, the exit to
    the Dwarf Village as before (PC, i386, soft renderer). Reached headless by leaving AREA02 s0 to the left
    (`--pad-script 1000:start,1300:circle:3,1700:left:500` from the debug select 2:0). Weak: the stone pattern
    repeats every 216 units; at 32:9 a crease between the copies shows against the sky.
  - Closed (the user, 2026-11-18): the brick staircase (AREA09 s5), "Tomba hops going downhill". It was the suit
    he wore, the reward of the red + blue quest, which makes Tomba run twice as fast: not the widescreen work, and
    too narrow a case to pursue. What was measured: the dash is Square with `GAME.area00_eventControl & 0x40`
    (`--poke 1590:8009C984:40:1x8`, pad `left+square`); H / Y per frame while dashing down are the same in the port
    (4:3 and 16:9, speed levels 0-3) and in the original code (tools/psxemu, same pokes), a straight diagonal within
    1 px. Not checked: whether the original game hops the same way with that suit.

## Parked (2026-11-17): new pictures for the cut Civilization towns

The user asked for the three town pictures (`tools/civ_rebuild.py`) to be redone; two approaches on Iron Town were
rejected and the user said to leave it for now. Nothing changed in the generator. Findings and what not to repeat:
docs/CIVILIZATION.md "Iron Town: findings of 2026-11-17". Do not restart without the user asking.

## Last release

v0.9.20 (2027-01-01, on the user's order, built from master 99ab3aaf; see notes/releases/0.9.20.md): dimx's picture points (scenery across sections, 4:3 and wide shape of the 224-line picture, HD movies), VSync and square pixels settings, the Japanese save and load screens. Run before publishing: CI's Linux programs of PAL, USA, JP and Rev 0 against v0.9.19's (same frames at 4:3), a Japanese save loaded from the title, the arm64 code on the PC of PAL and USA (same frames as i386). Not run: a device, a Switch, Windows itself, real Steam, the arm64 code of JP and Rev 0.

v0.9.19 (2026-12-28, on the user's order, built from master ee09714; see notes/releases/0.9.19.md): the stats after the ending in the game's language, the text patches on an original PAL Rev 0 disc, the Small Strange Room without its bars on a 4:3 screen on Auto. Windows / Linux exe, Android APK and Switch runs of ee09714 green. Run headless on efe79a5 (the same code; only VERSION and the notes changed after), a dumped frame every 40: CI's Linux programs, PAL and USA in six rooms (0:1, 3:4, 4:1, 6:0, 9:1, 10:2) = v0.9.18c's; PAL's = the arm64 code on the PC in the same rooms, the Small Strange Room and the Spanish stats; Rev 0 in 0:1 from Steam's image = from the rebuilt original disc. 3DS zip is 0.9.5's build. Website 0.9.19 (gh-pages 3ae9d01). Not run: a device, a Switch console, Windows itself, real Steam; in this check also OpenGL, JP, the USA / Rev 0 arm64 code.

v0.9.18c (2026-12-27, on the user's order, built from master 9c018fe; see notes/releases/0.9.18c.md): the 3D Tomba on the motocross bike, the blue Kokka bird and the parrot in 3D, one switch for all the 3D models, zoom out no longer experimental and its fixes. Windows / Linux exe, Android APK and Switch runs of 9c018fe green. Run headless on d97179e (the same code; only VERSION and the notes changed after), seven rooms (0:1, 3:4, 4:1, 4:2, 4:5, 6:0, 10:2), a dumped frame every 20: CI's Linux program = the arm64 code on the PC (PAL), 3D models on and off; off = v0.9.18b's Linux program; USA with the models on (CI's Linux program) runs, a few frames looked at. PC launcher tests pass. 3DS zip is 0.9.5's build. Website 0.9.18c (gh-pages 82ac30c). Not run: a device, a Switch console, Windows itself, real Steam; in this check also zoom out, widescreen, OpenGL, JP and Rev 0.

v0.9.18b (2026-12-27, a quick fix on the user's order, built from master 4002e6d; see notes/releases/0.9.18b.md): the crash entering the 100 Year Old Man's Hut (internal resolution above 1x, widescreen or zoom out), the same hut in the Japanese game, 3D Tomba's red trousers, "Update 3D models" in both launchers. Run: PAL, USA, Rev 0 and JP on the PC (i386), PAL and JP with the Android arm64 code on the PC. Not run: a device, Windows itself, Switch, Steam, the arm64 code of USA / Rev 0.

v0.9.18a (2026-12-27, on the user's order, built from master d77b1a7; see notes/releases/0.9.18a.md): the last Evil Pig's fight in every language but English, the 3D models without VRAM readbacks on OpenGL, the 3D Kokka bird (`--birds3d`, off by default), the Wobbly Wharf barrel, the Small Strange Room's sign and bars, the last pig's Spanish name. Windows / Linux exe, Android APK and Switch runs of d77b1a7 green. Run headless, 100 frames a scene: options off, 0:1, 3:4, 4:5 and 9:1 as in v0.9.18 (PAL, USA, i386); the three 3D models at 16:9 in 0:1 and 4:5, i386 = the arm64 code on the PC (PAL, USA), and CI's Linux programs the same (PAL both rooms, USA 0:1); OpenGL (PAL, 0:1) with the models: new way = old way = arm64 code; the Small Strange Room in Spanish at 16:9, i386 = arm64 code. 3DS zip is 0.9.5's build. Website 0.9.18a (gh-pages c6e8e8c). Not run: JP, Rev 0 and SCES-01330 with this build, a device (the frame rate gain is not measured), a Switch, Windows itself, real Steam.

v0.9.18 (2026-12-26, on the user's order, built from master eb6d9de; see notes/releases/0.9.18.md): Tombi! 2's 3D Tomba, weapons and pigs (`--tomba3d`, `--pigs3d`), the Rewilded title logo (`--rewilded-logo`), all three off by default; the 100 Flowers' joins at high internal resolution; the Armenian name per disc. Windows / Linux exe, Android APK and Switch runs of eb6d9de green. Run headless, 52 frames a scene (0:0, 0:1, 3:2, 3:4, 4:5, 6:0): with the options off, CI's Linux programs = v0.9.17's (PAL, USA); on, the Spanish and USA Tombi! 2 discs give the same frames, PAL = Rev 0; the arm64 code on the PC = i386, options on and off (PAL the six scenes, USA the first four). JP: the start of a game, off = v0.9.17, on looked at. Also 16:9 with the improved Spanish, the Armenian title, OpenGL 2x (one scene). Launcher tests pass; the 3DS zip is 0.9.5's build. Website 0.9.18. Not run: a device, a Switch, Windows itself, real Steam, the 100 Flowers' joins on the final build.

v0.9.17 (2026-12-25, on the user's order, built from master 18cea44; see notes/releases/0.9.17.md): Hari's 1080p shaders and slang presets, crt-royale's flicker with zoom out, more scenery (Evil Pig caves in solid rock), Steam's pink square and full screen without borders, the Armenian logo and name, place names in Spanish. Windows / Linux exe, Android APK and Switch runs of 18cea44 green. Run headless: CI's own Linux programs (PAL, USA, JP, Rev 0) and the arm64 code on the PC (PAL, USA): eight touched rooms at 32:9 with zoom out, the village at 4:3, the Armenian title, the Spanish patch; arm64 = i386 on every compared frame. Not run: a device, a Switch, Windows itself, real Steam; Hari's shaders not run again on the final build.

v0.9.16a (2026-12-25, bug fixes on the user's order, built from master d1e0a66; see notes/releases/0.9.16a.md): the Baron hang in widescreen, the top-down map on OpenGL with zoom out, missing scenery in zoom out / wide frames, the Dwarf Village's balloons, Russian on Steam, the Japanese Steam image's load list. Windows / Linux exe, Android APK and Switch runs of d1e0a66 green. Eight scenes (Baron at 21:9, zoom out rooms at 16:9 / 32:9, 4:3), 156 frames each: the CI's Linux programs = the arm64 code on the PC, PAL and USA; Rev 0 (the CI's) = PAL; JP start of a game at 16:9. 3DS zip is 0.9.5's build. Website 0.9.16a (gh-pages 604eb1f). Not run: OpenGL in this check, a device, a Switch console, Windows itself, real Steam.

v0.9.16 (2026-12-24, on the user's order, built from master c595dcd; see notes/releases/0.9.16.md): the launchers' new look and languages, Russian, Fuzzyness's Randomizer, Archipelago client, Check Tracker and four mods, press-to-bind. Windows / Linux exe, Android APK and Switch runs of c595dcd green. The opening of a new game, same 20 frames in the i386 build, the CI's Linux programs and the arm64 code on the PC: PAL English, improved Spanish 16:9 and Russian 16:9; USA plain and with the four mods 16:9. CI Linux programs also: JP, and a solo seed on USA. Launcher tests pass; the Linux bundle opens. Not run: Windows itself, a device, a Switch, real Steam, an online Archipelago server, a whole seed, Rev 0. The website (gh-pages) covers it; `site_shots.py --only launcher` grabs the PC launcher alone, the Randomizer page with data_usa/.

v0.9.15c (2026-12-24, a quick fix built from master 4d65796; see notes/releases/0.9.15c.md): the title screen's sides in widescreen with zoom out off. Windows exe, Android APK (second attempt: a font download answered 429) and Switch runs of 4d65796 green; title and start of a new game at 16:9, i386 = arm64 code on the PC frame for frame on PAL, USA i386 at 21:9; 3DS zip is 0.9.5's build. Website 0.9.15c (gh-pages c2cea10). Not run: a device, a Switch console, Windows itself, real Steam.

v0.9.15b (2026-12-23, bug fixes, built from master 3ce0b25; see notes/releases/0.9.15b.md): first dialogue at 21:9, music after loadings in widescreen, movies with the fast forward held, the pigs' achievements, event titles, Psychic Fish talk, Steam button icons in dialogues. Windows exe, Android APK and Switch runs of 3ce0b25 green; new game at 21:9 / 32:9 and seven rooms at 16:9, i386 = arm64 code on the PC frame for frame, PAL (135 frames) and USA (113 frames); a movie with the fast forward held on PAL; 3DS zip is 0.9.5's build. Website 0.9.15b (gh-pages 237a72f). Not run: a device, a Switch console, Windows itself, real Steam, the Japanese and Rev 0 discs with all the fixes together.

v0.9.15a (2026-12-23, a quick fix built from master 0037339; see notes/releases/0.9.15a.md): Tombi hangs from the stacked rocks of the start again on the 64-bit code (Android arm64, Switch): port2/wasm/apply_aliases.py keeps the sign / zero extension of call arguments. Windows exe, Android APK, Switch and 3DS runs of 0037339 green; the hang is the same on i386, the 64-bit code (PAL and USA) and the original in psxemu; 3DS zip is 0.9.5's build. Website 0.9.15a (gh-pages f1ff6bb). Not run: a device, a Switch console, Windows itself, the 64-bit code with the Japanese and Rev 0 discs.

v0.9.15 (2026-12-23, built from master a95ffc7, binaries of 507a282 (docs only since); see notes/releases/0.9.15.md): go-kart course fix, first Nintendo Switch zip (experimental), wide title, ultrawide fixes, shaders in the Steam patcher, "Use a shader" switch, Proof of Friendship. Windows exe, Android APK and Switch runs of 507a282 green; i386 = arm64 code headless on PAL and USA; 3DS zip is 0.9.5's build (`n3ds_run` 47561941365). Website 0.9.15 (gh-pages 6de4c8b). Not run: a device, a Switch console, Windows itself.

v0.9.14a (2026-12-18, a quick fix built from master bd618f2; see notes/releases/0.9.14a.md): Android hides the navigation bar in the game (2aea578). Windows exe and Android APK runs of bd618f2 green; Android launcher render OK. Website 0.9.14a. Not run: a device, Windows itself. The Leftovers "5" plaque read point change (icons thread) was not ready and is not in it.

v0.9.14 (2026-12-18, built from master ece9e9f; see notes/releases/0.9.14.md): achievements (translated names of the port's own, Leftovers needs both plaques, seven dwarves picture, scene pictures with DualShock, PC launcher switch), "Check for updates now" + hourly check in both launchers, Android shader previews whole picture + regenerate row, website achievements page. Windows exe and Android APK runs of ece9e9f green; i386 = arm64 frames headless, launcher tests OK. Website version 0.9.14 (gh-pages 49e64d3). Not run: a device, Windows itself.

v0.9.13a (2026-12-18, a quick fix built from master 544bc94; see notes/releases/0.9.13a.md): RetroArch shaders on GL ES at full precision (crt-royale-pal was teal / green on Android), Android shader previews; versions may carry a quick-fix letter (update checks, release.yml, version resources). Windows exe and Android APK runs of 544bc94 green; ES = desktop GL within 0.7 levels on 12 presets, i386 = arm64 = launcher library. Website version 0.9.13a. Not run: a device, Windows itself.

v0.9.13 (2026-12-18, built from master 541a68b; see notes/releases/0.9.13.md): achievements screen from the Select menu, 21 new port achievements with their own pictures, port actions on L2/R2 (zoom, fast forward, optional rewind), optional fast loading (off by default; its i386 PAL title/message box bug fixed in 541a68b), smooth 50 Hz in the Steam patcher, zoom out on the top-down maps, Android touch controls off by default. Windows exe and Android APK runs of 541a68b green; checked headless i386 = arm64 on 11 rooms, PAL and USA, and the fast-load repro after the fix; no Tombi-Tools; 3DS zip still 0.9.5's build. Website version updated to 0.9.13. Not run: a device, Windows itself.

v0.9.11 (2026-12-16, built from master 994abd2; see notes/releases/0.9.11.md): widescreen no longer experimental (PC launcher default Auto), the 32:9 rooms and top-down maps, widescreen view limits, Polish/Armenian dubbed intro on every disc, keyboard key order, points star centred, own end credits card, Steam patcher as a folder. Windows exe and Android APK runs of 994abd2 green; checked headless i386 + arm64 (PAL) and arm64 USA; no Tombi-Tools; 3DS zip still 0.9.5's build. Website version updated to 0.9.11.

v0.9.9 (2026-12-13, built from master 6451110; see notes/releases/0.9.9.md): keyboard keys on screen (13 px keys,
wide named keys, "key" texts in English / Spanish, Start = Enter), memory card "save" wording, internal resolution
6x / 8x, Steam HD movies / subtitles / overlay / the port's own achievement pop-up, translated Steam patcher.
Windows exe and Android APK runs of 6451110 green before the release; no Tombi-Tools; 3DS zip still 0.9.5's build
(`n3ds_run` 47561941365). Website rebuilt and published (version 0.9.9, "Before and after" keyboard keys section).

v0.9.8 (2026-12-10, built from master 98e91cc; see notes/releases/0.9.8.md): remastered music from Steam's ost.pak
(LRG's own Original/Remastered switch from Steam, launcher quick option on PC), Steam forum fixes of original-game
errors (EN "You're heading", IT/FR pop-ups, Wobbly Wharf barrel, Rev 0 Portuguese mansion text), patcher saves in
Steam Cloud's folder, options/screen adjust layout in every language. Windows exe and Android APK runs of 98e91cc
green before the release (7bad727 after it changes only the notes); no Tombi-Tools. The 3DS zip is still 0.9.5's
build (`n3ds_run` 47561941365). Website version text updated on gh-pages. Remastered music and the Steam Cloud saves
tried only in Wine (user chose to release without a real-Steam test).

Before it: v0.9.7 (2026-12-10, built from master e39232e; see notes/releases/0.9.7.md): Tomba! Special Edition Patcher for the
Steam release (fifth file, `tombi-port-0.9.7-steam-patcher.zip`; LRG's language menu with four more languages,
widescreen cache with a progress bar), PC launcher Import from Steam, two Rev 0 crash fixes, title menu centred in
every language. Windows exe and Android APK runs of 10d02ff green before the release (later commits only CI/notes);
no Tombi-Tools. The 3DS zip is still 0.9.5's build (`n3ds_run` 47561941365). The website's Steam page button resolves
to the release zip (checked headless). The patcher was tried by the user on real Steam (zip of 3aa439e); the
release build itself not confirmed on a device.

Before it: v0.9.6 (2026-12-09, built from master cbf2c44; see notes/releases/0.9.6.md): Steam Special Edition discs (PC lists
`.car`; PAL Rev 0 as its own game on PC and Android), Android touch controls with editor, USA second screen / HUD
switches on Android, redrawn words in all eight PAL languages, Mansion slab and clock fixes. Windows exe and Android
APK runs of cbf2c44 green before the release; four files, no Tombi-Tools, no Steam patcher (user's choice: not until
tried with real Steam). The 3DS zip is 0.9.5's build (`n3ds_run` 47561941365; user: no new 3DS version). Not
confirmed on a device.

Before it: v0.9.5 (2026-12-05, built from master b0b8cf0; see notes/releases/0.9.5.md): the USA menu button icons take the
icon style's colours (they came out mixed with the game's own). Windows exe and Android APK runs of b0b8cf0 green
before the release; four files, no Tombi-Tools. The published APK was downloaded: its manifest reads 0.9.5 and its
arm64 USA library differs from 0.9.4's. Not confirmed on a device.

Before it: v0.9.4 (2026-12-05, built from master 3c9a8b8; see notes/releases/0.9.4.md): the USA memory card screen in the
tall-letter testing language (button glyphs, box clear of the title and the list). Windows exe and Android APK runs of
3c9a8b8 green before the release; four files, no Tombi-Tools. The published APK was downloaded: its manifest reads
0.9.4 and its arm64 USA library differs from 0.9.3's. Not confirmed on a device, nor that this is the "green selector"
the user saw (no capture).

Before it: v0.9.3 (2026-12-05, built from master 3ac72be; see notes/releases/0.9.3.md): the USA disc's port features (widescreen
backdrops, 224-line pads, chest handlers / Old Tree Hill crash on 64-bit, skip intro, icons, launcher entries, cut
content). Windows exe and Android APK runs of 3ac72be green before the release; four files, no Tombi-Tools. Before
it: a new game started from the title on the four PC builds (PAL / USA, i386 and 64-bit, rc 0, frames looked at) and
the 96 rooms at 16:9 on USA i386 and 64-bit. Not confirmed on a device.

Before it: v0.9.2 (2026-12-05, built from master 962db6a; see notes/releases/0.9.2.md): the fix for 0.9.1 closing at start on arm64
Android. Windows exe and Android APK runs of 1355102 green before the release (the two later commits only touch
CLAUDE.md and docs/AGENT_GUIDE.md and start no build); four files, no Tombi-Tools. The published APK was downloaded:
none of its three arm64 game libraries (PAL, JP, USA) holds the `signature_mismatch` stub that all three of 0.9.1
hold. Not confirmed on a device.

**v0.9.1 is broken on arm64 Android (closes when a game starts, any disc)**: its `cd_chd.c` change put a stub `close`
in the wasm module (docs/AGENT_GUIDE.md section 2). Seen in the user's device log (Retroid Pocket Nova, USA disc, Polish),
reproduced with `build/wasm-usa/tombi2w`, fixed in 55a829d: with the fix the USA 64-bit build reaches the memory card
screen headless (plain and Polish) and the PAL one (`build/wasm/tombi2w`) a room from the debug select (English and
improved Spanish); not checked on a device. The same log shows the import fix of 0.9.1 working on that device.

v0.9.1 (2026-12-04, release requested by the user, built from master c7d576e; see notes/releases/0.9.1.md): the Android
fix for "cannot open /proc/self/fd/N" when adding a game. Windows exe and Android APK runs of the head green before the
release; four files, no Tombi-Tools. The published APK was downloaded and its libtombidisc.so (both ABIs) carries the
new message; the fix itself is not confirmed on the device.

v0.9.0 (2026-12-04, release requested by the user, built from master a1d91f3; see notes/releases/0.9.0.md): the testing
languages on the USA disc (game and both launchers), the launchers' interface in Polish and Armenian, the memory card
screen's boxes and taller slots, the Android launcher's larger text. Windows exe and Android APK runs of the head green
before the release; four files (windows exe, linux tar.gz, android apk, 3ds zip), no Tombi-Tools. Checked on PC headless
only; nothing on a device.

v0.8.9 (2026-12-04, release requested by the user; see notes/releases/0.8.9.md): the Android launcher's value rows by touch and the rail at the left edge on phones, the testing languages' Yes / No highlight boxes, the path-only fallback for "/" in the wasm host (the OnePlus 7T Pro start failure, unconfirmed). Next task asked by the user: the testing languages on the USA disc.

v0.8.8 (2026-12-04, release requested by the user; see notes/releases/0.8.8.md): the fog movie flicker fix with `--fps unlimited`, the testing languages' Start menu entry that leaves the game (`pauseQuit`), the Android in-app updater (first usable when updating from 0.8.8 to a later version; untested on a device).

v0.8.7 (2026-12-04, built from master 6a62c50, published): the Polish dub of the intro movie (`--movie-audio`), the Armenian music fix (`cd_keep_seq`),
the item popup's box fitted to its text in the testing languages and the reworded Armenian notice; notes in
`notes/releases/0.8.7.md`. Windows exe and Android APK runs of the head green before the release. Checked on PC only;
the fog cutscene's flicker on Android (the user's report) is open and named in the notes.

v0.8.6 (2026-12-03): the testing languages in the Android app and the graphics recipe (`--gfx-recipe`,
`patches/<l>_test.tbtr`) on every platform; notes in `notes/releases/0.8.6.md`. Windows exe and Android APK runs of
the head green before the release; the 3DS files are the newest green 3ds run of master (no testing languages there:
the user chose to wait). Checked on PC only (i386 and wasm2c frames, the Android launcher's Robolectric render);
nothing was tried on a device.

v0.8.5 (2026-12-03, built from master 38cd205): the same game as v0.8.1 with the version number in every build
(the exe workflow now runs when `VERSION` changes) and the first hand-written release notes
(`notes/releases/0.8.5.md`, covering everything since v0.8.0; docs/AGENT_GUIDE.md section 5). Windows exe and Android
APK runs of the head green before the release; the 3DS files are the newest green 3ds run of master. Nothing new was
tried on a device.

v0.8.1 (2026-12-03, built from master 6ca32fd): Polski and Հայերեն as testing languages in the PC launcher (text
patch + graphics pack drawn from data/ + `--gfx-loc`; the Android launcher does not offer them), the whole new-language
work behind them, and Spanish event title rewordings. Windows exe and Android APK runs of the head green before the
release. Checked on the PC only (headless renders with the launcher's command line; English and Spanish still as
before in three screens); the Windows exe itself and the device were not tried. v0.7.x and v0.8.0 were not noted
here. Before them:

v0.6.1 (2026-11-17, built from master 186beea): the widescreen fixes from the user's device feedback (Dwarf Village
back lane and prison hatch, the engine room's pipes in front of the actors, the Lumberjack Factory's jamb and sand,
the boat scene's left strip, the rock wall past the stone house of the Forest of 100 Flowers) and the Baccus notice
board read from its ledge (`--cut-content`). The Iron Castle's entrance strips are v0.6.0's. Checked on the PC only
(soft renderer; i386 = wasm2c frames in six rooms); the Windows exe workflow has a path filter, so its last run was
on the last code commit (0d24c55, success), the APK run on the head. Before it:

v0.6.0 (2026-11-17, built from master 2f5acec8; the head at release time, 48f1865, only adds docs): widescreen strips
for Baccus Pier (AREA08 s1 / s3), the Lumberjack Factory (AREA11 s1) and the Iron Castle entrance (AREA17 s1), all
approved by the user on PC captures (not tested on the device or on GL); the other agent's widescreen ends (the
Lake's beach and island screen, the mountain) and the LZ decoder fix. The APK job had failed since the LZ fix
(`getenv` undeclared in `shims/libc.c`, clang only): fixed in 57d5b75. Master kept moving during the wait (each push
cancels the running builds): docs-only pushes do not start builds, so the release took the last green pair.

Previous: v0.5.10 (2026-11-17, master 2583011b5): AREA05 square fixed (the back lane's fountain solid again, as an obstacle to
hop over; both lanes open to the right edge; the notice-board box change reverted), top-down map margins for the
Hidden Village and the Dwarf Village (other agent). First APK run with a warm ccache: 17 min (USA/JP 64-bit steps,
~4-5 min each, still redo gen2 + a one-file clang -O2 + WABT every run).

v0.5.9 (2026-11-17): same content as v0.5.8, published again because v0.5.8 went out with VERSION still at 0.5.7
(the Android launcher showed 0.5.7). v0.5.8: widescreen exits moved to the wide edge in the rooms reviewed with the
user (docs/PORT.md "Widescreen exits"), AREA05 notice board talk box widened, the first room's added foreground
trunks dropped, the collision view (with exits), the other agent's widescreen strips of the day. Earlier: v0.5.7
(Dwarf Village strips), v0.5.6 (CARGANDO redraw, AREA02 s5 strips), v0.5.5 (widescreen pop-in fixes), ... v0.3.1.
Bump VERSION before every release.

Release number: `VERSION` (repo root) is the version the Android launcher shows (build.gradle versionName) and the
default of release.yml; bump it before each release (it used to show 0.1.<CI run number>).

## Matching status (2026-11-09): milestone, the three retail releases are 100 % matched

| Version | Code | Functions | Left |
|---|---:|---:|---|
| PAL SCES-01331 | 100 % of game code; Psy-Q library 100 % | all | nothing |
| USA SCUS-94236 | 100 % | 3681 / 3681 | nothing |
| JP SLPS-01144 | 100 % | 3528 / 3528 | nothing |
| JP demo SLPM-80165 | 55.13 % | 1381 / 1717 | hand passes (docs/JPDEMO.md) |
| Beta 980203 | 92.35 % | 1800 / 1837 | hand passes (docs/BETA_980203.md) |
| PrePre 8 PCPX-96084 | 32.34 % | 997 / 1425 | hand passes (docs/PREPRE8.md); same compiler as retail, ASPSX 2.34 |

Demo work 2026-11-10: tools/demo_pair.py (fuzzy twins over every version's C) + demo_sweep --fix in CI, then three
rounds of hand passes per demo. Checked at the end: PAL full link (26 sha1 OK), reports PAL/JP/USA 100 %, PAL port
sweep 96/96 clean, Python tests, CI exe + APK green.

Details: docs/REMAINING.md. The last PAL function (D0SPSUB 800EFD6C) replaced a wip draft that the port built: that
draft cleared HUD_STATE+0x74..0x76 (past the 0x68-byte HUD state) where the game clears +0x64..0x66.

## In progress / open

- **Steam patcher (2026-12-09, asked by the user).** The user's requirement: Steam's Play opens Limited Run's own
  Tomba.exe and menu; a game started from it plays in the native port (full screen, 4x, widescreen, only the
  patcher's options), with the Steam achievements; Tomba.exe and the `.car` images untouched. The first version (a
  bridge replacing Tomba.exe and opening the port's launcher) was rejected and removed. Now: a `version.dll` hook in
  the game folder (`port2/steam/lrg_hook.c`) starts `TombiPort/tombi-pc-{usa,rev0}.exe` when the menu loads a
  language's start state and passes achievements through Limited Run's `steam_api64.dll`; `tools/steam_patcher.py`
  installs it (docs/STEAM.md section 7). 2026-12-10: the user ran patcher ccd8b4a with real Steam: the port starts
  from Limited Run's menu with the improvements and the achievements unlock. Then (user's request) the patcher makes
  every room's widescreen strips after patching, with a progress bar, from the player's `.car` into the port's
  ws_cache (`--ws-as-gl`, checked identical to OpenGL runs on Linux), and tidies leftovers of earlier versions. The
  rebuilt cut towns are not part of the Steam patch (user, 2026-12-10). Also 2026-12-10: in memory from the hook, four more entries in
  Limited Run's own language menu (English (Europe), Dutch, Swedish, Danish), with its arrows; the user tried it on
  Steam: works (the patcher's Force language option removed, not needed). Open: the pre-generation on Windows. Released in 0.9.7. 2026-12-10: the user published Steam Community guides (EN id 3853886523, ES id 3853896811) where players report bugs with `TombiPort\tombi-port.log` + `steam_hook.log` (both rewritten at every start); linked from README and the website's Steam page.

- **Steam Special Edition discs against retail (2026-12-09, asked by the user).** docs/STEAM.md lists every changed
  file (`tools/steam_diff.py RETAIL_FS STEAM_FS --list`): Limited Run swapped the face-button glyphs for letters (USA /
  JPN Nintendo layout, PAL Xbox layout), L1 / R1 for L R / LB RB, the square's pink for orange; the JPN image is the USA
  build with the JP script (WFM2 banks) and its own executable edits. Open: no retail PAL Rev 0 dump, so 770 PAL files
  stay unattributed (Rev 0 build vs Steam edit); what the AREA14 CLUT row-31 change draws; the PAL boot-menu NOP was
  read, not run.
- **The launchers' own interface in Polish and Armenian (2026-12-04, asked by the user).** Android: `values-pl` /
  `values-hy` (181 strings, 8 arrays) and `UI_LANGS`; the first region of `lib_regions` reads "PAL" in every language
  (the user: "Europa" is the Spanish word). PC: `pl` / `hy` in `tools/i18n.py` `LANGS`, all 345 keys at the end of
  `tools/port_launcher_lang.py`, the save editor's three tables at the end of `tools/tombi_save_editor_lang.py`
  (tombi-gfx / tombi-text fall back to English). Translated by agents, not reviewed by a native speaker (their unsure
  lists: vitality / health wording differs between the two launchers in Polish, AP as "PP", the towns' Armenian
  names). Seen: Robolectric renders (Android; Armenian page titles in the system fallback font) and offscreen Qt grabs
  of five pages per language (PC; the nav names and the update checkbox shortened to keep the 236 px sidebar);
  launcher tests green. Not seen on a device or in the Windows exe. v0.8.9 was published before this
  (title "Tombi port 0.8.9"; its loose `tombi-3ds.cia` and the two Tombi-Tools archives are still attached, because a cloud session may not edit releases, so the owner deletes them by hand: from now on a release holds one file per platform and nothing else, so no loose `.cia` (it is inside the 3DS zip; the FBI QR code of the README and the website is gone with it) and no Tombi-Tools unless the owner asks for them in that release; the first dispatch hung in "Collect the newest
  green builds" for 14 minutes and was cancelled and dispatched again).
- The testing languages' graphics pack already redraws everything the Spanish one does (loading word, LOAD / SAVE,
  TRY AGAIN, Select tabs and buttons, pause strip, the fonts of titles, options, lists and memory card): only the USA
  disc has none of it. The old man's intro movie is dubbed in Polish only (the user's file); Armenian plays the English
  audio, the user was asked: subtitles or a dub made like the Polish one.
- **USA disc, testing languages: the Yes / No bar of the pause popups (2026-12-06, after 0.9.5).** This was the
  user's "green selector misplaced" (a photo of the device: Polish, pause -> Load Game, the yellow bar on "Nie" ending
  in the middle of the "e"). The USA draw function (`func_8004F5A4`) puts the 24 px bar at 0x78 / 0xAC, the English
  words' places ("No", two letters at 0xB0, sits in its middle); a three-letter second word at 0xB0 ran 3 px out of
  it. `port_us_yn` (port/fixes.txt, only with a new language's strip) puts the bar on the chosen word of the list's
  lowest line (words are two or more blank cells apart), at least 24 px around its middle. Measured on headless
  frames at 16:9, i386 and 64-bit USA (identical frames): Polish Load Game / Exit Game / back to launcher, bar
  215..238 over ink 215..237 (before 211..234); Armenian and English unchanged. PAL draws a 40 px bar and was not
  affected (measured in Polish and Armenian). Not released, not seen on a device. Lesson: measure the bar against
  the ink in the raw frame; on a scaled sheet a 3 px overrun was read as "in place" three times.
- **USA disc: menu button icons kept the game's colours (2026-12-05, after 0.9.4).** The user: the coloured icon
  styles came out mixed with the plain ones on USA. `port_prompt_tex_clut` (shims/prompts.c) gives the port CLUT only
  to a primitive whose texels lie inside the icon's rect; the USA sprites are 16 rows over the table's 12-row rects
  (title X at v 200..215 over 202..213, the options footer's 12 x 16 over v 17..28), so the title's icon and the
  footer's B were our glyph drawn with the game's CLUT (bluish) next to correctly coloured ones. USA now allows 4 rows
  above / below (PAL: none, its frames are identical before / after). Seen on title, options and button config in
  xbox, thor and nintendo, and the default (no controller) still draws the PlayStation shapes; i386 = 64-bit on both
  discs. The defaults are the same as PAL's in both launchers (`auto`). Not in a release yet; not run on a device.
- **USA disc, testing languages: the memory card screen again (2026-12-05, after 0.9.3).** The user's "green selector
  not on its button" is on the save / load screen in the testing languages. The Yes / No highlight was on its word in
  every render (pl, hy; save, overwrite, load from the title and in game; 4:3, 16:9, 21:9; i386 = 64-bit); what was
  off, in Armenian only (tall letters): the footer's button glyphs rode 4 px above the text (the green A of the Xbox
  style), the wide title word ran into the message box (`port_mc_box_dx` was computed and not used by the USA box)
  and the taller Yes / No box covered the top of the first save row. Three port/fixes.txt lines on
  `subScreenDrawString_scus94236.c` / `func_800EAD70_scus94236.c`. Run on `build/port2-scus94236/tombi2` and
  `build/wasm-usa/tombi2w` (identical frames; a save written and a load done in hy), PAL hy frame unchanged. Not in a
  release yet. Not confirmed that this is what the user saw (no capture); the GL renderer does not start under xvfb in
  this container (`--window` hangs at frame 0, PAL too), so GL was not looked at.
- **USA disc: port features that were PAL-only (2026-12-05), in progress.** The user's list: skip intro, button
  icons, aspect ratio, the back-to-launcher entries, the extras (cut content); the second-screen panel is not wanted
  now. Done: `--skip-intro` (USA twins `bootSequenceTask_scus94236.c` / `bootLogoState_scus94236.c`, port/fixes.txt
  `@version usa`); the widescreen pads are computed for the 224-line picture (`port_ws_224` in runtime/main.c: 16:9
  = pad 39, 398 columns; auto with a 1920x1080 display gives the same), so the picture fills the height;
  `--launcher-exit` on the Start menu and the title ("End Game": the USA title font has no V; runtime/launcher_exit.c
  reads `SCUS_942.36` + `SYSTEM/A00003.GAM`), also in Polish and Armenian; `--prompts` on the title, options and
  button config (shims/prompts.c USA table; the message-box glyphs already matched); both launchers offer the icon
  style for USA games (`USA_FEATURES`, `LauncherActivity`). Run headless on `build/port2-scus94236/tombi2` and
  `build/wasm-usa/tombi2w` (rc 0, renders looked at), PAL rechecked on `build/port2/tombi2` and `build/wasm/tombi2w`.
  Not run: the Android Java change (CI compiles it), any device.
  `--cut-content` on USA: the hooks were already in the USA code; runtime/main.c lets the switch through except the
  event titles (bit 32: USA reads per-area title index tables, PAL one table), the cut lines come from
  `patches/en_cut_content_usa.tpatch` (built with `tools/usa_text.py tpatch` from the same JSON; shipped next to the
  PAL one), and both launchers offer the Extras page for USA without the titles, the wings glide and the rebuilt
  towns. Run: the Village notice board read with its text (i386 and 64-bit); the letter sign of Lava Caves only seen
  spawned; the boatman, berries, bubble and funga not triggered.
  Widescreen on USA: the rooms whose backdrop the port draws (`runtime/ws_backdrop.c`) were not extended: its tests
  are in PAL frame rows (pictures from row 16), a 224-line build draws from row 0; `port_ws_backdrop` now adds the 16
  rows outside PAL, and `shims/gpu.c` clips the strips to the drawing area. All 96 debug-select rooms rendered at
  16:9 on both discs (i386) and compared: USA matches PAL; PAL identical before / after. Not swept on USA: the camera
  limits of scrolling rooms (tools/ws_survey.py `sweep` uses PAL addresses), 21:9 / 32:9, the GL renderer, a device.
  USA wrong handlers (fixed in `port2/tools/gen2.py`): addrmap.c named a function by its unit, and a source built
  once per address (the 32-byte call thunks, `setUnusedGlobal8007A108`, ...) shares one unit name, so ten USA
  addresses were relocated to another function when an overlay loaded: the chest idle handler 0x80111C48 ran the
  player's collision thunk (no chest drawn anywhere; the 64-bit build crashed in Old Tree Hill, also in 0.9.2),
  0x800ED5BC, 0x800EE7C0, 0x80110DA0, 0x80110E30, 0x80112AEC, 0x80113BE0, 0x8005B874, 0x800664DC. Shared unit names
  now take the function map's per-address name; PAL's addrmap.c is byte-identical.
  Open: the USA event titles, wings glide and rebuilt towns; a "green selector not on its button" the user reports
  on USA that was not reproduced on the options / button-config screens (asked which screen).
- **USA disc, testing languages: the pause and Select popups (2026-12-04).** Words: `usa_text.py` applies the
  patch's `pauseStrip` / `pause` (written for PAL's `EXE/MAIN0.EXE`) to `SCUS_942.36` with `pause_text.apply_strip`
  and the `.tpatch` carries the executable as a 230-byte delta (50 files); `port_tpatch_install_pause` (tpatch.c) has
  a USA branch (lists `D_8007ED10/30/50/70`, file offsets 0x6F510..). Letters: `tools/gfx_preview/usa_tbtx.py`, the
  USA twin of `lang_tbtx.py`, makes the pack's one rect so far, the strip at VRAM (256,400), from the disc's own list
  font (`SYSTEM/A00014.000`, 512 bytes a row, font rows from row 104, small letters one cell to the right) because
  the USA disc has no other language to borrow from; `tbtx_recipe.py` picks `SOURCES_USA` when the data folder has
  `SCUS_942.36` (Polish: 3 literal texels of 4096, Armenian 82). Game: `port/fixes.txt` lines on
  `func_8004F5A4_scus94236.c` (the glyph's place from its code, the box and the highlight bar follow the words).
  Seen headless on the USA build with `--text-patch`, `--gfx-recipe` and `--gfx-loc`: Start and Select popups in
  Polish and Armenian; PAL unchanged (its recipe still runs, its popup words still load). Not done: the port's own
  4th Start entry on USA (not offered there), the Yes / No boxes were not looked at. The Select screen's wooden tabs
  and leaf buttons came next (same day): the screen's page is the first 256 texels of every row of
  `SYSTEM/A00014.000` (a 1024 x 256 sheet; that part equals PAL's English `A10301.000` and sits at the same VRAM
  place), so `usa_tbtx.py` runs `menu.py`'s composer over it with the one English page (more letters drawn from the
  free font than on PAL: 4.6 % literal texels in Polish, 6.3 % in Armenian). Seen headless: the tabs and the three
  leaf buttons of the Item page in both languages; the list names there are still English. Nothing of this is committed as
  a patch file or offered by a launcher yet. Polish letters redone after the user saw mixed stroke weights: the
  composer's `PREFER` picks pointed at language pages the USA disc lacks, so those letters fell to the thin free font;
  `subscreen_glyphs.build` now takes the first copy found when the preferred page is missing, the missing letters are
  hand-drawn at the game's weight (`subscreen_extra_glyphs.py` TAB c o r d y i W, LEAF a c b r j), c-acute / n-acute
  are built from c / n + acute (`menu.py` MARKED; this also changed PAL's `pl_test.tbtr`, rebuilt and seen), and
  `usa_tbtx.py` sets `OWN_FIRST` / empties `NUDGE`.
- **USA disc, testing languages: the lists' item and event names (2026-12-04).** The USA overlays keep the names as
  on PAL but in their own glyph encoding (ASCII - 32 up to "?", ASCII - 33 from "A"; table of 201 five-byte records at
  0x17ABC of `DSPSUB.BIN`, 0xE718 of `DSPSUB3.BIN`, 0x5A08 of `DSPSUB2.BIN`); the 8x16 list font sits in the Select page
  (VRAM (64,0), v 152 / 168 / 184), which has no free cells and no accented letters. `subscreen_text.py` has a `USA`
  mode (set by `usa_text.py`, which maps the patch's PAL English keys, `USA_NAMES` for the seven worded differently);
  a patch's own letters are glyphs `USA_NEW` (0x400) + k (`usa_chars`), which the port draws from 8x16 cells at
  (128,56) of the next page, between two draw modes (port/fixes.txt, `subScreenDrawString`), and `usa_tbtx.py` draws
  those cells (Polish built from the font's letters, Armenian from the free font). Seen headless in pl and hy: item
  list and event list. PAL build rebuilt and its Select page seen unchanged.
  The warp popup's place names came next (same day): the small 8x8 font of the page at (128,0), digits 90.., "A".."F"
  100.., everything else ASCII + 74, -3 line breaks; all 83 PAL keys exist on USA without the trailing break.
  `subscreen_text.apply_places_usa` repacks them; own letters are glyphs 0x800 + k (8x8 cells) or 0xC00 + k (8x16
  cells, Armenian's tall capitals with PAL's taller line step) drawn by the pack from (160,0). Seen headless with a
  poked Charity Wings (`--poke 5200:8009C60C:1:2 --poke 5200:8009C50C:7:1`, Select, Cross x4) in pl and hy; PAL's same
  popup seen unchanged in both. Not done: the
  second-screen panel with these glyphs, the wide-line spreading of PAL's popup (port_str_fit) on the USA twin.
- **USA disc, testing languages: the title screen (2026-12-04), done.** `menu_text.apply_usa_title` (called by
  `usa_text.py` before `apply_usa`): the patch's PAL "title" strings 0 and 2 with their palettes, rewritten in place
  ({96 + k} = `TITLE_TOKENS`, {176} = glyph 108, the (x) button; the palette pointers are the five words after the
  palette bytes, 24 bytes of room each). The font's page is at VRAM **(384,0)** (tpage 6; `SYSTEM/A000131.000`), free
  from v 216. Own letters, and the plain ones the page only has without a rim (J Z Y l u b), take the records of
  unused marks (`USA_TITLE_FREE`), repointed to cells `usa_tbtx.py` draws at (384,216): 8 px wide, 12 for Armenian.
  String 0 is drawn from a fixed x, so spaces go in front of a shorter line. The carousel's USA twins got PAL's
  --gfx-loc hooks (arrows follow the word, 12 px letters). Seen headless in pl and hy: the three menu words and the
  press-start line. Not done: the orange box PAL draws behind the letters was not looked at.
- **Android: "cannot open /proc/self/fd/134" when adding a game (2026-12-04, reported by the user on 0.9.0 with the
  USA .bin).** The launcher passes a picked document as `/proc/self/fd/N` and the native disc check reopened it by
  path, which fails where the app may not open the file itself. `port2/android/disccheck.c` `img_fopen` (also the
  .7z reader) and `port_chd_open` now fall back to a duplicate of the descriptor, rewound; the message carries the
  OS error. Tested on PC only: the helper as an unprivileged user on a file it cannot reopen (plain fopen: Permission
  denied; the fallback reads and seeks), the PC build of the disc check compiles. Not confirmed on the device.
- **USA disc, testing languages: the memory card screen's boxes (2026-12-04).** The USA message box
  (`func_800EAD70_scus94236.c`) has a fixed size per message; with a text patch it now fits the text as on PAL (the
  widest line plus 16 px; before: a multiple of 16, 160 at least, which the user found too wide), and the Yes / No
  highlight sits on the chosen word (`port_mc_yesno`, which now knows the USA space glyph 106 and a patch's own
  glyphs from 0x800; with tall letters it follows the 14-px lines and is 16 high). The small fonts' capital Z-dot
  keeps 7 rows under a one-row dot (it read as the small letter; `lang_tbtx.py` and `usa_tbtx.py`, both Polish packs
  rebuilt). Seen headless on the load screen with a card of fake saves (`tools/test_save_import.py` `fake_save`,
  product code changed to BASCUS-94236): message 16 with both choices, the list's place names, pl and hy on USA, pl
  on PAL. The messages 2, 4, 7 and 12 were seen too, forced with a temporary getenv rule (not committed): 12, the
  format question, was still English because `apply_card_usa` only repacked strings of up to 64 glyphs (`_is_str`);
  the message table's own 20 strings are now always targets, and both `_usa.tpatch` files were rebuilt. Not seen:
  the save screen (SAVE word). The box is 9 px a line high (the line pitch; it was 8) plus 4 under a Yes / No line: the
  user found the choices of the Polish format question stuck to the frame. With tall letters (Armenian) 4 more under
  the text and 8 under a Yes / No line, for the same reason.
- **Save list with tall letters: taller slot boxes (2026-12-04, PAL and USA).** The user found the Armenian place
  names stuck to the slot's bottom edge (and to the icon above when raised), and asked for bigger boxes: with a font
  of 8x16 cells the slot boxes and the selection frame are 4 px taller (`port_mc_grow`, fixes.txt: the box sprites
  repeat their plain rows 24..27), the wallpaper part in front of the list's lower edge starts 4 px lower, the rows
  stay 40 px apart. Seen headless in Armenian on both discs (three saves, first slot selected); the Polish USA list
  is pixel-identical to before. Not seen: a card with more than three saves (scrolling), the save screen.
- **USA disc, testing languages: in the launchers (2026-12-04).** `patches/pl_test_usa.tpatch` / `.tbtr` and
  `hy_test_usa.*` are committed (rebuild them when the translation JSON, `usa_text.py` or `usa_tbtx.py` change:
  docs/PORT.md "Testing languages"). PC launcher: a USA game's language box lists English and the testing languages
  (`test_lang_suffix`, the same `test_lang` setting; `tools/test_port_launcher.py` covers it), bundled by
  port2-exe.yml. Android: a USA game's language row (`lang_usa`, `buildArgsOther`); the APK already takes every
  `patches/*.tpatch` / `*.tbtr`. Not run: the Android launcher's render test, any device. No dubbed intro on USA.
- **USA disc, testing languages: the Status page's sprite words (2026-12-04), done.** "statusLabels" goes into the
  header padding of `SCUS_942.36` (`usa_text.py`, `subscreen_text.apply_status` with the USA glyphs; the frames are
  PAL's: Next 31, Normal 36...), `port_tpatch_install_status` reads that file on the USA build, and the hook in
  subScreenDrawSprite.c takes the font's page from `port_status_dp` (PAL: the next page; USA: the sprites' own).
  Seen headless in pl and hy (Next, Normal). "Experience" stays a picture, as on PAL. The map page's names were
  already right. PAL rebuilt, its Status page not rendered again (same constants).
- **USA disc, testing languages: the loading word, LOAD / SAVE and TRY AGAIN (2026-12-04).** The USA disc has
  PAL's pictures under other names: the loading page `SYSTEM/A00030.000` is byte for byte PAL's `A00900.000`, HUD
  `A00003.GAM` is PAL's `A10003.GAM`, and the memory card page is the first 768 texels of each row of
  `SYSTEM/A00017.000` (512 bytes a row; the small font's page is its last quarter), same u / v and VRAM place as
  PAL's `A00400.000`. So `usa_tbtx.py` feeds those to `newlangs.py` and the rects, keys and code hooks are PAL's
  (the sources with the hooks are shared). Seen headless in pl and hy: the loading word and the card screen's LOAD
  word. TRY AGAIN seen later in pl and hy (USA debug select: PAL's pokes 0xC98 lower, `--poke 900:1F8001B4:1 --poke
  1250:8009BCC8:AREA:2 --poke 1250:8009BCCA:SECTION:2 --pad-script 1000:start,1300:circle:3`, death with `--poke
  1700:8009BCA0:2:1`). Not seen: SAVE (same code path as PAL's).
- **USA disc, testing languages: the controls screen (2026-12-04), done.** Its words are pictures on the USA disc
  (`BUTTON_CONFIG_SEL_SPRITES[6]` at 0x800EA2A4: the layout name or letter, then the four actions, told apart by
  their u: 144 Menu, 96 Attack, 48 Jump, 184 Special; the first of `BUTTON_CONFIG_SPRITES` is the title), so options
  strings 5 and 0x18..0x1C never showed. Under `--gfx-loc` with a text patch the USA twin
  (`func_800E8570_scus94236.c`, port/fixes.txt) draws those strings with the font, as PAL's code does; a box grows
  to its word in 8 px slices (left box to the left, right ones clamped to x 320, covered connector pieces left out)
  and the green name box follows the name (`port_opt_name_box`). Seen headless in pl and hy, patterns Standard and
  B; the English screen is untouched (no text patch).
- **USA disc, testing languages: the options screens (2026-12-04), done.**
  `menu_text.apply_usa` (called by `usa_text.py`): the patch's PAL "options" texts ({96 + k} / {264 + k} are the
  letters of `USA_TOKENS`), own letters on the records no string uses (`usa_plan`), cells drawn by `usa_tbtx.py` at
  (576,144) (big) and (162,104) (small; 8x16 for Armenian), "cursorRects" 16 px higher. A record byte 0x80 must be
  avoided: the port takes an aligned 0x80xxxxxx word of the overlay's data for a pointer (v 128 broke two letters).
  Seen headless: the options page and screen adjust in pl and hy; PAL's still builds and renders.
- **USA disc, testing languages: options and title screens, facts found (2026-12-04).**
  `SYSTEM/OPTSUB00.BIN` loads at 0x800E7388 (as the DSPSUB files). TITLE_STRINGS[5] at file 0x2908, OPTIONS_STRINGS[45]
  at 0x2980 (same order as PAL's; PAL's `TS_TO_OPTIONS` 0x30 is 0x78 here, so `menu_text.Layout` does not find them).
  Title font: 106 five-byte records at 0x1FC0 (8x16 cells, v 152.. of the page at VRAM (384,0), `SYSTEM/A000131.000`,
  128 bytes a row; its outlined letters exist only for the English words). Options font: 170 records at 0x22C0: 0..89
  the big 8x16 font (the list font's encoding: ASCII - 32 up to "?", ASCII - 33 from "A"; page at (576,0),
  `SYSTEM/A00029A.000`, v 0 / 16 / 32, rows from v 128 free), 90..169 the small 8x8 font ("0".."~" as 90 + ASCII - 0x30,
  169 a space) of the help lines and the controls screen, drawn with tpage 2 (VRAM (128,0), the layout of the DSP small
  font). Strings end with -3, -1. The tables cannot grow, but unused records can be repointed in the file (big: the
  punctuation; small: ; < = > ? @ [ \ ] ^ _ ` { | } ~), so no code hook is needed, only the pack's cells and the
  `port_tex_patch_has` calls (titleDrawString.c is shared with PAL). The patches' PAL specs use PAL glyph ids ({96}.. =
  the pack's cells there) and need a mapping. Headless: `--skip-movies` reaches the title at frame ~900;
  `--pad-script 950:right:4,1050:right:4,1150:right:4,1300:cross:4` opens the options (frame 1600).
- **USA disc, testing languages: the memory card screen (2026-12-04).** `SYSTEM/DSPSUB2.BIN`: the same small font
  and encoding as the warp popup's; a table of 20 messages (PAL's first 20, same order) and one of 136 locations whose
  132 distinct strings are PAL's 132 indices in address order. `subscreen_text.apply_card_usa` packs all touched
  pools together (a text longer than its own pool fits); PAL's button glyphs {0xA8..0xAB} are 197..200. The page is at
  VRAM (256,0) on that screen: the pack's cells again at (288,0). port/fixes.txt on the USA twins: own glyphs and the
  tall line step in `subScreenDrawString_scus94236.c`, a footer wider than the screen broken before its second
  button, and the message box sized from the text when a text patch is loaded (the disc's frames are fixed per
  message; the user saw them too wide). Seen headless (pause, Load Game, Yes): the "no saves" message and the footer
  in pl and hy. Not seen: the other messages, the save list's location names, the Yes / No boxes.
- **USA disc, testing languages: the sub-screens' message banks (2026-12-04).** `usa_text.py` applies a patch's
  `eventDescriptions` / `itemDescriptions` (PAL `SYSTEM/D0SPSUB.BIN`, `D0SPSUB3.BIN` -> USA `SYSTEM/DSPSUB.BIN`,
  `DSPSUB3.BIN`, `MENU_FILES`) with `subscreen_text.apply_descriptions`, in the banks' own room, and the `.tpatch`
  carries both files (49 files, 10581 texts; Polish still without a stored glyph bitmap). Seen headless with the
  Polish patch: Select -> Item -> Use item on the pants gives the equip notice in Polish. Not seen: the event hints'
  balloon, "View". Still English in that render, i.e. the work left: the Select screen's tabs and leaf buttons (graphics), the list names (USA list strings are s16 glyphs
  = ASCII - 33, not PAL's latin-1 + 140, and the USA font page has no accented cells: `apply_names` /
  `apply_event_names` / `apply_places` fail on the USA files as they are), memory card, options, loading word.
  USA files of the pages the graphics pack redraws (found by content, 2026-12-04; PAL -> USA): HUD page with the
  pause strip `SYSTEM/A10003.GAM` -> `A00003.GAM` (same texels); loading word `A00900.000` -> `A00030.000` (same);
  options labels font `A00804.000` -> `A00029A.000` (same page, most bands identical); Select page `A10301.000` and
  list font page `A00401.000` -> both inside `A00014.000` (rows of 384 bytes: three pages side by side), `A00021.000`
  (256 a row) and `A00023.000` (128 a row, two pages one over the other): the Select page's rows are at the same v,
  the list font's rows are 48 lower in PAL (PAL v 64 capitals = USA v 16 of the second page; some rows 8 texels to
  the right), and the USA page has no accented rows. The title screen font `A00204.000` has no USA twin by content.
  Where each USA screen uploads these pages, and the USA glyph tables, are not looked up yet.
- **USA disc, testing languages: event titles too (2026-12-04).** `usa_text.py` now writes the CFNT999B bank with the
  layout tail of the free-form titles, and the USA `spawnEventTitle` got the PAL `#ifdef PORT2` block through
  `port/fixes.txt` (tiles from `port_title_layout`, which reads the USA banner tables `D_800774F8` / `D_80077508`).
  The 24 px font lacks Z, j, i-acute, o-acute and '-' on the USA disc: `tools/usa_glyphs24.json` (made by
  `tools/usa_glyph_recipes.py PAL_DATA USA_DATA`) writes each as the PAL disc draws it out of spans of rows of USA
  24 px glyphs (coordinates only, at most 3 spans a row), `add_title_glyphs` builds them, and the `.tpatch` carries
  them as a new op 3 (SPANS, `tpatch.c`). Polish patch: 9971 texts in 47 files, no glyph bitmap stored; Armenian: its
  own drawn letters as on PAL. Seen headless: "Rozwiej mgle" / the Armenian title of event 2 flying in (`--title
  2000:2`), the completed banner in both. Known and not mine: the title tiles have an orange box behind each letter
  in the USA build, in English and without any patch as well (compared with the fix line removed: identical frames);
  not looked into yet. Next: the sub-screen banks of `SYSTEM/DSPSUB.BIN`, memory card / options / pause texts, the
  graphics recipe, the launchers.
- **USA disc, testing languages: the dialogues run in the game (2026-12-04).** `tools/usa_text.py tpatch data_usa
  PATCH.json -o OUT.tpatch` compiles a patch for the USA port in tpatch_build's format with one addition: a name ending
  in "|gam" is a GAM file taken unpacked (source: the unpacked bytes; rebuilt file: the operations make the unpacked
  container, checked by sha1, and `tpatch.c` packs it again with a C twin of `gam_py.encode`, byte-identical on the 27
  containers). Containers that need more sectors get a second range past the disc's end, and `port_tpatch_fix_links`
  (now also in the USA build; the table is game memory there) follows them. The acute rows of the 8 px letters, which no
  USA glyph has, go inside the GLYPH op (row code 0xFE: the row's nibbles), so the Polish patch holds no glyph bitmap;
  the Armenian one holds its own drawn letters, as on PAL. `--text-patch` is accepted by the USA build (JP still
  ignores it). Seen headless on the PC (`build/port2-scus94236/tombi2 --data data_usa --text-patch ...`): the old
  man's opening talk in Polish and Armenian, nine boxes each; PAL with `pl_test.tpatch` still applies (113 files).
  No USA `.tpatch` is committed or offered by a launcher yet. Still to do, in order: event titles (CFNT999B bank; the
  24 px font lacks j q Q X Z 2 3 4 6 7 9), the sub-screen banks of `SYSTEM/DSPSUB.BIN`, memory card / options / pause
  texts, the graphics recipe against USA files, the launchers' USA options, then the Windows / Android USA builds.
- **Started (2026-12-04, asked by the user): the testing languages (pl, hy) on the USA disc.** Findings so far, nothing
  built yet:
  - The USA build ignores `--text-patch` (runtime/main.c, `!PORT_VERSION_PAL`) and a `.tpatch` is a delta against the
    PAL files, so nothing of today's patches applies to a USA disc.
  - USA dialogue banks are the same WFM3 format, one section of a GAM-compressed container (`AREAnn/D*.GAM`,
    `A0xx.GAM`) or inside `SYSTEM/DSPSUB*.BIN`. Checked on `AREA00/D003.GAM` with `SYS/LDAR00.BIN`: the unpacked file is
    the sections of the load list one after another (20-byte entries, type in the top byte of the word at +4, size at
    +12, 4-aligned; file index -1 = the next section of the same file), the bank is the type 0xD0 section (offset
    0x4578C = the sum of the sizes before it, size 0x8A7C) and the sizes add up to the file's 0x50000. So a rebuilt bank
    means: splice the section, write its new size in the list, repack the GAM (`tools/gam_py.py` pack / unpack round
    trips on USA files; it does not reproduce the disc's bytes).
  - PAL English and USA banks pair 1:1 by bank and index (docs/USA.md "English text: USA vs PAL"), and
    `tools/wfm_charmap_usa.json` names the retouched USA glyphs, so the patch JSON's edits can be encoded against the
    USA banks (glyphs must come from the USA disc: a USA owner has no PAL files).
  - Checked: `wfm_py.decode` / `encode` round-trip a USA bank byte for byte and, with `wfm_charmap_usa.json` merged into
    the character table, its dialogues read as text. All 19 USA area banks pair with one PAL English file by dialogue
    count and control-code skeleton (D003 = MFNT000B, D303 = MFNT001B, AREA01/A008 = MFNT010B ... AREA19/D208 =
    MFNT190B; the 24 px title bank, in 21 files, = CFNT999B), and the two banks of `SYSTEM/DSPSUB.BIN` (205 and 200
    entries) are the sub-screens' description banks.
  - `tools/usa_text.py` (first stage, dev side): `list` / `dump` read the 48 banks of 28 area files; `build USA_FS
    PATCH.json OUT` encodes a patch's edits into the USA dialogue banks, splices them, fixes the load-list sizes and
    repacks the containers. Both testing patches build (7115 dialogues in 27 banks each, every new bank reads back
    from the written containers; the 24 px title bank is skipped). A bank's size comes from the load list (its header
    has no end, and a last dialogue without a terminator makes a longer slice decode too). The USA disc is English
    only, so the letters PAL borrows from its other languages are built from USA glyph rows as the PAL disc draws them
    (`add_missing`, compared bitmap by bitmap with PAL: identical): o-acute 16 px (the 'o' plus row 4 of 'd' moved 2
    and 3 px left), o-acute 8 px (the 'o' one row lower; its two accent rows exist in no USA glyph, so those six
    pixels are written in the code, with the user's go-ahead "replicate it with code"), the 8 px '-' (the bar of '+')
    and the 8 px 'Z' (rows of 'P', the apostrophe and '+'). Nothing of this has run in the game yet.
  - Plan, what is left: (2) `.tpatch` sources / outputs that are GAM sections (the C side unpacks, and writes a stored,
    all-literal GAM), the load-list sizes and the file table in `SCUS_942.36`; (3) `--text-patch` enabled in the USA
    build, dialogue first; (4) then the rest, each a PAL-offset tool today: event titles, sub-screen lists and
    descriptions (DSPSUB), memory card and options screens, the pause strip, the graphics recipe (`.tbtr`), and the
    launchers' USA options (`game_library.VERSIONS[...]["text_patches"]`, Android `buildArgsOther`).
- **Android launcher by touch, after a tester's report (2026-12-04, on master, not released; Robolectric renders and
  taps only, not on a device):** a tap on a "◀ value ▶" row always gave the next value (the tap handler rebuilt the
  items before reading the row's rectangle), so a tap on the left arrow at the last value wrapped to the first; and the
  left arrow was glued to the value's text, so it moved with every change. Now the value sits centred in a slot of a
  fixed width with an arrow at each end (`Item.v0/v1`, `LauncherView.row`, `drawCustom`); a tap on the slot's left half
  is "previous", anywhere else on the row "next". The rail is drawn at the screen's left edge on screens wider than
  16:9 (phones) instead of floating with the centred 1280x720 canvas. A flat page with more rows than fit (Extras: 14) now scrolls (`drawPage`, the pad-mapping list's `listScroll`) instead of squeezing its rows. Asked by the user: the Extras page's cut-content items 2-6 (letter, board, berries, bubble, titles) live in a section of their own (`CUT_MORE`, `extrasMore`, the row "More cut content…" with how many are on; B / Back returns); the PC launcher is unchanged. `render.py --size WxH --test taps` renders a
  phone shape and prints the taps. Open: the user finds the texts small on a phone (the canvas scales with the screen's
  height; larger text needs pages that scroll), and asks for the testing languages on the USA disc (PAL-only today:
  the .tpatch is built against the PAL files and the USA game gets no text patch arguments).
- **Open, a guess fixed on master (2026-12-04): v0.8.8 does not start on a OnePlus 7T Pro (Android 12, arm64)**
  with the USA disc: `FATAL: no data/manifest.txt` although the loader had just read that manifest (a tester's log).
  The wasm2c host opens "/" for reading as the one WASI preopen (`port2/wasm/host.c`); if a device refuses that,
  every file open of the game fails. It now falls back to a path-only handle (`O_PATH`) and logs it. Checked on PC
  only by forcing the branch (`PORT_W2C_ROOT_OPATH=1`: same frames). **Not confirmed as the cause**: it could also
  be specific to the USA library; ask for a new log after the next version (the line `wasm host: "/" does not open
  for reading` tells), and whether the PAL disc starts on that phone.
- **Fixed on master, not released (2026-12-04, after v0.8.8): green highlight boxes that did not follow a text
  patch's words** (the user's photo: Polish "Czy chcesz nadpisać?" with the green over half of "Nie").
  * Memory card screen, the Yes / No of messages 7 (overwrite), 12 (format) and 16 (new block): the retail tile
    rects are fixed for the disc's words; `port_mc_yesno` (runtime/mcprop.c, port/fixes.txt on memCardDrawMessage)
    puts the tile on the chosen word when it is not inside the retail rect. The Polish texts of those boxes were
    also centred (`patches/pl_test.*` rebuilt).
  * Controls screen, the box of the layout name: 64 px in the code; "Standard" / the Armenian name (8 glyphs) ran
    out of it. `port_opt_name_box` makes it as wide as the name (Spanish keeps its own rule).
  * Checked and fine: the options screen (per-language `cursorRects`), the pause / Select menus, the item list.
    By the code, text-independent (full-row bars): the item popup menu, the event list. The slot-select tile is
    not shown in the port.
  Seen on PC only (i386 headless; the three memory card boxes forced with gdb on the load screen: `break
  *D0SPSUB2_memCardDrawMessage`, set the argument and MEMCARD_YESNO_CURSOR); the wasm2c build compiles with it.
- **Fixed on master, not released (2026-12-04): the fog-clearing movie flickered on Android with `--fps unlimited`**
  (the user's report; his log: Retroid Pocket Nova, 120 Hz panel, software renderer, `--hz 60 --fps unlimited`).
  That movie is shown in the 15-bit mode (pictures uploaded into the two display buffers), so the interpolation
  (`port2/shims/hfr.inc` `hfr_sync`) took the last game frames recorded for the two buffers as the displayed
  frames and replayed them over every other present. A picture uploaded into the displayed area after the last
  record that drew there now makes the present plain. Reproduced and checked on PC only (`--window --renderer soft
  --fps unlimited --dump-presents`, i386 and wasm2c: 100 jumps between the movie and the stale frame before, none
  after; gameplay still interpolates); **not on a device**. The intro was never affected (24-bit mode).
- **Fixed on master, not released (2026-12-04): the testing languages had no "leave the game" entry in the Start
  menu** (the user, on Android: the only way out was closing the app). The patches now carry it (`pauseQuit`,
  docs/PORT.md "Back to the launcher"); the strip got one more letter each, so `patches/*_test.tpatch` and
  `*_test.tbtr` were rebuilt. Seen on PC (headless, i386 and wasm2c: the menu, the question, Yes ends the game with
  status 0); not on a device. The app's log (`tombi.log` in the app's files dir) survives closing the app: it is
  only rotated at the next game start.
- **For the next version: the Android launcher's update row installs the update itself (the user, 2026-12-04).**
  Implemented (docs/PORT.md "Android: the update row installs the update"): download of the release's
  `-android.apk` with progress on the row, then a `PackageInstaller` session; fallback to the release page on any
  failure. Tested on PC with Robolectric (`render.py --test testUpdate`), **not on a device**: the first real
  check is updating from the build that carries this to a later release (v0.8.7 does not have it, so the test
  needs this build installed first, signed with the release key).
- **The redraws in all eight disc languages are native (2026-12-09, the user: "they should be done in C").**
  `port2/shims/gfx_es.c` now builds NOW LOADING, LOAD / SAVE and TRY AGAIN for every `--lang 1-8` at startup
  (`port_gfx_es_load(lang)`, `port_gfx_redraw` gates the three fixes.txt rules), byte-identical to
  `tools/gfx_es` `build(..., lang=N)` for all eight (gcc / clang, -O0..-O3, 32 / 64 bit). No launcher work: PC,
  Android and the other platforms get them from the port itself. Why they were Python only: they were designed on the
  preview page in Python (2026-12-01/02) and marked work in progress; only Spanish had been ported (2026-10-31).
  1:1: the loading word and TRY AGAIN were drawn stretched by one texel (the game's quads map u0..u0+w-1 over w
  pixels: one column and one row doubled mid-sprite, Spanish too since 2026-10); their quads now run to u0+w / v0+h,
  and a loading word wider than CARGANDO ends where CARGANDO ends (CHARGEMENT reached the screen edge). Checked:
  i386 and `build/wasm/tombi2w` headless renders of the loading screen, the title's load screen and a forced game
  over in all eight languages, every sprite at rest pixel-exact against its texture (script: palette-index ->
  colour consistency at a 1:1 offset), wasm frames identical to i386. Not checked: the SAVE word in a real save (same
  SPRT path as LOAD), the OpenGL renderer (xvfb GL hangs at start in this container), the device.
  The Select-menu labels of the other languages are still proposals only (`tools/gfx_preview/menu.py`).
- Port: `--gfx-loc` draws the redraws of a `--patch-tex` pack at any `--lang` (the rules are gated on `port_gfx_loc`;
  the loading word takes its size from the rect).
- Polish as the proof of a new language (the port runs it as English + a text patch, no language is replaced):
  `patches/pl_test.*` (opening talk, first event title, title screen). Polish letters: dialogue fonts (8 / 16 px) and
  the event title font (24 px) in `tools/wfm_py.py` (`_synth_polish`, every row a disc glyph row, so the `.tpatch`
  ships no pixels); title-screen capitals drawn over unused cells of the title font page by
  `tools/gfx_preview/lang_tbtx.py` (written `{96}`..`{103}` in the patch). Checked in headless PC renders only.
  Run: `python3 tools/gfx_preview/lang_tbtx.py pl.tbtx pl`, then
  `--lang 0 --text-patch patches/pl_test.tombipatch.json --patch-tex pl.tbtx --gfx-loc`.
- Polish options screens too (`menus.options` + `cursorRects` of the test patch): the eight capitals of the options
  font (SYSTEM/A00804.000 at VRAM (576,0)) over its unused cells, built like the disc's own O-acute. The small help
  font (page at VRAM (128,0), shared bit planes) has no Polish letters yet: those lines use words without them.
- Armenian the same way (`patches/hy_test.*`, `lang_tbtx.py ... hy`): a script the disc has no letter of, so its
  letters are drawn from a free system font (DejaVu Sans Mono: one 8 px cell a letter) by `wfm_py._synth_armenian`
  (16 px dialogue greys, 24 px outlined titles) and go into the `.tpatch` as literals (`"ownGlyphs": true`); the result
  depends on the font file installed. The 16 px dialogue letters are a semibold (the regular and the bold faces half and
  half, the font has no such face) drawn 8x and reduced to the 8x16 cell, with a wide grey fade on every side of the
  strokes as the disc's letters have (anti-aliasing, not a shade on one side) (baseline on row 12, x-height 8 rows;
  the first draft, the regular face at 13 px, was two rows lower and one pixel thin; then the bold face; the user
  picked the semibold with the wider fade from real renders). The marks inside
  a word (4 px advance) keep the cell's row size in their bitmap: the glyph header's first word is the row size in
  16-bit words (wfm_py calls it `clut`), not the advance, and a bitmap packed 4 px a row made the game read every
  other row and then the next glyph's data (a stray green pixel under the mark). Seen in PC headless renders of the
  opening talk only. The wording is a draft that needs a native speaker.
- Armenian options screens (`menus.options`, `optionsFont`, `cursorRects` of `hy_test`): capitals drawn from the free
  font for the labels' font, and for the help lines' small font as 8x16 letters over two rows of its 8x8 cells (8x8
  was unreadable; `"optionsFont"` makes those records 16 tall). That page shares its texels with another picture:
  the rect keeps value 14 as background and the frames differ from before only inside the help lines.
- Full translation of the dialogue text, both languages (2026-12-02): `patches/pl_test.*` and `patches/hy_test.*` now
  hold every dialogue and event title (8542 entries each = 1313 unique dialogue texts + 136 titles; glossaries in
  `patches/lang/`). Made with `tools/lang_kit.py` (export the unique English texts in chunks with the improved Spanish
  text as context / check a chunk with check_text_patch's rules / merge into a patch's `edits`): one agent per language
  wrote the glossary, the titles and chunk 0, nine more translated the other chunks against the glossary.
  check_text_patch: 0 problems for both. Build with `tools/tpatch_build.py ... --max-literal 131072` (the texts are our
  own, the default cap is for small patches). Seen in game (headless): the opening talk and the first event title only.
  The wording is machine-made and unreviewed; Armenian cannot be judged here.
- Port fix found on the way: MAIN0's file table is compiled in, so with `--lang 0` a patched file bigger than its
  original sectors was read cut (event titles stored past the cut drew as glyph 0). `port_tpatch_fix_links`
  (shims/tpatch.c) makes the table follow the rebuilt files' place and size.
- Menus of the two languages (2026-12-02), all through `--gfx-loc` + the pack of `tools/gfx_preview/lang_tbtx.py`:
  * pause / Select menu: the words in `menus."EXE/MAIN0.EXE"` (`pauseStrip` + `pause`, tools/pause_text.py
    apply_strip); the pack draws the letters over the strip, the port installs the lists from the patch's rebuilt
    EXE/MAIN0.EXE at start (shims/tpatch.c port_tpatch_install_pause) and takes glyph places from the codes;
  * sub-screen lists (item / event / place names of SYSTEM/D0SPSUB.BIN and D0SPSUB3.BIN): `lang_kit.py lists` fills
    them from the titles and item entries the patch already translates plus `patches/lang/<lang>_list_names.json`
    (88 names); the letters go over cells of the list font (`listChars`; Armenian also takes the small Latin
    letters' row). Six place names were shortened to fit pools that cannot be repacked.
  Seen in game (headless): both menus, the item and event lists with the first entries.
  * the Select screen's plank and leaf labels (pictures): the pack rewrites each label's rect of the screen's page
    (SYSTEM/A10301.000 at VRAM (64,0)) with menu.py's composer and its NEW words; seen in game in both languages.
  * the event / item descriptions (the hint boxes of the lists; `eventDescriptions` / `itemDescriptions` of D0SPSUB
    and D0SPSUB3): 281 unique texts each, `tools/lang_kit.py descs-export / descs-check / descs-merge`, sources in
    `patches/lang/{pl,hy}_descriptions.json`. Needed a port fix: `port_wfm3_len` (port2/runtime/ovl.c) walked the
    glyph table past the header's glyph count, so a grown first bank left the second bank open to relocation
    (garbled hint boxes). Seen in game in both languages.
  * the memory card screen's texts (`messages`, `locations`, `cardChars` of D0SPSUB2; `lang_kit.py card`, sources in
    `patches/lang/{pl,hy}_card.json`). `tools/memcard_text.py` now finds the tables of all nine disc languages.
    The screen draws its 8x8 font from tpage 4: the same page as SYSTEM/A00401.000 (A00501.000) but loaded at VRAM
    (256,0), so the pack's rects are at (256,24) (Polish, 16 letters) and (256,8) (Armenian, capitals for both
    cases). The Armenian letters are cells two rows tall (8x16, letter 7x11): the patch's `font` records give the
    glyphs 0x20.. h 16, and fixes.txt rules on memCardDrawString / memCardDrawMessage (active when glyph 0x20 has
    h 16) put the 8x8 glyphs on the letters' baseline, make a line 15 px instead of 9 and move the Yes / No
    highlight down with its line; the one-line place names of the save list sit 2 px higher, inside the row.
  * the memory card screen's title word (LOAD / SAVE) and TRY AGAIN, as `tools/gfx_preview/newlangs.py` draws them,
    in the pack at the Spanish rects ((64,160) / (64,176) and (279,479)); the title rule of fixes.txt takes the
    word's width from the rect, and a word that reaches the message box moves the box, its text and the Yes / No
    highlight right (`port_mc_box_dx`, port2/runtime/mcprop.c; with the Spanish words too).
    Seen in headless PC renders, both languages: the save list with place names (a card of fake saves made with
    tools/test_save_import.py `fake_save`), the messages 4, 7, 12, 14, 16 under the LOAD and SAVE words (forced
    with temporary getenv rules, not committed), TRY AGAIN (a death forced with `--poke 1700:8009C938:2:1` after
    the debug select). The Spanish load screen was looked at after the box rule too (CARGAR, the box 8 px right).
    The other seven disc languages too, each with a pack of its `tools/gfx_es/cargar_guardar.py` words (`--lang N
    --patch-tex PACK --gfx-loc`): load, and save with the overwrite / format questions; no word touches its box and
    the highlight is on Yes. A word wider than its slot (ENREGISTRER 84 px, CARREGAR 76 px) started left of the
    screen edge: the title rule now keeps it at x >= 2.
  * the place names of the Select menu's small font (the warp popups of the bells / Baron / the Wings: region list
    and place list; `placeNames` of D0SPSUB and D0SPSUB3, 83 strings): `tools/lang_kit.py places PATCH CARD.json
    [--chars JSON] [--font JSON]` takes each from the name the patch already has (lists, CARD.json "places"), one
    line up to 16 letters, else two. `apply_places` falls back to packing all touched runs together when a name
    does not fit its own run (Spanish output byte-identical). The small font is the page of the memory card's, at
    VRAM (128,0) here: Polish letters in a rect at (128,24); Armenian tall cells at (128,8) and (174,24) with the
    patch's `popupFont` records (`subscreen_text.apply_font`) and `cardChars`. fixes.txt: a string with tall letters
    has lines 14 px apart and its 8x8 glyphs on the letters' baseline; each popup entry has its own height (16 px,
    30 px with a line break; `port_pop_h`; a new language with 8 px letters, Polish: 16 px, 26 px with a line break, the text at the
    top of its row so every name has the same 8 px under it, `port_pop_dy`; the disc's languages keep the uniform
    16 / 20 px rows). A popup line with more
    letters than the highlight bar holds (18; three Polish names have 19: "Sala Tysiącletniego", "Sala
    Milionletniego", "Sala 10000-letniego") is drawn with its letters spread over the bar's 144 px instead of 8 px
    each (`port_str_fit`, set by `subScreenDrawPopupMenu` around its strings); checked in a PC headless render with a
    forced popup ("Sala Tysiącletniego"), not through a real bell and not on the device.
    Seen in headless PC renders: the Status and Map pages (their place lines use the list font and were already
    translated), and the two popups in both languages with 5 and 11 regions, forced with temporary getenv rules
    (not committed) from `--menu 1700:7`; not reached by using a bell in a real save.
    The memory card screen has no slot choice in the port (card 2 is "no card"): "Checking..." goes straight to
    the file list (seen in a capture).
- Status page words that are sprites (done for both): "Next", "Normal" and the other bitten states ("Frog", "Banana",
  "Crying", "Fat") plus "Dwarf Language" are frames of the areas' `.GAM` sprite bank (one bank per area and language,
  letters of the sub-screen page; a frame cannot grow), so the patch does not rewrite them: `"statusLabels"` of the
  D0SPSUB spec stores the words as list-font strings in the padding of `EXE/MAIN0.EXE`'s header
  (`tools/subscreen_text.py` `status_block`), `port_tpatch_install_status` (port2/shims/tpatch.c) reads them, and
  `subScreenDrawSprite` draws the string in place of the frame (port/fixes.txt). A word with more letters than its
  frame starts 1 px to the right, and the gauge's number moves 3 px right when "Next" has more than 4 letters (Polish
  "Nast." touched the gauge, then the number). Checked in a PC headless render of the
  Status page only ("Nast." / "Normalny", "Հաջ." / "Սովորական"); the other five words were not seen in a render (they
  need a bitten state / the dwarf language event), and nothing on the device.
  The 8 px font of the WFM files (item names, "Used the" / "Equipped the" / "Acquired!" notices) takes its Armenian
  letters from a pixel font made for that size, Monocraft (SIL OFL 1.1; 5 px letters on a 6 px advance, both cases,
  its own pixels at its native 9 px size, then made bold the bitmap way: every pixel doubled to the right and two
  more pixels of advance (the whole 8 px cell: with one the bold letters touched), as the font's own bold faces are
  not on the pixel grid at 9 px; plus the disc letters'
  shade, a grey pixel, value 2, to the right of every stroke): `bash tools/fetch_pixel_font.sh` downloads it to `tools/fonts/`
  (git-ignored; only rebuilding the patch needs it, the `.tpatch` holds the letters), `wfm_py._pixel_font` finds it
  there or in `$TOMBI_PIXEL_FONT`, and without it the tool falls back to the first draft (both cases as 7x7 capitals
  from the system font). The Armenian full stop is not in Monocraft and keeps the system font's shape. Seen in a PC
  headless render of the "Equipped the Flail" notice only (item menu -> Use -> Flail). The memory card
  font is capitals only too, but tall.
- **In the PC launcher as testing languages (2026-12-03)**: "Polski (testing)" and "Հայերեն (testing)" at the end of
  the game language list (`TEST_LANGS`, setting `test_lang`; docs/PORT.md "Testing languages"). Play draws the
  graphics pack from data/ (`lang_tbtx.build`, now a module: no scratch folder, no fixed paths, fonts through
  `tools/port_fonts.py`) and starts `--text-patch patches/<l>_test.tpatch --patch-tex data/port_gfx_<l>.tbtx
  --gfx-loc`. Checked: the launcher's tests (`test_testing_language`), the packs byte-identical to the ones used all
  along (system fonts and the downloaded DejaVu 2.37), the game started headless with the launcher's own command line
  (title, opening talk, Status page, both languages), and a PyInstaller build on Linux of the generator alone with the
  bundled fonts. Not checked: the Windows exe (port2-exe.yml only runs on master), a real window, the device. The
  Android launcher does not have them. (Superseded the same day by the recipe below.)
- **Testing languages on every platform through a graphics recipe (2026-12-03)**: the pack is no longer drawn with
  Python at Play. `patches/<l>_test.tbtr` (made by `tools/tbtx_recipe.py` from the `lang_tbtx.py` pack) says which
  texels of which disc files make each rect, plus short literal fragments (4 % Polish, 7 % Armenian); the game
  rebuilds the pack at startup (`--gfx-recipe FILE`, `port2/shims/gfx_recipe.c`, source files checked by hash). The PC
  launcher passes `--text-patch <l>_test.tpatch --gfx-recipe <l>_test.tbtr --gfx-loc` (fonts and the generator are out
  of the exe), and the Android launcher now offers "Polski (testing)" / "Հայերեն (testing)" too (`LANG_N` -1 / -2,
  the two files from `assets/patches`). Checked on PC: i386 and wasm2c (`tombi2w`) frames identical to the
  `--patch-tex` runs, both languages; the PC launcher's tests; the Android launcher's row and `buildArgs()` in the
  Robolectric render (`render.py --test testLang`). Not checked: the device, the Windows exe in a real window.
- **Armenian on the device, the user's first report (2026-12-04, v0.8.6 on Android):**
  - No background music in the first area: fixed in the port (`cd_keep_seq`, docs/PORT.md "A grown text patch over
    the area's music sequence"): the bigger text files were loaded over the sound set's sequence. Checked with
    `--dump-audio` on PC (i386 and wasm2c, identical, music back; English and Polish dumps unchanged). Not yet on the
    device, not released.
  - The capture notice read "Գորտ քո՜նն է։" (name + suffix, no article): the suffix is now "՝ քո՜նն է։" in the 22
    dialogue files, so the bare name works ("Գորտ՝ քո՜նն է։"). The "Used" prefix could not take the same mark (its
    box is at the game's limit of 88) and stays. Unreviewed by a native speaker.
    Seen in a headless render (`--test-item 4600:4`: "Կատաղի մորիկ՝ քո՜նն է։"). The `.tpatch` is built with
    `--max-literal 131072` (about 40 minutes here).
  - "։" at the end of sentences is the Armenian full stop, as intended.
  - The item popup's box was wider than its text (the user): `port_fit_box` (src/printInfoMessage.c) only shrank
    the box to the text with `--lang 5`; now also with `--gfx-loc` (a language in testing: the widths are still the
    English tables'). Armenian "Կատաղի մորիկ՝ քո՜նն է։": 216 -> 187 px. Renders of Armenian, Polish and English
    (unchanged), i386; the wasm2c frame is identical. A change in `src/` reaches the port only after
    `PORT_STALE_FULL=warn cmake .` in build/port2 (the filtered sources are written at configure time).
  - **Open: the movies flicker badly on the device.** Not reproduced on PC: no alternating frames in `--dump-frames`
    of the logos, the title and the opening movie, i386 and wasm2c, with and without `--hz 60 --fit`, English and
    Armenian (the frames of both languages differ only where text is drawn). The user: it is the fog cutscene
    (movie 2, `--movie 4000:2`), the intro is fine, Android, only Armenian tried. That movie does not flicker on PC
    either: soft and GL, `--hz 60 --fit`, 4:3 and 16:9, soft with `--second-screen` (GL + second screen under xvfb
    dumps black frames: no test). So it is in the Android presentation, which the dumps do not show. Asked for the
    app log, the renderer, whether the bottom screen is on, and the same movie in a disc language.
  - Seen in the PC log: with Armenian the panel reads its names as garbage (no Armenian letters in the panel).
- Open: the comma shift was copied from Spanish; options / memory card / pause / Select menu fonts, the panel and the
  launchers have no Polish letters; the loading word uses a system font for the W (a draft); nothing native-reviewed;
  Armenian has only the graphics drafts.

0. **Nintendo 3DS port (branch `claude/wizardly-heisenberg-5fllxj`, tested by the user on an Old 3DS, 2026-11-13)**:
   `--renderer pica` (n3ds/pica_c3d.c + shims/gpu_pica.c), 60 Hz with frameskip, the panel on the bottom screen
   (no map tab on an Old 3DS, the game's HUD there: `--hud-bottom`), improved Spanish translation stored on the SD.
   Start screen (n3ds/main_3ds.c, L held at boot): language, movies (skip = straight to the title),
   50/60 Hz, picture 4:3 / wide (`--widescreen 5:3`, experimental, off by default) / 3D (`--stereo`, experimental).
   Drawn in the look of the title screen's OPTIONS (runtime/launcher_game.c: the Tomba squares SYSTEM/A00801.GAM +
   A00802, green on the top screen and yellow on the bottom one, the 8 x 16 font A00804 + A00803, the green bar, the
   fixed texts in the LOAD screen's cream message boxes, the keys hint with drawn arrows and an A key drawn like the black Thor buttons, the title logo A00202 at half size, Start touchable; the disc is opened before the game and closed again,
   port_cd_close), the plain DejaVu screen (n3ds/launcher_ui.c) when the disc cannot be read; PC preview
   `PORT_LAUNCHER_PREVIEW=DIR` (with `--second-screen`).
   The OPTIONS screen's music plays under it (SOUND/SND_SYS.WVD + S_SYS00.SEQ through shims/sound.c, fed to the
   DSP (ndsp) by the start screen's loop, its buffers given back before the game; the screens in VRAM, not linear memory; PC check: PORT_LAUNCHER_MUSIC_WAV=FILE with the preview, its envelope
   matched the game's own options music, r 0.83, same level); moving an option or its value plays the disc's language
   menu cursor sound (its boot program's second VAB, sound 0: SsUtKeyOnV(23, vab, 0, 0, 8, 0, 100, 100)).  Not yet seen
   on the console.
   Measured on the console: gameplay 58-60 vblank/s in most rooms (the mansion AREA04 ~52: game logic 14 ms), Baccus
   wide 59 (tiles of the top-down map copied by 32 x 32 cells, not decoded again).  Top-down map side strips (the map
   pieces past the game's 384-px window, which filled in as the camera moved): on the pica backend they are decoded
   straight from the map picture in RAM into two 256 slots of their own (gpu_pica.c pica_ws_strips, only when a piece
   changes, only its cells) instead of being written into the game's VRAM and back every frame (that was ~0.9 M
   instructions a frame on the PC's count, now ~0.2 M); frames identical to the VRAM way (PORT_WS_VRAM_STRIPS=1) in
   AREA05/02/08/19 s0, 460 frames compared.  Not yet measured on the console.  3D: the left eye is the game's picture, the right
   one the same batches drawn again by the GPU with a per-vertex shift (GTE SZ, else drawing order), in front of the
   screen too; ~52 in the first village with the slider up before the last present change (presents no longer wait
   for the GPU: not measured yet).  Open: the 3D's speed on the console; the PC syntax check for 3DS code uses
   devkitPro headers in a scratch folder (not in the repo).
0b. **LZ decoder fix (2026-11-17, docs/PORT.md "LZ overlap", not released yet).** `lzDecompress`'s overlapping copies
   were compiled as `memmove` (a `bcopy()` call the compilers treat as a builtin) and left stale buffer bytes: the
   colour specks of the Million-Year-Old Man's room (AREA02 s4, 11 bad CLUT entries), small VRAM differences in 57
   of 96 rooms, and the Sacred Fish of the Flower Tower (AREA13 s0) never spawning from the debug select. Fixed in
   `shims/libc.c` (`psx_bcopy`); that room's grey clear (it shows through 16 transparent palette entries) is drawn
   under the picture with `--widescreen` (`ws_under`, `shims/gpu.c`). Checked headless on PC only (software + GL,
   4:3 / 16:9, i386 and the wasm2c build); not tested on the device. Worth a play-through look at rooms that load
   LZ-to-RAM data, which the one-frame sweep does not cover.
0a. **Widescreen exits (2026-11-17, docs/PORT.md "Widescreen exits", `runtime/ws_exits.c`).** Moved to the wide
   edge, reviewed room by room with the user: AREA02 s1 (and the blossom village, which runs as 2:1), s5; AREA03 s1,
   s5; AREA04 s2; AREA05 s1/s3 (+ right side opened on both lanes, the back lane's fountain an obstacle; the wider notice-board box was dropped); AREA06 s1, s2 (+ right side; its
   beach strips are the other agent's, still off by default); AREA18 s1 both sides. Kept at 4:3 by the user: door
   exits (AREA00 s5, AREA01 s4, AREA03 s3, AREA09 s1, s3, AREA10 s3/s7 left) and the AREA09 s4/s5 stairs. The edge
   exits the headless sweep could not reach (AREA01 s1, AREA03 s0/s2/s4, AREA09 s0, AREA10 s2, AREA10 s3/s7 right)
   were shown to the user as room pictures: none needs a change (2026-11-17). The
   top-down / tunnel exits (func_800270A0 with map coordinates) are not drawn by the collision view yet. Not tested
   on the device. Re-check after a change with `python3 tools/ws_exit_sweep.py` (places Tomba 70 units from each
   moved exit and walks him out at 4:3/16:9/21:9/32:9; needs `PORT_CVLOG`, built into the collision view).
0b. **Widescreen strips: what is left (2026-11-17, hand-over from the other agent).** Every room of the tables
   (`ws_backdrop.c`, `ws_room3d.c`, `ws_floor3d.c`, `ws_trick.c`, `ws_edge.c`, `ws_topdown_gen.inc`) is approved and on
   by default; no preview is waiting (the items below that say "off by default / waiting" are history). A fresh
   `tools/ws_survey.py rooms` + `sweep` at 16:9 over the 96 rooms lists these with flat strips next to a non-flat
   picture: **done, approved by the user on the game's captures and on by default** (2026-11-17): AREA08 s1 / s3
   (Baccus Pier, `gen_pr`, `runtime/ws_backdrop_pier.inc`; PORT.md "More rooms with picture strips" has how and what
   the user rejected on the way; not tested on the device or on GL).
   AREA11 s1 (Lumberjack Factory, `gen_lf`, `runtime/ws_backdrop_factory.inc`): approved by the user on the game's
   captures and on by default (2026-11-17; not tested on the device or on GL).
   AREA17 s1 (Iron Castle entrance, a 384-row picture drawn from frame row -144; `ic_take`,
   `runtime/ws_backdrop_castle.inc`): approved by the user on the game's captures and on by default (2026-11-17; not
   tested on the device or on GL). **Every room of the survey is done; nothing is left to do here.** **Valid as they are, decided by the
   user 2026-11-17 (black strips, do not list or propose again)**: AREA00 s3 (100 Year Old Man's Hut), AREA13 s1 (Pig
   Island Cave, the same picture), AREA10 s8 (10000 Year Old Man), all vignettes with black corners; AREA02 s4 the
   same; AREA09 s6 (Leaf Slider, 3D: the user sees nothing to do). AREA16 s5's white right strip is approved. The survey only
   finds flat strips, not weak joins in rooms already done.
0. **Widescreen room strips, next (2026-11-15).** Approved and on by default: AREA02 s5, AREA05 s1/s3, AREA02 s1
   (the bottom-left pink sphere left as the user accepted it "for now"). AREA19 s1 (Dwarf Village in blossom) redone
   2026-11-17 (`gen_cb`: every band quilted from the picture at run time, the front bushes' scalloped top included;
   the front's bottom joins redone 2026-11-15 after the user found them very noticeable: outline-scored windows,
   the outline bent to go on from the edge, tone per row and per kind over 20 columns; then the left front raised
   to the picture's bush height with a target outline, loose pink bits dropped and enclosed grass filled; PORT.md
   has the numbers and the weak points), OFF by default until the user approves it (`--ws-backdrop-rooms
   19:1`; to approve: `approved` = 1 in its ROOMS entry). Next: the Haunted Mansion 3D side rooms AREA04 s10/s11/s15/s19 (black past the model's outer wall; postponed by the
   user for token budget). The last fixed-camera picture, the AREA17 s3/s4 hall, has a preview since 2026-11-16
   (`gen_hl`: side walls rectified with the camera's pitch, the panel unit repeated with its period; the panels'
   light modelled along each wall from the picture (`hl_light`, 2026-11-16: B's pane continues B's light, the panels
   further out follow the trend, no gold glare repeated); OFF by default,
   `--ws-backdrop-rooms 17:3,17:4`; waiting for the user's verdict; PORT.md "More rooms
   with picture strips"). User rules: show before|after first, never mirror, measure geometry/tones in the picture, no roots, match
   blur; use tools/ws_seam.py on the joins.
   2026-11-15, two more rooms as previews, OFF by default, waiting for the user's verdict (`--ws-backdrop-rooms
   11:2,9:5`; docs/PORT.md "More rooms with picture strips"): AREA11 s2 (the cave with the brick tower, `gen_cv`: the
   rock quilted in 28-row bands, light per row matched to the edge) and AREA09 s5 (the brick wall with the staircase,
   `gen_st`: the wall quilted and relit, the stair continued exactly with its own steps, four steps = (90, 55)).
   Looked at and dropped for now: AREA09 s4 (rock wall, stair down to the right: the band of sconce mounds along the
   stair at the right edge cannot be quilted at a run-time cost like the others' ~2 s; the light-aware matching it
   needs took 8-20 s), AREA16 s4 (a 672-row picture scrolled vertically: the hook only took a picture at frame row
   16; since done, below), AREA08 s1 / s3 (a 4 bpp layer of near trees and translucent light rays over the 8 bpp picture: the rays converge
   and would need geometric continuation), AREA16 s5 (architecture: pillars cut by both edges).
   2026-11-16, one more preview, OFF by default (`--ws-backdrop-rooms 9:3`): AREA09 s3 (the treasure hall, `gen_th`):
   the side walls rectified about their vanishing point (159.625, 117.25), where a move along the depth is a plain
   shift, quilted there with `vb_quilt` and mapped back (beam, recess, dado and floor go on along their perspective
   lines).  Looked at in the same round and dropped (PORT.md lists the reasons): AREA18 s2, AREA10 s8, AREA11 s1,
   AREA16 s3 / s6, AREA17 s1, AREA17 s5, AREA18 s1, AREA09 s4 (again).  To approve AREA09 s3: `approved` = 1 in its
   ROOMS entry.  The lower wall's cut at both joins fixed (the strips are rectified from the picture as the renderer
   shows it under the arches' stretched quads, and the other wall's texels registered to this wall's rows): every
   sloped line within 0.3 row of its continuation (PORT.md); waiting for the user's look.
   2026-11-16, AREA09 s4 (rock wall, stair down to the right) redone as a preview, OFF by default
   (`--ws-backdrop-rooms 9:4`; `gen_rw` in the new `runtime/ws_backdrop_rooms2.inc`): the wall quilted on texels over
   their light (new 2-D quilter `rq_quilt`, 0.3 s) and relit, no mound or sconce copied (the mound cut by the right
   edge closes), the stair continued by its own step per side (it is in perspective: 20.4 / 24.5 columns), from the
   picture as shown (`th_shown`).  Rail and stringer within ~0.5 row across both joins.  To approve: `approved` = 1 in
   its ROOMS entry.  AREA08 s1 / s3 (the lake) looked at again and not delivered: layers and ray geometry measured
   (PORT.md), but the near leaves cut by both edges have no clean source to go on with yet.
   2026-11-17, AREA16 s4 (the green tower) as a preview, OFF by default (`--ws-backdrop-rooms 16:4`; `gen_tw` /
   `tw_take` in `runtime/ws_backdrop_rooms2.inc`): the 672-row picture is put together from its three sprite sets and
   the strips follow the camera's height (the pan up the tower when Tombi enters the door included; gpu.c's hook
   takes a row offset, 0 for the other rooms); sky per row from the edge, clouds quilted, the trees' foot and the
   grass as slices of the edges' clean columns.  The trees redone after the user rejected the first version (a wall of
   crown lumps with no trunks or points): per side the tree cut by the edge completed to its own point, one more tree
   beyond it, crowns W (2t - t^2) with leaf-clump lumps quilted with the picture's crown light as a guide, trunks from
   the picture's trunk texels (core and foot, moved, never mirrored).  ~0.3-0.4 s per room entry at 16:9.  To
   approve: `approved` = 1 in its ROOMS entry.

   2026-11-17, **3D rooms** (Haunted Mansion side rooms AREA04 s10 / s11 / s15 / s19): the black sides at 16:9 were
   missing geometry (the room model's front wall ends just past 4:3; no cull involved).  `runtime/ws_room3d.c`
   carries the wall on as extra facets in the model's own format, colours, texture tile and plane (PORT.md "3D room
   walls").  Preview, OFF by default: `--ws-room3d on` or `--ws-room3d-rooms 4:10,4:11,4:15,4:19`; waiting for the
   user's verdict per room (`approved` in its ROOMS).  Not in the launcher / Android options yet.

-2. **WIP (owner's request): restore the Funga Chief's cut event** on the Funga stage (`--cut-content=funga`, AREA10 s2,
   chief already walking there: runtime/funga.c).  **2026-12-31: his real sprite table (0x32, frames 0-13) and six animation scripts are already loaded in this
   section** (docs/CUT_CONTENT.md "Jungle (AREA10)"): use them instead of the port's own rectangles.  What survives (docs/CUT_CONTENT.md "Jungle (AREA10)", "Funga Chief"):
   the judgement dialogue MFNT100S group 2 dx 11-18 (PAL #222-#229: "It's you! Our friend!...", "If I had a **Funga
   drum** I would dance", "You may go!", "You hurt my friends!... I'll look into your fate... Fungaaa! Hongaaa!",
   "You were good, I forgive you", "You were wicked! You'll pay!"; dx 14 / 18 are the same speeches in Masakari
   gibberish, shown before Tombi understands the language), no code calls them; JP X10 event titles 59 (the chief's
   request), 60 (soak up words II), 61 (Masakari secret), 184 ("Am I a bad kid?": the fate check), 186 (Masakari
   village?); unused items Funga Leather / Tree / Sap (119/122/123, "drum material"), Small Drum (137), Funga Drum
   (125), Chief's Spear (140); the chief's sprite (talk / point / sit / stand frames on page 3).  To design: talking
   to the chief (playerTryTalkToNpc), which speech (friend vs. "you hurt my friends" by whether Tombi hit the spear
   Fungas, then the fate check by event 184 or AP), the drum request (bring materials -> Funga drum -> he dances),
   the event start/complete with titles 59/184, the reward.  Not started.

-1. **In progress: AREA10 section 2 (Old Tree Hill) unused Funga area (`--cut-content=funga`, bit 64).**  Done: the
   camera's right bound (SECTION_CAMERA_BOUNDS 220..1038, read by initSectionCamera) goes to 1680, so Tombi walks past
   the gate to x 1904 (the WHM ground already runs to 1920; the drums are updateSolidScenery objects already placed);
   the gate (updateAreaMechanisms subtype 2) swings open (+0x88 to 0x400, hinge at its edge) once Tombi passes x 1080.
   Gate: the game's door block (16 x 97 x 50, x -8..7 z -25..25) swings a quarter turn on its back edge once Tombi
   passes x 1180 (runtime/funga.c; its room copy flattened).  NOT the room's 21 polygons at x 1268..1296 z 155..205:
   those are the lintel over the gap (swinging them broke the top, reverted).  Drums: updateSolidScenery subtypes
   13..21 get no box (not solid) -> subtype 0, the springy drum; only the front one (x 1808) is on the path, the rest
   and the straw stand stand in the back row (z 258..286), off the single walking line (WHM plane 2 only).
   Back lane (runtime/funga.c back_lane): a copy of the WHM with a 4th plane (z 270..359, the plane cap lifted to 3 for
   the copy only in getCollisionPlaneAt) replaces WHM slot 0 on each load: ground from x 1336 (wall at its left end),
   the stand's top (x 1528..1615, y -232) as a one-way floor.  The game's own lane moves: floor bit 0x2000 = Up+Cross
   -> step 0x11 (+90 depth, into the background here), 0x1000 = Down+Cross -> step 0x12 (-90, to the front); the
   section's pier at x 352..384 uses both.  Front floors in front of the stand carry 0x2000, every back-lane floor
   0x1000.  Up+Cross there is turned into the lane jump (step 0x12) with depth +90 (port_funga_lane_flip, fixes.txt on
   src/playerStepIdle.c / src/playerStepLaneJump.c: velY -0x7A0 and 1 unit of extra lift a tick while rising, the
   gravity limit capping the plain arc below the roof) so it lands straight on the stand's top, in step 0x11's
   into-the-background pose (anim 0x15, his back) instead of 0x19.  Drum boxes take |dz| < 45: solid in the back lane only.  Fungas moved to drums 1353/1741/1788 (the middle
   drums and the stand are the back lane's path).  Verified headless: Up+Cross at x 1563 lands on the stand top, walk off onto drum 1643 / 1501 and bounce back up, Down+Cross back to the front; normal game unchanged.
   Next: the Funga Chief and Fungas.  Their sprites are SPR table 0x37 (SPR_DATA[7], frames 31, 47-58 chief, 59+ Fungas,
   docs/CONTENIDO_RECORTADO.md "Jungla"), loaded only by AREA10 lists 1 and 5 (sections 0/4: the 0x37 piece of the
   LD0SYS stream after D005.GAM); section 2 (list 3) has slot 7 empty, so the table has to be loaded there too; no
   animation scripts and no palette in use (the community rip shows a blue chief): a new object with its own frame
   cycle.  Also: the black past the model's right end at wide ratios.
   Original request:  Open the door object
   4:07 / 02 (82FF #026 "Door", WMD bank 1 model 7, position (1288, -187, 180), APD offset 0x01A0, SYS/LDAR10.BIN group 3)
   and make the unused area behind it walkable (collision for the ground strip; Tombi could climb the wooden stand in
   the middle and jump on the drums); add a Funga Chief walking around (he has walk and talk animations) and some
   Funga guys.  The owner's screenshot shows the area: palm cards, torches, drums, the straw stand, a river in front.
   The door is the palisade gate with the round Funga emblem (second screenshot): check the model's pivot (vertex
   extents relative to its origin) to see whether it swings on a hinge like the other doors or slides / lifts.
   A port mod (runtime data patch / spawned objects), never shipped game data.

0. **Widescreen picture strips for more rooms: previews waiting for approval (2026-11-14)**: the AREA02 s5 redraw is
   now a per-room table (`runtime/ws_backdrop.c` `ROOMS`, generators in `runtime/ws_backdrop_rooms.inc`; docs/PORT.md
   "More rooms with picture strips").  New, OFF by default: AREA05 s1 / s3 (the house: wood, fence, dry-stone wall,
   path, bushes; redrawn 2026-11-14 after the user rejected the first version; wall and fence redone the same day from
   a closer study of the picture: irregular limestone slabs, two-rail fence with posts every 33 columns, the short
   three-plank-looking object by each edge not continued; PORT.md has how; since approved and on by default), AREA19 s1
   (Dwarf Village in blossom; runs as area 2 s1, told apart by its picture: the first version, rejected by the user as
   garbage, redone 2026-11-17 like AREA02 s1, `gen_cb`, still off until approved) and AREA02 s1 (the village with the balloon trees: own generator `gen_vb`;
   third version 2026-11-16 after the user's detailed review: textures quilted from the picture's own texels at run
   time, the edge spheres completed from fitted circles; 2026-11-17: the cut the user saw at the right join fixed (the
   lightest cream sphere there was cut by a new sphere in front of it; the lit one ran to a flat white dome), measured
   with `tools/ws_seam.py`; waiting for the user's verdict).  Preview: `--ws-backdrop on` (every room) or `--ws-backdrop-rooms
   5:1,5:3,19:1,2:1` (only those); AREA02 s5 stays on by default.  To approve a room: set `approved` to 1 in its
   `ROOMS` entry.  AREA17 s3 / s4 (Iron Castle hall, 2026-11-16): preview `gen_hl`, OFF by default (the walls were
   not oblique: the camera is pitched up; numbers in PORT.md).  Checked headless (16:9 / 21:9, 4:3
   identical, defaults identical, i386 = wasm2c); not on the device.

0. **Widescreen AREA02 s5, Small Strange Room (2026-11-14)**: user report: Baron visible at 16:9 waiting right of
   the picture before his walk-in.  Fixed (`runtime/ws_entrance.c`, docs/PORT.md "Widescreen", "Parked actors"): he
   waits pad further right and walks in over the retail frame count (arrives on the same frame, script / events /
   flags as at 4:3; 4:3 runs identical).  Search of the 96 select rooms found one more parked pair, AREA17 s5 (raft
   return NPCs, x ~340 / ~384), not fixed yet (their walk is not in the overlay step).  Backdrop strips for this
   room: opt-in preview `--ws-backdrop on`, now a procedural redraw (2026-11-14; the user rejected the first preview,
   a mirror of the picture's edge, still there as `--ws-backdrop mirror`): wall, floor, roots and ivy drawn by code
   from colours sampled from the picture (docs/PORT.md "Room picture strips").  Second user report: "the room
   doesn't extend sideways, it closes like a box (the angle of the corner)": the strips are now the room's side walls
   in perspective (vanishing point (172, 85) measured from the picture's right edge; bricks in wall coordinates,
   floor in perspective up to the walls' foot, ivy spaced and sized along the wall).  Third user report (fixed the
   same day): "the right wall meets the floor at the wrong height against the corner", "take the room's lighting
   into account", "the left root is shabby, redraw it from the picture's root".  The right side wall is now the plane
   of the picture's slanted face (corner x 296.5, foot on the line from there through the VP: row 193 at the edge,
   where the picture's own ivy-covered wall beside the pillar ends; it was 184), the left one from a corner behind the
   trunk (x 19.5); walls, floor and ivy follow the picture's light (floor falloff fitted on the picture, the pillar's
   and the trunk's shadows, darker towards the viewer, contact shadows at the foot); the roots are a sweep of tapered
   roots shaded like the picture's root fan.  Waiting for the user's approval before it becomes the default.  Checked
   headless at 16:9 / 21:9: i386 = wasm2c strips, 4:3 runs identical, the 4:3 centre unchanged; not checked on the
   device.  Known weak points: the picture's lighting is painterly, not one consistent light (the pillar's front face
   is lit as from the camera, its floor shadow points towards the viewer), so the side walls follow the measured
   tones rather than a physical light; the left corner is a guess (hidden by the tree); near the viewer at 32:9 the
   bricks get big and soft; the right strip is mostly ivy.  Fourth user report: "the roots you drew are horrible,
   never draw roots again; and it's far too dark".  By the user's decision there are no generated roots any more
   (the left strip is side wall + floor + ivy; the edge ivy comes down to the floor over the picture's root, cut at
   its edge; no replacement root shapes, do not add any), and the strips are as light as the room next to them: the
   extra darkening (pillar / trunk shadows, under-ivy and contact shadows, steep falloff) removed or softened, then a
   per-region balance (wall / floor / ivy) maps the strip's luminance next to the join onto the mean and spread of
   the picture's 40 columns next to the edge.  Measured on the port's 16:9 frame (luminance, strip vs those 40
   columns; outer = the 10 outermost strip columns): left wall 44 (outer 44) vs 40, floor 84 (82) vs 81, ivy 61 (62)
   vs 64; right wall 47 (47) vs 48, ivy 47 (50) vs 49, floor 83-88 vs 87 (the picture's floor without the drums);
   before this pass the walls were 24-26.  Checked headless at 16:9 / 21:9: i386 = wasm2c strips, 4:3 on = off,
   the 4:3 centre unchanged; not checked on the device.
0. **Widescreen pop-in, second pass: pixel checks (2026-11-14)**: report: AREA09 s0 (Mushroom Forest) still pops at
   16:9, worst moving left, straight vertical cut edges.  Built pixel checks that cannot undercount (docs/PORT.md
   "Pop-in check", "Pixel check"): `tools/ws_popscan.py` (frame against the shifted previous frame, both ways), a
   reference run with every cull / block window widened far (`PORT_WSXTRA`, `PORT_WSBLK`), the 4:3 run of the same
   input; new research options `--sweep-fly DY`, `--dump-from N`, `PORT_PRIMLOG`.  A control with the 4:3 culls shows
   the method catches strip pops (AREA09 s0: 312 events).  Result on current master, 49 rooms flown both ways at two
   heights: nothing missing against the reference; AREA09 s0 clean in every pass (walk, fly at five heights, the climb;
   i386, wasm2c, OpenGL, `--fps 60`); its vertical cut edges are the rock / bush geometry, identical in the 4:3 picture.
   No game code changed (no fix was needed by these checks); frames with and without --widescreen identical to the
   build before.  Not checked: the device.  If the device still pops, get the app version (a build before
   2026-11-14 had the AREA09 / AREA10 block hooks unwidened: popping in the strips moving left) and a screen recording.
0. **Widescreen pop-in in the side-view rooms (2026-11-14)**: user report (AYN Thor, 16:9 auto): "quite a lot of
   popping" in the Forest of 100 Flowers and the other side-view stages.  Measured with the new research options
   `--log-pop` / `--sweep-x` and `tools/ws_popcheck.py` over the 52 scrolling side-view rooms (docs/PORT.md
   "Widescreen", "Pop-in check"): 1543 -> 254 pops in the strips at 16:9 (i386 and wasm2c the same).  Fixed: block hooks
   of AREA09 / AREA10 widened (palette uploads of the extra runs suppressed, `port_ws_dry`), AREA04's frustum
   widened, object windows 2 * pad world units (objects behind the screen plane), isObjectInView / isOnScreen widened
   (activation too), despawns keep their margin past the wide edges, edge spawns (AREA03 lizards, wind streaks,
   drifting sprites, AREA01 KomaPig drop-ins) moved out by 2 * pad.  Windows already wide enough are left alone (the
   AREA10 spear pigs' widened made one walk off before Tomba arrived).  Gameplay side effect: those objects start / are
   placed a little further out (they walk in a little later); listed in PORT.md.  No widescreen: frames identical.
   Headless only, not seen on the device.  Left: things that really appear (collected items, whole-layer toggles), a
   thin polygon that flickers every other frame (AREA01 s0/s2, same at 4:3), AREA10 s3/s7 and AREA01 s2 rows chosen by
   camera Y at the top edge.

0. **Widescreen room ends (2026-11-12)**: `runtime/ws_edge.c` carries a room's model on past its end (the free
   outward edges of the ground strips, risers and tree cards extruded along X with the room's own tiling; docs/PORT.md
   "Widescreen", "Room ends").  On: AREA00 section 0, left end (the sky strip left of the first hill at 16:9 / 21:9 /
   32:9).  Next: look at the other rooms with `--ws-edge all` (both ends; the right end of the first room is the way on
   to section 4 and was not reached headless without a room change) and add them to `ROOMS`; not built on wasm2c /
   the device yet.
0. **Widescreen top-down rooms: the wide frame stays inside the map picture (2026-11-12)**: at a map edge the game's
   camera clamp keeps only the 4:3 view inside the picture, so up to `pad` columns of black showed on that side (e.g.
   Dwarf Village's left edge, 53 px at 16:9). Fix `runtime/ws_topdown.c` `port_ws_topdown_begin` / `_end` (fixes.txt
   hooks in `drawGameplayScene`): while the scene draws, it moves dx columns (objects through `gte.c` `port_gte_dx`
   on RTPS / RTPT, the map through its packets, speaker balloons through `drawMessageBox`), dx putting the wide edge on
   the picture edge, or centring a picture narrower than the wide frame; culls keep pad + |dx|. Checked headless, i386
   and the 64-bit wasm2c PC build: AREA02/19 s0, AREA05/08 s0/s2, AREA19 s2 at 16:9 and 21:9 walking to the edges,
   every frame equal to the old frame moved by dx (pixel compare, objects/NPCs/Tombi with the map), the NPC dialogue
   balloon's tail on the speaker, a screen-positioned message box and the pause menu where they were, the hut
   interior (map hidden) unchanged; 4:3 and a side-view room at 16:9 byte-identical to before. Not checked: the
   device, USA/JP discs, `--fps` interpolation visually (runs); GL (xvfb) one room.
0. **Widescreen top-down maps drawn whole (2026-11-12)**: in the overhead rooms (I0NFO Dwarf Village AREA02/19 s0,
   I0NFO2 AREA05/08 s0/s2, AREA19 s2) the side strips past 4:3 filled in 32-px pieces as the camera moved (the user on
   the AYN Thor, `--widescreen auto`). Cause: the background is a 384x288 window of the map picture uploaded to fixed
   VRAM every frame, at most 32 px wider than 4:3 per side. Fix `runtime/ws_topdown.c` (fixes.txt hooks on the six
   map draw functions, PAL/USA/JP): the windows left / right are uploaded into the same VRAM at marker packets inside
   the ordering table (`shims/gpu.c` DrawOTag -> `port_ot_mark_fn`) and drawn, then the game's window put back; the
   game's window is cut at the picture's edge (it showed the wrapped next row). Checked headless, soft renderer: all
   seven sections at 16:9 and 21:9 (4:3 middle byte-identical to before in every frame, strips filled up to the
   picture's edge; the black past it is now gone, entry above), AREA05 on GL (xvfb); no widescreen: frames identical.
   Tunnels (I0NFO3 AREA02 s3) were already full width (3D blocks). Not checked: the device, USA/JP discs, `--fps`
   visually (runs).
0. **Proportional place names on the save list (default on, 2026-11-12)**: `runtime/mcprop.c` + port/fixes.txt hooks
   on `memCardDrawFileLocation` / `memCardDrawString` (PAL only): each glyph advances by its opaque width read from the
   font in VRAM + 1 px, the space 4 px (retail: 8-px cells). `--memcard-mono` restores the retail spacing,
   `--memcard-prop GAP[,SPACE]` tunes it. `check_text_patch.py` checks the place names against 229 px with the same
   widths. Spanish location 2 is "Cabaña del Anciano centenario" again (206 px). Headless PAL renders only.
0. **Mod "Saving does not refill vitality" (`--no-save-heal`, 2026-11-12)**: retail PAL/USA refill the vitality when a
   save is **loaded** (D0SPSUB2 `memCardFileListStep` sub 10, `GAME.playerHealth = playerMaxHealth` after the copy;
   PAL 0x800E8E30, USA 0x800E8A50), not when saving; JP never refills on load. port/fixes.txt guard + both launchers
   (docs/PORT.md "Mods"). Checked headless on PAL i386 only (vitality 1 saved -> 4 loaded without the flag, 1 with it;
   default frames identical); USA build and the device not run.
0. **JP retail port (SLPS-01144) boots and plays (2026-11-11)**: stage J1 of docs/PORT_VERSIONS_PLAN.md. `python3
   tools/build_full.py --version slps01144` (25 programs byte-identical), `cmake -S port2 -B build/port2-slps01144
   -DPORT_VERSION=jp && make -C build/port2-slps01144`, data from `python3 tools/extract_data.py game_jp/disc/tomba_jp.bin
   data_jp`. Headless the port goes logos → title → new game → AREA00 (the opening dialogue, the 100-year-old man event,
   HUD, fighting, walking; JP confirms with circle). What the JP build needed beyond the generator: the older libcd
   reader (`CdlReadN` + `CdReadyCallback` + `CdGetSector`, shims/psyq.c `cd_readn`), the older libetc pad
   (`func_80064B74` = PadRead polled by the vblank handler, fed by shims/pad.c `port_pad_read_libetc` through a
   `@version jp` fix), the JP overlay names in the JP branch of bootLogoState (`func_800EA048/60`, movie thread
   `func_8001D5E0_slps01144`), `SetRCnt/StartRCnt` removed in the JP frame wait; gen2: `asm("SYM+N")` externs as macros
   (clang / wasm2c), a native X000 function counts as a function start in a MAIN0 pointer table (the JP object table
   went data and trapped on wasm2c). Launchers (PC: supported, `tombi-pc-jp`, `saves_jp`; Android `libtombi_jp.so`),
   CI (`GAME_FILES_URL_JP` in port2-exe.yml / android-apk.yml, caches `fulljp-*` / `jplibs-*`), docs/JP.md "Native
   port". Open: the second-screen panel has no JP address column (`--second-screen` is refused in the JP build); the 7
   `.rodata overlaps` data units of the JP link; the Windows / Android JP builds are only built by CI (not run on a
   device yet).
0. **Wings glide in the port (2026-11-10)**: `--wings-glide JPDEMO_DIR --wings-pre9 PRE9_DIR` (its own switch, no `--cut-content` needed; PC launcher: Cut content page, own card with checkbox and the two demo disc images, the needed files are extracted into .wings/; the early-title field was removed from the launcher). `--cut-content` is now a pick list: `--cut-content=boatman,letter,board,berries,bubble,titles` (bits 1..32 in `port_cut_content`), the plain switch = all; the launcher shows one checkbox per item
   plays the JP demo's cut top-down Charity Wings animation (frames 77-79 + the feather item sprite spinning) in the
   wings exit and the landing of the three overhead engines (I0NFO2 Baccus Village / the pier, I0NFO Dwarf Village, I0NFO3 tunnels) (`port2/runtime/wings.c`, hooks in port/fixes.txt, docs/PORT.md). Checked headless in
   AREA08 s0 and AREA02 s0; Android launcher wired (Options > Cut content). Confirmed by the user on Windows and on the AYN Thor (2026-11-10); the Baron fix (5a750ccd2: the swapped tables are the area's own tables plus the three frames) confirmed by the user with Baron riding along (no duplicate Tomba). Side view too (e3ff5fefd): PrePre 9's orphan script (frames 282-284, fist raised) with the feather on the rise (playerEventStepRiseFadeOut) and the drop-in (playerEventStepDropIn), through `--wings-pre9`; checked headless in AREA00 / AREA02 s1. The user saw nothing in the side view with 0.4.0: both launchers extracted only `TOMBA/A00002.GAM` from the PrePre 9 image, not the `TOMBA/AREA01/A007.000` + `A008.GAM` the side set reads (fixed: the three files; the PC launcher re-extracts at start when a file is missing and the image is still set, Android asks for the image again). The rise then still showed retail's jump frames under the feather: `PlayerSetAnimIfChanged(o, 4)` runs every frame of the rise and reset the anim (guarded like the air spin, 0.4.2). Confirmed by the user on PC with 0.4.2: rise and drop-in in the side view, glide and landing in the overhead areas, Baron riding along. The full link (`tools/build_full.py`) had to be
   rebuilt first: a stale build/full made the port crash at frame 0 (initGlobalState).

0. **PrePre Vol.9 Tombi animations (2026-11-10)**: the demo's player frame table (TOMBA/AREA01/A007.000 = AREA02/D105.000,
   379 frames) holds 106 frames retail (AREA00/A004.000, 358) never got: 173 identical, 100 retouched, 106 new. Its player
   animation table (TOMBA/X01.BIN +0x380) has 56 ids against retail's 90, the same id is the same move in both (41 equal,
   5 retouched, 5 replaced: id 49 somersault -> roll land, id 33 dive-to-crouch -> crouch walk, id 37, idle/crouch
   single-frame -> animated). **20 orphan scripts** survive in TOMBA.EXE data (0x80011A50..0x800125E8, same region as the
   player scripts, nothing points at them): lift (112-114 / 115-120 / 121-124, three chained scripts), pull (255-258),
   punches (195-203), carry-walk (269-276, 277-281), 264-268, 238-240, 241-245, 298-300, 304-306, 317-320 + 321-326 loop,
   339-340, all `hold` ends with real tick counts. The lifted / pulled object is not in the demo: every AREA01/AREA02
   placement record of Pre9 has a retail twin at the same position (types renumbered, e.g. Pre9 L4 13 = retail L4 7), the
   texture pages differ from retail's only by retouches, and the log of A002 (4 rotation frames) is in retail AREA01 too.
   Pre8's PLAYER.WPP (313 frames, older art, palette in TOMBA.EXE +0x989A8) shares no frame with Pre9 or retail and has no
   script table (NPC tables only). Scratch scripts of the session were not kept; tools/anim.py got the CLUT row 16/17 fix.


0. **Port for the USA and JP discs**: staged plan in [docs/PORT_VERSIONS_PLAN.md](PORT_VERSIONS_PLAN.md) (U0 USA full
   link proof → U1 USA boots headless → U2 launchers/CI → U3 parity → J1 JP → demos). Open questions for the user there.
   **U0 done** (2026-11-09): `tools/build_full.py --version usa` links all 26 USA files byte-identical, name audit per
   program, 14 relocation/data bugs of the USA C fixed (docs/USA.md "Full link"). **U1 done** (2026-11-09):
   `cmake -S port2 -B build/port2-scus94236 -DPORT_VERSION=usa` builds a USA tombi2 that runs the USA disc headless
   through the title, a new game and AREA00 gameplay (docs/USA.md "Native port"); the PAL build is unchanged
   (generated files and frames identical). A USA full link made without `include/tomba/psyq` silently kept 611
   files as asm (port: 126 stubs, crash at frame 0); build_full now refuses that and gen_port refuses any link with
   C that fell back to asm (docs/USA.md "Native port"). **U2 done** (2026-11-09): PC and Android launchers are a game
   library (docs/PORT.md "Game library", `tools/game_library.py`, `Library.java`; `list` look by default, the user's
   pick), USA runs `tombi-pc-usa` / `libtombi_usa.so`, port2-exe.yml and android-apk.yml build them when
   `GAME_FILES_URL_USA` is set. **U3 in progress** (2026-11-09): the second-screen panel (docs/USA.md "Second-screen
   panel": `runtime/panel_addrs.h` per version; PAL panel PNGs identical), saves, debug menu, area select and the launcher
   cheats (docs/USA.md "U3 saves, debug menu, mods") work in the USA build; next: fixes.txt USA spellings, top-down rooms.

0. **Data bar of JP / USA** (2026-11-09): 0.94 % -> 83.74 % (JP), 0.97 % -> 90.88 % (USA); docs/JP.md "Data
   measure". Fixed the overlay base of the version data claims, the X00 prefix of the area overlays counted once,
   PAL data files reused where the version has them (tools/version_data.py), the rest as `src/data/<ver>/` files
   (`version_data.py gen`). Left: the sub-screen image / WFM banks (assets, as in PAL). Open: pointers as symbols in
   the generated files, per-array reuse of PAL files.

1. **NTSC picture (`--picture ntsc`, opt-in, experimental)**: top-down areas (AREA02/05/08/19) draw sprites/scenery
   out of step and movies flicker. An agent found the cause for top-down rooms (USA map strips start at the visible
   tile row, PAL 24 rows above; USA camera limits table MAIN0 0x8007B680; sprite cull 0xF1) but had not committed.
   The default picture is PAL at 60 Hz, so this does not block releases.
2. **FR/DE/IT/NL**: done on 2026-11-04 (no second disc needed). The SCES-01330 Rev.1 dump in `GAME_FILES_URL_SCES01330`
   is byte-identical to SCES-01331 Rev.1 except SYSTEM.CNF and the boot file name, so every PAL disc carries all
   nine MAINn.EXE and `--lang 1..4` already ran (lang.c). Now exposed: port usage, PC launcher (list, flags,
   launcher-language default), Android launcher (`LANG_N` appended). Checked on PC headless: in-game text in the
   four languages, panel names from `D<n>SPSUB`. Not checked: the device, the Android build. The panel's own chrome
   is translated since 2026-11-23 (see "Since v0.7.2"). Rev.0 (July 1998 build of either serial, MAIN0
   md5 3edd55b0) is not supported: 793 files differ from Rev.1 and the port reads overlay tables at Rev.1 addresses.
   Since 2026-11-04 the PC launcher, extract_data.py and the Android app name a Rev.0 disc as such (sha1 118459ce),
   and the messages say Rev 1 of SCES-01331 or SCES-01330 is needed. The SCES-01330 zip in R2 is Rev.1 again
   (2026-11-05): extracted with extract_data.py, the port ran 900 frames headless in French from it, launcher says
   "Compatible disc: SCES-01330".
3. Debug area select crashes, checked 2026-11-04 (i386 build, 3000 frames each): AREA10 sections 0-8 all run clean;
   AREA17 section 0 segfaults in `spawnSectionObjectsAlt` (empty load list, one of the 13 `DOOR_ROOMS` of
   tools/psxemu/rooms.py that crash in the real game too). Not a port bug; only the door transition from a sibling
   room enters those. Note: `--poke` values are hex (area 10 = `A`, 17 = `11`), easy to get wrong.
4. **Free text in the Select sub-screen fonts**: done 2026-11-04 (docs/PORT.md "Free text in those fonts").
   `--subscreen-labels` (port), the "Rótulos del menú Select" field of the PC launcher, our hand-drawn letters in
   `tools/subscreen_extra_glyphs.py`, `tools/subscreen_font.py` (TTF of both fonts from the owner's disc). Checked on
   PC headless only. Not exposed in the Android launcher yet (the port option works there too).
5. Trick Village Spanish name: user decision pending.

## Japanese decomp (SLPS-01144), hand pass 3 + SYSTEM overlays (100 %, 2026-11-09)

82.04 % of the code (docs/JP.md has the method, the JP systematic differences and every leftover with what was
tried). Pending, cheapest first: (a) `tools/jp_autofix.py` near misses in docs/JP.md "tried and left"
(scheduling/register puzzles: initGameConfig, updateL8Type01Object, updateParentFollowModel, drawBalloonFrame,
weaponHitCat2Type08); (b) a better pairer for the ~190 unmatched functions of 200-1000 bytes (masked words at 0.45
already swept: `scratchpad cand2`, rest are > 30 diff lines); (c) the structural big ones (updateSceneSequence,
updateFrog, blackCrowFlyAround, masterOfTheSkiesScene, the x10 seesaw, komaPigState0); (d) 28 functions >= 2 KB
with no PAL twin, to decompile from scratch. Demo SLPM-80165 at 40.87 % after `tools/demo_sweep.py`; BETA/PCPX only
sweepable in CI. Workflow per function: `tools/jpcheck.py --strict --norm`, `tools/jp_autofix.py --install-file`,
`tools/build_report.py --version slps01144`, `tools/progress_jp.py`. Pairing by callee names
(`tools/jp_pair_callees.py`, 2026-11-05) finds twins the masked-word pairer missed (contacts, attacks, event
handlers: 17 in one pass); a report line at 97-99.9 % that `jpcheck --norm` calls IDENTICAL is a PAL symbol name
that does not exist in the JP link: run `jpcheck --strict` without `--norm` and use the JP names (raw `D_`/`func_`
for overlay data and callees); three such lines (8001AA90, 8010D854, 801275C8) stay below 100 % after that, cause open. While `build_report` runs, `JP_TARGET_DIR=<copy of build/slps01144>` lets jpcheck
use a copy of the target objects (copy them before starting the build).

### JP sweep workflow

2026-11-09: `tools/demo_pair.py` (fuzzy twins from every version's C: opcode skeleton, callees, call graph) feeds
`tools/demo_sweep.py`; `--fix` adds scratchpad renames and runs in CI with `--budget 20`; PrePre 8 game code needs
`// ASPSX 2.34` (older assembler, `li` as `ori`). Demo figures and the residual-diff classes: docs/JPDEMO.md "Fuzzy
twins + fix pass". Open: the sweep checker hides `$at` store offsets (3 false matches removed by hand).

`.github/workflows/jp-sweep.yml`: on demand (workflow_dispatch) or when a push to master touches `src/**_slps01144.c`
or the JP/demo configs. Fetches the five discs, builds the reports, runs `tools/jp_autofix.py --install` on SLPS-01144
and `tools/demo_sweep.py --jobs 4` on the demos, and opens a PR (branch `jp-sweep/auto`) only when something was
installed. First run failed on the PrePre 8 image: that disc needs `tools/prepre8.py extract`, not `isoext.py` (fixed).
Second run (2026-11-04): SLPS-01144 0, SLPM-80165 0, beta 980203 +71, PrePre 8 +47, pushed to `jp-sweep/auto`; the
PR step failed because the repo did not allow Actions to create PRs; the user enabled the setting, PR #3 was opened
by hand and merged, and the third run (green) confirmed the PR step works. Open point: the CI demo report counts 1097 of 1832 functions, the local run of 7b8a7b3 counted 1098
(one function of 1788 bytes); no demo source changed, so compare the two reports when the demo disc is at hand.
Artifacts cannot be downloaded from the cloud container (the blob host is blocked by the proxy).
Since 2026-11-04 the sweep commits straight to master (the user approves every PR by default, so PRs are skipped) (the installer criterion is `--strict --norm`, so a match is real, but the file
placement may need a header fix).

### Data naming (checked 2026-11-04, nothing to do)

`tools/jp_globals.py --write` already gives every JP data address with a PAL name that name. The 148 raw `D_` globals of
the JP-only files split as: 53 pins inside PAL blocks (GVARS/GAME/GCD/GV6/DISPLAY_BUFFERS/PLAYER_POS fields, kept as
scalar externs on purpose: a struct access changes the address CSE and breaks the match; most of those fields are
unnamed in PAL too, `b42`-style) and 95 with no PAL twin. Naming data does not change the match figure.

### JP queue (one function per scheduled run; take the first open line, work it, then update this list)

Each run: `bash tools/session_bootstrap.sh --no-wasm --no-build` (fetches `game_jp/` from `GAME_FILES_URL_JP` and builds
`build/slps01144/report.json`), then on the chosen function: draft from the PAL twin (`tools/jp_autofix.py --pair
prog:addr:size:palfile --emit DIR`, or copy the PAL C and add the `// near-twin of PAL <name>` /
`// VERSION SLPS_01144 <prog> <addr> <size>` header), iterate with `python3 tools/jpcheck.py --norm DRAFT <prog>
<jpname>` (branch targets: `--strict --norm`), install with `tools/jp_autofix.py --install-file`, rebuild the report,
`tools/progress_jp.py`, update the progress line of docs/JP.md and this list, commit (explicit paths) and push.
Stop after about 90 minutes on one function: write what was tried under "tried" and leave it for the next run.

- [ ] x10 80119D9C / x14 80118580 (copies of updateA00FarBackdropWest with w1e 8 / 13): only the register of the
      object pointer (a3 in retail) and of the screen-origin halves differ (drafts wip25/80119D9C_b.c, 80118580.c).
- [ ] x00 8010D854 (playerStepSwimSpin x00 copy, src/func_8010D854_slps01144.c): jpcheck and a full objdump diff say
      identical, the report says 99.96 % (one word): probably unit size / trailing alignment, check with objdiff-cli.
- [ ] At one register / one scheduling spot each (drafts in the session scratchpad wip25/): x03 80126EC4
      wingedForkPigDefeated (v_80126EC4_b.c: the frame read lands in v1, retail v0), x03 80123E68 pig shot
      (v_80123E68_b.c: table base in v0, retail v1), x09 8012397C pickup object (v_8012397C_a.c: frame 32 vs 40 and
      the `li 16` placement), x10/x14 updateA00FarBackdropWest copies, x01/x09/x06 updateA00FarBackdropEast copies
      (8011FFFC.c: case 0 store order, 8011C2D8 w1e 9, 8011AA34 w1e 14 and anim by subtype).
- [ ] Next pairs from the scratch pair.py run (66-140 lines, real rewrites): x10 8011ED78 wingedForkPigContact (extra
      wb4 / subtype / b9c tests), x03 80126EC4 wingedForkPigDefeated, x00 80119278 spawnA00Tornado (extra global test,
      a/y stores reordered), x14 8011631C updatePoolType67Object, x00 80122B8C drawObjectProjectedSpriteB (type 44/45
      by subtype), x14 80116058 updateA00PoolType11, the three updateA00FarBackdropEast copies.
- [ ] 64-256 B band leftovers (see docs/JP.md "tried and left"): sound family 8001E2D4/388/458/528 (s1/s2 swap),
      8001E81C, 80027D58, pad readers 80016960/80020794, flag bits 800219F0/80021A40, x01 80131240, libcard
      80064E1C/E84. The rest of the band is libgte/libapi asm (RotMatrix*, ApplyMatrix*, OuterProduct*, SquareRoot0,
      _patch_*, start, __main, *_OBJ_* blobs, 8005851C BIOS stubs, 80061488).
- [x] x04 func_80124270: matched (redBirdStep3 form, see docs/JP.md "Inline pairer").
      the `% 40` timer; cases 1-4 need rewriting. The PAL file is full of matching hacks: keep them.
- [ ] x10 func_8011B4F8 (2356 B) <- src/x001/playerStepRideSeesaw.c: the PAL file is register-pinned and the JP reads
      the seesaw record as shorts at +0x30 (`lh 48` for `lw 140`); needs a rewrite from the disassembly.
- [ ] x00 func_801249EC weaponHitCat2Type08 (256 B): structure right, the temporary lands in a0/v0 instead of v1
      (draft: scratch wip25/801249EC.c of this session; see docs/JP.md).
- [ ] slps01144 func_80024B78 (5112 B) and func_80014D1C (4096 B): handwritten GTE routines (the lit modelDraw
      family); write them as C with the GTE macros of src/modelDrawG4Lit.c, instruction by instruction.
- [ ] x04 func_80115FD0 (6472 B), x00 func_800F4CDC (5464 B), x10 func_8011DCC8 (3872 B): no PAL twin, from scratch.

## Recently done (context)
- PrePre 9 graffiti line (2026-11-28, docs/CUT_CONTENT.md "PrePre Vol. 9: a dwarf links the "2" rock to the "5"
  rock"): AREA01 bank #125 "I found the same thing as the strange graffiti near the village entrance in the Monster
  Mansion" is villager 7 of `0140.WSS` (Charity Square; flags 20 and 35 done, 27 not); the square is not on the demo
  disc, so it never runs (shown once in tools/psxemu by calling the demo's message function). It ties the "2" rock
  (forest, by the village exit) to the "5" rock (Haunted Mansion, retail's other placed rock); retail replaced the
  line in the same slot with a Haunted Mansion line. No other graffiti text in PrePre 9 or Hyper 12.
- Graffiti rock in PrePre 9 (2026-11-12, docs/CUT_CONTENT.md "PrePre Vol. 9: the "2" rock can be examined"): layer 4
  type 0x13 at AREA01 (4110,-399) is examinable in PCPX-96093 (X01 0x800F1980): the plaque flies to the camera at
  twice the size until Circle, and the big "?" bubble (unused in retail) pops over Tombi; no text, event or flag.
  Same code in SLPM-80165 X00 (no rock placed); retail kept only the draw. Run in tools/psxemu on 2026-11-13
  (`tools/psxemu/pre9_rock.py video|trace`): confirmed; the trigger is Up held + Circle in front of the plaque; the
  run-time trace finds no script flag, event, text or counter tied to it (only the "?" SFX 0x1A, and the demo countdown is held while it runs).
- tools/psxemu multi-build (2026-11-13, tools/psxemu/README.md): `Machine(build=pal|usa|jp|beta|jpdemo|prepre9|
  prepre8|dengeki|hyper|yoiko2)`; non-PAL entry points from byte-signature tables (`libsig.py` -> `syms/<build>.csv`, FMV task
  included). All ten boot to gameplay (title, START, AREA00 or PrePre 9's Dwarf Village); PAL bit-identical.
- PAPX-90023 (*Yoi Ko to Yoi Otona no. PlayStation Taikenban Vol.2*, 2026-11-13, docs/JPDEMO.md "PAPX-90023, the
  same-day sampler build"): SLPM-80165 rebuilt two hours later for a sampler disc; data identical but for the text.
  New: no debug area select (the only 1997 build without it), no disclaimer / OP_UTA / 100JP, CdSearchFile loading,
  START+SELECT back to MAIN.EXE, the wise man's "this version ends here" moved into dialogue 56 with a new line, and
  event hint 4 "you have to be able to swim". No new area, object, graphic or sound.
- WSS scripts across all builds (2026-11-12, `tools/wss.py`, docs/CUT_CONTENT.md "WSS event scripts across builds"):
  retail orphan entries are movement/fade helpers only; 0200.WSS stages the woodcutter line (2,54) for villager 16,
  whose talk case is missing (every build); JP/beta 0201 give 2 Torches for event 177 and no Baron after 113 (PAL
  fixed); PrePre 9 keeps the 14 / 20 / 177 triggers as dead code, the 177 branch rewarding Charity Wings.
- PAL X000 at 100 % (2026-11-08): the A00_WOODEN_BRANCH_HANDLERS subtype 1/2 handlers woodenBranchBendMiddle / woodenBranchBendEnd
  (only port2/runtime/x000_handwritten.c had C for them), matched with the JP-round tricks (a `static __inline__`
  for the bend body moved the last register). Checked with tools/ncheck.py (no dosbox for matchcheck here). The
  port's hand-written copies may now be redundant: not touched. Then D0SPSUB 800E89F8 (4280 B) matched with a
  volatile asm copy of the `Pal *t` table pointer (hides its constant value from cse, which had swapped the addu
  operands). Whole game 99.68 %; left: D0SPSUB 800EFD6C (786), D0SPSUB2 800E999C (178, h must outrank the block-copy
  pointer), D0SPSUB3, and Psy-Q.

- Area names from the game's map in the area select (`port_mods.py`) and the save editor: `save_import.py`
  ROOM_NAMES_EN/ES + AREA_ROOMS (every disc area / section -> map area and room, improved Spanish applied),
  `place_name()`; the hand-made lists are gone (STATUS point 4 of 2026-11-03).

- Map graph across builds (2026-11-04, `tools/map_tables.py` + `map-tables.yml` on the GAME_FILES_URL_* secrets):
  PAL = USA = beta 1998-02-03: 65 nodes, 55 links, 115 route entries, node 41 (-269, -974, -40, in the sea west of
  Mushroom Forest) referenced by nothing. JP retail: the same first 55 nodes and links; PAL/USA/beta add the
  west-coast strip (nodes 55-63, region 10) and node 64 (region 7). PrePre Vol.8, PrePre Vol.9, Dengeki D5 and the
  SLPM-80165 demo: no node table, no links table and no retail signature anywhere on the disc (their DSPSUB.BIN is
  about 48 KB against 162 KB retail): the pause map graph did not exist yet in the 1997 demos.

- PrePre Vol.9 item / event text (2026-11-04, `jp-demo-text.yml`, disc PREPRE9, whole dump in the job log): the
  1997 demo has no sub-screen name table; its item names live in the "<item>をつかった" ("used <item>") lines of
  the WFM1 block 0 of AREA01/A008.GAM (AREA02/A003.GAM holds the same block), 37 items in retail order, and the
  event titles in block 1 (30 titles, 18 glyphs of that block not in jp_charmap.json yet). Two items are not in
  any retail build: ケガをしたコイヌ (injured puppy) and はやさレベル＋１ (speed level +1); the rest match JP retail.

- Demo item icons (2026-11-04, `tools/item_icons_find.py` + `item-icons.yml`; `--cells` looks for a demo's own cells
  on another disc): PrePre Vol.9 keeps them in TOMBA/A00012.000 (1536 px wide page, retail 15-column grid from x 512),
  41 of 46 cells pixel-identical to the retail icon of the same id; new art in cells 35 (pig snout = the demo's Baby
  Pig), 36 (orange curly key) and 44 (corkscrew). Dengeki D5 (TOMBA/SYSTEM/A00012.000) has 61 retail cells plus
  snout (24), pod (34), key (36), corkscrew (44), wine bottle (45), white powder (52), grey rocks (61): the community
  "demo exclusive" row. Its description bank (SYSTEM/A00013.000, 201 entries in retail id order) already calls 36 /
  44 / 45 the 1,000 / 10,000 / 100-million-year keys and 52 / 61 Rain Essence / Iron, so those icons are older art
  of the same slots; no demo has any text about a cork or wine. Item 64 is described there as "a valve that doesn't
  leak". The disc's own ITEM_ICON_CLUTS are not found by the retail prefix (renders use the retail row of the slot).
  Dengeki text (jp-demo-text, DENGEKI_D5): the event hint bank (A00014, 200 entries) is in retail event-id order up to
  ~124 (later ids are "???"); hints at ids 26, 83, 87, 88, 112, 115, 120, 121, 172, 173 describe things no retail text
  has (secret spell, a dinner party feast, melting something to open a path, rolling down as a snowball, a hidden
  power that stops you moving, words that make something move, winning a prize, "a forgotten thing is a memory?",
  Santa's parasol, "what's that!? bananas"). AREA00/A006 #59/#64: the 100 Year Old Wise Man offers to appraise items
  whose use you don't know (not in retail). `bash tools/disc_fetch.sh DENGEKI_D5` puts the disc in game_dengeki_d5/.
- Dengeki D5 vs PAL, code and objects (2026-11-04, disc in game_dengeki_d5/ via disc_fetch.sh, scripts kept out of the repo):
  xmatch finds 735 PAL functions in TOMBA.EXE (31 % of its code, 111 identical) and 151 in AREA00/X00.BIN (overlay
  base 0x800F4A48, from its jal targets). fn_vs_pal: the pump rocks are the retail ones (pumpRockSquash
  81 %, pumpRockHitWobble 78 %; taken for village NPC walkers until 2027-01-01); the hooded old man handler (layer 3 type 0x15 in
  this build, 2704 B) is only 48 % similar to updateHoodedOldMan. Load lists are the PrePre 8 layout (20-byte
  records after the file table at exe 0x5D31C), no APD kinds: the object placement lists live inside D003.GAM
  (= D103 = D203) at +0x481CC/+0x488DC/+0x490DC (rooms 0-2) and +0x4962C (area list), D302 +0x5CC, D503 +0x11784,
  same 16-byte records as PAL. By bytes 300 of 422 PAL AREA00 records are there; by position the only objects PAL
  does not place in the village: five layer 4 type 8 "static solid" sprites (handler at X00+0x28E60, the
  cullObjectToDrawList(360) variant of updateStaticSolid; PAL emptied that slot) at (1021,-120)/(1117,-197)/
  (1198,-251) in room 0 (sprite frames 46-48) and (2546,-476)/(2612,-370) in room 1 (frames 53-54); two layer 7
  type 0 and four type 1 effects in room 0 (y 144 / 260); one flying bug (layer 2 type 0x27) in the area list at
  (2642,-300,168); plus re-placed foliage (type 0x24), backdrop sprites (0x14) and climb props (0x0A). The handler
  tables are at exe 0x8006A3E8 (layer 4, 49 entries), 0x800679B8 (layer 2, 50) and 0x80069D64 (layer 3, 58).
  Not done: rendering those five sprites (the village SPR bank was not located; A006 is a 16-bit page).
- Hyper PlayStation Re-mix No.12 (SLPM-80167, build 1997-09-22; secret / variable GAME_FILES_URL_HYPER12, 2026-11-04):
  the missing link between PrePre 8 and the October demos. Same file layout as PrePre 8 (DATA000-004, TIM000-011,
  PLAYER.WPP, single TOMBA.EXE with the test menus, PLAY DEMO / RANKING DEMO / TO BE CONTINUED) but already with WFM
  text (DATA000: 64 dialogues + 16 event titles), the three sub-screen overlays (DSPSUB*.BIN) and a new COCKA.WPP
  (82 frames: the Kokka bird; PrePre 8's "grey bird" is this). Load lists: 20-byte PrePre 8 records at exe file
  0x681E0 (system) and 0x68604 (area 0): lists 1-3 village (DATA001, TIM004/005 + CLUT01-03), 4 the 2D interior
  (TIM007 + DATA002 collision, still there), 5 the street (DATA003: WHM 2140 then WMD at +2140, 77 KB, 1137
  polygons; PrePre 8 had 1001) and 6 the house (DATA004: WMD at +3420, 983 polygons; the pig sign of PrePre 8 is
  gone). Renders made with tools/room.py + jpdemo_rooms.parse_wmd_demo from those lists (nothing committed).
  Text: all 64 lines have a close JP retail twin except the place names and the 100 Year Old Man's two appraisal
  lines (so the cut appraisal mechanic spans Sept-Nov 1997). The hungry monkey introduces himself as サンタ (Santa):
  the Dengeki hint "Santa's stylish parasol" is the monkey, renamed Charles later. Kid at the pond: "can you swim?
  the turtle helped you this time, beyond that door you must swim" (the swimming gate of the big puddle). Event
  titles include 大きな水たまり？ (unused retail event 6), コッカタマゴの中身, オイラ泳げない…, かくれ里のヤン.
  Code: xmatch 643 PAL functions in TOMBA.EXE (25 %). Rooms 4/5 (lists 5/6): the PrePre 8 exit triggers (x >= 0x4A2
  in room 0, 0x4EC..0xA46 in room 1, x < 0x51 / 0x29 back) are in the Hyper player controller too (0x8002D81C..
  0x8002DB00), but the PrePre 8 entry-record table (x, y, mode, area, room, entry) was not found in the same shape
  and func_8002816C has no masked twin, so reachability is likely but unverified (no emulator run).
  Discs now live in game_<name>/ (tools/disc_fetch.sh): /dev/shm is wiped when the idle container restarts.
- Demo event triggers vs retail (2026-11-04): the demos' setEventStarted / setEventComplete are not masked twins of
  PAL's (Dengeki 0x8001C25C / 0x8001C37C, Hyper 0x8001D414 / 0x8001D510, found through fn_vs_pal + the l3 wise-man
  handler's calls). Ids with an immediate: Dengeki starts 2, 4, 8, 37, 166, 169, 182 and completes 2, 3, 5, 166;
  Hyper completes 2, 5. Against every PAL immediate (MAIN0 + all overlays) the one trigger retail lacks is
  **event 4 "Motocross Course" started from the village scroll controller** (Dengeki X00 0x80116730, 1456 B, 25 %
  like updateA00ScrollController): a state machine on the player position (0x1F80016A/16E) with the PrePre 8 room
  exits (x >= 1186, y >= -60; 1261..2630 / y < -149) and, high in the village (y < -1369, scroll word 0x1F800172
  == 450, x < 2188, then a flag at 0x1F8001CC), setEventStarted(4, 0, 1). Retail starts 4 in AREA03 (X003).
  Follow-up: that top zone is the hut door (dispatchAreaInitB sub 4 at 1987,-1379) and sign sub 7 (2327,-1356), both
  placed in PAL too; the trigger stops the BGM (0x8001E7D4 / 0x8001E724, SsSeqStop-like), creates a thread (task
  0x8002CF40) and only then starts event 4: it is the demo's stand-in for the climb to Phoenix's Mountain, whose
  area is not on the disc (the wise man's "this version ends here" lines; the TO BE CONTINUED card is drawn by
  0x8001B904, reached through a table, no direct caller). Not a lost location. Dengeki hint 166 names the monkey
  サンタ, confirming Santa = Charles. Event 5
  / 166 are completed in the same scenes as retail (a00DarkCloakedFigureScene, Charles talk) but by register there.
  pumpRockSquash / pumpRockHitWobble (the pump rocks, taken for patrols then) in the Dengeki are a different revision (word-aligned diff useless),
  not a constant tweak; no other movement code without a PAL counterpart was found. Map tables: none in any 1997 demo.
- Game-file downloads (2026-11-04): every workflow and the bootstrap go through `tools/ci_download.sh`, which takes
  direct / Dropbox / Drive / public MEGA links (megadl). Drive hit its quota on the PAL, JP and Dengeki files that
  day; the owner moved PAL, JP and Dengeki to MEGA links.

- psx_tomba cross-check (2026-11-05): their JP symbols gave us 29 names for generic `func_*` functions (files
  renamed, e.g. `src/CdStatus_slps01144.c`) and 54 missing function symbols paired with PAL by name; on top of the
  sweep's 85.03 % the JP report is 85.05 % (2779 of 3102 functions, +13). 23 naming disagreements kept on our side (notes/psx_tomba_jp_names.md).
  Their overall progress is below ours (SDK 88 %, main 78 %, overlays 77 %); LICENSE claims MIT but the file 404s.
  Our LICENSE is now the plain MIT text (the scope note moved to the README) so GitHub identifies it.

- Bootstrap check (2026-11-05, a full run from a restarted container): two fixes. `tools/session_bootstrap.sh`
  installed wasi-libc only when clang-18 was missing (the image ships clang-18 without it: every wasm file failed,
  exit 0); now each piece of the wasm toolchain is checked, and a failed wasm build is reported in the log. And
  `port2/wasm/patch_w2c.py` forwards a `.Lname_bitcast_invalid` stub to the function under its real wasm2c name
  when `name` is only an alias (wasi-libc's ftello / fseeko are __ftello / __fseeko: `w2c_tombi_0x5F_ftello`); the
  rebuilt build/wasm/tombi2w ran 600 headless frames. Python tests, the patch validator and the i386 smoke test pass.

- PC window fit (2026-11-05): a window dragged to a size that is not within 1/16 of an integer multiple of the
  picture now gets the aspect-keeping fractional fit instead of floating at the integer scale inside borders
  (`port_window_fit`, sdl.c; `--fit` still forces the fractional fit always). Checked under Xvfb with xdotool: 682x512
  window -> 682 px wide picture (2x), 953x1000 -> 953 wide, 700x520 -> 682 wide (still 2x, small borders).

- Panel (c8529a5): event detail page redone as the Items showcase (icon 3x on stone, title 16 px + state; Dónde =
  plate / area / room lines + "Ver en el mapa" when the marker is in the loaded room (Map tab centred on it, zoom 2);
  Quién only when it adds something, else Pista, else no window; planks Volver / Seguir / Ocultar; no route graph,
  no face, no key help on Android). One shared scroller (`Scroll`, panel.c) for the Events lists, the Items grid and
  the warp destinations: pixel drag, time-based fling, clamp, indicator, no paging; `drag@...@N` spreads a swipe
  over N vblanks. The Map tab still only shows the loaded room (events elsewhere get no map plank).
- Android arm64 support through wasm2c; SDL/JNI calls on the thread's own stack; panel canvas handed to Android
  unscaled; short/char returns sign-extended (fixed vanishing scenery at the bending branch).
- `--fps auto` turns interpolation off when the display is not faster than the game (fixed movie flicker on 60 Hz
  screens).
- Panel: Items page = showcase + scrolling icon grid (double-height action plank, 24 px label); Status = 2x2
  dashboard; Events list one thing per line with place plates; improved-translation letters (glyphShift undone),
  built accented capitals, Á/ª decoding; side map drawn once into cached tiles.
- Save import: replace (asks, backs up the card, keeps last 5 in saves/backup), "Guardar en otra ranura"; the port
  emulates only memory card 1 (old card 2 saves merged once); launcher dialogs drawn in the launcher style.
- Spanish "Objetos"/"Usar objeto" labels built from the disc's own Swedish/Spanish letters; SV/DA Select crash fixed.
- Translation: Garfio → Gancho; caged leaf-butterfly dwarf rewritten from the JP/EN originals.
- GitHub wiki (afsenovilla/Tombi-Decomp/wiki): the session cannot push to it; the user pastes pages
  (`docs/wiki/Home.md`, `Builds.md`).
