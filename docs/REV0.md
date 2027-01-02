# PAL Rev 0 (the July 1998 build; Steam "Tomba! Special Edition" `t_data_e.car`)

The first European pressing of SCES-01330 / SCES-01331, `MAIN0.EXE` sha1 `118459cef9b3747f57b13a498c475ffb8ab512ec`,
build stamp "98/7/31 9:16". Steam's "Tomba! Special Edition" ships it as `assets/data/t_data_e.car` (a plain raw
2352-byte BIN, 209164 sectors) for French, Italian, German, Spanish and Portuguese (docs/STEAM.md). The decomp's
reference disc is Rev 1; Rev 0 is the version target `sces01331r0` (aliases `rev0`, `palrev0`; tools/versions.py).

## Layout

- Same files as Rev 1 (`EXE/MAIN0..8.EXE`, `AREAnn/X0nn.BIN`, `SYSTEM/*.BIN`), 1028 of 2287 differ (code, load
  lists, texts, and the Steam LRG palette edits).
- Overlay base `0x800E7B28` (Rev 1 `0x800E8028`), the X000 part shared by every area overlay is `0x2DE38` bytes (area
  code from `0x80115960`). Psy-Q libraries from `0x8005B930` (FlushCache). 50 Hz, 256 lines, like Rev 1.
- Most functions that differ are the Rev 1 C without the `GetGraphType()` checks (Rev 1 added GPU-type checks to the
  hand-written tpage values; only the arcade-board GPU takes them, docs/REV0_DIFF.md has every difference between the two
  revisions and why); the port's `GetGraphType` returns 0, so the PAL body with `GetGraphType()` -> 0 is
  usually byte-exact for Rev 0 (`// VERSION SCES_01331_R0` branches in the shared files).
- The message box (`0x8002CEF4`), the floor / wall probes (`0x8004077C`, `0x8004174C`), the script opcode at
  `0x80038218` and the layer-2 event actor (`0x8004AF10`) are hand-translated in `port2/runtime/main0_handwritten.c`
  for PAL Rev 1; Rev 0 builds them from copies of the USA version's psx_tomba ports
  (`src/func_<addr>_sces01331r0.c`) with the Rev 0 addresses. The message box keeps the PAL margins (24 lines top
  and bottom).

## Pipeline

```
bash tools/disc_fetch.sh REV0          # GAME_FILES_URL_REV0 -> game_rev0/fs (+ disc.bin)
python3 -I tools/xmatch.py game_rev0/fs/EXE/MAIN0.EXE game_rev0/fs/AREA*/X0*.BIN game_rev0/fs/SYSTEM/{D0SPSUB,D0SPSUB2,D0SPSUB3,G0OVER,I0NFO,I0NFO2,I0NFO3,O0PTSUB0}.BIN --csv build/sces01331r0/xmatch.csv
python3 -I tools/jpdemo_syms.py build/sces01331r0/xmatch.csv --version sces01331r0
python3 -I tools/xmatch_fill.py build/sces01331r0/xmatch.csv build/sces01331r0/xmatch_filled.csv --version sces01331r0
python3 tools/build_report.py --version sces01331r0 --objdiff /root/.cargo/bin/objdiff-cli
python3 tools/jp_data_units.py --version sces01331r0 --write
python3 tools/jpdemo_reuse.py --version sces01331r0
python3 tools/build_report.py --version sces01331r0 --objdiff /root/.cargo/bin/objdiff-cli --no-split
python3 tools/demo_sweep.py --version sces01331r0 --report --fix
python3 tools/jp_globals.py --version sces01331r0 --write
python3 tools/build_full.py --version sces01331r0 -j 8
cmake -S port2 -B build/port2-sces01331r0 -DPORT_VERSION=rev0 && make -C build/port2-sces01331r0 -j8
PORT_STALE_FULL=warn python3 port2/wasm/build.py --version sces01331r0 --out build/wasm-rev0   # arm64 code, PC build
```

`tools/xmatch_fill.py` adds the functions xmatch leaves out (under its 20-byte floor, or with repeated masked words)
between two matched neighbours that moved by the same amount, and repairs xmatch rows that name another program's
function (a 32-byte overlay thunk paired with MAIN0's `DecDCTout`, I0NFO2's `topdown*` paired with I0NFO's
`overhead*`): a misnamed thunk sent the Sunny Room's `callAreaScroll` to the MDEC shim. It keeps
`tools/jp_globals.py`'s block at the end of a symbol file (jp_globals rewrites from its `BEGIN` line to the end).

## State (2026-12-09)

- 2026-12-10: the PC port closed a few seconds into a new game in the Village (the user's Steam log: access
  violation at frame 3267 in X000 code, from updateObjectsLayer1). Cause: gen_port's symkind.txt made every X000 name
  at an address where an area starts a function a function, and Rev 0's koma pig animation `D_8013A21C` (0x80139CB0)
  sits where X001 starts checkPuppyRumorNpcTalk: linked to the dispatch thunk, komaPigSubtype00Step read the thunk's
  code as its animation. Now only function names get that rule; data names (D_/DAT_/PTR_/jtbl_/data_, ALL_CAPS) stay
  data. It also fixed A00_AP_BOX_SPARKLE_TABLE and A00_POOL_TYPE16_ANIMS on Rev 0, and D_8013A1E4 / D_8013B244 on USA.
  The room sweep had missed it because it never ran a new game long enough: a new game with 12000 frames of play
  (Village to Dwarf Village) now runs without a fault on i386 and wasm2c, Rev 0 and USA.
- 2026-12-10, second crash (the user's PC, Steam): the first blackjack attack (circle) faulted in updateObjectsLayer1.
  Four Rev 0 functions differ from Rev 1 and are no unit of the Rev 0 symbol files (the matching link keeps them as asm
  inside the previous unit): `weapon0ObjTick` 0x80032F78 (Rev 0 inlines weapon0Init), `weapon8to9Init` 0x800351A8,
  `weapon8to9ObjTick` 0x80037060 and X00's `drawObjectModelKind19` 0x800EC888 (docs/REV0_DIFF.md section 1). The port
  had no native code for them: the layer-1 handler table kept 0x80032F78 and the port jumped into the data image
  (`drawObjectModelKind19` was even linked as data). `config/sces01331r0/port_twins.txt` now builds them for the port
  from the PAL C (same behaviour: Rev 1 calls the init the Rev 0 code inlines; the port's GetGraphType is 0). Checked:
  the old build faults at the first attack, the new one plays 15000 frames of a new game with attacks (i386 and wasm2c,
  Spanish and English); a scan of the data image finds no other handler word left at a Rev 0 function start (Rev 0
  and USA).
- Report 99.60 % of code (3666 of 3684 functions); all 26 programs link byte-identical.
- Port: every PAL Rev 1 feature runs on Rev 0 (the user: "it has to work 1:1 with v1"). Checked headless on PC,
  i386, against the PAL Rev 1 build with the same flags (frame dumps compared byte for byte):
  - the 96 rooms of tools/psxemu/rooms.py (`DOOR_ROOMS` excepted) load and play 2400 frames without a fault, 4:3 and
    `--widescreen` 16:9: every frame equal to PAL's. The one difference first seen, the stone slab of the North side
    of the Mansion (AREA04 s0, from Thief's Room 1) missing with a hole behind it, was a port bug, not Rev 0's: the
    real Rev 0 code in tools/psxemu (`rev0` profile) draws it. `updateStaticDecorModel` calls `f1()` / `f2()`
    (ObjListPush / ObjCullRegister) with the object left in $a0; gen_port's forward_short_calls reads the callee's
    address from the `#define f1 ObjListPush_1F800224 /* @80018CF0 */` header lines of the other versions, but read
    them in the comment-blanked text, so it never matched and the object was not passed (USA had the same bug). Fixed
    (the address is read in the raw text; an area's own function at an address has that area's arity, not the largest
    of all areas'). A second one, 16:9 only: in the top-down rooms a balloon that follows its speaker (the Village
    dock's "Phew, we're finally here") had its tail off the speaker, as port/fixes.txt's `port_ws_topdown_end` hook
    of drawGameplayScene was gated to `@version pal usa jp beta prepre8` (Rev 0 added). A third: in the Mansion
    dining room (AREA09 s2) the clock was drawn over the table from ~170 frames after entering: runtime/ovl.c relocates
    Rev 0's round words that point inside the overlay (the AREA04 camera table), and that took a one-entry animation
    script's end word 0x80100000 for a pointer; the backdrop's anim then ran on into the next script. Such end words
    are now kept. The 96-room sweep (16:9, a frame every 200) is then equal to PAL but for one frame, "Blue Powder
    Acquired!" in AREA09 s6, whose text is Rev 0's own (Rev 1 removed a space, docs/REV0_DIFF.md);
  - `--lang 1..8` (the language overlays: lang.c has the Rev 0 file-table offsets), the improved Spanish (`--lang 5
    --text-patch patches/es_mejorada.tombipatch.json`: title, load screen, Select menus, pause, memory card screen),
    the testing languages (`patches/pl_test`: pause and Select menus, Status words), the message box line spacing;
  - the second-screen panel (4 tabs), `--launcher-exit` (pause and title), `--title-debug`, `--debug-menu`, `--hz 60`,
    `--picture ntsc`, `--achievements`;
  - `--cut-content` (every item: AREA05 notice board, AREA06 save sign, boatman, letter, berries, bubble, event
    titles, Funga stage) and the rebuilt towns (`--civ-town 11/16/17` with `--civ-maps/--civ-wfm` built from Rev 0's
    own data/: the maps come out equal to Rev 1's).
- Text patches for Rev 0: the Rev 0 build loads `NAME_rev0.tpatch` / `NAME_rev0.tbtr` when it exists next to the
  requested `.tpatch` / `.tbtr` (or the JSON's compiled twin), so the launchers pass the same names for both revisions.
  They are `tools/tpatch_build.py data_rev0/ patches/NAME.tombipatch.json -o patches/NAME_rev0.tpatch` (pl_test and
  hy_test need `--max-literal 32768` / `65536`; es_mejorada `16384`, ru_test `65536`); the `.tbtr` from the language's pack over Rev 0's files
  (`tools/gfx_preview/lang_tbtx.py` build, then `tools/tbtx_recipe.py data_rev0 PACK.tbtx -o patches/NAME_rev0.tbtr`).
  Rebuild them when the JSON changes (`lang_tbtx.py` finds the executables' table of pause letters by its bytes: it lies elsewhere
  on Rev 0, and the Russian pause menu showed bits of other drawings there until 2027-01-02). The Steam PAL fonts draw the face-button glyphs as letters (A B X Y); `tools/wfm_charmap.json`
  maps those bitmaps to the PlayStation symbols, so `check_text_patch.py` and the patch compiler read Rev 0's texts.
- Launchers: the library tells a Rev 0 disc from a Rev 1 one of the same serial (`SCES-01330 Rev 0`), with its own
  data folder (`data-sces01330rev0`), card folder (`saves_rev0`), rebuilt-town cache (`civ_cache-sces01330rev0`) and
  binary (`tombi-pc-rev0`, Android `libtombi_rev0.so`). CI builds them from the `GAME_FILES_URL_REV0` secret.
- `tools/jpdemo_reuse.py` now pairs a version's function with the PAL function of the same name before an identical
  twin: Rev 0's `spawnSectionObjectsAlt`, `topdownA11SceneryHandler` and `topdownA17ActorInit` were built from their
  twins' files and lost the port hooks of their own (the towns crashed); 161 pairs of `config/sces01331r0/reuse.txt`
  moved to their namesakes (all programs still link byte-identical).
- Runtime code must not read Rev 1 data addresses: `ws_pigs.c` / `ws_trick.c` read `CAMERA_SCROLL` at PAL's
  0x800A4550 (the 16:9 camera of the Stormy Evil Pig room was off on Rev 0, and on USA); they use the symbol now,
  as do the `-v` log, the texture dump and the rebuilt towns (`PORT_A_GAME`, `PORT_A_PLAYER`, `PORT_A_OBJECT_POOL`).
- Debug select address: `GAME` is `0x8009C450` (Rev 1 `0x8009C960`): `--poke 1250:8009C450:AREA:2 --poke
  1250:8009C452:SECTION:2`. MAIN0 data sits 0x514 bytes below Rev 1's, I0NFO2 data 0x554 bytes (tools/topdown.py).
- Not run on a device (the arm64 code was run headless through the PC wasm2c build, `build/wasm-rev0/tombi2w`).
- Port fixes it needed: `PORT_VERSION_PAL50` (a 256-line, 50 Hz disc: widescreen column count, title band, backdrop
  rows, play-time ticks), the event-title tables of `port_title_layout` (PAL names, USA ones on USA only), and the
  overlay relocation of round pointers (`0x80130000` is a real pointer into a Rev 0 overlay).

## The original disc

The Rev 0 image this project has is Steam's, and Limited Run edited it: 279 files carry 2024 dates in the image's
directory, 228 of them with other bytes than a disc of 1998 (`tools/rev0_orig.py`):

- `AREAnn/MFNTnnn[FGIPS].WFM` (85): letters drawn over the PlayStation button glyphs of the dialogue fonts;
- `AREAnn/CLUTnn.GAM` (122) and the `SYSTEM` font pages (about 20);
- `SCES_013.30`. `EXE/MAIN1/2/3/5/6.EXE` have the date and no edit was found in them.

A player's own Rev 0 disc (SCES-01330 or SCES-01331, July 1998) has the original files. Up to v0.9.18c every
`_rev0.tpatch` and the `_rev0.tbtr` recipes checked their sources' sha1 / FNV-1a against Steam's files, so on such a disc
they were refused ("source AREA00/MFNT000F.WFM: sha1 differs ... NOT applied") and the game ran with the disc's own
text: no improved Spanish, no Polish / Armenian / Russian, no English cut lines, no Portuguese mansion fix. Since then:

- `tools/tpatch_build.py` and `tools/tbtx_recipe.py` take nothing from an edited file on Rev 0, except to rebuild that
  same file;
- `shims/tpatch.c` accepts the disc's own version of the dialogue fonts and `MAINn.EXE` above (`tp_steam_edited`, same
  size): the rebuilt file then keeps the disc's own button glyphs, which `shims/prompts.c` knows;
- `runtime/rev0_text.c` knows both versions of `MFNT040P.WFM`.

To test without such a disc, `tools/rev0_orig.py` puts the 1998 files back into Steam's image, taking them from the
SCES-01330 Rev 1 disc and undoing the letters. It is a reconstruction: no dump of the original disc was at hand to compare it with.

    bash tools/disc_fetch.sh SCES01330
    python3 -I tools/rev0_orig.py game_rev0/disc.bin game_rev0/fs game_sces01330/fs OUT.bin

Checked on 2026-12-27 against PAL Rev 1 with the same flags, frame by frame (i386): the 96 rooms (16:9, zoom out), title,
load screen, pause, Select menus, the first talk and event title, 3D Tomba, the three testing languages (arm64 code):
no difference.
