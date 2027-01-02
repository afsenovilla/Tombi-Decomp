# The cut top-down towns of the Land of Civilization

*Versión en español: [CIVILIZACION.md](CIVILIZACION.md).*

Section 0 of AREA11, AREA16, AREA17 and AREA18 was meant to be a top-down town. It would use the same engine as the
Baccus Village and Baccus Lake overviews (`SYSTEM/I0NFO2.BIN`). The code for these towns is on the PAL disc and fully
matched in `src/i0nfo2/`. The NPC and prop placements are also on the disc, as data inside I0NFO2. The section
data is missing: the load lists are empty, so there is no picture, cell map or sprite table. The resident palettes, however, survive in the areas' CLUT files (see Palettes). This page
covers two things:

1. Every data format the top-down engine reads. Each one is checked against a working section with
   `tools/topdown.py`.
2. What each cut section expected: its actors, behaviours, sprite tables, flags, events, exits and Japanese dialogue.

Like `game/`, nothing taken from the disc is committed: no images, text dumps or extracted blocks. Run the tool on
your own copy of the disc.

Addresses: MAIN0 is PAL `SCES_013.31`. I0NFO2 functions and data are at their run address (base `0x800E8028`, file
`SYSTEM/I0NFO2.BIN`, 0x218DC bytes, 196 functions, 100 % matched). Text references are given as `(k, dx)`, the bank
and the index passed to the message functions. The dialogue number shown on screen is `base[k] + dx`, where `base[k]`
is the u16 table at `WFM + 0x10`. For the town WFMs these bases are:

| File | k=1 | k=2 | k=3 | k=4 | k=5 |
|---|---|---|---|---|---|
| `AREA11/MFNT110S.WFM` | 207 | 208 | 227 | 249 | - |
| `AREA16/MFNT160S.WFM` | 207 | 208 | 230 | 248 | - |
| `AREA17/MFNT170S.WFM` | 207 | 208 | 257 | 269 | 270 |
| `AREA18/MFNT180S.WFM` | 207 | 209 | 223 | - | - |

## Which places these areas are

The README calls areas 11/16/17/18 "Village of Civilization (…)". The retail text gives better names (save-point
captions are dialogue 207 of each area's `MFNT*S.WFM`):

| Area | Retail place (PAL Spanish text) | Evidence |
|---|---|---|
| AREA18 | **Ciudad de civilización**, the hub (Civilization Town) | save caption #207 "Ciudad de civilización"; signpost #208 "↑ Castillo de hierro → Torre reloj ↓ Serrería" (Iron Castle, Clock Tower, Sawmill); Mizuno the witch #223-#237; exits of s1 lead to AREA11 s1, AREA17 s1, AREA16 s4 and AREA10 |
| AREA16 | **Ciudad de Piedra**, the Stone People's quarter with the **Torre reloj** (Clock Tower) | #207 "Ciudad de Piedra"; #213-#223 clock tower stopped / repaired by the Miner; #248 "Los piñones de piedra están rotos" |
| AREA17 | **Ciudad de hierro**, the Iron Men's quarter with the **Castillo de hierro** (Iron Castle) | #207 "Ciudad de hierro"; #220 "the gear room"; #240-#247 the Evil Pig bag, the 10,000-year Old Man, the raft "en la fábrica" |
| AREA11 | the **Fábrica** (Factory) and the power station, on the Wood People's side | #220 "Estoy al mando de esta fábrica"; #211 coal; #212 "la central eléctrica funciona de nuevo"; #218 the GoGo car; #221-#226 the bomb for the Iron Castle door; #229-#233 the Funga drum |

The landmarks mentioned in the brief:

- **Torre reloj** (Clock Tower) is in AREA16 (#213/#214/#220/#221/#223). AREA10 #258 calls it "la Torre del reloj"
  and AREA18 #208 points to it.
- **Torre de vigilancia** (Watchtower) is not in this group. It is a save point of AREA01/AREA07 (`MFNT010S` #211,
  Bosque de las 100 flores / Dwarf Forest) and is only mentioned from here (AREA11 #213 "un ascensor cerca de la Torre
  de vigilancia en el Bosque de Enanos", AREA18 #225).
- **10,000-year and million-year bells** ("Campana 10.000 años" / "Campana 1 millón años") are item names. They sit
  at #154/#155 of every area's MFNT (the shared item list), so they do not place anything. The 10,000-year Old Man
  lives "near the pool above the waterfall" (AREA17 #243).
- **Máquina de civilización** (Civilization Machine) is an event title (`CFNT999S.WFM` #95, the shared event list),
  next to "¡Rompe la puerta oxidada!" #93, "Necesito una bomba" #94 and "¡Vamos en la balsa!" #97. These are the
  Factory / Iron Castle / raft quests of AREA11/17.

The Japanese text tells us what the cut towns were. AREA11 k4 is the **Wood People's** (木人) village ("wood really
is the best", the raft craftsman's hut, a maze under the floor). AREA16 k3 is the **Stone People's** (石人) town
(the elevator on the wall, the clock tower gear). AREA17 k5 is the **Iron Men's** (鉄人) town ("Welcome... the Iron
Men's town", the lift, Dr. Gantetsu, the Iron Castle). AREA18 k2 is the **reunited town**, after the Evil Pig's wall
falls ("we could all make one country together again... thanks to Tomba", "more than four times the size of the old
Stone People's town"). So the four top-down sections are the three feuding villages plus the epilogue town. The retail
game replaced them with the side-scrolling quarters.

## Step 1: the data formats

### Where the engine runs

The top-down engine replaces the area overlay: the section list loads `I0NFO2.BIN` (kind 0xF0) at the overlay base
instead of `X0nn.BIN`. Retail sections using it, and the sections it was written for:

| Section | Load list (`SYS/LD0ARnn` list s+1) | NPC set (unlayered variant) | Section controller (`D_80079AD0[area+7]`) | Actor / scenery handler |
|---|---|---|---|---|
| AREA05 s0, s2 (Baccus Village) | complete | 0x07 `updateNpcSet07` | `topdownSectionStepA` 0x800E8B28 | `topdownActorHandler` 0x800F05B0 / `topdownA05SceneryHandler` 0x800F07C0 |
| AREA08 s0, s2 (Baccus Lake) | complete | 0x0C `updateNpcSet0C` | `topdownSectionStepB` 0x800E8C98 | `topdownA08ActorHandler` 0x800F18C0 / `topdownA08SceneryHandler` 0x800F1A60 |
| AREA19 s2 (Ciudad oculta) | complete | 0x11 `updateNpcSet11` | `topdownSectionStepBySection` 0x800E9174 | `topdownA19ActorHandler` 0x800F6B4C / `topdownA19SceneryHandler` 0x800F1590 |
| **AREA11 s0** | **empty** | 0x0D `updateNpcSet0D` | `topdownSectionStepC` 0x800E8D98 | `topdownA11ActorHandler` 0x800F2CA8 / `topdownA11SceneryHandler` 0x800F6D5C |
| **AREA16 s0** | **empty** | 0x0E `updateNpcSet0E` | `topdownSectionStepD` 0x800E8ED4 | `topdownA16ActorHandler` 0x800F3D84 / `topdownA16SceneryHandler` 0x800F0C0C |
| **AREA17 s0** | **empty** | 0x0F `updateNpcSet0F` | `topdownSectionStepE` 0x800E9040 | `topdownA17ActorHandler` 0x800F528C / `topdownA17SceneryHandler` 0x800F126C |
| **AREA18 s0** | **empty** | 0x10 `updateNpcSet10` | `0x80116234`: not an I0NFO2 function (see AREA18) | `topdownA18ActorHandler` 0x800F548C / none |

How the pieces are wired, all in MAIN0:

- **Section objects.** `spawnSectionUnlayeredObjects` (0x8004BFE4) walks `PTR_8007BEE4[area][section]`, a list of
  4-byte entries `{type, variant, ?, init}`. Every top-down section lists type 2 (spawner), type 1 (section/fade
  controller) and type 4 with the NPC set variant. Type 4 is `dispatchUnlayeredByVariant` (0x8004D3B8), which calls
  `D_8007C1C8[variant]`: entry 7 is `updateNpcSet07`, entries 0x0C..0x11 are `updateNpcSet0C..11` (I0NFO2).
- **Section controller.** The controller's subtype indexes `D_80079AD0`. The dispatchers sit at entries 9 (AREA02),
  12, 15, 18, 23, 24, 25 and 26, which is `area + 7` for every area that has one. We inferred this from the table
  layout; it is consistent with what each dispatcher calls. Entries 12..26 are the
  per-area dispatchers named `dispatchSectionUpdate/Draw/Input/Scroll/Select/Close/Confirm` in `src/`. Those names do
  not describe what they do: each one picks the I0NFO2 step function for section 0 (and 2) and the X0nn function for
  the other sections. The step function checks the exit rectangles and calls `tryStartItemInteraction` (0x800270A0,
  which arms exit n). Then `cameraEventScrollHandler` (0x8002A4D0) reads the exit record from `D_80079A48`.
- **Actors.** Layer 2 type 0x30 is `updateL2Type30Object` (0x8003BCD0), which switches on the area to the
  `topdownAnnActorHandler` above.
- **Scenery and props.** Layer 3 type 0x1D is the MAIN0 function named `dispatchAreaDialogInit` (0x8002E414). That
  name is also misleading: it is the per-area scenery handler switch.
- **Map, player and shadow.** The map object is layer 7 type 0x0A (`topdownMapObjHandler` 0x800EDA90). The player's
  shadow is layer 3 type 0x3A (`topdownShadowHandler` 0x800E94AC). Item spots are layer 2 type 0x2D and talk spots
  layer 2 type 0x2E.
- **Save points (retail).** The top-down sections save through a talk spot, not through the side-view save sign
  (`updateL4Type1AObject`, layer 4 type 0x1A, which no top-down APD list places). `spawnNpcSet07` / `spawnNpcSet11`
  turn a record whose room word has bit 0x80 into a type 0x2E object. `topdownTalkSpotHandler` (0x800EEAC8) draws
  `SPR_DATA[4]` (kind 0x34, the resident item table, `AREAnn/A00x`) frame 50 with `w1e` 0x15 (page at VRAM (0x140,
  0x100), `SYSTEM/A00000`): a wooden signpost. `topdownTalkSpotStep` (0x800EE8B0) opens
  `showMessageBox(TOPDOWN_TALK_SPOT_DEFS[sub])`, and entries 0-4 (the placed records use 0 and 4) are all (1, 0), the
  area's save prompt (AREA05 #207 "Ciudad Baco ¿Guardar DATOS?", AREA19 #208 "Ciudad oculta ¿Guardar DATOS?"), the
  same message the side-view save signs open. Placed: AREA05 s0/s2 at (240, 456) in all six record lists, AREA19 s2 at
  (6, 390). AREA08 (set 0x0C) has none. It is the only `showMessageBox` (0x8002DC50) call in I0NFO2; I0NFO2 never
  calls `openMenuScreen`. The cut sets: 0x0D/0x0E/0x0F/0x10 have no such record (`spawnNpcSet10` makes every record a
  type 0x30 actor).

### Section load list

What a working top-down section loads (AREA08 s0 shown, the others follow the same pattern). Run
`tools/topdown.py lists` to see them all:

| Kind | Slot pointer | Size (AREA05 / AREA08 / AREA19) | Content |
|---|---|---|---|
| 0x10 GRPX | VRAM | B000.., CLUTnn | texture pages at x = 0x40.. and the 256 x 32 CLUT block at (128, 480) |
| 0x8E | `APD_DATA[14]` = scratch `0x1F800390` | 0x4008 each | cell map |
| 0x8F | `APD_DATA[15]` = scratch `0x1F800394` | 0x80620 / 0x3BA20 / 0x2EA20 | the map picture (TIM) |
| 0x62 | `WPP_DATA[2]` | 0xCA3C, the same bytes in every section | Tombi's top-down frames |
| 0x3A | `SPR_DATA[10]` | 0x11DC, the same in every section | Tombi's top-down sprite table |
| 0x3B..0x3E | `SPR_DATA[11..14]` | depends on the area | actor and scenery sprite tables (selected by the `spad` field of the defs) |
| 0x80+n | `APD_DATA[n]` | | placement records (treasure chests, AREA08 lamp posts) |
| 0xF0 | | 0x218DC | `I0NFO2.BIN` |

In AREA08/19, the 8E/8F/62 blocks are sub-records (`type 0xFFFFFFFF`) of one RAW_4 `.000` file. In AREA05 they are
separate `.000` files. Either way the loader stores them by kind, so file packing does not matter.

### Cell map (kind 0x8E): collision and triggers

`topdownLoadMapTiles` (0x800ECA74) reads `*(u16 **)0x1F800390`:

```
u16 w, h          map size in 8 x 8 px cells (AREA05 110 x 77, AREA08 68 x 56, AREA19 48 x 62)
u8  cell[0x4000]  copied to TOPDOWN_MAP_TILES, row-major, w cells per row (w*h <= 0x4000)
```

It also fills `D_800A4668` (`{tp0, clut0, tp1, clut1, tp2, clut2, w, h, w>>2, h>>2, tim, tim+0x220}`):
`D_800A4674` = w, `D_800A4678` = w>>2 (the picture width in 32-pixel blocks), `D_800A4680` = the TIM pixels.

The world-to-cell mapping (`topdownCollideMapTile` 0x800EE18C, `topdownCheckTileTrigger` 0x800EE440):

```
cell = TOPDOWN_MAP_TILES[((x + 0x80) >> 3) + ((y - 0x28) >> 3) * w]   collision (feet)
trig = TOPDOWN_MAP_TILES[((x + 0x80) >> 3) + ((y - 0x30) >> 3) * w]   trigger test, 8 px higher
```

The picture uses the same origin: world (x, y) is picture pixel (x + 128, y - 40). The renders below confirm that
fences and deck edges line up with the walls.

The low 7 bits of a cell give its shape. Bit 7 marks a trigger cell. In the code, `x`, `y` are `& 7` inside the cell
and `a`/`y` are the object's x/y.

| Value | Shape | Push applied (`f & 2` = moving horizontally) |
|---|---|---|
| 0 | free | none (FORMATS.md said "0 = not walkable": that is wrong, 0 is open floor) |
| 1 | diagonal, solid below the "/" line `y >= 7-x` | pushed back along the axis of movement |
| 2 | diagonal, solid above `y <= 7-x` | idem |
| 3 | diagonal "\", solid above `y <= x` | idem |
| 4 | diagonal "\", solid below `y >= x` | idem |
| 5 | wall: push left by `x` | `x -= x&7` |
| 6 | wall: push up by `y` | `y -= y&7` |
| 7 | wall: push right to the next cell | `x += 7 - x&7` |
| 8 | wall: push down to the next cell | `y += 7 - y&7` |
| 9 | corner / solid block: `topdownResolveCornerTile` (0x800EE05C) moves the probe to the nearest edge of the quadrant, and the cell found there decides | |
| bit 7 | trigger cell: sets `o->b68 = 1` for the player | |

**Triggers and rooms.** When the player stands on a trigger cell, `topdownPlayerMainStep` tests their position against
`TOPDOWN_TRIGGER_RECT_LISTS` (0x800FEC9C, one list per area: AREA05, 11, 16, 17, 19; `{x0, y0, x1, y1}` world
rectangles, ended by 0xFF). Inside rectangle i, the current room becomes i + 1 (`D_800A60A3`). Every actor, prop and
scenery object then compares its room (`wb6`, the record's `room` field) with `D_800A60A3`. Objects in the current
room are drawn (`b6b = 0x80`), all others are hidden. With `D_800A60A3 = 0` only room-0 objects are drawn. This is how
house interiors work: the roof is a room-0 prop and the furniture and occupants are room-n objects. The map layer is
hidden whenever a room is active (`topdownRefreshMap` sets `b6b = 0` if `D_800A60A3 != 0`). AREA19 s2 shows it: its
three trigger patches cover the three house doors.

### Map picture (kind 0x8F)

The picture is a plain 8 bpp TIM: `10 00 00 00 09 00 00 00`, then the CLUT block (`0x20C` bytes, x=0 y=0 w=256 h=1),
then the image block (`len, x, y, w words, h`). The game only uses fixed offsets: the CLUT at `+0x14` (`LoadClut` to
VRAM (0x80, 0x1FE)) and the pixels at `+0x220`. The picture is `(w>>2)*32` x `(h>>2)*32` px: AREA05 864 x 608,
AREA08 544 x 448. AREA19 is 384 x 496, 16 rows more than the cell map needs. Its own 256-colour CLUT makes it
independent of the area's CLUTnn.

The picture stays in RAM and is streamed to VRAM. `topdownBuildVisibleTileList` (0x800ED7EC) lists the 12 x 10 blocks
of 32 x 32 px around the camera. `topdownBuildMapStrip` / `topdownUploadMapStrip` (0x800ECC18 / 0x800ED380) copy five
strips into `TOPDOWN_MAP_STRIP_BUFFER` and `LoadImage` them:

| Strip | Source | VRAM (8 bpp, in 16-bit words) |
|---|---|---|
| 0 | 256 rows x 64 words | (0x300, 0) |
| 1 | 256 rows x 32 words | (0x380, 0) |
| 2..4 | 32 rows x 32 words each | AREA05: (0x40, 0x180+y); `GAME == 0x20013` (AREA19 s2): (0x40, y); others: (0, 0x100+y) |

`topdownDrawMapLayers` (0x800EC710) draws them as five `SPRT` (code 0x65) with `TOPDOWN_MAP_LAYER_RECTS` (0x800FECB8),
each with its texture page and clut0..2. This VRAM layout is what an authored section must leave free: the town's
own pages must not overlap (0x300..0x3FF, 0..255) or the strip-2..4 area.

### Actors (layer 2 type 0x30) and props (layer 3 type 0x1D)

The towns do not use APD records for their people. `spawnNpcSet0D/0E/0F/10/11` (0x800FB054...) read two lists from
I0NFO2. `tools/topdown.py npcs` dumps them.

`SpawnA`, 28 bytes, actors, ended by type 0xFF. Each becomes an `allocObjectLayer2` object of type 0x30 with
`b0a = 0xD`, stored in `SCRIPT_OBJECTS[i]`:

| Offset | Field | Object |
|---|---|---|
| 0 | type (0..2) | `_pad0e[0]` |
| 2 | room | `wb6` (0 = outdoors, n = inside house n) |
| 4 | frame | `animFrame` (facing: 0..3) |
| 6 | anim set | `wb4` (index into the def's anim list at init) |
| 8..E | patrol box x0, y0, x1, y1 | `w74..w7a` (absolute in sets 0D/0F/10/11, relative to x, y in 0E) |
| 10 | dialogue case | `wba` (selects the `(k, dx)` in `topdownAnnActorOpenDialogue`) |
| 12 | behaviour | `wb8`: 0 idle, 1 vertical patrol, 2 horizontal patrol, 3 / 4 diagonal patrols, 5 / 6 scripted (nothing) |
| 14, 16 | x, y | world position |
| 18 | subtype | index into `TOPDOWN_Ann_ACTOR_DEFS` |
| 1A | b0c | spawn condition (set 0E) / dialogue table row |

`SpawnB`, 16 bytes, props and scenery (`ObjAlloc` layer 3, type 0x1D): type, room, -, anim, x, y, subtype, b0c.
The first field ("type") is copied to object byte +0x0E and is a **draw-order kind**, not an item or handler id:
`topdownSortDrawOrder` Y-sorts kind 0 with the other objects and gives kind 1 a fixed depth -12 and kind 2 +12 (+0x0F)
(SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
The 16th prop (index 15) adds `D_8009CFA1` to its anim, which is a progress-dependent prop.

Actor definitions, 12 bytes each, `{u8 box[4]; u16 w1e; s16 spad; void **anims}` (`topdownAnnActorInit`).
`box` is the contact box, `w1e` the CLUT/page offset word, `spad` the `SPR_DATA` slot, and `anims` a table of animation
scripts. The scripts use the script index `animFrame + k`: +0..3 idle facing, +4..7 walking, +8..11 talking
(`TalkStep` uses `b69 + 7`):

| Table | Subtypes | `spad` | `w1e` per subtype |
|---|---|---|---|
| `TOPDOWN_A11_ACTOR_DEFS` 0x800FEEB8 | 5 | 11 (kind 0x3B) | 0x01, 0x0A, 0x0B, 0x10, 0x11 |
| `TOPDOWN_A16_ACTOR_DEFS` 0x800FEEF4 | 4 | 11 | 0x01, 0x01, 0x01, 0x11 (boxes 8/16 and 16/32) |
| `TOPDOWN_A17_ACTOR_DEFS` 0x800FEF64 | 5 | 11 | 0x01, 0x0A, 0x0B, 0x10, 0x08 (subtype 4's anim table points into MAIN0, see below) |
| `TOPDOWN_A18_ACTOR_DEFS` 0x800FEFA0 | 7 | 11 | all 0x01 |
| `TOPDOWN_A11/16/17_SCENERY_DEFS` 0x800FF054 / 0x800FEDD0 / 0x800FEE04 | 2 / 3 / 4 | 13 (kind 0x3D) | 0x02.. 0x08 |

`tools/topdown.py defs` prints the full table, with the anim table addresses and script counts.

AREA17 subtype 4's table (`anims` 0x801098A4, the last 96 bytes of I0NFO2) holds 24 pointers into **resident MAIN0**,
0x80014C90..0x80015008 (inside `D_80014C90`). They are valid 8-byte animation scripts: every frame id from 148 to 202
appears, the box and argument words are zero, each script ends with bit 0x8000 and none jumps. The frames continue the
A17 sequence (subtype 3 ends at 147). The JP copy (INFO2 0x8010854C → SLPS 0x80014B6C..) is byte-identical (920 bytes).
Nothing but the nine `I*NFO2` copies points at them. Earlier versions of this page said "no anim table": `topdown.py
defs` only followed pointers inside I0NFO2 (fixed). Found by SiergiejW, checked here on PAL and JP
(SiergiejW, TombaEdit docs/cut-villages-jp-research.md). The scripts give frame order and timing only: the SPR rectangles and the page (w1e 8 = VRAM x 512) are still
lost, so the sprite itself stays unknown.

### Sprite tables (kind 0x3B..0x3E, SPR)

The tables use the usual SPR layout (FORMATS.md, "SPR"): `{u16 parts, u16 offset}` per frame, then 16-byte parts
holding u/v, CLUT, page. Tombi's table (0x3A) and the WPP (0x62) are identical in every top-down section and can be
reused as they are. The actor table (0x3B, `SPR_DATA[11]`) and the scenery table (0x3D, `SPR_DATA[13]`) are
town-specific. The anim scripts in I0NFO2 index frames of these tables, so the frame numbering is fixed by the code
even though the tables themselves are lost.

### Palettes

- The picture brings its own 256-colour CLUT inside the TIM.
- Sprites use the area CLUT block (`CLUTnn.GAM`, 256 x 32 words at (128, 480)). The SPR part's CLUT word picks a
  row, and `w1e` adds an offset.
- **The resident palettes survive.** A CLUT row here is 16 u16 entries (file offset row * 32 of `CLUTnn.GAM`; row r
  sits in VRAM at (128 + (r % 16) * 16, 480 + r / 16)). Rows 48..54 of these files hold the villager palettes of the
  side-scrolling quarters (44..47 and 60..63 are flash/tint variants of the same block), and the same rows colour the
  top-down pages:
  - **AREA16/CLUT07 row 53** (also in AREA16/CLUT06, AREA17/CLUT03, AREA17/CLUT06 and AREA18/CLUT02, same row number):
    TCRF's "Male Stonetown Resident" (the strongman). With this row the A07600 4 bpp page at (75, 202), 50 x 52, matches TCRF's "Male
    Stonetown Resident" sprite pixel-exact (100 % of the pixels in 5-bit colour, no silhouette mismatch); no other row
    of the file does. **Confirmed.**
  - AREA16/CLUT07 rows 48 and 54 as TCRF's "Female Stonetown Resident" and the other Stone People: **refuted**. Row 54
    is the red-shirt resident of the FMV (A08600 figure, see below), and the Female Stonetown Resident uses row 21.
  - The TCRF names, and reading AREA11 as TCRF's "Lumberjack Town" (the hard-hat worker belonging to the Factory, the old
    man to the town), are our identification.
  - **AREA11/CLUT02 rows 4, 36 and 68** (the same rows are in AREA17/CLUT03, AREA17/CLUT06 and AREA18/CLUT02):
    row 4 = TCRF's "Lumberjack Factory Worker" (the hard-hat worker of SYSTEM/A06100), row 36 = TCRF's "Male Lumberjack
    Town Resident" (the old man), row 68 = the same old man "cursed" (darker). **Confirmed by TCRF colours**: all 14
    colours of each TCRF sprite are in that single row (by colour set; TCRF's frames differ slightly, so not
    pixel-exact). Rows 32 apart belong to one set of resident palettes; AREA16/CLUT07 shows the same layout (16/48/80,
    21/53).
  - **AREA17/CLUT03 row 1** (= AREA17/CLUT06 rows 1 and 129, AREA18/CLUT02 row 6): the Iron Men (orange riveted
    suit, white sleeves, green trousers, black spiky hair). **Confirmed: the same row the retail side-view Iron Town NPC
    uses**, proven from the side-view room's data: AREA17 room list 3 (section 2) loads `AREA17/B202` at VRAM (0, 256)
    and `AREA17/CLUT03` at (128, 480); its SPR table `AREA17/D205` (kind 0x33, slot 3) draws the spiky-haired Iron Men
    of B202 (frames 94-112) with the part CLUT word 0x7809 = (144, 480) = row 1 (frames 113-130, the turbaned men,
    use 0x7849 = row 17). The handler that draws them is not pinned (it must leave `b0d` 0 so the part word is used);
    `updateScriptActor` subtype 10 of the area overlays also sets `w08 = 0x7809`. B202 is the same character as the
    A08000 figures but drawn again larger; no frame is pixel-identical.
  - **Community FMV crops with palette strips (images 138-140 of the project).** Each strip is a real disc row,
    15/15 colours exact (shown as 5-bit << 3), so these are not FMV-derived palettes:
    - red-shirt, curly-haired Iron Town resident (BUNMEI.STR, frame not identified):
      `0000 0421 7FFF 56B5 318C 4AFF 3639 2174 21BC 10D6 0010 01B6 0174 0132 6358 4AF0` = **row 54** of AREA16/CLUT06/07 and AREA18/CLUT02,
      **row 49** of AREA17/CLUT03/06 (all discs; row = 16-entry block of the file);
    - purple-dressed resident (BUNMEI.STR, frame not identified):
      `0000 2A17 7FFF 4210 318C 2108 52DD 3A59 6593 5571 454F 011B 00B3 006B 0218 0173` = **row 38** of AREA16/CLUT06/07 and AREA18/CLUT02, **row 33** of AREA17/CLUT03/06;
    - bald, brown man inside a building: `0000 0421 4210 294A 6B5A 1E39 012F 1193 56B5 4A52 2D6B 5EF7 35AD 6B5A 0000 7FFF`
      = row 255 (the docs said "row 15": slot 15 of VRAM line 495) of the CLUT files of AREA00, 01, 02 and other areas (a row every area shares, not a Civilization row).
    - blue-hat, red-cloaked figure seen from behind on the Iron Town lawn (image 143; BUNMEI.STR, frame not identified).
    These colours fit the **AREA18 figure page `SYSTEM/A08600`** (4 bpp in its first 64 words; tested with every resident row of
    AREA18/CLUT02, judged by eye; FMV renders are 3D, so this is not a silhouette proof):
    - 139 = the big curly-haired figure of A08600 (rows y 144-191) with row 54: red hair, red/salmon clothes;
    - 140 = the same figure with row 38: orange hair, purple dress;
    - 143 = the wide-hat cloaked figure (y 96-141, which has back views); the closest row is AREA18/CLUT02 row 22 (blue-grey
      hat, orange trim), but no row gives a red cloak, so this one is unresolved.
    These residents are drawn only on A08600 (AREA18's page), not on the surviving Iron Town / Stonetown pages. Row 54 of
    AREA16/CLUT07, the old guess for the Female Stonetown Resident, is therefore the red-shirt resident's palette; the guess
    was wrong (that subtype uses row 21).
- Which row each top-down resident uses is not in the surviving code: a resident's CLUT comes from the parts of its
  SPR table (the actor inits clear `b0d`, so `w08` is not used), and those tables are lost. `tools/civ_sheets.py`
  states the file and row it draws each resident group with (`sub_pal`, `PAL_NOTE`).

### The surviving texture pages (SYS lists 61 / 76 / 80 / 86)

`inventoryScreenHandler` (MAIN0) closes the sub-screen with `queueSystemLoadList(D_80077A8C[area][section])`, which
reloads the VRAM the menu overwrote. For a working section this list is an exact copy of the section's first texture
page(s), clipped to x = 0x40..0x200. We checked this byte for byte: `SYSTEM/A03900` equals `AREA05/B000` columns
0..447, `SYSTEM/A04700` equals `AREA08/B000`, and `SYSTEM/A09100` equals `AREA19/B200` columns 0..127.

The cut sections still have their entries, so their first pages survived:

| Section | SYS list | Files | VRAM |
|---|---|---|---|
| AREA11 s0 | 61 | `SYSTEM/A06100` | 448 x 256 words at (0x40, 0) |
| AREA16 s0 | 76 | `SYSTEM/A07600`, `A07601` | 320 x 256 at (0x40, 0) and 128 x 256 at (0x180, 0) |
| AREA17 s0 | 80 | `SYSTEM/A08000` | 448 x 256 at (0x40, 0) |
| AREA18 s0 | 86 | `SYSTEM/A08600`, `A08601` | 320 x 256 at (0x40, 0) and 128 x 256 at (0x180, 0) |

`A06100` holds a 4 bpp page of villager sprites in its first 64 words: a cap-wearing worker in four facings, walk
frames, a hammer and a sitting pose, which fits the raft craftsman. The rest is 8 bpp scenery cut-outs: an octagonal
plaza, house walls and roofs, fences, trees. In other words these are the actor and room/roof sprites the SPR tables
pointed into. The **map picture is not among them**, because it lives in RAM and is streamed to (0x300..) when
needed. Their palettes are the CLUT rows listed under Palettes.

## Step 2: what each cut section expected

`tools/topdown.py plan AREA OUT.png` draws the set on a 32 px grid. It shows actors (red outdoors, magenta indoors),
patrol boxes (green), props (yellow) and house rectangles (blue). Every indoor record falls inside a house rectangle
of the same area, which supports the decoding.

Flag bytes below are `GAME`/`SCRIPT_FLAGS` bytes (the event table is `SCRIPT_FLAGS` = 0x8009CDA4).
`setEventStarted` is 0x8005A8A8. A talk handler that sets `o->wac = E` and returns through `state 2` starts event E
once the box closes.

Three progress variables are set by the spawners:

- `D_8009CFA5` (sets 0D/0F) is 0 at first, 1 once `D_8009CE0A != 0`, and 2 once `D_8009CDF1 == 0xFF`.
- `D_8009CF60` (set 0E) is 0..3, from `D_8009CDF1 != 0`, `D_8009CE0A` and `D_8009CDF1 == 0xFF`.
- `D_8009CFA1` picks the animation of prop 15.

### AREA11 s0: the Wood People's village (NPC set 0D)

- **Size and exits** (`topdownSectionStepC`, `D_80079A48[11][0]` = 0x800798B4):
  - exit 0 at x > 0x22B, y 0x169..0x1CC goes to AREA18 s1 spawn 1;
  - exit 1 at y < 0x4F, x 0xC7..0x107 goes to AREA11 s1 spawn 0 (the Factory side-scroller).
  - The actors span x -21..496 and y 204..581, so the town was about 640 x 560 px (80 x 70 cells).
- **Houses**: three, rooms 1..3 at (-10,191)-(154,283), (-60,278)-(51,379) and (361,419)-(500,520).
- **Actors** (5 subtypes, `SPR_DATA[11]`):
  - room 1: two villagers.
  - room 2: one villager.
  - room 3: one villager (subtype 4, `dlg 11`). `dlg 11` has no talk case, so `OpenDialogue` returns 0 and he says
    nothing through this path. He is the Green Fortune Teller (k3 dx16..19, see "The fortune-teller of house H3").
  - outdoors: eight villagers, six of them on patrols (two vertical, three horizontal, one diagonal).
- **Props**: 14. Three type-2 props sit in rooms 1..3, at the house rectangles. The other 11 are outdoor props with
  anims 3..15.
- **Dialogue** (`topdownA11ActorOpenDialogue` 0x800F1C88, by `dlg`):
  - 0 → (3,0)
  - 2/5 → (4,2) "this machine is iron..."
  - 3 → (4,0) the fortune-teller's hut
  - 4 → (4,1) "wood really is the best"
  - 6 → (4,3) the maze under the floor
  - 7 → (4,4) "you can only reach that hut from under the floor"
  - 8 → (4,5 / 10 / 16) by progress: the gear, "go get a coconut", "Karakuri Village sank"
  - 9 → (4,6) the workshop entrance
  - 10 → (4,7) the dangerous old signboard, or (4,11) "you're always so full of energy"
  - 1 sets `D_8009CFA9` (1, or 2 if `D_8009CDF3`)
  - `topdownA11ActorDialogueBank2` (0x800F1BAC) shows (2,4), then (2,5) and starts **event 0x4F**. Nothing calls it:
    no `jal` and no pointer to it in PAL or JP (MAIN0/SLPS, I0NFO2/INFO2) (SiergiejW, TombaEdit docs/cut-villages-jp-research.md). It is not
    a raft helper: JP #195/#196 are "the bomb worked and the generator is fixed, well done" and "my grandpa said the
    tower in the Dwarf Forest has a lift going underground". The retail Factory keeps the same pair: X011
    `powerPlantThanksTalk` shows (2,4)/(2,5) and starts event 0x4F, called from `stepFactoryNpcTalk` (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
- **Spawn** (`spawnNpcSet0D`): while event 0x4D (`D_8009CDF1`, JP 0x8009E999) is still 0, actor 1 (the flag setter
  in H1, (12,256)) is moved to x = -200; only x changes. The spawner also sets the phase `D_8009CFA5` once (see above);
  the dialogue code only reads it. The controller `updateNpcSet0D` has no scene: state 1 is empty, so nothing reads
  `D_8009CFA9` and no raft scene exists (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
  - These are MFNT110 #249-#265. PAL replaced them with "···??". The JP lines are in AREA11 A002 block 0 #220-#249;
    the raft craftsman (#237-#241 "you want a raft? bring wood from under the Wise Old Tree... bang clang... ouch")
    is k3 dx10-14.

### AREA16 s0: the Stone People's town (NPC set 0E)

- **Exits** (`topdownSectionStepD`):
  - exit 0 at x < -0x74, y 0x208..0x211 goes to AREA18 s1 spawn 3;
  - exit 1 at x 0x6B..0x72, y 0x13F..0x140 (a door) goes to **AREA11 s2** spawn 0;
  - exit 2 at x > 0x93, y < 0x4A goes to AREA16 s1 spawn 0 (also cut).
- **Houses**: four (rooms 1..4).
- **Actors**: 13. `b0c` gates spawning: b0c 8 only after the first progress step, b0c 11/12 only before it,
  b0c 15 only at the end.
- **Dialogue** (`topdownA16ActorOpenDialogue` 0x800F2E84):
  - Dialogue cases 0..7, 13 and 14 show `(3, TOPDOWN_A16_ACTOR_DIALOGUE_IDS[b0c][D_8009CF60])` (0x800FEF24,
    `u8[16][4]`). Rows used: b0c 1 → 0, 2 → 1, 3 → 2 (the elevator that does not move), 4 → 3/7/10/14,
    5 → 4/8/11/15, 6 → 5/5/12/16, 7 → 6/6/6/17, 8 → 0/9/13/13. Together they cover MFNT160 #230-#247: "heave ho",
    the elevator, "the other towns", the gear, the generator, "make up with everyone", "beat the Evil Pig".
  - Case 8 → (2,2) or (2,0).
  - Cases 12/15 → (2,0x15) = #229 (Mizuno). Case 12 also starts **event 0x67** when `D_8009CE0B == 0`.
  - Cases 9/10 set `D_8009CFA7`.
- **Scenes**: `npcSet0ESceneStep1` starts **event 0x61**. `npcSet0ESceneStep3` shows (2,1)/(2,2) and starts
  **event 0x3E**.
- **Props**: the prop list switches to `NPC_SET_0E_EXTRA_RECORDS_ALT` when `D_8009CFA8 == 4`. That alternative list
  differs only in prop 5's anim (12 instead of 10), most likely the repaired clock. `topdownA16SceneryUpdate` moves
  prop `wb8 == 5` to (-4/-3, 0x193) with anim 0xB/0xC as `D_8009CFA8` goes to 2/3.
  That update only writes the index (`wb4`) and the position, never the script pointer `anim`, so the prop keeps
  drawing frame 10; only a respawn from the alternative list shows frame 15 (slot 12). Nothing ever sets `D_8009CFA8`
  to 1: the only writes are the three increments in `npcSet0ESceneStep2`, which needs it to be 1 to start (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).

### AREA17 s0: the Iron Men's town (NPC set 0F)

- **Exits** (`topdownSectionStepE`):
  - exit 0 at y > 0x23A, x 0xA7..0x117 goes to AREA18 s1 spawn 2;
  - exit 1 at y < 0x50, x 0xB0..0x10F goes to AREA17 s1 spawn 0.
- **Houses**: five (rooms 1..5).
- **Actors**: 16, seven of them patrolling. **Props**: 35, including two rows of eight identical props (anim 23)
  at y = 302 and y = 84. That is most likely the Evil Pig's wall, or the lift rails.
- **Dialogue** (`topdownA17ActorOpenDialogue` 0x800F4110):
  - Case 0 → (2,0xA); case 1 → (2,7).
  - Case 2 → an inline copy of `topdownA17ActorDialogueBank2` (the function itself has no caller; the same holds for
    `topdownA16ActorDialogueBank2`, inline in Stone case 8), the smith: (2,5) "you need something?", (2,6) "an iron gear?" plus
    **event 0x63**, (2,9), (2,10).
  - Case 3 → `topdownA17ActorDialogueBank3`, the bomb maker: (3,0) "haven't seen your face", (3,2), (3,3) plus
    **event 0x69**, (3,5) "first I need electricity", (3,8) "now the bomb mixture", (3,0xB) "more bombs?".
  - Cases 5..15 → (5,0..19) by progress: the Iron Men's villagers, the lift, Gantetsu, the Iron Castle, "wood,
    stone and iron: balance is what matters".
- **Scenes**:
  - `npcSet0FSceneStep1` starts **event 0x4C**.
  - `npcSet0FSceneStep2` shows (2,6) and starts **event 0x63**.
  - `npcSet0FSceneStep4` shows (2,7) "good material... wait" and (2,8) "take it", then gives **item 0x3E** (the iron
    gear, retail name Iron Wheel) with `addItemToInventory(0x3E, 1, 1)` and completes **event 0x62**
    (`setEventComplete`). Event 0x62 is the one the retail Clock Tower starts (X016 `brokenStoneGearsTalk`), and
    `checkStoneGearsTrigger` / `brokenStoneGearsRepair` take item 0x3E there. `npcSet0FPickStep` starts this scene only
    when item **0x3D** is used (`GVARS_USE_ITEM_PENDING`) in room 5 (H5, the smith's house). It cannot run as shipped:
    item 0x3D's menu condition is list 0, the always-false one (D0SPSUB `D_800FECE8[0x3D]` = 0 → 0x800FEDB0
    `FF FF 00 FF 00 00 00 00`; JP DSPSUB 0x8010472C → 0x801047F4, same bytes). The scene also uses an actor pointer
    that is never set (`n` in the C; JP keeps it in `s1`, saved at 0x800FE7DC and read at 0x800FE80C with no
    assignment). It does not remove item 0x3D and has no one-time guard (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
  - Steps **5, 6 and 7** are what the bomb maker asks for (`npcSet0FPickStep`: event 0x69 at 2 → step 5;
    `D_8009CFA6` 1 → step 7; `D_8009CFAB` 1 → step 6). All three go to one block that only resets `step`/`state` to 0
    (`updateNpcSet0F`; JP jump table 0x800EA534 has 0x800FED64 for entries 5, 6 and 7). There is no bomb-making scene
    (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
  - `npcSet0FCheckTriggerSpots` and `topdownA17SceneryUpdate` drive two moving platforms (props `wb8` 0xD/0xE
    between `TOPDOWN_A17_SCENERY_LIMITS`, carrying the player when bit 0x40 is set). These are the lifts. The stops are
    `D_80100788` (JP 0x801018CC), seven `{x, y}` points, each a 3 x 3 px square that starts scene 3: (55,375),
    (231,367), (390,375), (-999,-999) (a placeholder no one reaches), (111,159), (230,151), (334,159). Scene 3 picks
    the platform with `index >= 4` and the stop with `index & 3`, so there are two lifts with three stops each, one
    around y 370 and one around y 155 (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
  - The same function has four rectangles for scenes 8-11, which hide the player and walk them straight up or down
    in the same section (no warp): scene 8 x 100..128, y 420..428 → from (116,426) 84 px up; scene 9 x 110..128,
    y 348..354 → from (116,346) 84 px down; scene 10 x 295..312, y 406..410 → from (302,407) 145 px up; scene 11
    x 280..296, y 268..272 → from (288,272) 145 px down. So 8/9 and 10/11 are two hidden north-south passages; what
    they looked like (tunnel, gate, stairs) is not in the code (SiergiejW, TombaEdit docs/cut-villages-jp-research.md).
- **Text**: MFNT170 #213-#218, #257-#268 and #270-#289. They are "···??" in PAL; the JP text has them.

### AREA18 s0: the reunited town (NPC set 0x10), never implemented

- The NPC set has 10 actors with no patrol, no props and dialogue cases 0/1 only.
- `topdownA18ActorHandler` (0x800F548C, JP 0x800F6804) only cycles the animation (`wb4 = (wb4+1) & 7`) while pad bit 0x1000 is
  held. It is a sprite viewer, with no talk code at all.
- The section controller entry `D_80079AD0[25]` (`dispatchSectionClose`) calls 0x80116234 for section 0. That is X0nn
  space, not I0NFO2 (in X018 it is not even a function start). A top-down AREA18 s0 would therefore jump into the
  wrong overlay.
- Its exit table (0x800799D0) points to AREA01 s5 and AREA03 s1, which are placeholders.
- Its JP text (MFNT180 k2 dx0-12 = #209-#221, "we're one country again thanks to Tomba") has no caller anywhere.
- This town was planned but never got past test data.
- **The test data copies the FMV.** The 10 records sit 1:1 on the residents of `MOVIE/BUNMEI.STR` frames 135-225 (the
  pan across the joined Iron Castle / Stonetown squares; frames 206-225 continue it to the left). With one translation
  and no scaling, five records land on the five residents the movie shows: actor 3 (sub 1) on the wide-hat man (frame
  220), actor 5 (sub 0) on the figure at the castle gate (cut off by the top of the frame), actor 9 (sub 6) on the
  bald crouching man, actor 7 (sub 3) on the boy on the balcony, actor 2 (sub 2) under the blonde head at the bottom
  edge. Fitted x scale 0.998, residuals 1 px or less; FMV mosaic pixel = record (x, y) - (215, 104) for the 135-205
  median mosaic of `tools/civ_rebuild.py`. Actors 0, 1, 4, 6 and 8 fall outside what the movie shows.
- **What each subtype looks like (consistent, not proven: the 0x3B table is lost).** All seven defs use `w1e` 1, so in
  AREA18 they draw from `SYSTEM/A08600`. The anim tables are one list of scripts with overlapping windows (a subtype's
  scripts 12-23 are the next subtype's 0-11; sub 1 has no talk frames, its scripts 8-11 are sub 2's idle). Frames used
  by scripts 0-11: sub 0 0-26, sub 1 27-35 (scripts 0-7), sub 2 36-62, sub 3 63-89, sub 4 90-116, sub 5 117-143 (its
  scripts 12-23 reach 150-179), sub 6 144-149 (8 scripts only). A08600 holds, in this order, a boy in a vest (21
  drawings), the wide-hat man (9), the curly-haired figure (9) and an Iron Man (5, plus parts cut at row 255). Sub 1
  has exactly 9 frames and is the second group, and the FMV shows a wide-hat man at its record; sub 0 is the first
  group. The balcony boy (sub 3) and the bald man (sub 6) are not on A08600; the boy is the Stonetown boy of A07600
  (row 37 colours). Sub 2 shows only a blonde head in the movie. Sub 4 (Iron Man?) and sub 5 are not in the movie; sub
  5 is a walking actor with idle/walk/talk scripts like the others, not a save sign (see "Save points" above).

### How section 0 would have been entered (and why it cannot be)

The exit records (`D_80079A48[area][section]`, 8 bytes `{s16 x, s16 y, u8 kind, u8 area, u8 section, u8 spawn}`,
printed by `tools/topdown.py warps`) still describe the planned routes. Section 0 of each town was meant to be the
gate between the hub and the town's side-scrolling sections:

- AREA11 s0 exits to 18:1 and 11:1. AREA16 s0 exits to 18:1, 11:2 and 16:1. AREA17 s0 exits to 18:1 and 17:1.
- **No exit record of any area points to 11:0, 16:0..3, 17:0 or 18:0.** The scan covered the MAIN0 tables of
  areas 2/5/8/11/16..19 and the overlay tables of X000/X001/X003/X004/X006/X009/X010/X013/X014.
- The retail hub instead jumps past them: AREA18 s1 exits 0/1/2 go to **AREA11 s1** spawn 0, **AREA17 s1** spawn 0
  and **AREA16 s4** spawn 0.
- AREA16 s4..s6 are copies of the cut s1..s3, with the same exit tables (0x80079908.. shared). AREA17 s6..s10 likewise
  share the tables of s1..s5.
- AREA10 s0/s4 lead to 18:1 spawn 4, AREA00 s0 exit 2 leads to 18:2, and AREA14/15 lead to 16:5.

So the cut towns are unreachable for three reasons: no door leads in, the load lists are empty, and (for AREA18) there
is no controller. Restoring one means:

1. pointing a retail exit at it, for example AREA18 s1 exit 0 → 11:0 spawn 0, whose exit 1 already continues to
   11:1;
2. filling the load list;
3. leaving everything else as it is.

The town's spawn points are the `GAME_SELECTED_SPAWN_POINT` values its own exit records use when coming back
(AREA11 s1 exit 0 → 18:1 spawn 1 and so on).

### Scenery colours, the FMV and community reference images

- **The 8 bpp scenery cut-outs have no surviving palette.** The pages hold room interiors, walls, gates, fences and the
  windmill. We fitted community colour renders of SYSTEM/A06100, A08000 and A08600 (index → colour, exact page match)
  against every 256-colour window, at 16-entry steps, of every file on the PAL and USA discs. Nothing came close: the
  best mean error was over 60 per colour. The real scenery CLUTs went with the lost section data.
- **The only colour reference is the FMV.** `MOVIE/BUNMEI.STR` (文明, "civilization"), identical on PAL and USA, is the
  purified-Civilization flyover. It shows Lumberjack Town with the windmill, the hard-hat worker and the old man, Stonetown
  with its green-tiled roofs, and Iron Town with the round iron gate and the "Iron the No.1" sign. `BUNMEI2.STR` follows
  with the machine room and the gears. `python3 tools/str.py frames game/disc/Tombi.bin BUNMEI OUT 12 25` extracts
  stills (never committed).
- **Only BUNMEI2 is played.** The movie id is `MOVIE_ID` (0x1F8001CD); `moviePlayerTask` plays file
  `MOVIE_FILE_IDS[D_80077F3C[id]]`, so id 11 is BUNMEI.STR (file 323) and id 12 is BUNMEI2.STR (324). Nothing stores 11:
  the PAL writers set 0-9, 0x14, 0x15, and x014's section-clear table `D_80125684` holds 10, 13-19. BUNMEI2 is id 12,
  set only by `waterfallElderHintScene` (x017, `sb` at 0x80119204), the elder's 10,000-year scene that ends with event
  0x49. Leftover: that scene first calls `cdSeekStream(0xB)` (0x801191A0), a pre-seek to BUNMEI, then plays 12. JP
  (SLPS-01144 x17) also uses 12. BUNMEI.STR is on the disc but unused.
- **Community reference images.** A TCRF contributor coloured the reload pages and assembled scenery views (seven
  images, plus two "screenshots" of Iron Town and Lumberjack Town). They are reconstructions made from BUNMEI.STR frames
  with a custom-derived CLUT, not pre-release screenshots and not in-game palettes. We use them as visual reference
  only, and they are not in the repository.
- **The community VRAM files are the PAL pages.** The seven `.000` files (USA names) are, byte for byte:

| USA name | PAL name | Content |
|---|---|---|
| SYSTEM/A00147 | SYSTEM/A06100 (SYS list 61) | Lumberjack Town page |
| SYSTEM/A00153 | SYSTEM/A07600 (SYS list 76) | Stonetown page |
| SYSTEM/A00154 | SYSTEM/A07601 (SYS list 76) | Stonetown page, second part |
| SYSTEM/A00157 | SYSTEM/A07702 (SYS list 77) | 128 x 256 page at (0x180, 0) |
| SYSTEM/A00163 | SYSTEM/A08000 (SYS list 80) | Iron Town page |
| SYSTEM/A00175 | SYSTEM/A08600 (SYS list 86) | AREA18 page (interiors of all three towns) |
| SYSTEM/A00176 | SYSTEM/A08601 (SYS list 86) | AREA18 page, second part |

  They are the same SYS reload pages under the USA disc's file numbering, not USA-only data.

### Which drawing each subtype is (evidence)

The animation scripts survive in I0NFO2 (`TOPDOWN_Ann_ACTOR_DEFS[sub].anims`, 8-byte steps `{u16 frame, -, -, u16 control}`).
The idle/walk/talk code reads scripts `animFrame + 0/4/8` of table 0. Per subtype:

| Town | Sub | w1e (page) | Frames used by its scripts | Drawing | Status |
|---|---|---|---|---|---|
| AREA11 | 0 | 0x01 | 0..29 (idle, walk, talk), plus 30..50 in extra scripts 12..23 | hard-hat worker, Lumberjack Factory Worker (the old man is on the same page, frames 30..50) | page proven; figure consistent |
| AREA11 | 1, 2, 3, 4 | 0x0A, 0x0B, 0x10, 0x11 | 36..89, 75..128, 108..196, 204..240 | on pages no surviving file fills | lost |
| AREA16 | 0 | 0x01 | 30..80 | first figure group of A07600 (Female Stonetown Resident) | page proven; figure consistent |
| AREA16 | 1 | 0x01 | 60..110 | second group (the boy) | page proven; figure consistent |
| AREA16 | 2 | 0x01 | 90..129 | third group (the strongman, Male Stonetown Resident) | page proven; figure consistent; palette pixel-exact |
| AREA16 | 3 | 0x11 | 0..29 | page at VRAM y 256 | lost |
| AREA17 | 0 | 0x01 | 0..55 | the spiky-haired resident of A08000 | page proven; figure consistent |
| AREA17 | 1, 2, 3, 4 | 0x0A, 0x0B, 0x10, 0x08 | 41..96, 82..135, 115..147, 148..202 (subtype 4: scripts in MAIN0) | lost pages | lost |

- **Page (proven).** A part is drawn from page `part.tpage + w1e`. In the retail top-down tables (AREA05/08/19) the actor
  parts use relative page 0. The surviving SYS reload pages start at VRAM x 0x40, which is page 1, and the 4 bpp
  sprite area is their first 64 words. So only subtypes with w1e 1 can draw from them; every other subtype's page is
  filled by no surviving file.
- **Figure (consistent).** In AREA05/08 the frames of SPR_DATA[11] are packed on the page in frame-id order, row by row,
  with mirrored frames reusing the texels at u - 1. The AREA16 subtypes 0/1/2 start at frames 30/60/90, in the same
  order as the three figure groups on A07600 from the top: hooded women, the boy, the strongman. The strongman's colours
  match TCRF pixel-exact. AREA11 subtype 0 uses frames 0..29 first, and the hard-hat worker is the first group on
  A06100.
- **Not shown.** The facing frame drawn on the sheets is our choice (the record's field +4 picks the real one).
  Residents whose page is lost are drawn as grey capsules with a question mark.

### Music of the cut sections

Short answer: no dedicated town theme survives, and none is missing. Each cut section 0 still has a music entry, and it
points at the same track as the rest of its area. `tools/music_refs.py` prints the whole table from your MAIN0.

- **How music is picked (proven, MAIN0 code).** Music is not in the `SYS/LDnARxx` lists. Those lists carry only the
  small `0xB2`/`0xB3` sub-pieces inside the area bundle. `loadAreaSectionResources` (0x8001D1BC) reads a sound-set
  number from `PTR_DAT_80077c4c[area + AREA_VARIANT][section]`. `loadSoundSet` (0x8004FB68) then runs
  `SOUND_SET_LOAD_LISTS[set]` (0x8007D1B4). This is 0x34 load lists stored inside MAIN0: one WVD (kind 0x93) plus one
  SEQ (kind 0xB0). `openAreaBgm` (0x8001EC80) plays whatever SEQ was loaded. It changes only the volume (per area, plus
  section tweaks for AREA06/09) and the reverb. No code chooses music per section.
- **I0NFO2 does not touch music (proven).** None of the `topdown*` handlers sets a BGM. The only sound-control call is
  `stopBgm(1)` in `topdownPlayerDropExitStep` (0x800EAAA0), which fades out when an exit leads to another area. Working
  top-down sections use the plain area table: AREA05 s0 set 0x0F `S_AR050` (same as s1..s3), AREA08 s0 set 0x13
  `S_AR080` (same as s1..s3), AREA19 s0 set 0x2B `S_AR192`.
- **What would play if a cut section were entered (proven from the table, not run):**

| Section | Row (byte) | Set | Files | Shared with |
|---|---|---|---|---|
| AREA11 s0 | 0x80077C10 | 0x1B | `SND0110.WVD` + `S_AR110.SEQ` | AREA11 s1..s3 (Factory) |
| AREA16 s0 | 0x80077C34 | 0x27 | `SND0160.WVD` + `S_AR160.SEQ` | AREA16 s1..s7 (Stonetown) |
| AREA17 s0 | 0x80077C3C | 0x28 | `SND0170.WVD` + `S_AR170.SEQ` | AREA17 s1..s7 (Iron Town) |
| AREA18 s0 | 0x80077C44 | 0x29 | `SND0181.WVD` + `S_AR181.SEQ` | AREA18 s1 (hub); s2/s3 use 0x2A `S_AR1802` |

- **No unused track (proven).** All 44 sound sets are reached from the area table, from the extra effect-bank tables at
  0x80077C9C/CA4/CB0, or from boot/title code. Every `SOUND/*.SEQ`/`*.WVD` belongs to a reached set. There is no XA
  audio on the disc. The only streamed audio is inside `MOVIE/*.STR`.
- **Names (inference).** Files are named after an area and the first section that uses them (`S_AR003`, `S_AR023`,
  `S_AR147`...). So `S_AR110`/`S_AR160`/`S_AR170` carry the section-0 name of the cut towns. The same naming applies to
  every area's default track (`S_AR050`, `S_AR080`), so this does not show a town-only theme. AREA18 is the exception:
  its first track is `S_AR181`, not `S_AR180`. That may mean an `S_AR180` for the reunited town was planned. No table,
  file or string names one.
- **JP disc (SLPS-01144, `game_jp/disc/tomba_jp.bin`).** The banks sit in the area folders: `AREA11/SND0110.WVD`,
  `AREA16/SND0160`, `AREA17/SND0170`, `AREA18/SND0181` and `SND0182`. Their sizes match PAL byte for byte, and there is
  no `SND0180`. We did not trace the JP set table. The JP and 980203 beta executables have no byte copy of the PAL rows.

## The cut towns, one by one (sheets)

`tools/civ_sheets.py` draws three explanatory sheets per town, in Spanish or English, from your own extracted disc
(`game/disc/fs` or `TOMBI_FS`). The sheets contain disc art (the AREA08 picture and the surviving resident sprites),
so they are never committed: regenerate them locally.

```
python3 tools/civ_sheets.py                                   # all towns, both languages, all sheets -> build/civ/
python3 tools/civ_sheets.py --area 16 --lang en --sheet esquema --out OUT   # one sheet
```

| Sheet | File (ES / EN) | What it shows |
|---|---|---|
| esquema | `civ_esquema_aNN.png` / `civ_esquema_aNN_en.png` | evidence only. Panel A is the real AREA08 s0 picture with the marks its own code places. Panel B is the cut town at the same scale on grey, with the real resident sprites in real in-game palettes, houses, patrol boxes, props and the exits at their code positions. Below: what each mark means, where each exit leads, what each resident says, and where every element comes from |
| explicado | `civ_explicado_aNN.png` / `civ_explicado_aNN_en.png` | a flat plan with drawn house shapes, sprites, exit arrows and a side legend, next to the AREA08 reference |
| perspectiva | `civ_perspectiva_aNN.png` / `civ_perspective_aNN_en.png` | the same data in perspective; the only invented value is the house height |
| personajes | `civ_personajes_aNN.png` / `civ_personajes_aNN_en.png` (also AREA18) | who goes where: every resident at its record position, numbered as in the tables below, next to a table (name, sprite, confidence, where, behaviour, line). A drawing is shown only for the subtypes listed under "Which drawing each subtype is" (and the Green Fortune Teller); it is marked known (palette proven on disc: AREA16 subtype 2, AREA17 subtype 0) or probable (palette or figure from TCRF / community matching); every other resident is a grey "sprite unknown" silhouette. Names carried only by the tables below (e.g. AREA11 #6/#8-#10 "Lumberjack Factory Worker", which are subtype 1 on a lost page) are flagged as unsupported |

Marks: houses are the `TOPDOWN_TRIGGER_RECT_LISTS` rectangles, where the roof disappears and the inside shows when
Tomba walks in; red residents stand outdoors, purple ones inside a house; green is the box a resident walks in;
yellow squares are props. The resident lines are short glosses of the Japanese text (the PAL slots hold "···??").
Which subtypes use the surviving page, and which figure each is, is set out under "Which drawing each subtype is"; residents on lost pages are grey capsules. The picture size of each town is an
estimate from the placements (AREA11 736 x 608, AREA16 544 x 608, AREA17 832 x 704 px with margins).

### AREA11 s0, the Wood People's village

- **Houses** (`TOPDOWN_TRIGGER_RECT_LISTS` 0x800FEC9C, world x0,y0-x1,y1): H1 (-10,191)-(154,283); H2 (-60,278)-(51,379); H3 (361,419)-(500,520).
- **Residents** (NPC_SET_0D, list at I0NFO2 0x80100080; lines via topdownA11ActorOpenDialogue 0x800F1C88 → AREA11/MFNT110S.WFM #249-#265): 12, numbered as on the sheets.

| # | Where (x, y) | Room | Who / what they say (gloss of the JP line) |
|---|---|---|---|
| 1 | (88, 240) | H1 | Lumberjack Factory Worker — House 1: "...Now I can make something really interesting..." (PAL text #227) |
| 2 | (12, 256) | H1 | Lumberjack Factory Worker — House 1: no line, sets a flag (moved to x = -200 until event 0x4D starts) |
| 3 | (16, 352) | H2 | Lumberjack Factory Worker — House 2: "It doesn't work, but this machine is iron... I could use it" |
| 4 | (400, 520) | outdoors | Lumberjack Factory Worker — Diagonal patrol: "A fortune-teller lives in this hut, but he has a condition" |
| 5 | (300, 470) | outdoors | Lumberjack Factory Worker — Horizontal patrol: "Wood is the best; stone and iron are cold" |
| 6 | (170, 528) | outdoors | Lumberjack Factory Worker — Horizontal patrol: "It doesn't work, but this machine is iron..." |
| 7 | (172, 424) | outdoors | Male Lumberjack Town Resident — Neighbour: "There's a maze under the floor; don't wander in carelessly" |
| 8 | (50, 320) | outdoors | Lumberjack Factory Worker — Vertical patrol: "You can only reach that hut from under the floor" |
| 9 | (62, 294) | outdoors | Lumberjack Factory Worker — Horizontal patrol: "A gear? Made of wood it would break" → "I'm thirsty, I'll get a coconut" → "Karakuri Village sank" |
| 10 | (280, 236) | outdoors | Lumberjack Factory Worker — Vertical patrol: "The workshop entrance is up there; go take a look" |
| 11 | (496, 344) | outdoors | Male Lumberjack Town Resident — Neighbour: "This sign is old and dangerous" → "You're always so full of energy" |
| 12 | (432, 448) | H3 | The Green Fortune Teller (subtype 4) — House 3, sitting: "I only talk to those with 300,000 AP" (k3 dx16..19; the code gives him no dialogue, the port reconstructs it) |

- **Exits** (`topdownSectionStepC`, I0NFO2 0x800E8D98; destinations MAIN0 0x80079A48): Civilization Town (AREA18); Factory (AREA11 s1).
- **Props**: 14 (I0NFO2 0x800FFE24); the code does not say what each one is.
- **Sprites**: `SYSTEM/A06100` (SYS reload list 61), drawn for subtype 0 only (Lumberjack Factory Worker, AREA11/CLUT02 row 4, confirmed by TCRF colours); subtypes 1-4 are on lost pages.
- **Missing**: background picture, cell map (collision), sprite tables.
- **Regenerate**: `python3 tools/civ_sheets.py --area 11 --lang all --out build/civ`

### The fortune-teller of house H3 (AREA11 subtype 4)

- **Drawing found.** The turbaned man (green turban, red jewel, green trousers, purple shoes; community sheet) is
  `AREA02/B300.GAM` words 64..127 (4 bpp page at VRAM (192, 0) in AREA02 s3, the underground tunnels; also the SYS
  reload copy `SYSTEM/A02100`). Pixel-exact: the sheet is that page from u 1. Retail draws it top-down with
  `SPR_DATA[3]` of the section (`AREA02/D305.GAM`, SPR chunk at 0x143C), frames 10..46 (+ shadow part u 208 v 48),
  for `TUNNEL_ACTOR_DEFS[1]` (w1e 3), with the template CLUT 0x780D = **AREA02/CLUT04 row 5 = the Blue Fortune Teller**
  (blue turban/clothes). **Row 21 of the same file is the green one**: its 15 colours are exactly the sheet's
  (`0000 4A52 7FFF 2260 19E0 1161 08E1 0482 327D 29F7 2192 192D 6535 480D 03FF 0219`); row 37 is the shadow.
  Nothing on any disc file sets row 21, and no CLUT row anywhere has this skin ramp with red clothes, so the Red
  Fortune Teller does not use this sheet+skin (not found).
- **Resident.** AREA11 subtype 4 (`TOPDOWN_A11_ACTOR_DEFS[4]`, w1e 0x11 = page (64, 256), lost in AREA11) is resident
  12, the only resident of H3, next to resident 4 ("a fortune-teller lives in this hut"). Its scripts (frames 204..240:
  idle 3, walk 3x6, talk 3x3, extras 234 / 235-237 / 238-240) have exactly the layout and timings of the tunnel teller's
  frames 10..46, frame f = retail f - 194. One difference: the walk/talk/extra scripts (compact slots 3-8, 10, 11) end
  in hold (0x8000) here but loop (0x4000) in the tunnel copy. The table also has no direction aliases, so the Wood
  talk step (`b69 + 7`) lands on slots 8..11 (one talk script, then the extras) (SiergiejW, TombaEdit docs/cut-villages-jp-research.md). So he is the Green Fortune Teller, not the raft maker guessed before. His
  `dlg 11` has no talk case in PAL and no code starts event 89.
- **His lines survive, his talk code does not.** AREA11 bank k3 dx16..19 = PAL MFNT110 #243-#246 (translated in every
  PAL language; JP A002 block 0 #226-#229): "I am one of the fortune-tellers who tell a person's experience level" /
  "I only talk to those with 300,000 AP" / "...your experience seems enough... let's see" / the colour hint (JP: navy
  = the beach door, orange = the lake mansion, yellow = the time keeper; PAL changed the colours). No code of any
  disc reaches them: JP's `topdownA11ActorOpenDialogue` (JP AREA11/INFO2.BIN 0x9508) is the PAL one (`sltiu dlg, 11`,
  cases 0..10, same lines), and the only (3, 0x10..0x13) calls on the JP disc are in X18 (AREA18's own bank). JP's
  sub-screen hint for event 89 is 緑の占い師の話をきく "listen to the Green Fortune Teller".
- **Softlock (fixed, port only).** With no case, `OpenDialogue` returns 0 and the A11/16/17 `TalkStep`s (unlike
  `topdownActorTalkStep` / A19) never give Tomba back: talking to him froze the game. With `--civ-test` that branch
  now releases the player as A19 does, for any resident whose dlg has no case (AREA11 dlg 11, AREA17 dlg 4).
- **His talk (reconstructed, port only, `port_civ_teller_talk` / `port_civ_teller_next` in port2/runtime/main.c).**
  The lines are original; the order and the event are our reconstruction from them and from the event-89 hint: dx16,
  then with AP < 300,000 dx17 and event 89 started (the game's own TalkStep state 2, title "The Green Fortune
  Teller"), with AP >= 300,000 dx18, dx19 and event 89 completed. Checked headless (`--civ-town 11 --civ-spawn
  418,500`, up, Square) in `--lang 5` and `0`, with and without `--poke 1550:8009C96C:493E0:4`: the boxes show,
  close, and Tomba walks on.
- **Port (`--civ-town 11`, port only, `port_civ_teller` in port2/runtime/main.c).** Copies B300 words 64..127 to
  VRAM (64, 256) (his own w1e page), CLUT04 rows 21 / 37 to (0, 510) / (0, 511), and rebuilds his table from the
  retail parts of D305 (frames 10..46 at ids 204..240, CLUT words relinked). The A08 stand-in substitution (fixes.txt)
  skips subtype 4.

### AREA16 s0, the Stone People's village

- **Houses** (`TOPDOWN_TRIGGER_RECT_LISTS` 0x800FEC9C, world x0,y0-x1,y1): H1 (78,351)-(202,486); H2 (160,264)-(235,343); H3 (219,176)-(299,258); H4 (-25,146)-(51,244).
- **Residents** (NPC_SET_0E, list at I0NFO2 0x80100364; lines via topdownA16ActorOpenDialogue 0x800F2E84 → AREA16/MFNT160S.WFM #230-#247): 13, numbered as on the sheets.

| # | Where (x, y) | Room | Who / what they say (gloss of the JP line) |
|---|---|---|---|
| 1 | (86, 460) | outdoors | Neighbour lifting something: "Heave... HO!" |
| 2 | (144, 332) | outdoors | Neighbour lifting something: "Hup... HAAA!" |
| 3 | (244, 427) | outdoors | Female Stonetown Resident — Neighbour by the lift: "This thing on the wall is supposed to be a lift... but it doesn't move" |
| 4 | (176, 384) | H1 | Male Stonetown Resident — House 1: "Can't get into the other towns? Don't know, don't care" → later talks about the gear and the generator |
| 5 | (-72, 362) | outdoors | Female Stonetown Resident — Vertical patrol: "The folks from the other towns..." → "A gear that won't break? If it were iron..." |
| 6 | (0, 245) | outdoors | Diagonal patrol: "First time in this town?" → "Long ago I tried to go into the river..." |
| 7 | (86, 315) | outdoors | Neighbour: "Should I go in...?" → "You'll beat the Evil Pig who cursed this land, right?" |
| 8 | (239, 106) | outdoors | Diagonal patrol (after the first milestone): "I secretly opened the door between the Iron and Wood towns" |
| 9 | (26, 174) | H4 | House 4, craftsman: "Hmm... I want to make something" / "Come to think of it..." |
| 10 | (140, 192) | outdoors | Neighbour (before the first milestone): no line, sets a flag |
| 11 | (169, 210) | outdoors | Neighbour (before the first milestone): no line, sets a flag |
| 12 | (205, 290) | H2 | House 2: no dialogue in the code |
| 13 | (37, 528) | outdoors | At the end: the boy who saw Mizuno the witch (PAL text #229), starts event 0x67 |

- **Exits** (`topdownSectionStepD`, I0NFO2 0x800E8ED4; destinations MAIN0 0x80079A48): Civilization Town (AREA18); Factory (AREA11 s2), door; AREA16 s1 (also cut).
- **Props**: 7 (I0NFO2 0x801001D4 / 0x801001D8); the code does not say what each one is.
- **Sprites**: `SYSTEM/A07600` (SYS reload list 76), drawn with real palettes: AREA16/CLUT07 row 53 for Male Stonetown Resident (subtype 2, confirmed against TCRF), row 37 for the boy (subtype 1, confirmed by TCRF colours: all 14 colours of TCRF's sheet are in that row, also in AREA16/CLUT06, AREA17/CLUT03/06 and AREA18/CLUT02), and for the Female Stonetown Resident (subtype 0) **row 21** (`0000 0421 7FFF 4AFD 3238 29B2 6EB6 5E33 4DD0 3D6E 22FC 1E56 1DD1 4210 2108 19FB`, also in AREA16/CLUT06, AREA17/CLUT03/06 and AREA18/CLUT02): real disc row, found by matching TCRF sheet's appearance (blonde woman, lilac dress); TCRF colours are shifted (up to 9 levels). Superseded: a custom CLUT derived pixel-exact from the TCRF sheet with `tools/clut_from_sprite.py` (24 frames, 0 silhouette mismatches, all 15 indices with one colour); not found on any disc (best disc row: mean error 30): `0000 0000 7FFF 3A78 25D2 194F 5233 41B0 314D 1D0C 1677 0DD1 096E 1D4C 10EA 21D2`.
- **Missing**: background picture, cell map (collision), sprite tables.
- **Regenerate**: `python3 tools/civ_sheets.py --area 16 --lang all --out build/civ`

### AREA17 s0, the Iron Men's village

- **Houses** (`TOPDOWN_TRIGGER_RECT_LISTS` 0x800FEC9C, world x0,y0-x1,y1): H1 (177,203)-(270,336); H2 (454,280)-(580,420); H3 (373,100)-(488,195); H4 (-62,75)-(81,197); H5 (-151,257)-(0,422).
- **Residents** (NPC_SET_0F, list at I0NFO2 0x80100784; lines via topdownA17ActorOpenDialogue 0x800F4110 (+ DialogueBank2/3) → AREA17/MFNT170S.WFM #213-#218, #257-#268, #270-#289): 16, numbered as on the sheets.

| # | Where (x, y) | Room | Who / what they say (gloss of the JP line) |
|---|---|---|---|
| 1 | (7, 152) | H4 | House 4: "I hear you fixed the stone clock tower" |
| 2 | (27, 140) | H4 | House 4: "Good material! Wait a moment..." |
| 3 | (-75, 371) | H5 | House 5, the smith: "Need something? An iron gear?" → gives you the gear (item 0x3E; the scene needs item 0x3D, which the menu never lets you use) |
| 4 | (223, 123) | outdoors | The bomb maker: "Haven't seen your face before..." → "To make bombs I need electricity" (the scenes he asks for are empty) |
| 5 | (223, 0) | H1 | House 1: no dialogue in the code |
| 6 | (175, 424) | outdoors | Neighbour: "Want to go up? Go into this hut" |
| 7 | (256, 450) | outdoors | Horizontal patrol: "Welcome, this is the Iron Men's town" |
| 8 | (500, 363) | H2 | House 2: "Iron is sturdy and lasts" → "You even fixed the generator?" |
| 9 | (370, 310) | outdoors | Diagonal patrol: "Why are we always at each other's throats?" |
| 10 | (300, 313) | outdoors | Horizontal patrol: "Everyone and their wood and stone..." → "Wood, stone and iron: balance is what matters" |
| 11 | (290, 191) | outdoors | Neighbour: "Use me as a landmark and go straight down to leave" |
| 12 | (440, 152) | H3 | House 3: "The lift used to run on machinery" |
| 13 | (300, 108) | outdoors | Horizontal patrol: "Ride the lift and take the middle path to the Iron Castle" |
| 14 | (90, 120) | outdoors | Diagonal patrol: "That old Gantetsu won't let me go to the Castle" → "Sorry I made fun of you" |
| 15 | (128, 232) | outdoors | Diagonal patrol: "This land is under the Evil Pigs' spell too" |
| 16 | (70, 290) | outdoors | Diagonal patrol: "If you want something iron, try the lift hut" → "Are you a good swimmer?" |

- **Exits** (`topdownSectionStepE`, I0NFO2 0x800E9040; destinations MAIN0 0x80079A48): Civilization Town (AREA18); inside Iron Town (AREA17 s1).
- **Props**: 35 (I0NFO2 0x80100368); the code does not say what each one is.
- **Sprites**: `SYSTEM/A08000` (SYS reload list 80), subtype 0 drawn with the real palette AREA17/CLUT03 row 1 (confirmed: the row the side-view Iron Men of AREA17/D205 use); subtypes 1-4 are on lost pages.
- **Missing**: background picture, cell map (collision), sprite tables.
- **Regenerate**: `python3 tools/civ_sheets.py --area 17 --lang all --out build/civ`


## Port test (`--civ-test`)

A dev flag of the native port (`port2/`, port only; the console build is unchanged) that runs AREA11 s0 with its own
code (NPC set 0D, `topdownSectionStepC`, the AREA11 actor and dialogue handlers) over a stand-in map: AREA08 s0's
picture, cell map, sprite tables and I0NFO2 (rules in `port/fixes.txt`, gated on `port_civ_test`). The residents walk
their patrols and talk (Square, facing them). They wear the AREA08 villager, because the town's own sprite tables are
lost. Their PAL text slots hold "···??", so the test data puts short Spanish glosses of the Japanese lines there.

```
python3 tools/civ_test_data.py OUT/civdata                      # symlinked copy of data/ + rebuilt MFNT110S / LD5AR11
PORT_STALE_FULL=warn cmake -S port2 -B OUT/bp && cmake --build OUT/bp -j 8
OUT/bp/tombi2 --headless --skip-movies --data OUT/civdata --lang 5 --civ-test --civ-spawn 100,294 --frames 1760 \
  --poke 900:1F8001B4:1 --poke 1250:8009C960:B:2 --poke 1250:8009C962:0:2 \
  --pad-script 1000:start,1300:circle:3,1600:left:1,1610:square:2x120/8 --dump-frames OUT/shots --dump-every 20
```

The pokes open the debug area select on AREA11 s0. `--civ-spawn 100,294` puts Tomba on the patrol line of resident 9,
and Square talks to him (frame 1740 shows his line). `tools/civ_test_data.py` keeps the translations as text and
writes them in priority order while the WFM stays under 26540 bytes (`--cap`). Bigger builds showed garbage glyphs, so
six of the 18 lines fit (`#249 #250 #251 #252 #254 #257`) in the disc file. The script also writes `civ_MFNT110S.WFM` with all 18 lines; `--civ-wfm OUT/civdata/civ_MFNT110S.WFM` makes the port load that bank straight into memory before a resident talks, so every line plays (checked: with the retail data and this option, resident 9 says his translated line).

## Playable towns (`--civ-town`, port only)

The three rebuilt towns run in their own area slots (AREA11, AREA16 and AREA17 section 0, the real cut sections),
with the town's own code (NPC sets 0D/0E/0F, StepC/D/E exits, the actor and dialogue handlers). Everything is
port-only and opt-in; the console build is unchanged (rules in `port/fixes.txt`, gated on `port_civ_test`).

```
python3 tools/civ_rebuild.py --out OUT/maps [--refdir IMAGES] [--community-cluts CLUTGEN]   # pictures, cells, rooms
python3 tools/civ_test_data.py OUT/civdata              # civ_MFNT110?/160?/170?.WFM, one per language letter
OUT/bp/tombi2 --lang 5 --civ-town 17 --civ-maps OUT/maps --civ-wfm OUT/civdata [--civ-collision]
OUT/bp/tombi2 --lang 5 --civ-route --civ-maps OUT/maps --civ-wfm OUT/civdata      # through the hub, in normal play
```

- The launcher (tools/port_launcher.py, "Patches and mods") offers it as section "0 — rebuilt town" of the ★ areas in
  the area select, plus checkboxes for `--civ-collision` and `--civ-route`. On first use it builds the maps and texts
  in-process from its own data/ (civ_cache/ next to tombi-port.json; rebuilt when the generator sources, the bundled
  layout or MAIN0 change). No disc image is needed: tools/area000.py reads the ISO layout from data/manifest.txt and the
  BUNMEI.STR mosaic comes from data/MOVIE when TOMBI_FS points at a launcher data folder.
- `--civ-town 11|16|17` is `--civ-test` plus the debug area select opened on that town's section 0 (Start, then
  Circle, as the pokes of the old command did). Tomba starts just inside the exit from Civilization Town
  (AREA11 world (530, 410), AREA16 (-95, 524), AREA17 (223, 540); `--civ-spawn X,Y` overrides it). The camera limits
  follow the rebuilt picture (x max = W - 288; y kept in 175 .. about H - 114, so the visible tile rows and the
  strip margins never leave the picture), and the camera starts at the spawn clamped to them.
- AREA11's page A06100 has its own BUNMEI.STR anchors (four windmill cut-outs registered on the 'wood' mosaic,
  layout `fmv_anchors`; 141 colours, the rest filled). Before, it had none: without community CLUTs every colour was
  black and the town drew as a black background.
- `--civ-maps DIR` loads `DIR/AREAnn/map8F.tim` and `map8E.bin`, and the room view `map8F_in.tim`.
- `--civ-collision` swaps in the debug pictures `map8F_cells.tim` / `map8F_in_cells.tim`: the cell map tinted over
  the picture (red solid 9, orange diagonal 1-4, magenta one-sided wall 5-8, cyan trigger, every cell outlined), so
  the fit can be checked while walking.
- `--civ-wfm DIR` gives each town its translated bank for the current `--lang`: `civ_MFNTnn0<L>.WFM` with L =
  `BFGIHSPWD` for `--lang 0..8` (falls back to B, then S). The texts are translated from the JP lines: Spanish (S) and
  English (B); the other PAL languages get the English text in their file names (fallback, no translation yet). The
  launcher builds every language into civ_cache/wfm. A file instead of a folder still works for AREA11.
- `--civ-route` (opt-in): the hub AREA18 s1 sends exits 0/1/2 to 11:0, 17:0 and 16:0 instead of 11:1, 17:1 and 16:4,
  and Stonetown's top exit (to the cut 16:1) continues to 16:4. The towns' own exits already lead on to 11:1 / 17:1
  and back to 18:1. Checked: walking right from the hub enters the rebuilt Stonetown. Needs `--civ-maps`.

**Residents.** AREA11 subtype 0 (the hard-hat worker, AREA11/CLUT02 row 4), AREA16 subtypes 0/1/2 (rows 21/37/53
of AREA16/CLUT07) and AREA17 subtype 0 (AREA17/CLUT03 row 1) are drawn from their surviving page with their real
row. The tables that order the frames are lost; the worker (frames 0..29) and the woman (30..56) animate with a rebuilt table: the frame order comes from the community GIFs of these residents (Tomba Unused Animations), whose frames match the page pixel-exact (worker: every frame; woman: idle and talk, walk inferred from the page layout and the worker's mirrored walk-back/front frames). The boy, the strongman and the Iron Town resident stay one standing figure. The other subtypes wear the
AREA08 villager (its page loaded at VRAM x 512) in one real resident row of the town (AREA11 36, AREA16 54,
AREA17 49), because the villager's own rows are not in the town's CLUT block. Scenery and props with lost tables
(roofs, signs, the lift, the platforms) are not drawn; their logic runs.

**Rooms.** The engine hides the map layer while a room is active (Tomba on a trigger cell inside house n) and draws
the room's furniture as objects, whose tables are lost. The port keeps the layer and builds it from `map8F_in.tim`
instead: black, with each house rectangle showing its matched interior (layout `interiors`). Back outside, the town
picture returns. The residents of room n appear as the engine shows them.

**Event titles and scene text.** A scene's `setEventStarted` (e.g. AREA17 H4, `npcSet0FSceneStep1`, event 0x4C)
spawns the event title from a per-area table that lives in the town's lost area data; the stand-in list never loads
it, so the port reads AREA08's table instead and skips the title when that is not usable (it crashed before: a code
word read as the table). The title stays hidden: the AREA17 table and its title glyphs are lost, and no cheap source
for event 0x4C's title was found. The "banks" of `showMessageBoxDirect(k, dx)` are not separate files: k is a group of
the one main WFM (`WFM3_DATA[0]`, line = u16 group start at +0x10 + 2k, plus dx). AREA17's groups start at 0, 207,
208, 257, 269, 270 (AREA16: 0, 207, 208, 230, 248), so bank 2/3 lines live in `civ_MFNT170<L>.WFM` already. The scenes
open their boxes without a talk step, so `--civ-wfm` now also swaps the town's bank in at `npcSet0ESceneStep1` /
`npcSet0FSceneStep1` (`port/fixes.txt`). The H4 lines (2,0..4) = #208-#212 are AREA17's own PAL text: the two
residents talk about swimming up the Masakari to the waterfall ("¿Sabías que si nadas contra la corriente del
Masakari...?" / "Did you know, if you swim against the current..."; AREA08's #209.. are other lines). The other
"···??" slots are now translated from the JP disc too (PAL # = JP block # + 17 in AREA11/17, + 23 in AREA16, found by
matching the surrounding PAL lines): AREA16 #208-#210 (the H4 craftsman, JP #185-#187: wants to build something, the
Masakari, the Funga drum), AREA17 #219, #221-#239 (the JP generator start-up scene: fuel, coal, overheating, the
improvised fan; JP #202-#222), #253 (the rusted castle door), #254 ("switch on!"), #261 (Gantetsu agrees to make a
bomb), and AREA11 #237/#238/#241 (the raft maker, JP #220/#221/#224). No code of the rebuilt towns opens AREA17
#219-#239 (PAL X017 runs its own rewritten scene with #220/#240+), so they were checked by putting them in resident 6's
slot (#271): every page renders in `--lang 5` and `0`. Only the AREA11 save prompt #207 stays "..........???" (JP
names the town バッカスの村).

**Collision** (`tools/civ_rebuild.py`, layout `towns.N.collision`): editable shapes in picture px, traced over the
v2 pictures: `{"t": "wall", "poly": [...]}`, `{"t": "line", "pts": [...], "w": px}` (fences, railings), `{"t":
"rect", "r": [x, y, w, h]}`, `{"t": "water"}` (blocks like a wall: the top-down engine has no water or drop shape)
and `{"t": "floor"}` (carves, in order). Each item has a `note`. The raster becomes retail-style cells, because the
engine's 9 is a corner and not a fill (`topdownResolveCornerTile` pushes the probe out by the quadrant and gives up
when the next cell is blocked too, so a body walked into along its edge lets Tomba slide through): a solid cell with
one free side becomes the one-sided wall that pushes towards it (5 left, 6 up, 7 right, 8 down), half-covered corner
cells become diagonals 1-4, corners and the inside stay 9, as in AREA05/08/19. Then the houses (walls on the code's
trigger rectangle, or on `body` where a room-0 resident stands in its front yard, a door gap and a trigger interior),
the picture edge (shut except at the exit rectangles), the residents (every spawn and patrol box carved to floor) and
a reach check (flood fill from the entry spawn, layout `spawn`; a resident or exit that cannot be walked to is
reported). What is traced: Iron Town's rock, pillar fences, fortress walls, lamp posts, the key tower, the blocks of
the front building with a passage from the gate to the dome, the outer wall with the round gate, the lamps and the
bucket; Lumberjack Town's hedges and log fences, the spire, the big house, the windmill base, the deck house, bushes
and the saw-horse; Stonetown's rampart, the house wings, the broken pillar, the rock dome, the arches and the well.
These are our reading of the reconstructed pictures, not original data.

**Checked headless** (screenshots, frames dumped with `--dump-frames`): in each town, walking with the overlay on and
off, entering a house (AREA17 H5, AREA16 H1, AREA11 H3: the room view and its occupant appear) and a dialogue
(AREA17 resident 6 "¿Quieres subir?"; in English, `--lang 0 --civ-town 17 --civ-spawn 300,462 --pad-script 1600:left:300,1600:square:2x60/6` shows "Welcome. This is the village of the Iron men." at frame 1700, AREA16 resident 7 "¿Entro o no entro...?", AREA11 resident 9).

## Validation (tools/topdown.py)

The tool rebuilds working sections from disc data alone:

- `tools/topdown.py render 8:0 out.png --grid` draws the Baccus Lake overview. The 544 x 448 TIM uses its own CLUT,
  the cell shapes are tinted on top (bit 7 outlined), and APD records and set 0C actors are marked. The walls follow
  the deck edges exactly.
- `render 19:2` gives the same picture for AREA19 s2. Its trigger cells cover the three house doors, and the blue
  house rectangles from `TOPDOWN_TRIGGER_RECT_LISTS` enclose them.
- `render 5:0` (Baccus Village) and `grid AREA:SEC` (the cell map alone, plus a value histogram) cover the rest.
- `info`, `lists`, `npcs`, `defs` and `warps` print the tables quoted on this page.

## Step 3 (authoring the towns): feasibility

| Piece | Status | Work |
|---|---|---|
| Code (all handlers, NPC/prop placement, dialogue, events, exits) | complete in I0NFO2 and matched | none for AREA11/16/17. AREA18 needs a controller (any of StepA..E logic with its own rectangles) |
| Load list | empty | write a list like AREA08 s0's: GRPX pages + CLUT, 8E, 8F, 62 + 3A (copy them from any top-down section), 3B..3E, APD, I0NFO2 |
| Cell map 8E | missing | author it. It is a byte grid with 10 shapes plus a trigger bit and is easy to paint over a picture. The constraints are fixed by the placements: houses at the trigger rectangles, exits at the StepC/D/E rectangles, and patrol boxes free of walls |
| Map picture 8F | missing | the hard part. One pre-rendered 8 bpp picture per town, about 640 x 576 (AREA11), 448 x 544 (AREA16) and 704 x 480 (AREA17). It can be painted, or assembled from AREA05/08/19 and the scenery cut-outs in the SYS reload pages |
| Actor sprites 3B | missing table, pages partly survive | the 4 bpp villager page of A06100 (and the matching parts of A07600/A08000) has the frames. A new SPR table must lay its frames out in the order the I0NFO2 anim scripts expect, or new anim scripts must be supplied |
| Scenery 3D / roofs | missing table, cut-outs survive in the 8 bpp part of the reload pages | the same work as 3B. The roofs must cover the house rectangles |
| Palettes | resident rows survive (AREA16/CLUT07 row 53 confirmed, row 37 (the boy) confirmed by TCRF colours; 48/54, AREA11/CLUT02 4/36/68 confirmed by TCRF colours; AREA16 48/54, AREA17/CLUT03 1 confirmed from the side-view SPR table AREA17/D205) | load the area CLUT file whose rows 48..54 hold them; the TIM carries the picture's own palette |
| Text | PAL has "···??", JP has everything | translate the JP lines into the PAL slots (they already sit at the indices the code uses) |

In the port this is a data task, not a code task. The engine already runs AREA05/08/19 s0/s2, and loading I0NFO2 at
the overlay base works (docs/PORT.md). The cheapest test is to load AREA08 s0's picture, cell map and sprite tables
under AREA11 s0 with set 0D. The NPCs, houses and dialogue would then appear on the lake's deck (`plan 11 --from 8:0`
shows the overlap) before any art is made.

## USA disc (SCUS-94236)

Checked against the USA disc (*Tomba!*) with `tools/usa_compare.py USA_IMAGE USA_FS`. **Result: the USA disc has none of the
cut top-down data either.** It is the same build of the assets as PAL, renamed, so it brings back nothing PAL lost.

- **Layout.** One load-list set (`SYS/LDARnn.BIN`, `LDSYS.BIN`; PAL has LD0..LD8, one per language) and the file table inside
  `SCUS_942.36` at file offset 0x699A0 (1054 entries, same format as MAINn). Files were renumbered (PAL `SYSTEM/A07600.000`
  = USA `SYSTEM/A00153.000`, A07601 = A00154, ...), so a name diff is meaningless: 367 "USA-only" and 1392 "PAL-only" names in
  AREAnn + SYSTEM are almost all the same bytes under another name. The comparison is therefore by content, every load-list block
  and every whole file (GAM unpacked) against all of PAL.
- **The files named USA-only in AREA11/16/17/18** (`A003.GAM`, `B404.GAM`, `D303.000`, `D305.GAM`, `D401.000`, `D402.GAM`,
  `B103.GAM`, `Xnn.BIN`, `INFO2.BIN`) belong to the side-scrolling sections or the area list: kinds 0x10 GRPX, 0x30/0x34 SPR,
  0x54, 0x60 WPP and 0xF0 code. Their blocks are either byte-identical to PAL blocks or are text/code (below).
- **Section 0 load lists are empty on USA too:** AR11 `[12, 0, 21, 12, 0, 0]`, AR16 `[11, 0, 0, 0, 12, 13, 15, 13]`, AR17
  `[12, 0, 10, 13, 11, 11, 13, 0, ...]`, AR18 `[11, 0, 16, 12]` records per list (list 1 = section 0).
- **No new 0x8E / 0x8F / 0x3B..0x3E block anywhere.** The 302 USA blocks with no byte-identical PAL twin are kinds 0xF0 (code:
  `Xnn.BIN`, `INFO2.BIN`), 0x54 / 0xD0 / 0xD1 / 0x34 / 0x39 (English text, fonts, the HUD word sprites), 0x70, a few APD
  placement blocks 0x80..0x86 of side-scrolling sections, and 17 SYSTEM GRPX pages (title / menu graphics in English). The
  only 8 bpp TIMs on the disc are the working top-down pictures (AREA05 D003/D203, AREA08 D002/D202, AREA19 D005/D206, AREA02
  D005) plus the one inside X13.BIN; no ISO directory gap holds data (the gaps are directory sectors, the tail is zeros).
- **Orphan files.** Not in the SCUS table: AREA11 CLUT01/04/05, AREA16 CLUT01..03, AREA17 CLUT01/07..11, AREA18 CLUT01 and the
  per-area `INFO2.BIN` copies. The CLUTs are byte-identical to PAL (AREA11/16/17/18 CLUT01 is the same file in all four areas).
- **`INFO2.BIN`** (USA name of `I0NFO2.BIN`, one identical copy in SYSTEM and in every top-down area, 136672 bytes vs PAL 137436)
  is another build of the same overlay: the NPC_SET_0D/0E/0F/10 records of the cut towns are there with the same contents,
  0x340 bytes lower (e.g. PAL 0x8010009C = USA 0x800FFD3C); only the embedded pointers differ.
- **Female Stonetown Resident palette.** No USA block improves the match with TCRF's (colour-adjusted) sprite: the best rows are
  the same ones as on PAL (weighted mean nearest-colour distance about 24, ignoring black/white/grey), and the best row from
  USA-only data is worse (about 35). The page itself (`A07600` = USA `A00153`) and AREA16/CLUT07 are unchanged, so the rows 48 / 54
  guess stands.

**1998-02-03 English preview CD-R** ([BETA_980203.md](BETA_980203.md)): checked the same way, nothing new either. The
section-0 lists of AREA11/16/17/18 are empty, there is no new 0x8E/0x8F/0x3B..0x3E block and no new 8 bpp picture, the
only beta-only CLUT rows are HUD rows, and the town dialogue slots are already "···??".

**SLPM-80165 Japanese demo** ([JPDEMO.md](JPDEMO.md), "Civilization check"): nothing either. There are no AREA16/17/18
folders and no AREA11/16/17/18 load lists at all (the exe's named file table only lists SYSTEM, MOVIE, AREA00 and
`AREA15/0000.WSS`); `AREA11` holds only the unreferenced 294-byte `CA11.BIN`, a data table whose first 204 bytes match a
table at file offset 0x30D58 of PAL `X016.BIN` (side-scrolling AREA16 code, not top-down data). The only 8 bpp picture is
`AREA08/D002.000`, pixel-identical to PAL `AREA08/D002` (the known AREA08 map). No 32-byte run of the reload pages
A06100 / A07600 / A07601 / A08000 / A08600 / A08601 occurs anywhere on the disc; the demo-only SYSTEM pages are village,
pig, elder and menu sprites. No Civilization text (only the item names Stone/Iron Boomerang).

## Palette catalog (all discs)

`tools/clut_catalog.py catalog OUT` collects every palette on every disc we have and `tools/clut_catalog.py test OUT ...`
fits them against the lost colours. Sources: the `CLUTnn` files (and the bare `SYSTEM/DSPCLUT.TIM`), the small load-list
CLUT blocks (`.000` files of 32..1024 bytes, e.g. PAL `SYSTEM/A00007` 256 x 1, `A00805` 16 x 16), every TIM CLUT at any
4-aligned offset of any file (this includes the 0x8E/0x8F top-down pictures, TIMs inside chunks and in the exe/overlays),
PrePre 8 `CLUT00` (640 x 32) and `SYS001/002/004/006/007`, and a conservative scan for 16-colour runs in the remaining
non-page data (entry 0 = 0, 15 non-zero 15-bit colours, >= 12 distinct, at least two runs in a row). Every source is cut into
16-colour rows and 256-colour windows (16-entry steps) and hashed. SLPM-80165 was added later (8 CLUT files, 40 demo-only rows: AREA00 `CLUTnn` HUD/village rows and 16-colour runs in `AREA03/CA03.BIN`).

| Disc | Distinct 16-colour rows | Only on this disc | Where the disc-only rows are |
|---|---|---|---|
| PAL SCES-01331 | 1981 | 59 | 256 x 1 title/menu palettes `SYSTEM/A00203`, `A00402`, `A00502`, `A09401`; the two TIMs in `SCES_013.31` (CLUT at (128,480) and (320,480)) |
| USA SCUS-94236 | 1980 | 26 | `SYSTEM/A00013`, `A001901` (English menu palettes); 16-colour runs in `X14.BIN` and `DSPSUB3.BIN` |
| JP SLPS-01144 | 1851 | 308 | the same HUD/system rows in nearly every `CLUTnn` (rows 2, 4, 5..7, 16..25 at fixed columns), some area-specific rows, `DSPCLUT.TIM`, the AREA19 `D005` picture CLUT |
| PrePre 8 PCPX-96084 | 269 | 62 | `CLUT00` (59 rows), `SYS006`, two TIMs in `TOMBA.EXE` |
| JP demo SLPM-80165 | 431 | 40 | AREA00 `CLUT01..06` (HUD/village rows), 16-colour runs in `AREA03/CA03.BIN` |

1305 rows are on PAL, USA and JP; 171 also on PrePre 8. No AREA11/16/17/18 `CLUTnn` row is disc-only except the JP
HUD/system rows, which are on every area.

**Tests, no match.**
- Female Stonetown Resident (TCRF sprite, weighted mean nearest-colour distance over its non-grey colours, every row on
  every disc): best 24.1 (a row shared by PAL/USA/JP, AREA00/CLUT06), best JP-only row 26.9, best PrePre 8 row 29.8. No
  disc-only palette improves on the AREA16/CLUT07 rows 48 / 54 guess.
- Scenery pages, community renders as index → colour reference, pixel-weighted mean error of every 256-colour window:
  A08000 72.9, A08600 67.4 (a 256 x 1 system palette), A06100 82.4; the best PrePre 8 windows are worse (85.4 / 72.3 /
  94.8), and so are the best SLPM-80165 windows (A08000 83.6, A08600 67.5 with `SYSTEM/A00009` = PAL
  `A00201`, A06100 95.7); the demo's best sprite row (24.1) is the shared AREA00/CLUT06 row. Renders with the best windows are noise. The scenery CLUTs are not on any of these discs.

### Wide-tolerance palette search (scenery CLUTs)

After the Female Stonetown Resident's real row turned out to differ from TCRF's colours by up to 9 levels, the scenery
search was redone with a much looser match (`tools/clut_wide/`, scripts only).
- **Corpus:** every file of PAL, USA, JP, the beta, SLPM-80165 and PrePre 8 (both dumps), except `.STR`. GAM files are
  read raw and unpacked; duplicates are removed (3283 unique files). Both byte phases give 272 M words.
- **Layouts:** a 256-entry window at **every** word offset with strides 1, 2, 4 and 16. This covers 256 x N / 512 x 1
  VRAM images, 16 x 16 blocks, interleaved rows and columns. Separately, the best 16-entry block anywhere for each CLUT
  row (non-contiguous assembly).
- **Targets:** the quantized custom CLUTs of `civ_rebuild.py`. Only indices measured by clutgen or the FMV anchors are
  used (interpolated ones are ignored), weighted by how many page pixels use them.
- **Metrics:**
  - raw: per index, the max channel difference in 5-bit levels, and the weighted share within 6 / 9 / 12;
  - corrected: a weighted per-channel affine fit (gain 0.5..2, computed for every offset by FFT correlation), then the
    same shares;
  - windows with fewer than 80 distinct colours, or less than 2 levels of spread per channel, are dropped.
- **Positive control:** the real 256-colour CLUT of AREA08/D002, perturbed like an FMV CLUT (gain 0.85, +2, noise
  sigma 3, 10 % random entries), is found first with 83 / 94 / 96 % within 6 / 9 / 12. The best unrelated window
  reaches 24 / 52 / 64 %.
- **Result (best window per page, raw w6/9/12 -> corrected):**

| Page | Best window | Raw | Gain-corrected |
|------|-------------|-----|----------------|
| A06100 | AREA02/CLUT03 unpacked 0x3DAE (all discs) | 31/52/66 % | 50/74/86 % |
| A07600/01 | JP AREA09/CLUT04 0x1294 stride 2 | 28/44/58 % | 48/70/81 % |
| A08000 | AREA11/CLUT03 unpacked 0x3E1A | 43/69/79 % | 67/84/88 % |
| A08600/01 | USA AREA05/INFO2.BIN 0x130 stride 2; USA X03.BIN 0x2E510 stride 4 | 46/66/79, 42/78/94 % | 67/88/97, 65/94/98 % |

  Every fit hits the gain floor (0.5). It flattens the window towards the target's mean, so the corrected shares
  reward low contrast, not a match. Rendered with these windows, every page is noise. The 16-entry block assembly
  takes each row from a different, unrelated file (CLUT files of other areas, a font, overlays), which is chance.
- **Conclusion:** no real scenery palette exists on any disc we have, even at 12 levels of tolerance with a gain/offset
  correction. The custom FMV-derived CLUTs stay.

## Reconstruction (not original)

`tools/civ_rebuild.py` builds a **best-effort** background picture (kind 0x8F) and cell map (kind 0x8E) for AREA11,
AREA16 and AREA17 s0, from your own disc plus the layout file `tools/civ_rebuild_layout.json`. That file holds only
coordinates and reasons, no pixels. None of the output is original data.

```
python3 tools/civ_rebuild.py [--area 17] [--both | --no-fmv] [--refdir DIR] [--community-cluts DIR] [--preview DIR]
```

Output goes to `build/civ_rebuild/AREAnn/` (`AREAnn_nofmv/` without the FMV layer):

- `map8F.tim`: the 8 bpp TIM exactly as the engine reads kind 0x8F (CLUT at +0x14, pixels at +0x220).
- `map8E.bin`: the cell map as kind 0x8E (`u16 w, u16 h`, then 0x4000 bytes).
- `picture.png`, `cells.png`, `preview.png` (residents, patrol boxes, houses, props and exits overlaid), `source.png`.
- `manifest.json`: CLUT provenance and the warnings from the cell-map checks.

Sizes: AREA11 is 736 x 672 (92 x 84 cells), AREA16 is 544 x 608 (68 x 76), AREA17 is 832 x 704 (104 x 88).

**What is real**
- Every cut-out pixel and its index comes from the SYS reload pages. Page identities: A06100 is Lumberjack Town,
  A08000 is Iron Town, A07600 and A07601 are Stonetown, A08600 and A08601 are AREA18. Each pair shares one CLUT;
  this was confirmed by the community files, which share a palette across each pair.
- The house rectangles, residents, patrol boxes and exit rectangles are read from I0NFO2 and the StepC/D/E code
  at build time.

**What is ours**
- **Colours: FMV-derived, not original.** For each index, the first available source wins:
  1. `--community-cluts`: the community *clutgen* pairs (labelled "community FMV-derived CLUT (clutgen)"), re-run
     with their own method. Each 2x2 block of a `PHOT*.png` is averaged into the index whose `GGDdefault.act` colour
     the matching `CLUT*.png` pixel has.
  2. `--refdir`: the community renders 125/127/128 (an exact index-to-colour mapping).
  3. Our BUNMEI.STR anchors (`fmv_anchors`): page patches registered in the median mosaic of the flyover.
  4. Harmonic interpolation over the page's index adjacency, which comes within 18-26 per channel when tested on
     known pages.

  The result is **quantized to the PS1's 15-bit colour**: each channel becomes `round(c*31/255)`, shown back as
  `round(v*255/31)`, the same rule as `tools/clut_from_sprite.py`. This applies to every scenery CLUT, the town
  picture CLUT and `map8F.tim`, whose CLUT holds those 15-bit words with the same STP rule as before. The change is
  at most 4 and about 2 on average per channel. Some indices collapse onto the same 15-bit colour: 26 (A08000),
  25 (A06100) and 33 (A07600/01). The manifest lists each CLUT as hex 15-bit words (`clut.clut15`), together with
  the maximum and mean change and the collapse count.
  The `1..6.bmp` files in that folder carry only the default palette (`GGDdefault.act`), not a finished CLUT, so they
  are used only to identify the pages. Agreement between sources: clutgen and the renders differ by 23.6 (A08000)
  and 15.1 (A06100) mean per channel; the renders and our FMV anchors differ by 17.2 (A08000). Stonetown has no
  render, so its CLUT is clutgen plus our anchors plus fill.
- **FMV layer.** BUNMEI.STR pans across each town at 1 FMV pixel = 1 picture pixel. The median of the pan (frames
  61-91 Iron, 6-30 Lumberjack, 31-60 Stonetown) removes the sparkles. It is re-indexed into the town CLUT and laid
  under the cut-outs. Its placement:
  - Iron Town is pinned by the code. The dome fills house H1, the gate, dome and top-door axis is world x 223 (the
    centre of both exit rectangles), and the people in the FMV stand on residents #15, #6 and #7.
  - Lumberjack Town and Stonetown are our guesses. The old man is placed on resident #11, and the strong man on
    resident #2.

  The FMV's own people are erased, leaving flat ground patches. `--no-fmv` drops this layer.
- **Placement.** Real cut-outs go where they register on the FMV (the A08000 double-gate cut-out lands on the
  round gate). Elsewhere it is our design:
  - houses outside the FMV are a roof of page tiles, a real wall cut-out tiled along the front, and a door;
  - fences continue the FMV's own fences;
  - the ground is FMV or page tiles.

  Every choice is recorded with its reason in the layout file.
- **Collision.**
  - Shape 9 is used for the map border, for the house blocks and for our "solid" rectangles.
  - House interiors and door gaps are trigger floor (0x80). The engine resets the room whenever the player stands on
    a non-trigger cell, as AREA05 and AREA19 show.
  - The exit rectangles from the code are kept open.
  - Every resident and patrol box is forced onto floor, and each carved cell is reported.
  - No diagonal shapes are used.

### House interiors and community layout (v2, our guesses)

**Layout source: the community assemblies.** We used community images 129-132 (credited here as the layout source)
to see how the page fragments join.
- How they were matched: every 8x8 window of an assembly was matched exactly against our pages, by colour↔index
  relabelling. Votes on the offset give each fragment's page rectangle and its position in the object. The
  rectangles were then grown pixel by pixel while they still agreed.
- Small corrections: isolated slivers were dropped, and pixels of neighbouring cut-outs packed inside the same page
  rectangle are skipped as "cuts". Flat floors that the window matcher skips were found by an offset search; in the
  Stonestown stool room this added A07600 128,122,44,80 and 129,129,104,42.
- What is stored: `assemblies` in the layout lists, for every object, its fragments `[page, sx, sy, w, h, x, y(,
  cuts)]` and how much of the community object they reproduce. All pixels come from your own disc.

There are 19 rooms in all:
- 5 Iron Town rooms (4 chain-drum crank huts and the pipe room);
- 4 Stonestown rooms;
- 3 Lumberjack rooms;
- 7 rooms on the AREA18 page A08600. A08601 holds walls only.

`--rooms OUT` draws each room three ways: the fragments apart, assembled, and assembled with the filled pixels in
magenta. The fill only closes seams and pinholes: a morphological closing of radius 2, filled from the nearest pixel
in the same row or column, 0.2-1.4 % of each room. Each room is clipped to its house rectangle only after it is
assembled.

**Towns.**
- Iron Town takes the full south wall with the round gate and the dome's barrel roof as the community joined them
  in image 131. Both are anchored on the FMV by colour matching.
- Lumberjack Town takes the windmill block (anchored on the FMV), the long fence, and the three house exteriors from
  image 132, set on the code's house rectangles (bottom-aligned).
- Stonestown gets the "Stone the No.1" slab (A07601, Folkin). The code and the FMV disagree about the well: exit 1,
  the hole to the Dried Wishing Well, is about 40 px east of the FMV's keyhole well. The exit cells stay open, as the
  code says.
- Section names follow the D0SPSUB table (0x80108E5C).
- The ground is grid tiles broken up by randomly placed, irregularly masked patches sampled from the FMV and the
  pages.
- The people baked into the FMV are inpainted by diffusion rather than replaced with ground.

**FMV stripes.**
- Each frame's near-black border rows and columns are dropped before the median.
- Thin dark bands, solid or dotted, that remain in the median are replaced by vertical interpolation. A faint
  remnant of one dotted band can remain near the Iron Town dome arch; the community mockup 133 shows the same band.

`aNN_vs_mockup.png` compares our Iron Town and Lumberjack Town with the community mockups 133 and 134.

**AREA17 (Iron Town)**

| House | Assembled room | Confidence | Why |
|---|---|---|---|
| H1 | `room_iron_pipe` (A08000, 1 fragments, filled 0.4 %) | plausible | H1, the dome (93x133): the tall pipe room (75x138), the only iron room as tall as the dome |
| H2 | `room_iron_hut_c` (A08000, 5 fragments, filled 0.8 %) | plausible | Iron Town has four chain-drum crank huts (Folkin) and four houses besides the dome, so every other house gets one. Which hut goes where is a guess, by size: 117x135 for the 126x140 house |
| H3 | `room_iron_hut_d` (A08000, 2 fragments, filled 0.7 %) | plausible | H3 ('the lift used to run on machinery'): a chain-drum hut with a doorway, the smallest (104x117) for the smallest house (115x95) |
| H4 | `room_iron_hut_b` (A08000, 4 fragments, filled 1.3 %) | guess | H4 ('good material! wait a moment'): the chain-drum hut with a plant shelf |
| H5 | `room_iron_hut_a` (A08000, 2 fragments, filled 0.6 %) | guess | H5, the smith with the iron gear: the largest chain-drum hut (118x143), whose coal basket reads as a forge |

**AREA11 (Lumberjack Town)**

| House | Assembled room | Confidence | Why |
|---|---|---|---|
| H1 | `room_wood_logs` (A06100, 1 fragments, filled 1.2 %) | plausible | H1, the two workers ('now I can make something'): the log workshop with tools and a pot |
| H2 | `room_wood_table` (A06100, 4 fragments, filled 0.2 %) | guess | H2: the remaining wooden room (round table on a green rug) |
| H3 | `room_wood_zzz` (A06100, 1 fragments, filled 0.5 %) | plausible | H3, next to resident #4 who says 'a fortune-teller lives in this hut': the ornate octagonal room with the 'ZZZ' sign; same width as the house |

**AREA16 (Stonestown)**

| House | Assembled room | Confidence | Why |
|---|---|---|---|
| H1 | `room_stone_chair` (A07600, 3 fragments, filled 0.6 %) | plausible | H1, the strongman, largest house: the largest stone room |
| H2 | `room_stone_stool` (A07600, 5 fragments, filled 0.8 %) | guess | H2 (#12, no dialogue): the remaining room, drawn clipped |
| H3 | `room_stone_closet` (A07600, 7 fragments, filled 0.9 %) | plausible | H3, top right: the teal room with the inner wooden door = Folkin's locked closet |
| H4 | `room_stone_shelves` (A07600, 4 fragments, filled 1.1 %) | plausible | H4, the craftsman: shelves, jugs and a book |

Nothing derived from the disc, the FMV or the community files is committed. The palettes are rebuilt at every run.

## Iron Town: findings of 2026-11-17 (a new picture was tried and parked)

The user asked for the three town pictures to be redone "like the widescreen strips". Two approaches were tried on
Iron Town (AREA17 s0) and rejected by the user; the work is parked. What was learnt is kept here.

**What does not work.** (1) Carrying the flyover's bands on sideways (texture quilting and period copies, as for the
room strips): endless strips, no town. (2) A 2D collage on a drawn plan (materials from the flyover, the page's
cut-outs pasted on): better structure, still far from a real map. The real maps (Baccus Village, AREA05 s0) are
complete pre-rendered 3D scenes; only a real 3D model rendered with one light could come close, which is days of work
per town and was not started. Also rejected: copies of the dome as the other four houses (the user wants the
current entrances kept: the real wall cut-out with the flyover's door).

**Findings (mosaic = BUNMEI frames 61-91; picture px = mosaic + (196, 36) = world + (128, -40)).**
- **The inner court is an octagon.** The walls leaving the two upper pillars (mosaic (40, 78) and (272, 78)) run
  outwards and down at about 0.78 rows per column; the lower diagonal walls come back in at about 0.9. Carried on,
  they meet at mosaic (-28, 132) and (340, 132), just outside the flyover: exactly on props 21 (world (48, 219)) and
  22 (world (404, 211)). So those two props are the court's side corner posts, and the page's posts with a wall on
  two sides (`corner_post_1` / `corner_post_2` below) are the likely drawings. H4 and H3 stand outside the octagon,
  on the upper terraces; H5 and H2 at the sides of the two plazas (copper tiles west, paving east).
- **The dotted dark lines of the flyover are the lift rails**, not video defects: the two rows of eight equal props
  (anim 23, 63 px apart) at world y 302 and y 84 fall on the dotted lines at mosaic y 226-240 and y 8-22.
  `tools/civ_rebuild.py` `destripe` removes them ("FMV stripes"); it should keep them.
- **Symmetry.** Props and houses are laid out almost in mirror about world x 223 (gate, dome, castle door).
- **Other props.** 5 / 6 sit on the outer fence either side of the gate; 7 / 10 at the foot of H5 / H2 (their doors
  from the lawn); 11 / 12 are the two ring-and-chain wall blocks of the upper terrace; 13 the gate; 18 / 19 the
  pillars at the plaza's edge; 20 the dome's roof.
- **The world map draws the three towns (2027-01-02, found by the user):** three six-sided walled enclosures, stone in the west (menu point 37 Clock Tower), wood in the
  east (39 Lumberjack Factory), iron in the south (38 Iron Castle); point 36 The Y Crossing at the joint of stone and wood. JP `SYSTEM/A00024.000` and the western
  redrawing agree on places and materials, not on details. Iron: double wall, symmetric castle, straight path to the south end (a corner in the western map, against the
  straight front of the flyover). Stone: round light grey shape in the south-west corner. Wood: plank wall, round red roof in the east. About 45 texels per town.
  `tools/unused_map.py` `civilization()`; site entry `rooms.html#civ-map`. No reconstruction was changed with it.
- **The outer outline is only known from that map.** The flyover only shows a straight south front (fence and round gate); the
  page has no diagonal fence segment.

**Exterior pieces of SYSTEM/A08000 (x >= 384).** The layout file catalogues 12; there are 35. Rectangles are
approximate (drawn by eye on the page; neighbours may touch), `x, y, w, h` in the page's 8 bpp view:

| # | name | x, y, w, h | in the flyover? |
|---|---|---|---|
| 1 | `fence_a` | 388, 2, 160, 52 | in the flyover |
| 2 | `fence_b` | 384, 58, 166, 52 | in the flyover |
| 3 | `gate_ring` | 552, 0, 88, 56 | in the flyover |
| 4 | `gate_leg` | 588, 56, 34, 54 | in the flyover |
| 5 | `gate_left` | 640, 0, 96, 128 | in the flyover |
| 6 | `gate_right` | 736, 0, 96, 128 | in the flyover |
| 7 | `arch_door` | 832, 0, 34, 50 | in the flyover |
| 8 | `dome_roof_a` | 772, 172, 50, 38 | in the flyover |
| 9 | `dome_roof_b` | 772, 212, 38, 38 | in the flyover |
| 10 | `vane` | 734, 128, 30, 72 | in the flyover |
| 11 | `yard_wall_sw` | 386, 112, 88, 50 | in the flyover |
| 12 | `yard_wall_arc` | 458, 112, 40, 48 | in the flyover |
| 13 | `yard_wall_se1` | 580, 152, 24, 66 | in the flyover |
| 14 | `yard_wall_se2` | 606, 152, 34, 80 | in the flyover |
| 15 | `pillars_row` | 548, 112, 82, 40 | not in the flyover |
| 16 | `pillars_tall` | 688, 214, 50, 42 | in the flyover |
| 17 | `notch_wall_w` | 388, 160, 126, 44 | not in the flyover |
| 18 | `notch_wall_e` | 772, 130, 50, 40 | not in the flyover |
| 19 | `ring_post_w` | 512, 160, 36, 42 | not in the flyover |
| 20 | `ring_post_e` | 548, 198, 52, 32 | not in the flyover |
| 21 | `plant_1` | 540, 156, 40, 32 | not in the flyover |
| 22 | `plant_2` | 514, 205, 34, 30 | not in the flyover |
| 23 | `lamp_pole_1` | 645, 134, 17, 84 | not in the flyover |
| 24 | `lamp_pole_2` | 666, 132, 16, 84 | not in the flyover |
| 25 | `sign_rail_a` | 690, 128, 44, 36 | not in the flyover |
| 26 | `sign_rail_b` | 640, 212, 38, 44 | not in the flyover |
| 27 | `crank_wheel` | 824, 150, 34, 26 | not in the flyover |
| 28 | `crank_lever` | 826, 128, 20, 22 | not in the flyover |
| 29 | `corner_post_1` | 384, 200, 31, 43 | not in the flyover |
| 30 | `corner_wall` | 416, 200, 56, 42 | in the flyover |
| 31 | `corner_post_2` | 472, 192, 40, 60 | not in the flyover |
| 32 | `slab_pillar_ne` | 848, 0, 48, 60 | in the flyover |
| 33 | `mossy_wall_e` | 864, 64, 32, 60 | in the flyover |
| 34 | `yard_wall_pair` | 688, 163, 40, 48 | in the flyover |
| 35 | `post_wall` | 608, 216, 24, 40 | not in the flyover |

Not in the flyover and unused by the current map: the lift machinery (`crank_wheel`, six rotation frames from
(824, 150) on, and `crank_lever`, three frames from (826, 128)), the two `sign_rail` panels, `ring_post_w / e`,
`notch_wall_e`. Two thin strips ((792, 212, 32, 4) and (864, 124, 32, 4)) were not identified.

### Prop pivots: the convention of a working town, and Iron Town's props against the flyover (2026-11-17)

The cut towns' scenery sprite tables (kind 0x3D) are lost, so which cut-out a prop draws and its offset from the
placement point are not known. The Hidden Village (AREA19 s2, NPC set 0x11) works the same way and has its table, so
its offsets show the convention. Per prop: the box of its first frame's parts around the placement point (part
`dx, dy`, `w, h`; SPR_DATA[13], anim scripts at 0x801038CC):

| prop | kind | size | dx | dy | reading |
|---|---|---|---|---|---|
| 0, 1, 2 (rooms 3, 2, 1) | 2 | 88-96 x 96-104 | -48/-56 .. 32/40 | -32/-40 .. 64/72 | a house's cover: the point is inside it, above its middle |
| 3 | 0 | 72 x 48 | -40 .. 32 | -40 .. 8 | upright: the point is at its foot |
| 4 | 1 | 40 x 40 | -24 .. 16 | -40 .. 0 | foot |
| 5 | 0 | 24 x 32 | -16 .. 8 | -24 .. 8 | foot |
| 6 | 0 | 120 x 120 | -64 .. 56 | -64 .. 56 | flat on the ground: centred |
| 7 | 0 | 112 x 80 | -48 .. 64 | -64 .. 16 | foot |
| 8 | 1 | 200 x 88 | -96 .. 104 | -96 .. -8 | foot (wide piece) |
| 9, 10 | 1 | 120 x 160, 80 x 192 | -64 .. 56, -24 .. 56 | -96 .. 64, -112 .. 80 | tall pieces: the point is 64-80 above the bottom |
| 11, 12, 13 | 1 | 40-64 x 88-120 | -14 .. 26, -32 .. 24, -16 .. 48 | -84 .. 4, -80 .. 8, -120 .. 0 | foot |

So: offsets are multiples of 8 for most parts; the point is horizontally within about 16 px of the drawing's middle;
vertically it is the object's foot (the Y-sort line) for upright things, the middle for flat ones and for house
covers. It is not one fixed corner.

Iron Town's props read against the flyover with that convention (mosaic coordinates, read off the frame by eye,
about 5 px; piece names as in the table above):

| prop (world) | mosaic | what stands there | likely piece | fit |
|---|---|---|---|---|
| 5 (125, 487), 6 (349, 487) | (57, 411), (281, 411) | the fence either side of the gate (rows 395-432) | `fence_a` / `fence_b` | x at the segment's middle; y 20 above its foot |
| 13 (263, 457) | (195, 381) | the round gate (columns 105-205, rows 345-440) | the gate's right panel | 40 right of the gate's middle: the gate is drawn in two panels |
| 18 (143, 283), 19 (295, 283) | (75, 207), (227, 207) | the low walls with the oval notch (rows 195-215) | `notch_wall_w` / `notch_wall_e` | middle, at the foot |
| 8 (103, 340), 9 (344, 343) | (35, 264), (276, 267) | the cylinder balustrade (west), the railing (east) | `pillars_row` (west); east not on the page | x at the middle; y at the top |
| 11 (148, 137), 12 (297, 127) | (80, 61), (229, 51) | the wall blocks with a ring and chain | `ring_post_w` / `ring_post_e` | middle, at the foot of the top face |
| 20 (226, 211) | (158, 135) | the dome | `dome_roof_a / b` | x at the middle; y near the top (a cover, like the rooms) |
| 21 (48, 219), 22 (404, 211) | (-20, 143), (336, 135) | outside the frame: the court's side corners | `corner_post_1 / 2` | from the walls' geometry, not seen |
| 7 (-33, 432), 10 (473, 428) | (-101, 356), (405, 352) | outside the frame: the foot of H5 / H2 | unknown (a door piece?) | not seen |

Not matched: props 14-17 (anims 16, 17, 13 is the gate), the room covers 0-4, and the two rail rows (anim 23).

### Which page slice each prop draws from (2026-11-17)

A prop's subtype picks its scenery def, and the def's `w1e` is added to every part's page word (FORMATS.md "SPR").
In the Hidden Village every part's own page word is 128 (8 bpp, page 0), so `w1e` alone gives the page: 2 -> VRAM x
128, 4 -> 256, 6 -> 384, 8 -> 512; a part's u, v then address a 256-texel slice from there. The cut towns' parts are
lost, so their own page words are not known; with the same convention:

- The pages' VRAM places (SYS reload lists): A06100 and A08000 at x 64, 448 words wide; A07600 at x 64, 320 wide,
  A07601 at x 384, 128 wide. So in a page's 8 bpp view, VRAM x 128 is view column 128, x 256 is 384, x 384 is 640.
- **Iron Town** (defs `w1e` 2, 4, 6, 8): subtype 0 (the five room props, anims 0-4) draws from view columns 128-383
  (the hut interiors); subtype 1 (props 5-12, anims 5-12) from 384-639; subtype 2 (props 13-34, anims 13, 16-23) from
  640-895. That agrees with every match made by eye: fence segments and ring posts in 384-639, gate panels, dome
  roof and the east notch wall in 640-895.
- It also settles some: props 19 / 20 (anims 21, 22; the court's side corners) are subtype 2, so they are the two
  pillars with a diagonal wall of columns 848-895 (`slab_pillar_ne`, `mossy_wall_e`), not `corner_post_1 / 2`
  (columns 384-511). The rail props (anim 23) are subtype 2: the thin strips at (792, 212) and (864, 124).
- **The lifts are props 13 and 14** (list indices; anims 17 and 16, kind 1): they start on the two rail rows
  ((83, 300) and (142, 82)), and they are the `wb8` 0xD / 0xE platforms of `topdownA17SceneryUpdate`. Their drawings are in
  columns 640-895: most likely the two dark panels on a post (`sign_rail_a / b`), which are then lift platforms, not
  signs.
- **Prop 15** (anim 13, kind 2, at world (263, 457)) is the one whose anim takes `D_8009CFA1` (0..2): frames 13, 14,
  15. The page has two full pictures of the round gate (columns 640-735 and 736-831): gate states, by progress.
- **Scenery scripts.** Iron Town's 24 scenery anims are one still frame each (anim n = frame n, hold). Lumberjack
  Town's anims 0-15 likewise; Stonetown's def points at Baccus Village's anim table (0x80102FA0).
- **Lumberjack Town** (defs `w1e` 2, 8): props 0-11 (rooms and outdoor, anims 0-11) from A06100 view columns
  128-383; props 12, 13 (anims 14, 15) from VRAM x 512, which is outside the town's page.
- **Stonetown** (defs `w1e` 2, 6, 8): the four room props from A07600 columns 128-383; props 4 and 6 (anims 8, 9)
  from VRAM x 384 = A07601 (the page with the "Stone the No.1" slab); prop 5 (anim 10, or 12 in the alternative
  list: the clock) from VRAM x 512, outside the town's pages.

## Folkin's rough notes — verification

Folkin (TCRF) left rough notes on the Civilization towns. Each claim was checked against the decompiled code and the
PAL disc (USA/JP where noted). Verdicts: **confirmed**, **refuted**, **partly** (part holds, part does not),
**unverifiable** (the data needed is not on the disc, or the claim is visual and we cannot pin it down).

**New anchor: the per-section room-name table.** D0SPSUB `0x80108E5C` (20 pointers, one per area) points into a list
of English name pointers (strings in D0SPSUB's 16-bit font code: `0xED`+n = a..z, `0xCD`+n = A..Z, `0xAC` = space).
Read in section order it gives:
- AREA03: s0/s1 Stormy Mountain, **s2 Lava Caves**, s3 Phoenix's Nest;
- AREA11: **s0 Lumberjack Town**, s1 Lumberjack Factory, **s2 Dried Wishing Well**, s3 Factory, s4 Dried Wishing Well;
- AREA16: **s0 Stonestown**, s1..s6 Clock Tower;
- AREA17: **s0 Iron Town**, s1..s10 Iron Castle.

So the cut top-down sections had retail names: Lumberjack Town, Stonestown and Iron Town.

| # | Claim | Verdict | Evidence |
|---|---|---|---|
| 1a | Lava Caves purification FMV differs | **confirmed** | `MOVIE/HONOO2.STR` (炎 "flame", 230 frames) shows rain clouds and rain putting out the lava. HANA, KARAKURI and the others (BAKKASU, ARASHI, JUNGLE, MANTION: 232 frames) show a sparkle/light sweep. There is no HONOO1 on the disc. |
| 1b | The cowboy in the Lava Caves says rain could put out the flames | **confirmed** | `flameBlockedNpcTalk` (X003 0x80132D80) runs in AREA03 sections >= 2. It shows (7,0..3) = MFNT030 #249-#253 (English: "If we weren't inside a cave, maybe some rain could help put out these flames"). The same NPC starts event **0xAC "The Fire Pig Bag"** (`setEventStarted(0xAC)`). |
| 1c | Rain Essence can only be used in the Lava Caves | **confirmed** | Item-use check in D0SPSUB `subScreenItemListStep`: `D_800FECE8[item]` picks a condition list in `D_800FFAF8`, run through `D_800FFBB0`. For item 52 (list 16, 0x800FF290): `area != 3 → no`, `section != 2 → no`, else yes. AREA03 s2 is "Lava Caves" (table above). No X003 code reads `useItemId == 0x34`, so using it there does nothing. Same table, condition and absence of a reader in JP, USA and the 1998-02-03 prototype (2026-12-22). Tried in the PAL and JP ports with the item poked in: "Used the Rain Essence", the flames stay, no movie, the item is not consumed. The movie is started only by `updateSectionClearController` (X014) from `A14_SECTION_STREAM_IDS[section]` (section 3 = 10, HONOO2), which reads no item. JP description: 雨雲を呼んで雨をふらせる奇跡のアイテム ("calls rain clouds and makes it rain"). |
| 1d | The "Fire Pig Bag" event icon is the Lava Caves icon | **refuted** | Icons are `ICONS[event-1]` (D0SPSUB 0x800FE974). Event 0xAC (Fire Pig Bag, CFNT #54) uses frame 0xA6 (uv 0x98,0x68). Event 0x22 (Lava Caves, CFNT #55) uses frame 0x82 (uv 0xE0,0x28). The two cells have different pixels (A00300 words 128..191). |
| 1e | The Green Evil Pig Bag is in the Lumberjack Factory VRAM, so it was found there | **partly** | A pig-faced bag is on `AREA11/B101` (factory s1, VRAM x 904, v 0..24). But the same pixels are on pages of AREA02, 03, 05, 08, 10, 18 and 19 (e.g. `AREA08/B302`, `AREA19/B003`). It is part of a shared object strip, so it proves nothing about the factory. X011 has no copy of the pig-bag portal code (`updateEvilPigBagPortal`: only X002, X010, X016). Its colour is not fixed by any SPR part we found. |
| — | Overall: the Fire Pig, not the Lava Caves, cursed Civilization | **unverifiable** | 1a-1c show that rain at the Lava Caves was planned. In retail, Fire Pig Bag is already the Lava Caves bag (0xAC is started there). Nothing in the code ties it to the Civilization curse. |
| 2 | Iron Wheel can only be used in the Clock Tower | **confirmed (retail)** | Item 62 (list 20, 0x800FF3A0): `area != 16 → no`; `section 3 or 6 → yes`. AREA16 s1..s6 are "Clock Tower". X016 `checkStoneGearsTrigger` / `updateBrokenStoneGearsNpc` consume it (`useItemId == 0x3E`) and `brokenStoneGearsRepair` removes it. The item is used in retail, not cut. |
| 3a | Iron Town is entered from the bottom; the top path leads into the Iron Castle | **confirmed** | `topdownSectionStepE`: exit 0 at y > 0x23A goes to AREA18 (the hub); exit 1 at y < 0x50 goes to AREA17 s1, named "Iron Castle". Resident #11: "go straight down to leave". |
| 3b | A crank left of the "Iron the No.1" sign | **partly** | A08000 holds a crank wheel with a handle in 6 rotation frames (page px 817..896, 152..202 = VRAM words 472..512). Its position next to the sign needs the lost map. |
| 3c | Sign-falling-over sprites | **unverifiable** | A08000 has two signboard cut-outs on a post (px 690..728, 128..143), but no tilt sequence we can read. |
| 3d | Chain lifts with 4 crank huts, with interior sprites | **confirmed** | A08000 has four interiors, each with a chain drum on a hexagonal base and the chain running up the wall (px 128..390). Code: two moving platforms (props `wb8` 0xD/0xE, `TOPDOWN_A17_SCENERY_LIMITS`) and the lines "want to go up? go into this hut", "the lift used to run on machinery", "try the lift hut". There are five houses, four of them with a hut room. |
| 4a | A different (cursed) Clock Tower render | **unverifiable** | No clock-tower art identified on A07600/A07601. AREA16 s1..s6 reload pages (A077xx/A078xx/A079xx) are byte-identical to the retail B300..B600 pages. |
| 4b | A "Stone the No.1" sign sprite | **partly** | A07601 has a stone slab with raised letters (px 137..176, 200..240); only "...ton..." can be made out. It is the counterpart of the Iron sign, but not legible enough to be sure. |
| 4c | The well leads to the "Dried up wishing well" area | **confirmed** | `topdownSectionStepD` exit 1 is a 7 x 1 px hole (x 0x6B..0x72, y 0x13F..0x140), not a doorway, and leads to AREA11 s2 spawn 0. AREA11 s2's retail name is "Dried Wishing Well". |
| 4d | A locked closet in the top-right house | **unverifiable** | H3 (219,176)-(299,258) is the top-right house: one type-2 prop (room 3), no resident and no code for a lock. A07600 has a teal room with a wooden inner door (px 280,154), used for H3 in the reconstruction above. |
| 5a | Lumberjack Town has an underground section under the floor | **confirmed (text)** | JP lines (4,3) "there's a maze under the floor" and (4,4) "you can only reach that hut from under the floor" (`topdownA11ActorOpenDialogue` cases 6/7). |
| 5b | The factory is reached by the top road | **confirmed** | `topdownSectionStepC` exit 1 at y < 0x4F (x 0xC7..0x107) goes to AREA11 s1, "Lumberjack Factory". Resident #10: "the workshop entrance is up there". |
| 5c | A rock in the Lumberjack Factory | **unverifiable** | No rock/blast object found in X011 or the factory pages. |
| 6 | Two Female Stonetown Residents (#1, #2), a Stonetown Kid, a Male; the Male has top-down and side sprites | **partly** | NPC set 0E uses four subtypes. **0** = the hooded woman (#3, #5, feminine lines: #241 あたしも). **1** = the kid (#7, #8, childish lines, the secret door). **2** = the strongman (#4; scripts 16-23 are lifting anims, frames 120-129). **3** = 8 residents (#1, #2, #6, #9-#13) on a lost page (box 16x32, male speech おれ). A07600 has one woman frame set (frames 30-59). An actor's colour comes from its SPR parts, so one subtype gives one palette: the code has room for **one** female type. A second woman can only be the same drawing in another palette (rows 48/54 of AREA16/CLUT07, or TCRF's own CLUT, see image list), and no surviving code uses it. The strongman's top-down frames (front, back, side) are on A07600; its side-scroller frames are on the retail page B201 (AREA10/16/17/18). |
| 7 | The secret-door line («Abrí en secreto la puerta…») is resident 8 of AREA16 | **confirmed** | Actor 7 (#8 on the sheets: sub 1 kid, b0c 8, diagonal patrol, spawns after the first step) uses row b0c 8 = (3, 0/9/13/13). (3,9) = MFNT160 #239 = JP block #216: へへ・・・こっそり、鉄人の町と木人の町のトビラ・・・あけてきちゃった・・・ないしょだよ ("hehe... I secretly opened the door between the Iron Men's and the Wood People's towns... it's a secret"). At progress 2/3 it becomes #243 (JP #220): "they found out my prank... but it's no fun when everyone fights". |

Also found: item 109 (Black Water) passes the use-check only in AREA18 s2 with the player's H between 128 and 192
(list 22, 0x800FF3E8). No code reacts to it.

**Images** (not committed; regenerate from your own disc). The Stonetown and Iron Town pages are 8 bpp with no
surviving CLUT, so they are coloured with the FMV-derived CLUT of `tools/civ_rebuild.py`, which is **not original**.
Resident sprites use real CLUT rows where known:
- `stone_sign_A07601.png`
- `crank_huts_A08000.png` (the four chain-drum huts)
- `cranks_signs_A08000.png` (crank wheel frames, posts, signboards)
- `rails_A08000.png`
- `pig_bag_factory_B101.png` (CLUT02 rows as candidates; the real row is unknown)
- `stonetown_residents_palettes.png` (A07600 with AREA16/CLUT07 rows 48, 54, 37, 53 and TCRF's derived CLUT)
- `icons_lava_vs_firebag.png`
- `fmv/sheet.png` (HONOO2 vs HANA vs KARAKURI)

## SiergiejW's JP research — verification

SiergiejW, TombaEdit docs/cut-villages-jp-research.md (static research on the JP disc, citing this repo at 4220d8e1)
was checked against our PAL decomp and the JP retail disc (SLPS_011.44 and INFO2.BIN hashes match theirs). JP
INFO2 runs at 0x800E9AF8; for the functions below a JP INFO2 address is the PAL I0NFO2 address + 0x1378 (the data tables
move by other amounts). Where they are right, the sections above now say so.

| # | Claim | Verdict | Evidence |
|---|---|---|---|
| 1 | AREA17 subtype 4 has 24 animation scripts in resident MAIN, frames 148-202 | **confirmed** | PAL def 0x800FEF94: box 8/16/8/16, w1e 8, spad 11, anims 0x801098A4 → 24 pointers 0x80014C90..0x80015008; JP 0x8010854C → 0x80014B6C..0x80014EE4. Frame set = 148..202 exactly; the 920-byte region has the same SHA-256 on both (89d502a0...). Our "no anim table" was a `topdown.py` reader limit, now fixed. The sprite rectangles and page are still lost. |
| 2 | Dialogue functions Wood 0x800F3000, Stone 0x800F41FC, Iron 0x800F5488 | **confirmed (JP addresses)** | They are JP: PAL `topdownA11/A16/A17ActorOpenDialogue` 0x800F1C88 / 0x800F2E84 / 0x800F4110 + 0x1378. JP SLPS 0x8003CA98 switches on area - 5 through 0x80013460 and calls 0x800F4020 (A11), 0x800F50FC (A16), 0x800F6604 (A17), **0x800F6804 (A18)**. 0x800F6804 = PAL 0x800F548C, so our `topdownA18ActorHandler` (PAL, AREA18 set 0x10, the pad-0x1000 viewer) is right and unrelated to JP 0x800F5488. Their wrong-handler finding is about TombaEdit's editor, not our names. |
| 3 | Lumberjack Town: actor 1 → x = -200 while event 0x4D is unset; phases set at spawn from 0x66 / 0x4D; controller empty; `topdownA11ActorDialogueBank2` uncalled | **confirmed** | `spawnNpcSet0D.c` (`D_8009CDF1 == 0` → `SCRIPT_OBJECTS[1]->x = -0xC8`); JP 0x800FC32C `lbu 0x8009E999` / `sh -200`. Phase stored at JP 0x800FC1F8 (`sb → 0x8009EB4D`). `updateNpcSet0D` state 1 is empty (JP 0x800FC470). No `jal` or pointer to PAL 0x800F1BAC / JP 0x800F2F24 anywhere. The condition is "event byte 0" (not started), not "not completed". |
| 4 | Iron lump 0x3D in room 5 → Iron Wheel 0x3E + event 0x62; menu never allows 0x3D; actor pointer unset; no removal / guard | **confirmed** | `npcSet0FPickStep.c` line 18; `npcSet0FSceneStep4.c` (`n` never set, `addItemToInventory(0x3E)`, `setEventComplete(0x62)`); X016 starts 0x62 and consumes 0x3E. Menu condition of 0x3D = list 0 = always false on PAL and JP. The item's retail description ("lump of iron") was not re-read here. |
| 5 | Bomb-making steps 5, 6, 7 share a reset-only block | **confirmed** | `updateNpcSet0F.c` cases 5/6/7; JP jump table 0x800EA534 entries 5..7 = 0x800FED64 (`if state == 0: step = state = 0`). |
| 6 | Lift: six stops + one placeholder; four rectangles for hidden passages in the same section | **confirmed** | `D_80100788` / JP 0x801018CC, same 7 pairs; rectangles and motion in `npcSet0FCheckTriggerSpots.c` and `npcSet0FSceneStep8..11.c`; no warp call. |
| 7a | JP: the four cut s0 load lists are empty | **confirmed** | JP SLPS per-area row 0x800855EC: s0 lists 0x800819E0 / 0x80083D6C / 0x800843C0 / 0x80084ADC are `FF FF` + zeros. |
| 7b | JP: entrance lists of 11:0, 16:0, 17:0 are shared with other sections | **confirmed** | JP entrance table 0x80075328: 11:0 = 11:1 = 11:3 (0x80075028); 16:0 = 16:1 = 16:4 (0x80075090); 17:0 = 17:1 = 17:6 (0x800750B8); 18:0 unique (0x80075100). |
| 7c | JP music: town s0 lists carry no WVD / main SEQ; neighbour sections' SEQ match PAL | **unverified** | Not re-checked (only the empty s0 lists are). |
| 7d | JP X19: same 0x2B680-byte prefix as X02; its 73 script blocks (1,476 bytes) all occur in X02 | **confirmed** | Prefix equal; 81 pointers → 73 starts; all 73 bounded blocks found in X02 with the 7 jump words wildcarded. |
| 7e | JP disc residue: 13 uncatalogued CLUT files are one shared 16 KB block; 8 INFO2 copies identical; unused sectors zero | **partly checked** | The 13 CLUT files are byte-identical (4,078 B) and unpack to one 16,384-byte block, SHA-1 dfa19034..., 3,143 non-zero bytes. The 8 INFO2 copies share SHA-1 15ea8894.... LBA 122907..123056 (the tail) is all zero. We did not rebuild the full sector-allocation map or check file slack. |

**What their page has that ours lacked** (now added above): the MAIN0 scripts of A17 subtype 4, event 0x62 in the gear
scene and the blocked 0x3D menu condition, the unset actor pointer, the empty bomb-making steps, the lift stops and
hidden passages, Wood's actor-1 move, and the JP-side checks (empty s0 lists, shared entrances, X19, CLUTs).
**What ours has that theirs does not use:** which subtype each surviving page draws and with which palette row, the four
lift-hut interiors on A08000, the reconstructed interiors and the port's playable towns, and the USA / beta disc checks.

### Later audits (1 November 2026) — verification

SiergiejW added four more passes to the same page (deeper orphan data, resident actions, state consumers). Checked
on PAL I0NFO2 / the matched C and on the JP disc; where they hold, the sections above now say so.

| Claim | Verdict | Evidence |
|---|---|---|
| A. Wood scenery table: props select slots 0-11, 14, 15; slots 12, 13, 16-23 are selected by nothing (12/13 = held frames 12/13; 16-23 = frames 141-166 in 8 scripts) | **confirmed** | PAL table 0x8010751C: the 14 `NPC_SET_0D_EXTRA_RECORDS` anims are exactly {0..11, 14, 15}; slots 16..23 = 141 / 142-147 / 148,149,150,149,148 / 151,152,153,152 (8,1,10,4) / 154 / 155-160 / 161,162,163,162,163 / 164,165,166,165, all ending in hold. |
| B. A fourth Iron scenery definition (page offset 8) is kept but no prop uses it | **confirmed** | PAL 0x800FEE28 `08 00 00 00 0D 00 00 00`, anims 0x801082A8, right before the A19 table at 0x800FEE34. `tools/topdown.py` / `tools/civ_i0nfo2_diff.py` now list four. |
| C. Scenery palette destinations: Wood indoor 0x7F48, Wood outdoor / Stone / Iron 0x7FC8, with the override flag +0x0D = 1 | **confirmed** | `topdownA11/16/17SceneryHandler.c` (`b0d = 1`, `w08`). |
| D. Several helper bodies have no caller but their logic is inlined (A16/A17 `DialogueBank2`, scenery Init/ApplyState) | **confirmed** | `topdownA17ActorOpenDialogue.c` case 2 = `inl_800F3EA0`; no C calls the standalone bodies. Our "Case 2 → topdownA17ActorDialogueBank2" was loose wording, fixed. |
| E. Iron P16 shows frames 13 → 14 → 15 as passage scene 8 sets `D_8009CFA1` to 1, then 2 | **confirmed** | `topdownA17SceneryUpdate.c` (`wb4 = flag + 0xD`), `npcSet0FSceneStep8.c`. Matches our "16th prop adds `D_8009CFA1`". |
| F/M. The prop record's first word goes to +0x0E and is a draw-order kind (0 Y-sorted, 1 depth -12, 2 depth +12), not an item | **confirmed** | `spawnNpcSet0D.c` (`type = 0x1D`, `_pad0e[0] = e->type`), `topdownSortDrawOrder.c`. Added to the SpawnB line. |
| G. Wood subtype 3's table has 12 extra pointers (frames 167-203) that are a copy of the teller's 12 scripts with every frame 37 lower; nothing points at that block | **confirmed** | PAL `data_80107648[28]`, last 12 = 0x80107E08..; compared record by record with `data_801076B8`: frame + 37, same durations and flags. No pointer to 0x80107688. Who it belonged to is unknown. |
| H. Wood subtype 0 slot 16 (33,34,35,34) and subtype 1 slots 16/17 (69-71, 72-74) are not selected | **confirmed** | PAL tables of 17 and 18 entries (0x8010757C, 0x801075C0). |
| I. Iron subtypes 0/1 slot 16: looping 9-record actions (33-40, 74-81), control 0x403C jumping to their own start | **confirmed** | PAL 0x80108638 / 0x801087EC. That subtype 1 includes the smith (#3) is their placement reading; "forging" is a guess. |
| J. The teller's compact table does not fit Wood's selectors, and its scripts hold where the tunnel copy loops | **confirmed** | PAL I0NFO3 tunnel scripts: same frames - 194 and timings, end 0x40xx vs 0x80xx in compact slots 3-8, 10, 11; `topdownA11ActorTalkStep.c` uses `b69 + 7`. |
| K. Stone P6: the updater changes only the index `wb4`, never the drawn script; nothing sets `D_8009CFA8` to 1 | **confirmed** | `topdownA16SceneryUpdate.c`; the only writes to `D_8009CFA8` are the `++` in `npcSet0ESceneStep2.c`, which runs only when it is 1. |
| L. Stone scene 3 copies a position from an uninitialized pointer before loading the craftsman | **confirmed (PAL C)** | `npcSet0ESceneStep3.c` (`Pos6 p = *(Pos6 *)&n->a` before `n = D_8009F2F8`). That `s0` is the controller on JP is their trace. JP #185-#187 (Funga drum) were already here. |
| N. `topdownA11ActorDialogueBank2` is the generator thanks + Dwarf Forest tower hint, kept in retail X011 | **confirmed** | JP AREA11 #195/#196 read; `x011/powerPlantThanksTalk.c` (2,4)/(2,5), `setEventStarted(0x4F)`. We never called it a raft helper. |
| Gantetsu (Iron resident #4) asks for an electric eel and black water; #246 "catching an eel bare-handed? take this" | **confirmed (text)** | JP AREA17 #240 (わしの名はガンテツ), #245, #246, #247 read. No code shows #246 or gives an item: it points to the cut eel / Rubber Gloves chain. |
| No Yan dialogue in Lumberjack Town | **consistent** | The only ヤン in the AREA11 bank is the item-use line ヤンの弁当をつかった. We never claimed one. |
| Community civ_towns sheet: 82 of 108 palettes match JP; JP and PAL BUNMEI2 differ | **not checked** | The sheet was not re-read here. |
| TombaEdit helper palettes, editor sync | **n/a** | Editor features, not disc evidence. |

## JP retail vs PAL: new Civilization evidence (2026-11-09)

The JP top-down engine (INFO2.BIN) holds the same town records as PAL I0NFO2 for all four towns (residents, props,
patrol boxes, behaviours, dialogue cases, defs, anim tables, warps), and the town rooms' placements match. What is
new is in the JP **text**, the JP **per-area event-title tables**, and one stale event id in the town code.

1. **Lumberjack (Wood) village "placeholder" lines are real dialogue in JP.** PAL MFNT110 group 4 dx 8/9/12-15/17
   ("···??" in PAL, reached by no code; `topdownA11ActorOpenDialogue` uses dx 0-7, 10, 11, 16) are written in JP
   (AREA11 A002 block 0, JP # = PAL # - 17). In English: dx 8 "That was close..." (after dx 7's old, dangerous
   signboard: a falling-sign beat); dx 9 "See that big rock there? It's really in the way..." (event 95, JP title
   "The Wood Village's Big Rock": the rock was in the Wood village, not the Factory); dx 12 "the owner of this weird
   vehicle, where did he go?"; dx 13 "once the Evil Pig's magic is broken, this country too has to be reborn"; dx 14
   "The clock tower moved, but inside the town it's still no good..."; dx 15 "The raft craftsman in that hut... is he
   doing well?"; dx 17 "Maybe I'll get myself a Stone People wife... they're cute, right?". The village had more
   progress-phase lines than its code has phases.
2. **Iron Town's bomb-making chain is complete in JP.** PAL MFNT170 group 3 dx 4/6/7/9/10 (JP #244-#250, PAL # = JP #
   + 17). `topdownA17ActorDialogueBank3` (I0NFO2 0x800F3F80) reads `D_8009D11A` = item 118, the **Coconut**. Intended
   order: (3,3) "the door won't open, use a bomb" starts event 105; empty step 5: (3,4) "How to make a bomb? ...
   alright, let's try! Gather some things", (3,5) the electric eel and the Black Water, (3,6) "Catch an eel bare-handed?
   Take this" (Rubber Gloves); hand-in with no code: (3,7) "Both are here. I'll take the materials" (where events
   76/74 would complete; nothing completes 76); (3,8) "fetch me a coconut from the jungle"; empty step 6
   (`D_8009CFAB`, set while holding a Coconut): (3,9)/(3,10) the bomb mixture stuffed into the coconut shell; (3,0xB)
   "More bombs? Bring coconuts." Empty step 7 (`D_8009CFA6`) fits (3,1) "a boy like you fixed the clock tower...".
3. **The retail Factory chief's bomb is Gantetsu's cut quest rewritten.** JP AREA17 #244 (Gantetsu) and JP AREA11 #205
   (Factory chief, PAL #222, `factoryBossIronCastleDoorTalk` (2,0xD..0xF)) open with the same sentence ("How to make a
   bomb? Hahaha... you took me seriously?"); retail then has a pre-made bomb hidden in the tallest jungle tree, and PAL
   #223 still says "it looks like a coconut".
4. **The town scenes use event 7's state byte.** `D_8009CDAB` (`SCRIPT_FLAGS` + 7, "Hide and Go Seek": started in
   AREA00 `a00DarkCloakedFigureScene`, completed in AREA19) is used as a scene counter by `npcSet0ESceneStep1` (starts
   97), `npcSet0FSceneStep1` (76), `npcSet0FSceneStep2` (99) (`++` each) and `npcSet0FPickStep` (Iron Town H4 scene only
   while it is 0): in retail that scene could never play after Hide and Go Seek starts, and each `++` corrupts event
   7. Same code in JP INFO2. Likely written against an older event numbering (inference).
5. **JP per-area event-title tables place the cut events in towns** (AREA18 table in the exe at 0x80075F08 via the
   area table 0x80071CE4; titles in A003.GAM block 1): AREA11: 94, 65, 95 "Wood Village's Big Rock", "The Unfinished
   Bridge", 100, 150 "Let's Build a Raft!", 79, 104, 103, 89, ..., 76, 105 "How to Make a Bomb"; AREA16: 94, 62, 6 "A Big
   Puddle?", 76, 67, 97, 98, 73, 103; AREA17: 24, 76, 99, 73, 102, 105, 74, 118, 150, 77 "The Civilization Machine";
   AREA18: the AREA11 list plus 6, 76, 67, 97, 98, 73, 99, 102, 105, 74, 118, 96, 77. This verifies that the Wood village
   owned 94/95/96/100/89. In the X11/AREA18 tables event 178 points at title slot 5, now "The Unfinished Bridge", and JP
   hint 95 says "stopped by a broken bridge": event ids were reshuffled around 95/96 (inference).
6. **The AREA00 boatman's cut lines name the Iron Men** (JP #156-158 = PAL MFNT000 #162-164 = (7,3..5), "!!!!!!!!!!" in
   PAL): "...there's a lock here" / "looks like a lock made by the Iron Men of the Land of Civilization" / "I'll be on my
   boat at the beach near the Mushroom Forest". Ties the Ol' Pond gate lock to the Iron Men (the retail AREA17 Iron Man
   hands over the Ol' Pond key, PAL #246).
7. Minor: JP `topdownA18ActorHandler` (INFO2 0x800F6804) uses pad bit 0x10 where PAL uses 0x1000; JP item 61 (Iron)
   reads "a lump of iron that looks like it could make sturdy tools"; AREA16 JP #219 "once I tried to go into the river
   and got zapped" foreshadows the electric eel.

8. **The bridge, gathered (JP text survey 2026-11-12, all 7710 JP dialogues searched for 橋 / 渡 / 向こう / 木材).**
   Every bridge reference is an event title or hint, none is dialogue, and none has code (notes/secrets.md "Where the
   0xFF events are started / completed"):
   - event 96, title 「未完の橋…」 "The Unfinished Bridge..." (JP AREA11 A002 block 1 #5; in the AREA11 / AREA18
     per-area title tables, point 5);
   - event 95, hint 「こわれた橋で　あしどめ」, PAL DSPSUB#1 #95 "A broken bridge blocks the way." (the hint text is on
     the PAL disc too, in every language; title "The Wood Village's Big Rock");
   - event 52, title 「渡れなくなっちゃった…」 "No Way Across..." (JP AREA03 A005 block 1 #14), hint 「橋がなくて　こまる」,
     PAL DSPSUB#1 #52 "Can't cross without a bridge." (AREA03's title table, not a Civilization town).
   The way across that survives as dialogue is the raft: the AREA11 raft craftsman (JP #220-#224) builds one from wood
   found under the Wise Old Tree, "use it at the riverside of the Old Tree hill", with the JP-only item description
   DSPSUB#0 #95 「イカダをつくるには、もってこいの　木材」 ("just the wood to make a raft") and event title
   「イカダを作ろう！」 "Let's Build a Raft!" (event 150 in the AREA11 table). Whether the raft replaced the bridge is an
   inference. The only other "can't go to the other side" line is the AREA00 boatman's lock (point 6), not a bridge.

Checked, nothing new: JP INFO2 vs PAL I0NFO2 civ tables (identical; PAL has ~9 KB of data JP lacks, not the reverse);
town placements (only clouds, backdrop sprites, moved chests); JP-only `AREA18/B100.000` (a copy of PAL B101 textures);
JP X11/16/17/18 code (rewrites with the same message/event/item calls); AREA15 scripts; JP exe strings. Open: which
vehicle dx 12 means; whether A11 scenery slots 16-23 animate the falling sign; the H4 scene's pool wording vs event 76.
