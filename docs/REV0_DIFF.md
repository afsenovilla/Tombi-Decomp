# PAL Rev 0 vs Rev 1: what changed and why

Rev 0 is the first European pressing (`MAIN0.EXE` build stamp `98/7/31 9:16`, the image Steam's "Tomba! Special
Edition" ships as `t_data_e.car`, docs/REV0.md). Rev 1 is the retail pressing the decomp and the port are built on
(stamp `98/8/26 14:10`). docs/BUILDS.md gives 1998-08-28 as the release date of the Rev 0 discs, so Rev 1 was built
two days before Rev 0 reached the shops.

Everything below was measured on 2026-12-09 by comparing the Rev 0 image (`GAME_FILES_URL_REV0`, SCES-01330) with the
Rev 1 SCES-01331 image (`GAME_FILES_URL`); both discs carry the files of all nine languages and differ only in the
boot executable. Reproduce with `tools/rev0_diff.py` (`funcs`, `diff MOD NAME`, `text`).

## Summary

| Kind of change | Where | Effect on a retail console |
|---|---|---|
| `GetGraphType()` checks added to hand-written texture-page values | 22 game functions (MAIN0, SYSTEM and area overlays) | none (only the arcade-board GPU takes the new path) |
| A different build of Sony's controller library (libpad) | 13 libpad functions in MAIN0..8 | controller driver behaviour; not identified in detail |
| Memory card list: slot number shown as 00..14 instead of 01..15 | `memCardScreenDraw` (D?SPSUB2) | the number in the save list matches the save's name |
| Dutch item pop-up box width | `printInfoMessage` in MAIN4 only | the "Met ..." pop-up box fits its shorter text |
| Text fixes | WFM text files: Portuguese, Italian, Dutch, Danish, Swedish, English | see "Text" |

There is no change to gameplay, levels, enemies or physics. Apart from the functions listed here, every Rev 1 function
is in Rev 0 with the same instructions (relocated addresses only); details under "Method".

The fixes a player could see are all in the text, the Dutch pop-up and the memory card screen. The most serious
one is in Portuguese: in Rev 0 every message of the Haunted Mansion text file from one item on is the message that
should come after it (wrong item names and wrong dialogue). That, the Italian and Dutch renames and the Danish save
prompt are the most likely reason for a second pressing. The libpad update and the `GetGraphType()` additions most
likely came along because Rev 1 was relinked with newer code and libraries.

## 1. `GetGraphType()` added to hand-written texture pages (22 functions, no retail effect)

Rev 1 calls `GetGraphType()` (libgpu) where the code writes a texture-page or blending value by hand instead of
through `GetTPage()`, and picks another constant when it returns 1 or 2. Typical Rev 1 code (src/drawNowLoading.c):

```c
if (GetGraphType() == 1 || GetGraphType() == 2) v = 0x24; else v = 0x14;   /* Rev 0: v = 0x14 */
```

Several functions also gained a dead `if (GetGraphType() != 1) GetGraphType();` (a call whose result is not used,
most likely left by a macro).

What the values mean: `GetTPage()` (src/GetTPage.c) builds the texpage word in another bit layout when
`GetGraphType()` is 1 or 2: Y base in bits 5-6 (`(y & 0x300) >> 3`), blending in bits 7-8, colour depth in bits 9-10,
instead of the usual Y in bit 4, blending in bits 5-6, depth in bits 7-8. The new constants are exactly the old ones
recoded for that layout: 0x14 -> 0x24 (page x 256, y 256), 0x20 -> 0x80 (blending mode 1), 0x26 -> 0x86 (page x 384,
blending 1), 0x2A -> 0x8A, 0x35 -> 0xA5 (page x 320, y 256, blending 1), 0x8C -> 0x20C (8-bit page at x 768). `GetGraphType()` returns the value `_version()` (src/_version.c) found at `ResetGraph()`: 0 on the
original 160-pin GPU, 3 or 4 on the later retail GPU (the one that answers "version 2"), and 1 or 2 only on a GPU
that is neither, which is the 208-pin CXD8538Q ("v1" in psx-spx's list), used only in some arcade boards
(https://psx-spx.consoledev.net/graphicsprocessingunitgpu/). So on every PlayStation and PSone, Rev 0 and Rev 1 draw
the same. In Rev 0 only Sony's libgpu calls `GetGraphType()` (10 calls, in `SetDefDrawEnv`, `GetTPage`, `DumpTPage`,
`SetDrawTPage`, `DumpDrawEnv`); Rev 1 adds 46 calls in the game's own code (MAIN0 32 calls in all, the shared part of
the area overlays 6, the area code 6, the SYSTEM overlays 12). So Rev 1 made every hand-written texture page of the
game follow libgpu's rule. Why is not known: a requirement of Sony's (the game passing on any PlayStation-compatible
hardware), or test hardware with that GPU, are guesses, not facts.

The port's `GetGraphType()` returns 0 (port2/shims/gpu.c), so the port draws Rev 1's code the way Rev 0 does.
(The note "24-bit display modes" that docs/REV0.md and the `VERSION_SCES_01331_R0` comments used to give for these
checks was wrong: it is the GPU type, not a display mode.)

| Program | Function (Rev 1 address) | What the check selects | Notes |
|---|---|---|---|
| MAIN0..8 | `drawLoadingSprites` (0x80021150) | dead call only | the "Now loading" screen |
| MAIN0..8 | `drawNowLoading` (0x800212B4) | 0x14 / 0x24 texpage | |
| MAIN0..8 | `updateGrabSnout` (0x8002E4B4) | 0x35 / 0xA5 texpage | the snout grab effect |
| MAIN0..8 | `weapon0Init` (0x80031664) | 0x20 / 0x80 blending, plus a dead call | the blackjack weapon |
| MAIN0..8 | `weapon0ObjTick` (0x80033040) | none | Rev 0 inlines `weapon0Init` here; Rev 1's bigger `weapon0Init` is called instead |
| MAIN0..8 | `weapon8to9Init` (0x80035198) | 0x20 / 0x80, plus a dead call | the grapple |
| MAIN0..8 | `weapon8to9ObjTick` (0x800370A4) | none | same inlining effect as `weapon0ObjTick` |
| MAIN0..8 | `drawMessageBox` (0x80055FAC) | dead call | |
| MAIN0..8 | `drawPauseMenu` (0x800597BC) | 0x14 / 0x24 texpage | |
| MAIN0..8 | `drawScreenFade` (0x80059D44) | 0x20 / 0x80 blending | |
| I?NFO | `overheadPlayerInit`; `overheadMapObjHandler` | dead call; 0x8C / 0x20C texpage | |
| I?NFO2 | `topdownPlayerInit`; `topdownMapObjHandler` | dead call; 0x8C / 0x20C texpage | |
| I?NFO3 | `tunnelPlayerInit` | dead call | |
| O?PTSUB0 | `titleDrawCarouselGlyph` (0x800E9F5C) | 0x26 / 0x86 | the title menu letters |
| X?00 (shared part of every area overlay) | `drawObjectModelKind19`, `playerInitMode` | 0x80 blending; dead call | |
| X?00 (AREA00) | `updateA00SporeCloud` | 0x2A / 0x8A texpage | |
| X?13 | `drawGameStats` | none: both branches call `AddDrawMode(0xE, 5)` | |
| X?14 | `drawEvilPigEffectKind20`, `drawEvilPigEffectKind21` | 0x20 / 0x80 blending | |

For most of them the Rev 0 decomp builds the function byte-identical from the Rev 1 C with `GetGraphType()` taken as 0
(`VERSION_SCES_01331_R0` branches). For all of them the instruction diff (`tools/rev0_diff.py diff`) adds only the
`GetGraphType` calls, the compare with 1 / 2 and the alternative constant; no other call or constant changes.

## 2. libpad, Sony's controller library (13 functions)

Rev 0 links the same libpad build as the USA release (the Rev 0 decomp takes these functions from the USA C,
`src/*_sces01331r0.c`); Rev 1 links another one. The functions that differ: `PadGetState`, `_padVsyncHandler`,
`_padInitSioMode`, `padCommandStep`, `_padSioRW`, `_padSioExchangeByte`, `_padRecvAtLoadInfo`, `_padGetActSize`,
`_padIfSioRW`, `padDirReadBlockCount`, `padDirSioTransfer`, `_dirFailAuto`, and `_padSendCmdByte` (a constant, -9
in Rev 0, -4 in Rev 1). Rev 1's driver keeps more state per port: for example `PadGetState` checks two more flag bytes
of the port record (+0x37, +0x38) before it reports a state. The two BIOS stubs `SysEnqIntRP` / `SysDeqIntRP` are
linked in the other order. libpad has no version string, so which Psy-Q release each one is was not identified. The
libpad is replaced by the port (docs/PORT.md, "libpad"), so the port behaves the same with either.

Likely reason: the libraries were updated when Rev 1 was relinked; the newer libpad probably fixes controller
handling (DualShock / analog mode, multitap). No bug of Rev 0's controller handling is known to me.

## 3. Memory card list number (`memCardScreenDraw`, D?SPSUB2)

```c
memCardDrawNumber2(f->icon + 1, x + 0xA, y + 6, 1);   /* Rev 0, like the USA release */
memCardDrawNumber2(f->icon,     x + 0xA, y + 6, 1);   /* Rev 1 */
```

The save list numbered the saves 01..15 in Rev 0. The save's own name, the one the console's memory card manager
shows, uses the slot number without +1 (`TOMBA-%02d` and the title digits, `memCardFillSaveData`, 00..14; docs/SAVE_FORMAT.md),
so Rev 1 shows the same number in both places. Most likely a Sony Europe QA report about the mismatch.

## 4. Dutch item pop-up (`printInfoMessage`, MAIN4 only)

`printInfoMessage` adds a per-language width to the pop-up box of each message kind (`port_lang_box_pad`,
port2/runtime/lang.c). Rev 0's Dutch `MAIN4.EXE` linked the Spanish build of this function (its masked code equals
MAIN5's, 24 bytes shorter, kinds 1 and 4 share one case with 0x58). Rev 1's MAIN4 has its own: kind 4 is 0x30. Kind 4
is the pop-up of some items used from the item screen (`subScreenItemListStep`), which starts with message 1 of the
area file. In Rev 1 that Dutch message became shorter, "Gebruikt " (BOX 88) -> "Met " (BOX 48): 40 pixels narrower,
and 0x58 - 0x30 is also 40. The code and the text were changed together, so this is a Dutch layout fix.

## 5. Text (WFM files)

French, German, Spanish: no text change. The other languages:

- **Portuguese, Haunted Mansion (`MFNT040P.WFM`, read in AREA04 and AREA12): the serious bug.** In Rev 0 message 41
  is "Saco Laranja do Porco", then a stray translator note `#MSG# item it039`, then "Saco Amarelo do Porco", all in one
  message: the note line made the text tool join two messages. The file has 257 messages instead of 258, and every
  message from 42 on is the one meant for the next number: the item names (from the Yellow Evil Pig Bag on) and the
  lines of the mansion's characters are off by one. Rev 1 rebuilt the file. Only SCES-01331 offers Portuguese.
  The port's Rev 0 build fixes it when the game starts (`port2/runtime/rev0_text.c`, 2026-12-10): the file is rebuilt
  from its own words (message 41 split in two without the note, message 154 given the Million Year Old Bell's name,
  which Rev 0 had as "Comer do Peixe") and checked against the expected sha1; its 258 texts then read as Rev 1's.
- Portuguese, other areas: "Foram esmagados todos os / Frutos da Morte!" -> "Todos esmagados!" (AREA09), "Sino De 1
  Milhão d'Anos" -> "dAnos" (AREA02/19).
- **Italian:** names made consistent and shorter: 1,000 Year Old Key "Chiave millenaria" -> "Chiave millenne",
  1,000 Year Old Bell "Campana millenaria" -> "Campana millenne", Million Year Old Key "Chiave da / di un milione di
  anni" (two spellings) -> "Chiave millenaria", "Dente di Tartalligatore" -> "Dente di Tartadrillo"; the dialogues that
  name these items follow (11 messages).
- **Dutch:** the item verb "Gebruikt" -> "Met" (section 4); "1.000 jaar oude sleutel" -> "1000 jaar sleutel"; seven
  event names of the event list (`CFNT999H.WFM`) shortened, two of them so that they no longer end in "...":
  "Kannietstoppen..." -> "Huilenstoptniet", "Deketting..." -> "Kett.zeemrmn", "Eengrotesleutel?" ->
  "Schild.gr.sleut.?" and others.
- **Danish:** the save prompt of every save point, "Gem DATA?", gets 3 more spaces and its box is widened from
  104-120 to 128 pixels where it was narrower (32 messages): the box was too narrow for the "Ja / Nej" line.
- **Swedish:** one event name, "Djungelgrispåsen" -> "Djungel-grispåsen".
- **English:** "Blue Powder " loses a trailing space and its box shrinks from 112 to 104 (4 copies).

## 6. Other files

- 999 of the 2287 files differ from the SCES-01331 Rev 1 image (measured with the boot executable paired by name),
  almost all for reasons above or as a side effect: the code overlays (the overlay region
  starts 0x500 bytes later in Rev 1, `0x800E8028` instead of `0x800E7B28`, because MAIN0 grew, so every pointer moves),
  the WFM files, the load lists `SYS/LD?AR??.BIN` / `LD?SYS.BIN` (a few bytes each: positions of the files that moved).
- Not Rev 0 vs Rev 1: 122 `CLUT*.GAM`, 20 `SYSTEM/A?0?0?.000` palettes and the redrawn button glyphs of the French,
  German, Spanish, Italian, Dutch and Portuguese WFM fonts are the Steam re-release's edits (docs/STEAM.md, the same
  kinds of change as on Steam's USA image). Without a retail Rev 0 disc they cannot be fully separated from Rev 0;
  `tools/rev0_diff.py text` leaves the glyph-only changes out.
- The missing slab in the Haunted Mansion entrance (AREA04 section 0) seen when the port first ran Rev 0 was a port bug
  (a `gen_port` call forwarding error, also on USA), fixed; Rev 0 and Rev 1 have the same room data.

## Method

`tools/rev0_diff.py funcs` takes every Rev 1 function with a size in `config/symbol_addrs_*.txt` (MAIN0 and the
SYSTEM and area overlays), masks the relocated fields (xmatch's mask) and looks for it in each Rev 0 program near the
address the previous match predicts; MAIN1..8 and the language overlays (X1nn..X8nn, D1SPSUB.. etc.) are compared the
same way, and a function that also differs between Rev 1 MAIN0 and Rev 1 MAINn (a language difference) is left out.
Every function was found except the ones listed above. Two further checks on the matched functions of MAIN0 and the
language-0 overlays: every `jal` goes to the same function in both, and every constant loaded with `addiu/ori $r,
$zero` is equal; the only differences were `_padSendCmdByte` and the `SysEnqIntRP` / `SysDeqIntRP` order. Not compared:
initialised data tables of MAIN0 and the overlays beyond what the decomp's byte-identical Rev 0 build implies, and the
boot executables (`SCES_013.30` / `SCES_013.31` belong to different discs).
