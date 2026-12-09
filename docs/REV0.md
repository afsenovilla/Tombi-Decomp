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

- Report 99.60 % of code (3666 of 3684 functions); all 26 programs link byte-identical.
- Port (i386, headless): boots, title, debug area select; the 96 rooms of tools/psxemu/rooms.py (`DOOR_ROOMS`
  excepted) load and play 2400 frames without a fault; the pictures match PAL Rev 1 apart from the message box line
  spacing (Rev 0 keeps the retail 13 px, the PAL port adds 2).
- Debug select address: `GAME` is `0x8009C450` (Rev 1 `0x8009C960`): `--poke 1250:8009C450:AREA:2 --poke
  1250:8009C452:SECTION:2`.
- Off on Rev 0 for now, like on USA: the language overlays (`--lang`), the text patches (the improved Spanish), the
  PAL->NTSC picture, cut content. The Steam image's languages other than English need `--lang`, which reads Rev 1
  addresses.
- Port fixes it needed: `PORT_VERSION_PAL50` (a 256-line, 50 Hz disc: widescreen column count, title band, backdrop
  rows, play-time ticks), the event-title tables of `port_title_layout` (PAL names, USA ones on USA only), and the
  overlay relocation of round pointers (`0x80130000` is a real pointer into a Rev 0 overlay).
