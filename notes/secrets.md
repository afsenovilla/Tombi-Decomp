# Hidden / debug features and cut content

Method: byte scans of MAIN0.EXE, MAIN1..8.EXE and every overlay on the disc for stores to scratchpad flags (`sb/sh/sw x, 0x1B4(reg)` etc.),
the Ghidra decompile of MAIN0 (`game/MAIN0_EXE_decomp.c`) for readers, and `tools/psxemu` (poke the flag, drive the pad) for verification.

## Result in one line
There are **no button-sequence cheats** (no table of pad codes with a counter) in the pad readers of MAIN0 that were reviewed, and **no code
anywhere writes the debug flags**: they stay 0 unless set from outside (GameShark / emulator poke). All of it is dead debug code left in the retail game.

## Debug flags (scratchpad, 0x1F800000 + off). Nothing in MAIN0..MAIN8 or any overlay stores to these offsets
| flag | read by | effect when != 0 | verified |
|---|---|---|---|
| `0x1F8001B4` `debug_mode_enabled` | `introSequenceHandler` (0x80019D88, 2 reads), `displayDebugScreen` (0x8001A0F0), `debugSelectHandler` | NEW GAME opens "AREA SELECT = nn / SECTION SELECT = nn" (gameplay mode 0) instead of the village; UP/DOWN pick the row, LEFT/RIGHT change value (clamped by the section table at 0x80078790), CIRCLE/START loads that area+section. Also re-entered when Tombi dies in a debug-started game. | yes, PNG `debugselect` (title -> poke -> START; reproduced by `capture.base_state`) |
| `0x1F8001AB` | `initGameConfig` (0x8001783C) | NEW GAME gives a **debug loadout**: equipment/inventory bytes at 0x8009D1A4.. = 1B 21 22 15 16 17 20 1D 18 1C 05 06 24 14, `0x8009D2A4` = 0x0E (instead of 0x20 / 2), and ~12 progress flags (0x8009D0A9..0x8009D0C8) set to 1. | yes (poke before START: bytes read back as listed, game starts normally) |
| `0x1F8001B3` | `initGameConfig` | != 0 skips both the normal and the 1AB loadout (leaves the config as the caller set it). | no (static) |
| `0x1F8001BD` | main loop (`main`, 0x80016604) | while R2 is held (`pad & 0x200`) and a display mode flag (0x1D0/0x1D1) is on: the D-pad moves the display environment (`DAT_8009BC80/82` +-4 per frame) = screen position adjuster. | no (static) |
| `0x1F8001BE` / `0x1F8001BF` | main loop (0x80016824 / 0x80016790) | frame control through `0x1F8001F0` / `0x1F8001EE`: with 1BE: L1 (0x400) toggles pause (1EE), L2 (0x100) held steps / freezes (`1F0 ^= 0x4000`, the thread table is not run when 1F0 > 0x4000); with 1BF: L1 flips `0x8000 - 1F0`. Needs 0x1CC == 0, 0x1CE == 1 and 0x1D0/0x1D1 != 0. | partly: poke 1BE = 1 in AREA00, L2 sets `1F0` to 0x4001 (freeze); L1 toggle did not change 1EE in the test (not understood) |
| `0x1F8001BB` | area task step (0x8001A810, `FUN_8001A64C`) | != 0 stops the countdown `0x8009C980` that ends the mode (timer / auto exit of a state). | no |
| `0x1F8001B8` | `FUN_8001CA58` (0x8001CBD8) | != 0 blocks the button-mask check (`0x1F8003CA & pad`) in a menu = disables that input. | no |
| `0x1F8001BA` | message box step (0x8002D89C; JP source `src/func_8002DA3C_slps01144.c`, `debugNoSaveScreen`) | != 0: in a box with a choice (save sign), Cross no longer calls `openMenuScreen(4)` (the save screen). | no (static) |

`fontDebugPrintf`, `SetGraphDebug(0)`, `CdSetDebug` are Psy-Q leftovers (printf into a stub); the debug screen text is drawn by the game's own font.
No other debug menu or unreachable screen found: `displayDebugScreen` / `debugSelectHandler` are the only ones named.

## Title screen
`loopTitleScreen` (0x8004E41C): holding RIGHT-ish bit `0x20` in `0x1F8001F8` (held pad word) draws one extra sprite (`func_800E972C(0x38, 0xA0, 0)`), probably a
cursor/hand; not a secret. Button sequences: none (only UP/DOWN/CROSS/START handling; menu has 3 entries incl. the options).

## Event titles (CFNT999*.WFM, 136 entries 0..135)
The title text of event e is `D_800806B4[area][e]` (RAM 0x80080410, 200 bytes = 200 events, identical for all 20 area slots; the 0x800806B4 array holds 20
pointers to it). Layout record list = area-overlay table `[e]`.
- Referenced entries: 2..134 except **90 "The Black Water"** and **126 "The Rusty Steel Car"** (English; 90 / 126 are never selected by any event id;
  the other 131 distinct entries are used, with a few unused slots 0xFF in the table: events 6, 18, 45, 48, 52, 58 .. = no title, fallback entry 1
  "!!!DUMMYCUBE!!!").
- **Entry 52 "MiniatureMakingTrumpets" IS in the table (event 32)**, so it is not removed from the title table; it is the one without a layout list in the
  aligner (`tools/title_layout.py`), the alignment of lists to dialogues is by length so the "missing lists" are 4 guesses (52, ~90, ~126, 135): 90 and 126
  being unreferenced fits the "no list" for them. 135 ("......................") is past the table end (max 134) = placeholder; 0 ("CLEAR!") is the banner bitmap source only.
  Whether event 32 can ever be awarded was not checked (script op not located; `awardEventProgress` is reached from script op 0x8003AA68 `scriptOpAwardEvent`,
  which is not in a MAIN0 table, so the scripts use the overlay op table). Not resolved: tracing the per-area table at 0x8013A044 (it holds a pointer and
  a byte table, not the pointer array the decompile assumes).

## Event titles in other versions (tools/event_titles.py)  [V]
- **Beta 980203**: one 200-byte table (exe 0x6623C), byte-identical to PAL (90/126 unreferenced too).
- **JP (SLPS-01144)**: one 200-byte table per area into that area's own title list (WFM2 block 1 of AREAnn/A00x.GAM; AREA01/A008 and AREA18/A003 have a block whose dialogue-table word is only valid as u16, so tools/jp_text.py skips them). Tables: X00 0x4E0B4, X01 0x5151C, X03 0x4B850, X04 0x45E80, X06 0x358B8, X09 0x409B0, X10 0x44068, X11 0x2EE74, X13 0x2D164, X14 0x39F08, X16 0x2E638, X17 0x2E8F0; exe file offsets 0x662D0 (area 2), 0x66438 (5), 0x665A0 (8), 0x66708 (18), 0x66870 (19). PAL's 20 identical pointers are the remains of this.
- Only JP title text no table uses: 風になりたい ("I want to be the wind", AREA19 list). CLEAR!/dummy as in PAL.
- Events PAL leaves 0xFF that JP titles (JP description from SYSTEM/DSPSUB.BIN block 1 in brackets):
  6 大きな水たまり？ (Big puddle?) · 18 ドワーフの助け (Dwarves' help; area 0: 魔女の忘れもの) · 45 ＡＰスロットマシーン · 52 渡れなくなっちゃった… (Can't cross any more) ·
  59 族長のたのみごと？ · 60 コトバを吸いとろう！Ⅱ · 61 マサカリ族のヒミツ · 67 解読？らくがき岩 (Decode the graffiti rock) · 74 電気うなぎを捕まえろ！ ·
  **76 黒い水の不思議 = PAL #90 "The Black Water"** · **83 動かない鉄の車 = PAL #126 "The Rusty Steel Car"** (so both "unreferenced" PAL strings are just unwired: 76/83 are 0xFF in PAL) ·
  89 緑の占い師 (Green fortune teller) · 94 仲良くしようよ · 95 木人の村の大岩 · 96 未完の橋… · **97 = 0x61 動かない時計台 ("The clock tower that won't move", [clock with stopped hands])** ·
  98 こわれない歯車？ (Unbreakable gear?) · **99 = 0x63 材料はどこだ！？ ("Where's the material?!", [something tougher than stone])** · 100 鉄のカギ穴 (Iron keyhole) ·
  138 つかまえてごらん · 139 ３姉妹のかくれんぼ · 140 ３姉妹への手紙 · 184 おいら、悪い子？ · 186 マサカリの集落？
- The other cut-town events are titled in PAL already: 0x3E #89 "Tree of Knowledge Knows", 0x4F #98, 0x67 #100 "The Cute Witch", 0x69 #94 "I Need a Bomb".
- Port candidates: 0x61 -> new string "The Clock Tower That Won't Move" (started by Stonetown npcSet0ESceneStep1, the stopped-clock talk); 0x63 -> "Where's the Material?!" (npcSet0FSceneStep2, the smith / iron gear item 0x3E); 0x62 "An Unbreakable Gear?"; 76 -> #90, 83 -> #126 (existing PAL strings). No version gives English text for 0x61/0x63.
- Still 0xFF everywhere checked: 48, 66, 68-72, 75, 84, 91-93, 101, 106-110, 117, 122, 130, 131, 136, 137, 141-143, 147-149, 152, 154, 155, 158, 162, 163, 165, 192-199.
- **None of those 45 numbers is a silent flag (2026-12-31)** [V]: `tools/event_flags_scan.py` follows the number of every call to the four event routines and every load / store in `SCRIPT_FLAGS` through the registers, reads
  the WSS operands and decodes the tables that hold numbers (scene steps of X000 / X002 / X004 / X006 / X013, X014 boss rooms, D0SPSUB item conditions). In PAL 65 of the 200 numbers have no hit: these 45 and the 20 titled dead ids
  (6 18 32 45 52 59 60 67 74 83 89 94 95 96 100 138 139 140 184 186); the other 135 all have one, which is the control. `--disc usa|jp|beta`: no hit for the 65 either (code only, data tables not decoded there).
  Hints exist for 75 91 106 109 117 122 143 165 (PAL and JP) and 130 136 137 198 199 (JP only). Icons of their own: 75 (frame 200), 122 (249); 143's slot (205) has event 88's drawing.
- CI run 41058469474 (report.yml): beta 980203 table == PAL (confirmed on CI too); jpdemo SLPM-80165 and PrePre8: no table found by event_titles.py (PrePre8 draws titles from a TIM strip; the jpdemo titles are mostly イベント０xx placeholders); USA SCUS-94236 (run 41059231331, secret now set): one table at exe 0x67C28, byte-identical to PAL (90/126 unreferenced); USA adds nothing. PrePre8's TIM title strip (docs/PREPRE8.md) adds 少年旅立ち and あれま大きな水たまり (= event 6).

### Port: titles for the 0xFF events (with --cut-content; console untouched)
`port_civ_title` (port2/shims/psyq.c, hook in port/fixes.txt spawnEventTitle) now also runs with --cut-content in every area:
76 (0x4C) -> CFNT999 #90, 83 (0x53) -> #126, and 22 titles translated from JP (tools/port_event_titles.py ->
port2/shims/port_event_titles.h: glyph indices of each CFNT999x font + word layout; other languages use the English text
when their font has the letters, else no title). Checked with `--title 3000:ID` (EN 97/99/139/83/95, ES 97/99/74/83).
The sub-screen event list is not changed. English / Spanish:
  6 (0x06): "A Big Puddle?" / «¿Un gran charco?»
  18 (0x12): "The Dwarves' Help" / «La ayuda de los Enanos»
  45 (0x2D): "AP Slot Machine" / «Tragaperras de PA»
  52 (0x34): "No Way Across..." / «Ya no se puede cruzar...»
  59 (0x3B): "The Chief's Favor?" / «¿El encargo del jefe?»
  60 (0x3C): "Masakari Language" / «Idioma Masakari»
  61 (0x3D): "The Masakari Secret" / «El secreto Masakari»
  67 (0x43): "Decipher? The Graffiti Rock" / «¿Descifrar? La roca garabateada»
  74 (0x4A): "Catch the Electric Eel!" / «¡Atrapa la anguila eléctrica!»
  89 (0x59): "The Green Fortune Teller" / «El adivino verde»
  94 (0x5E): "Let's Get Along" / «Llevémonos bien»
  95 (0x5F): "The Wood Village's Big Rock" / «La gran roca del pueblo de madera»
  96 (0x60): "The Unfinished Bridge..." / «El puente sin terminar...»
  97 (0x61): "The Stopped Clock Tower" / «La torre del reloj parada»
  98 (0x62): "An Unbreakable Gear?" / «¿Un engranaje irrompible?»
  99 (0x63): "Where's the Material!?" / «¡¿Dónde está el material?!»
  100 (0x64): "The Iron Keyhole" / «La cerradura de hierro»
  138 (0x8A): "Catch Me If You Can" / «Atrápame si puedes»
  139 (0x8B): "The Three Sisters' Hide and Seek" / «El escondite de las tres hermanas»
  140 (0x8C): "A Letter to the Three Sisters" / «Carta para las tres hermanas»
  184 (0xB8): "Am I a Bad Kid?" / «¿Soy un niño malo?»
  186 (0xBA): "The Masakari Village?" / «¿La aldea Masakari?»

### Where the 0xFF events are started / completed (PAL and JP)  [V = binary scan, I = inferred]
Method: every `jal` to `awardEventProgress` / `setEventStarted` / `setEventComplete` / `getEventState` (PAL 0x8005A7A0/A8A8/A9A4/AA60, JP 0x8001C784/C88C/C988/CA3C)
with an immediate a0, in MAIN0..8 and every X/I/D overlay of both discs (`/dev/shm` throw-away scanner); `lui 0x800A` + load/store of `SCRIPT_FLAGS` (0x8009CDA4) + E in the
language-0 binaries; `objects.py events` (doors, sequences, AREA14 controller); the 9 WSS scripts; src/** (`setEvent*`, `o->wac` is a timer in enemies, not an event id here).
**JP = PAL for every hit** (same functions in JP INFO2.BIN / X16.BIN). JP hint = DSPSUB.BIN block 1 dialogue E. Icon = `ICONS[E]` frame (see "Event icons" in docs/CUT_CONTENT.md).
| E | started | completed | flag read | JP hint | verdict |
|---|---|---|---|---|---|
| 6, 18, 45, 52, 59, 60, 67, 74, 94, 95, 96, 100, 138, 139, 140, 184, 186 | nowhere | nowhere | nowhere | 6 "heard about a big puddle", 18 "have the lumberjack dwarf cut a tree", 45 "more AP = better item", 52 "no bridge, stuck", 59 "find the spear the chief lost", 60 "learn the Masakari language", 67 "decode the graffiti rock", 74 "catch the dangerous electric eel", 94 "don't compete, get along", 95 "stopped by a broken bridge", 100 "a door with a keyhole that won't open", 138 "keep calm, find the exit!!", 184 "friends matter", 186 "climb high to see far"; 96/139/140 "······???" | dead ids: no code, no data, no script references them [V]; icon and JP title only. 60/61/186 (Masakari), 94/95/96/100 (Wood village / bridge / Iron keyhole) belong to cut content by theme [I] |
| 61 Masakari Secret | nowhere | nowhere | AREA16 s0 Stone town (I0NFO2 `topdownA16ActorOpenDialogue` case 8 / `topdownA16ActorDialogueBank2`): 0x3E started -> (2,2), 61 == 0 -> (2,0), else a counter | "solve the Masakari secret" | read only in the cut town [V] |
| 76 Black Water (PAL #90) | AREA17 s0 Iron town scene `npcSet0FSceneStep1` (I0NFO2 0x800FC7D4; JP INFO2 +0x13E20), after (2,3)/(2,4) | nowhere | AREA17 bomb maker `topdownA17ActorDialogueBank3` (compares its byte with event 97's) | "a thing with dangerous power" | cut town only [V]. Item 109 "Black Water" is never given (no `addItemToInventory(0x6D)`) and its use-check (AREA18 s2) has no reaction |
| 83 Rusty Steel Car (PAL #126) | nowhere | nowhere | nowhere | "how do you move the iron car?" | dead id [V]; tie to the AREA11 Factory "GoGo car" text is [I] |
| 89 Green Fortune Teller | nowhere | nowhere | nowhere | "hear the green fortune-teller's story" | dead id [V]. Only context: AREA11 s0 (Wood village) villager dlg 3 "a fortune-teller lives in this hut, but she has a condition" and the ZZZ hut H3 (docs/CIVILIZATION.md); icon frame 227 |
| 97 Stopped Clock Tower | AREA16 s0 Stone town scene `npcSet0ESceneStep1` (I0NFO2 0x800FBAC8; JP +0x13114), two Stone People, (2,5)..(2,9) | **X016 `brokenStoneGearsRepair`** (0x80117710; JP X16 0x80114FF0): use item 0x3E Iron Wheel at the gears (Clock Tower, AREA16 s3/s6) | AREA17 smith / bomb maker (== 0xFF = done) | "a clock with stopped hands" | start cut; completion in the side-view Clock Tower code [V]. `checkStoneGearsTrigger` only needs 97 != 0xFF, so it does not need the start. The Iron Wheel is given only by the cut AREA17 smith (`npcSet0FSceneStep4`, only immediate `addItemToInventory(0x3E)`); a data-driven chest was not ruled out |
| 98 Unbreakable Gear? | **X016 `brokenStoneGearsTalk`** (0x801175E0; JP 0x80114EC0): Up at the gears, MFNT160 (4,0) "the stone gears are broken", when 98 == 0 | AREA17 s0 `npcSet0FSceneStep4` (I0NFO2 0x800FD844), with the Iron Wheel gift | AREA17 smith | "the clock tower's important gear" | start in the Clock Tower side view (loaded in AREA16 s1..s6) [V]; completion cut |
| 99 Where's the Material!? | AREA17 s0 smith (`topdownA17ActorDialogueBank2` / `OpenDialogue`: `o->wac = 0x63` after (2,6) "an iron gear?") and `npcSet0FSceneStep2` | nowhere | smith: started -> (2,9) | "something tougher than stone?" | cut town only, never completed [V] |
Conclusion: of the 24, only **97 (complete) and 98 (start)** have code outside the cut top-down towns, both in the X016 Clock Tower gears object; whether a retail player can reach
them depends on the Clock Tower sections being loadable (docs/CIVILIZATION.md: AREA16 s4..s6 from AREA18 s1) and, for 97, on having the Iron Wheel. Everything else is either cut-town
code (61, 76, 99 and the other halves of 97/98) or a dead id (20 events).

### Pre-release builds (2026-11-12)  [V = binary scan, I = inferred]
Same method, throw-away scanner (not committed): every `jal` to the four event routines with a0 resolved backwards (also through
`move`, and through a branch whose delay slot loads a0, which the PAL/JP pass had missed for X000 0x8012D7A8 = event 167), plus
`lui`+load/store at `SCRIPT_FLAGS`+E, plus op `9a` in every WSS, plus the data-driven sites decoded (sequence steps `{op, arg}` of the
wise-man scene, the area/room/entry records). PAL rescanned first as a control: it reproduces the table above exactly.
| build | event routines (award / started / complete / get) | `SCRIPT_FLAGS` | files scanned |
|---|---|---|---|
| USA SCUS-94236 | 0x8001E118 / E220 / E31C / E3D8 | 0x8009C10C | exe + SYSTEM/*.BIN + AREA*/*.BIN (base 0x800E7388) |
| beta 980203 | 0x8001D87C / D984 / DA80 / DB3C | 0x800A2884 | exe + SYSTEM + AREA* BINs (base 0x800EDAA8, checked by jal/prologue histogram) |
| JP demo SLPM-80165 | 0x8001C3F8 (title/AP notify) / C4F4 / C614 / C6CC | 0x8009AC54 | exe, X00/DSPSUB/DSPSUB3/OPTSUB00 (0x800E7698), the unreferenced CA01..CA14 (0x8010F560) |
| PrePre 9 PCPX-96093 | 0x8001ED24 (notify) / EE20 / EF40 / EFF8 | 0x800A258C | TOMBA.EXE, X01/X02/INFO/DSPSUB/DSPSUB3 (0x800ED548) |
| Dengeki D5 SLPM-80186 | 0x8001C160 (notify) / C25C / C37C / C434 | 0x800A78BC | TOMBA.EXE, SYSTEM X00/DSPSUB/DSPSUB3/OPTSUB00 (0x800F4A48) |
| Hyper Re-mix 12 SLPM-80167 | 0x8001D374 (?) / D414 / D510 / D5A4 | 0x800A47BC | TOMBA.EXE, SYSTEM A00/DSPSUB/DSPSUB2/DSPSUB3 (0x800EF518) |
| PrePre 8 PCPX-96084 | 0x800216F4 start / 0x800217A8 set-4 / 0x800217F0 complete / 0x80021914 get | 0x800DE21C | TOMBA.EXE (single binary) |

**Lost ids: nothing new.** None of the 24 ids of the table above (6, 18, 45, 52, 59-61, 67, 74, 76, 83, 89, 94-100, 138-140, 184, 186)
is started, completed or read by any pre-release build, apart from the retail sites themselves:
- **USA = PAL** for every event site (same files, same kinds, same counts); WSS byte-identical in effect (same `9a` list).
- **beta 980203 = PAL** for the lost ids: INFO2 (Stonetown/Iron Town scenes) starts 97 at 0x80100D9C, 76 at 0x80101AA8, 99 at 0x80101C38,
  completes 98 at 0x80102B18 (USA 0x800FAAC8 / 0x800FB7D4 / 0x800FB964 / 0x800FC844); X16 starts 98 at 0x8011AF10 and completes 97 at
  0x8011B040 (USA 0x80116930 / 0x80116A60); 61 is only read (INFO2 0x800F81A0 / 0x800F82BC). Same verdict as retail.
- **JP demo, PrePre 9, Dengeki D5, Hyper 12**: zero hits for any lost id. Ids touched at all: JP demo 0, 1, 2, 3, 5, 8, 9, 10, 13, 14, 17,
  20, 21, 22, 37, 127 (read), 166, 167, 169, 177, 178, 179, 181, 182; PrePre 9 1, 2, 13, 14, 17, 37, 127 (read), 169, 177, 178, 179, 182;
  Dengeki 0-5, 8, 9, 10, 13, 14, 17, 20, 21, 22, 37, 127 (read), 166, 169, 177, 179, 182; Hyper 0, 1, 2, 3, 5, 8, 9, 10, 12, 13, 14, 17,
  23, 177. Data-driven sites hold no lost id either: the wise-man sequences (Dengeki X00 table 0x801321A4, JP demo X00 0x8012C480,
  Hyper A00 0x8013069C; ops 8/9 = start/complete) award only 1, 9, 10 (Hyper also 12, like PAL); the area/room/entry records of PrePre 9
  X01/X02 (0x80114A8C, read at 0x800F4908) and Hyper A00 (0x801202C4, read at 0x800F727C) are all -1 (PrePre 8 had event 2 there).
- **PrePre 8 uses its own numbering = retail id + 1** for its 25 list slots [V by title: 1 ジィちゃんの形見 = retail 0 ... 13 ドワーフの長老 =
  retail 12, 23 のぞいてごらん?! = 22, 24 バロンは友だち = 23; only slot 21 消えた長老 differs from retail 20 "Stop the Fight!"]. So the lost
  **6 = PrePre 8 slot 7 大きな水たまり?** and **18 = slot 19 ドワーフの助け** ("Help from the Dwarves"). Neither is started, set or read
  (constants in the exe: 1, 2, 3, 4, 6, 9, 10, 11, 13 = retail 0, 1, 2, 3, 5, 8, 9, 10, 12): both were list titles with no trigger already
  in June 1997. Hyper 12's title block (AREA00/DATA000.GAM, 16 entries, entry 0 = CLEAR!) has 大きな水たまり？ at index 7 = event 6 + 1,
  and PrePre 9's (AREA01/A008.GAM block 1, 30 titles) has ドワーフの助け between ドワーフを救え (17) and 魔女の忘れもの (19), i.e. in
  event 18's place: titled in every demo that reaches it, triggered in none [V for the titles, I for the slot].
- Hint banks: JP demo `SYSTEM/A00014.000` already has the retail hint for 6 ("heard about a big puddle"); slot 18 is an **empty string**,
  while every other unfilled slot is an `イベント０xx` placeholder. Dengeki `A00014.000` has the retail JP hints for all lost ids **except 83**:
  お食事会には ごちそう いっぱい ("a dinner party has a lot of feast") instead of retail's "how do you move the iron car?" [V]: id 83 was a
  different event in November 1997 and became 動かない鉄の車 / "The Rusty Steel Car" later (still never triggered).

**Moved or extra triggers of other events** (not lost, but different from retail) [V]:
| event | retail (PAL / USA) | pre-release |
|---|---|---|
| 169 Biting Plant Flower | completed only when item 8 (Biting Plant Flower) is given to witch Mizuno, X018 `witchMizunoCandyRecipeTalk` (PAL 0x80119A14) | **beta 980203 and JP retail**: completed by *using* item 8 from the sub-screen, `setEventComplete(0xA9, 1)` in the item-use switch (beta DSPSUB 0x800EF290 / DSPSUB3 0x800EF1E8; JP DSPSUB 0x800EB290 / DSPSUB3 0x800EB1D8, src/d0spsub/func_800EA2BC_slps01144.c `case 8`); neither has the X18 call. Moved to the witch for USA (1998-03) |
| 47 Some Cheese Please | I0NFO2 `setEventStarted(47)` 0x800F84D8 | beta INFO2 0x800FD83C: `awardEventProgress(47, 0)` then `SCRIPT_FLAGS[47] = 1` written directly (0x800FD84C); same place |
| 168 The Evil Pig Bag | only completed, by 0210.WSS | Hyper 12 `AREA15/0200.WSS` +0x51A also starts it (`9a` 168, 0); PrePre 9's 0200.WSS does not. Hyper ships only area 0, so this script cannot run on that disc [I] |
| 4 Motocross Course | AREA03 | Dengeki X00 scroll controller (already in docs/STATUS.md) |
| reads | PAL reads 166 in every X overlay's shared part and D0SPSUB, 180 in MAIN0, 20 in I0NFO | beta reads 166 only in X00, no MAIN0 read of 180, no INFO read of 20 (status checks added for USA) |
WSS (`9a` op): USA = beta = PAL. PrePre 9 (AREA01/*.WSS, 7 files) and Hyper (AREA15, 8 files, no 0201) carry the early-area subset
(1, 12, 13, 14, 17, 20, 23, 168, 177, 179, 180, 181); their 0140.WSS awards nothing (retail: 27, 151, 187-189). JP demo and Dengeki: one
0000.WSS (award 1 only).
**Correction (2026-11-12, reachability walk of `tools/wss.py`):** in PrePre 9 the awards of 14 (0210), 20 (0210) and 177 (0200)
are in dead code jumped over by the demo (the 177 branch also gives item 7 = Charity Wings); the live PrePre 9 scripts award 1, 12,
13, 17, 23, 168, 180, 181 only (179 is only read there; it is awarded by Hyper's 0220). Hyper's 0200 awards 14 and 177 live. Details: docs/CUT_CONTENT.md "WSS event scripts across builds".

## Not done
- Exhaustive proof that no overlay has a button sequence (checked: MAIN0 pad readers; overlay pad code not audited one by one).
- Unreferenced dialogue / room / item text.

## Follow-up research: event 32 / titles 90, 126 / dialogue references
Legend: **[V]** verified by reading the binaries (scripts in this section: `tools/dialogue_refs.py`; the event census was a throw-away scan of `jal` sites), **[I]** inferred.

### Event award paths  [V unless marked]
- The award op of the script VM is **game opcode 0x9a** (`execGameOpcode` -> `FUN_8005a7a0` = `awardEventProgress(arg0 = event, arg1 = 0 started / 1 complete)`), not
  `scriptOpAwardEvent` (0x8003AA68): nothing references that address (no jal, no table word in MAIN0 or the overlays), so the earlier note above
  ("reached from script op 0x8003AA68") is wrong; it is a dead psx_tomba-named stub.
- Event ids reach the three routines `awardEventProgress` (0x8005A7A0), `setEventStarted` (0x8005A8A8) and `setEventComplete` (0x8005A9A4) from: (a) MAIN0 and the area
  overlays X0nn / I?NFO* code, (b) script op 0x9a, (c) `rewardJewel` / `rewardPigBag` / `rewardMysteriousMushroom` (MAIN0, immediate ids).
- **Scripts are only 9 files**: `AREA15/{0000,0120,0130,0140,0200,0201,0210,0220,SCR0100}.WSS` (magic `W\0S\0`, u32 size, 64 x u16 entry table from +8, code at +0x88;
  `05 nargs [kind imm32 | 00 var]* opcode` loads the argument registers, then the 1-byte game op). Events awarded there (`05 02 01 id 01 flag 9a`): 1, 12, 13, 14, 17, 20, 21, 23, 25, 26, 27, 80, 86,
  87, 88, 113, 151, 168, 177, 179, 181, 187, 188, 189. **32 is not among them.** (Many of these small numbers are probably not event ids of the title table: 86/87/88/113 etc. look like
  item/other ids of the same op family; not checked.)
- Static `jal` census with an immediate in a0 (MAIN0..8, all unique X*/I* overlays): 116 distinct ids are referenced with a constant. **Event 32 is not one of them**, in no
  language. Neighbours: AREA03 completes 29, 31, 33, 35, 36 and starts 30, 31, 33, 35 (X003); 32 and 34 are the gaps. Titled events (title table byte != 0xFF) with NO constant reference
  at all: 0, 4, 9, 10, 11, **32**, 34, 41, 42, 44, 57, 77, 85, 111, 124, 133, 135, 170, 172. Event 4 is known to be awarded in game (motocross, AREA00), so these are awarded with
  **data-driven ids**: the AREA03 sites are `lh a0, 0xAC(obj)` (X003 0x8011AD10, 0x8011AD54...), the id is a field of an object filled from room object data (not
  located; no overlay writes +0xAC). Conclusion on #52: **not proven either way.**
- Event 32 has real AP values: `EVENT_STARTED_AP_TABLE[32] = 2` (AP_TABLE 1000) and `EVENT_COMPLETE_AP_TABLE[32] = 3` (2000)  [V]. The events that really are dead (title byte 0xFF) all have AP 0/0
  (6, 18, 45, 48, 52, 59-61, ...). So event 32 is a **fully designed event** (title + AP), unlike event 52 (note: event 52 is a different thing: no title). [I] It is probably awardable
  through an AREA03 object whose id comes from room data (its neighbours 31/33 are AREA03 events and the US name list puts MINIATUREMAKINGTRUMPETS between them), or it is a cut event whose
  trigger object was removed from the room data. To settle it: find the object spawn records that fill obj+0xAC (X003 handlers 0x8011AD10 / 0x8011AD54) or run AREA03 in `tools/psxemu` with a watch on 0x8005A8A8/0x8005A9A4.
- Title table: `D_800806B4` (20 identical pointers) -> 200 bytes at 0x80080410 [V, same in MAIN0..8]. Only `spawnEventTitle` reads it (code scan for lui/addiu 0x800806B4 in MAIN0..8 and every overlay: single reader).
  Title entries 0..135 never selected: 0, 1 (fallback for 0xFF), **90, 126** and 135 [V]. So **90 "The Black Water" and 126 "The Rusty Steel Car" are unreferenced** (no event id maps to them and
  no other code reads CFNT999 dialogues, since the table reader is unique) [V]; entry 52 is selected only by event 32 [V]. That they were titles for cut events [I] (their neighbours in the table are in
  event order 89 -> 0xFF, 91 -> 0xFF: the events 89 / 91 exist but have no title, AP 0 [V]; 90/126 titles belong to the 0xFF slots 89/91 or 122/124 by order [I]).

### WFM3 header bytes 16..143 are a group table  [V]
Not "reserved": 64 x u16 bases. `openMessageBox(k, dx, ...)` (src/openMessageBox.c) shows dialogue `*(u16*)(wfm + 0x10 + 2k) + dx`; `showMessageBox*(k, dx, x, y)` pass them through, script op 0x85 (`scriptOpShowMessageBox`
cmd 4 / 8) takes k = arg2, dx = arg3 (WSS: `05 04 01 obj 01 4 01 k 01 dx 01 ... 85`). Group 0 (base 0) = system / items / info text (207-208 entries); groups 1.. are small blocks, e.g. MFNT030S: bases 0, 207, 211, 227, 232, 234, 237, 249, 254
(group 1 = save-point name + a filler, 2 = a character's conversation states...). `k = 13` is called with dx 2 from the overlays (base 0: dialogue 2).

### Unreferenced dialogue  [I, weak]
`tools/dialogue_refs.py` lists, per MFNT0nnS file and group, the dialogues for which no static caller (jal with immediate k/dx in the area overlay, or WSS op 0x85) exists. It over-reports massively: whole groups
of ordinary NPC speech (MFNT020S group 6, the digger's story, 20 lines; MFNT000S groups 7, 9) show up as "no reference" because NPC objects read (k, dx) from room data / state variables (7-12 call sites per area have
computed arguments, many more NPCs are dispatched by a table). So **no cut text could be established**. Cheap hints only (not proof): filler lines that repeat or are punctuation only,
e.g. MFNT020S group 4 `·····???` x3 and group 8 dx 1 `·····???`, MFNT030S group 1 dx 1 `..........???`, MFNT030S group 3 dx 0 and 2 both `...¡Funga!`; MFNT000S group 8 `···`. Save-point
name dialogues (group 1 of most areas: "Montaña tormentosa", "Laberinto subterráneo", "Ciudad de Enanos" followed by `¿Guardar DATOS?`) are never called by an immediate either (the save point object passes the area/section).
Needed for a real answer: decode the NPC object spawn data of the room files (which holds k and dx).

## Room object records: where the data-driven events live  [V = verified in code/emulator, I = inferred]
Format and tool: `notes/formats.md` "Object placement records", `tools/objects.py` (`events`, `list --event N`). The task premise "event 32 is a field of the room record
(obj+0xAC)" is only half true: **+0xAC is written by the object handler, not by the spawner**; the record only supplies the object type and subtype.
- AREA03 `func_8011A874` (and AREA04/12 `func_8011B7C4`) is layer 4 type 7 (`dispatchAreaInitB`): `o->wac = <const by subtype>` then `setEventStarted/Complete(o->wac)`
  (the `lh a0, 0xAC(obj)` sites X003 0x8011AD10/0x8011AD54). AREA03: subtype 0 -> **41**, 4 -> **170**, 8 -> 55; AREA04/12: 0 -> 41, 4 -> 51, 8 -> 55, 10 -> **42**. [V]
- Other non-constant award sites are `lh a0, 2(s)` = `e[1]` of scene sequences ("event cutscene" objects, layer 2) and the AREA14 controller table. [V]

Placement of the 19 events whose award had no immediate (`objects.py events`, own-slot records only):
| event | where | how |
|---|---|---|
| 0 Grandpa's bracelet | AREA13 s1 (type 0x56 scene sequence, X013 op 7 arg 0 at the end of the sequence) | sequence [I: arg 0 read as event 0] |
| 9, 10 | AREA00 s3 (area-wide record, layer 2 type 0x34, X000 sequences) | 9 started (ops 9) / 9 and 10 completed; also 1, 12 |
| 11, 57 (and 58) | AREA04 and AREA12 s15 (type 0x35, X004 sequences) | 11 completed (flag check), 57 started+completed, 58 started |
| 34, 85, 111, 124 | AREA14 s3, s5, s1, s2 (controller types 0x3E, 0x40, 0x3C, 0x3D) | `D_801256A8[section]`, on clearing the room |
| 41 | AREA03 s1 and s5 (type 7 subtype 0), AREA04/12 s0 and s1 | door/switch objects |
| 42 | AREA04/12 s0 and s1 (type 7 subtype 10) | " |
| 170 | AREA03 s1 and s5 (type 7 subtype 4) | " |
| 133, 135 (and 134) | AREA06 s2 (type 0x51, X006 sequences: start via op 10 / complete via op 11) | sequence |
| **4, 32, 44, 77, 172** | **no record/handler found that can award them** | see below |
Also awarded through the same objects (not in the 19): AREA14 30/54/80/160, AREA06 121, AREA02 144/156, X001 164/180, AREA10 150, AREA09 189.

**Event 32 ("MiniatureMakingTrumpets", title #52): no room object awards it.** It is not an immediate, not a sequence/controller/door id in any overlay,
not in the 9 WSS scripts, and no record field carries an event id. Remaining blind spots (so "not proven impossible"): the layer-8 type-1 object
`func_8002B0BC` (`setEventStarted(o->wd2)`, spawned only by X001 code, field filled elsewhere) and overlay functions with no C source yet.
Together with its full AP table entries (2000/1000) the best reading is a **cut event** whose trigger (neighbours 31/33 in AREA03) is gone: AREA03 s1/s5 only holds the doors 41/170/55.
Same verdict for 4 (motocross course; AREA06 awards 133..135/121 via its sequences), 44, 77, 172.

Dialogue references: NPC `(k, dx)` are literals inside the handlers (per state: `m = 8; n = 0..4` ...), NOT record data; room data only selects the variant (subtype). `tools/dialogue_refs.py`
now joins the matched C sources (+~100 pairs: e.g. X003 41 instead of 30, X010 47 instead of 26) with the static call scan; per-group "unreferenced" lists got shorter but remain
a candidate list (handlers without C source and `D_xxx[state]` indexed dialogues are still invisible). `objects.py dialogues` lists the pairs per room (only for handlers with a src file).

## JP vs PAL (AREA11/16/17), first pass
Method: JP read with tools/jp_text.read_disc; function starts = `addiu sp,sp,-N` prologues, matched by function-length sequence (difflib). [V] verified, [S] suspected.
- INFO2: JP `AREAnn/INFO2.BIN` (125,620 B) is byte-identical across AREA11/16/17, as PAL `I0NFO2.BIN` (137,436 B) is. 163 PAL vs 161 JP functions, 139 length-identical; the rest are same-shape functions a few bytes smaller in JP (compiler/text-size), plus one JP-only 692-byte function at INFO2 +0x1938 [S: probably a split of a PAL function, not new content]. The town NPC scene block is the last chunk (PAL 0x16b00, 44,508 B; JP 0x16174, 35,136 B): PAL is larger [V], no JP-only block [S].
- X overlay: X11 193,716 B / X16 191,476 / X17 (JP) vs PAL X011 214,788 / X016 210,692 / X017 214,648 (PAL +~21 KB). Functions: 254 vs 268 (X11), 251 vs 265 (X16). Only JP-only candidates: X11/X16 +0x18438 (1,620 B), +0x1a058 (64 B + 504 B) [S, not verified as new; PAL has no length match nearby]. PAL tail (0x31b80, 11,140 B) vs JP (0x2ed1c, 1,944 B) is PAL-only [V by size], likely data/English.
- Dialogue (WFM2 block 0 of JP A002/A003.GAM vs PAL MFNT*B): AREA11 250 vs 267 (+17), AREA16 226 vs 249 (+23), AREA17 273 vs 290 (+17). Non-empty 250/211/259 vs 259/241/282. JP has NO extra slots [V]; PAL-only is +17 prefix everywhere, plus AREA16 +6 slots and 34 skeleton-different PAL lines at PAL 168..201 in both AREA16 and AREA17 (JP 165) [S: shared bank, not cut-town specific]. Block 1 (event titles): 33/11/12 JP entries.
- Conclusion: no JP-only code path, placement or dialogue found in these three areas at this level; remaining JP-only content is the known 25 event titles. Not done: per-function opcode diff of the town scene functions and placement tables.

### Second pass (opcode diff + placement tables)
Method: opcode skeleton per function (immediates and jal targets masked, difflib ratio); NPC/prop/room records searched in JP by exact bytes. [V] verified, [S] suspected.
- JP INFO2 +0x1938 (692 B): [V] not new logic. Opcode skeleton matches PAL I0NFO2 +0x1988 (716 B) at 0.983 (24 B smaller in JP, same neighbours order); next best 0.29. It is the same function, renumbered.
- X11/X16 +0x18438 (1,620 B): [V] same code in both JP areas, no PAL function matches it (best 0.50 vs PAL +0xab70, 2,632 B, only 265 of 405 opcodes in common; 0.26 with a +-50% size window). Calls 9 targets. [S] a rewritten/shortened variant of PAL X011 +0xab70, not proven new content. +0x1a058 (64 B): 0.80 vs PAL +0x1c3cc (96 B), [S] same family. +0x1a098 (504 B): 0.75 vs PAL +0x1c42c (580 B), [S] same family (smaller JP variant). X11 has many JP functions at 0.5-0.85 (+0x4af8 0.24, +0xcd7c 0.30), so these are not outliers. PAL-only in X011: 41 functions / 39 KB unmatched (X016: 33 / 34 KB, of which one 11,332 B tail at +0x30ac0) [V by skeleton]. No JP function lacks an analogue by a wide margin, except the 1,620 B one.
- Town NPC scene block (PAL 0x16b00 / JP 0x16174): [V] it is DATA, not code (1 prologue, 66% / 73% zero bytes, no ASCII strings). All NPC sets are present in both: SpawnA/SpawnB records of sets 0C,0D,0E,0F,10,11 and the house rect lists of areas 11/16/17 are byte-identical JP vs PAL (JP at 0x173e0 set 0C, 0x17560 0D, 0x17828 0E, 0x17bf4 0F, 0x17df0 10, 0x18018 11; rects 0x16250/0x16270/0x16298). PAL excess +9,372 B: 364 B before the sets and +9,008 B after set 0D (nonzero bytes in the tail: PAL 12,158 vs JP 7,527). [S] the extra is non-placement data after the sets (pointer/animation/dialogue tables, probably language-dependent); content not decoded.
- Placement (areas 11/16/17 via topdown.npc_set): [V] 12/13/16 actors (sets 0D/0E/0F), props 14/7+7/35, rects 3/4/5: zero JP-only and zero PAL-only records (actor subtype, position, room all equal). The three JP INFO2 copies are identical, so the result is the same for all three towns.
- Updated conclusion: nothing JP-only in code, placement or dialogue for AREA11/16/17; only open item is +0x18438 in X11/X16 [S].
