# Third-party notices

## psx_tomba — https://github.com/hansbonini/psx_tomba
Decompilation of the NTSC-U release of the same game (*Tomba!*, `SCUS_942.36`), MIT licensed (per its README).
Used here:
- `include/tomba/` — headers (`common.h`, `game.h`, macros) copied unmodified (refreshed from psx_tomba commit #21,
  "Add function matches, PsyQ matches, apply enums and rename functions"), plus its library-internal headers
  `libsnd_i.h` and `libspu_internal.h` (from `src/scus_942.36/psyq/libsnd/` and `libspu/`). Its PSY-Q SDK headers
  (`include/tomba/psyq/`, Sony copyright) are NOT stored here; `tools/setup_native.sh` fetches them locally.
- `include/tomba26/` — its headers at commit d848c00 (2026-11-08), without `psyq/`; one change: `include_asm.h` also
  skips its trailing `.include "include/macro.inc"` under `SKIP_ASM`. `include/padlocal_scus94236.h` — its
  `src/psyq/libpad/padlocal.h` (USA libpad 4.2 layout) with typedefs added.
- `src/*.c` files whose header says `Portado de psx_tomba` — functions ported from its C sources and
  re-verified byte-for-byte against the PAL executable.
  The `src/**/*_scus94236.c` files with that header were verified against the USA executable.
- `notes/names_main0.csv` entries whose comment mentions `psx_tomba` — function names, mapped onto the PAL
  executable either by matching compiled bytes or by address alignment.
- `config/slps01144/symbol_addrs_slps01144.txt` lines marked `psx_tomba name` — Japanese-build function names and
  addresses taken from its `symbols/slps_011.44/` (2026-11-05; see notes/psx_tomba_jp_names.md).

## Other PSY-Q library decompilations (ports in `src/`, header line `Ported from <project> ...`)
The functions below are copies of Sony's PSY-Q library objects as the PAL executable links them, re-verified
byte-for-byte here (`tools/ncheck.py`). Like the psx_tomba ports they are decompilations of Sony Computer
Entertainment's library code; the MIT grants below cover their authors' work in them, not Sony's code. Each file's
third header line names its project, the source file it comes from and the copyright line; the C was adapted to
our headers, PAL addresses and names (the `port:` comments mark every change to the body). The names in
`notes/names_main0.csv` whose comment names one of these projects were confirmed by those bytes.

### sotn-decomp — https://github.com/Xeeynamo/sotn-decomp
The repository as a whole is AGPL-3.0; the files of its PSY-Q library decompilation, `src/main/psxsdk/`, each carry
the line `SPDX-License-Identifier: MIT`, and only those files are used here (the same reading psyz and
eternal-silver-sssc-decomp apply). sotn-decomp gives no copyright line of its own for them; psyz's `decomp/LICENSE`
names the same contributors.
- Used: `cb_read`, `memmove`, `sprintf`, `ratan2`, `rcos`, `rsin`, `setIntr` (prototype form), `startIntrDMA`, `_card_clear`,
  `_spu_setInTransfer`, `vmNoiseOn` (with its static helpers), `_SsVmPitchBend`, `_SsVmSeKeyOn`, `_SsVmSeKeyOff`,
  `_SsVmGetSeqVol`/`LVol`/`RVol` (their `SpuVm*` names mapped to libsnd's `_SsVm*`).
- MIT License. Copyright (c) github.com/xeeynamo/sotn-decomp contributors.
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
  documentation files (the "Software"), to deal in the Software without restriction, including without limitation
  the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
  to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
  copyright notice and this permission notice shall be included in all copies or substantial portions of the
  Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT
  LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT
  SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
  OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
  DEALINGS IN THE SOFTWARE.

### eternal-silver-sssc-decomp — https://github.com/bashalarmistdecomp/eternal-silver-sssc-decomp
Matching decompilation of *Lunar: Silver Star Story Complete* (SLUS_006.28), MIT licensed (`LICENSE`, (c) 2026
Bash Alarmist); its `NOTICE.md` states that the C under `decomp/<serial>/src/` derives from the game's program and
Sony's PSY-Q 4.5 libraries and that the licence grants nothing in them. Its own files credit sotn-decomp, psyz and
psy-q-decomp for parts they match (their notices are in its `LICENSES/`).
- Used: `_SsSetNrpnVabAttr0` .. `_SsSetNrpnVabAttr16`, `_SsSndPlay`, `_SsVmDamperOn`, `SsStart`, `_spu_init`,
  `_spu_FsetPCR`, `trapIntr`, `setIntr`, `startIntrVSync`, `init_ring_status`, `memcpy`, `bcopy`, `strcpy`,
  `strncpy`, `strlen`; as a non-matching algorithm reference only (`src/wip/`): `_SsVmSetVol`, `_SsContDataEntry`. The `IntrEnv`/`IntrCallbacks` and `SsAdsr` typedefs in those files are its.
- MIT License. Copyright (c) 2026 Bash Alarmist.
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
  documentation files (the "Software"), to deal in the Software without restriction, including without limitation
  the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
  to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
  copyright notice and this permission notice shall be included in all copies or substantial portions of the
  Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT
  LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT
  SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
  OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
  DEALINGS IN THE SOFTWARE.

### dcb_decomp — https://github.com/ReGame-Labs/dcb_decomp
Matching decompilation of *Digimon Digital Card Battle* (SLUS_013.28), MIT licensed (`LICENSE`, (c) 2026 ReGame
Labs); its `src/main/psyq/` holds the PSY-Q 4.7 library objects the game links, decompiled one file per object.
- Used: `csqrt` (with its two static helpers), `memchr`, `printf`, `rand`, `memset`, `bzero`, `strcat`, `toupper`,
  `_SsVmSelectToneAndVag`.
- MIT License. Copyright (c) 2026 ReGame Labs.
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
  documentation files (the "Software"), to deal in the Software without restriction, including without limitation
  the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
  to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
  copyright notice and this permission notice shall be included in all copies or substantial portions of the
  Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT
  LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT
  SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
  OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
  DEALINGS IN THE SOFTWARE.

### psy-q-decomp — https://github.com/sozud/psy-q-decomp
MIT licensed matching decompilation of the PSY-Q 3.5 libraries; its `src/etc/intr.c` and `src/spu/` were compared
with ours during the port (the same bytes as the files above); no file of it is used on its own.

## TombaEdit — https://github.com/SiergiejW/TombaEdit
MIT licensed (Python/PyQt6 asset viewer for Tomba!/Tombi!). Used here as a reference, not vendored:
- `docs/FORMATS.md` — summary of the WMD, SPR, WPP, GRPX, CLM, WHM, WFM, WSS, APD and archive layouts, taken from its `docs/formats.md` and `docs/collision.md`.
- `tools/objinit.py` — the idea of resolving an object's texture page offset, CLUT and SPR bank by running its init code on an object
  filled from the placement record, and the PAL routine addresses it stubs (from `formats/level/runtime.py`, `game/builds.py`); the code is ours.

## Font Awesome Free — https://fontawesome.com
`tools/port_launcher.py` `STEAM_SYMBOL`: the path of the "steam-symbol" icon of Font Awesome Free 6.7.2 (Copyright
2024 Fonticons, Inc.), icons licensed under CC BY 4.0 (https://fontawesome.com/license/free), drawn unmodified on the
launcher's "Import from Steam" tile. Steam and the Steam logo are trademarks and/or registered trademarks of Valve
Corporation in the U.S. and/or other countries; the symbol is used only to name Steam as the source of the files.
This project is not affiliated with or endorsed by Valve.

## Luckiest Guy — https://fonts.google.com/specimen/Luckiest+Guy
`port2/third_party/fonts/luckiest_guy.inc`: the font file LuckiestGuy-Regular.ttf 1.001 (Copyright 2010 Brian J.
Bonislawsky DBA Astigmatic (AOETI)) from Google Fonts (https://github.com/google/fonts, `apache/luckiestguy`), as a C
array made by `tools/embed_font.py`, unmodified, under the Apache License 2.0 (`port2/third_party/fonts/LICENSE.txt`).
The port draws the movie subtitles with it (`port2/runtime/movie_subs.c`); it is the font of Limited Run's Tomba!
Special Edition subtitles. The same file, unmodified, is `tools/save_editor_assets/fonts/LuckiestGuy-Regular.ttf` (its
licence beside it): the launchers' titles, tabs and Play button.

## Nunito — https://fonts.google.com/specimen/Nunito
`tools/save_editor_assets/fonts/Nunito-*.ttf`: Nunito (Copyright 2014 The Nunito Project Authors,
https://github.com/googlefonts/nunito) from Google Fonts, instanced at its weights with fontTools, under the SIL Open Font
License 1.1 (`tools/save_editor_assets/fonts/OFL-Nunito.txt`). The launchers' and the save editor's text.

## Comic Neue — https://github.com/crozynski/comicneue
`port2/third_party/fonts/comic_neue_bold.inc`: the font file ComicNeue-Bold.ttf 2.003 (Copyright 2014 The Comic Neue
Project Authors) from Google Fonts (https://github.com/google/fonts, `ofl/comicneue`), as a C array made by
`tools/embed_font.py`, unmodified, under the SIL Open Font License 1.1 (`port2/third_party/fonts/OFL_ComicNeue.txt`).
The port draws its own end credits card with it (`port2/runtime/movie_subs.c`).

## Noto Sans Armenian — https://github.com/notofonts/armenian
`port2/third_party/fonts/noto_armenian_black.inc`: NotoSansArmenian[wdth,wght].ttf (Copyright 2022 The Noto Project
Authors) from Google Fonts (https://github.com/google/fonts, `ofl/notosansarmenian`), instanced at weight 900 (Black),
width 100 and cut to Basic Latin + Armenian with fontTools, as a C array made by `tools/embed_font.py`, under the SIL
Open Font License 1.1 (`port2/third_party/fonts/OFL_NotoSansArmenian.txt`). The port draws the Armenian movie subtitles
with it (`port2/runtime/movie_subs.c`), as Luckiest Guy has no Armenian letters.

## Russian translation of Tomba! — ExclusivE, 2011
`patches/ru_test.*` (texts) and `patches/lang/ru_font.json` (the lettering of its dialogues) come from the Russian fan
translation of Tomba! (PlayStation, SCUS-94236) by ExclusivE, 2011, with some names and menu texts shortened or reworded
to fit the port. The logo that `tools/gfx_preview/logo_ru.py` draws follows theirs. Their credits: programming, Сергей
«bsv798» Бизин; translation, Тимур «SonyLover» Фасхутдинов; editing, Леонид «DarkSquall» Алексеев; graphics, Владимир
«Dangaard» Лымарев and Станислав «JumpErr» Козлов; testing, Леонид «DarkSquall» Алексеев and Никита «nikita600»
Ксенафонтов. Adapted for Tomba! Special Edition on Steam by PixelFinch, whose files were the source here. The menus'
letters (`tools/cyrillic.py`) are this project's own.

## stb_truetype — https://github.com/nothings/stb
`port2/third_party/stb/stb_truetype.h` v1.28 (Sean Barrett), public domain / MIT (the licence is at the end of the file),
unmodified: rasterises the subtitle and end credits fonts.

## libtheora and libogg — https://github.com/xiph/theora, https://github.com/xiph/ogg
`port2/third_party/theora` (the decoder's and encoder's sources and headers of libtheora, git 28fd5ec, Copyright (C) 2002-2009
Xiph.org Foundation) and `port2/third_party/ogg` (framing and bitwise of libogg, git 06a5e02, Copyright (c) 2002
Xiph.org Foundation), unmodified apart from `ogg/config_types.h` (written for stdint.h), under their BSD-3 licences
(`COPYING` in each folder). They decode Limited Run's HD movies (`--lrg-videos`, `port2/runtime/lrg_video.c`) and encode the Steam patcher's
fixed copy of one (`--fix-lrg-video`).

## Mods, randomizer, Check Tracker and Archipelago client: Fuzzyness — https://github.com/FuzzynessUK
`port2/ap/`, `port2/runtime/fuzzy_*`, `port2/runtime/fast_tomba.c`, `tools/tomba_rando*.py` and their hooks in
`port/fixes.txt` come from Fuzzyness's work for this port and for TombaRecomp (https://github.com/FuzzynessUK/TombaRecomp).

## Tomba! Randomizer: T4g1 — https://github.com/T4g1/ArchipelagoTomba
The randomizer's item, location and event tables and its logic (`port2/ap/src/*.inc`, `tools/tomba_rando_data.py`) and the
client's behaviour derive, heavily modified, from T4g1's original Archipelago world for Tomba! (BizHawk), with
contributions from bosshunter and testing by
TombaDT, El rey mono, Tristan Un-Chained and many others. Its licence:

```
MIT License

Copyright (c) 2017 LLCoolDave
Copyright (c) 2025 Berserker66
Copyright (c) 2022 CaitSith2
Copyright (c) 2021 LegendaryLinux

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Subdirectories of this repository may contain their own LICENSE file. Files within
subdirectories containing their own LICENSE file are exempt from the above license
and are subject to the license contained within the LICENSE file in their containing
directory.
```

## APCpp — https://github.com/N00byKing/APCpp
LGPL-2.1. Not stored in the repo: `port2/ap/build.sh` downloads commit 26545e3 and builds it, with
`port2/ap/ixwebsocket.patch`, as a separate shared library (`libAPCpp.dll` / `libAPCpp.so`) that ships next to the game
and can be replaced; its licence text travels as `APCpp-LICENSE.txt`. It contains IXWebSocket (BSD-3-Clause, Machine Zone),
JsonCpp (MIT / public domain, Baptiste Lepilleur and The JsonCpp Authors), zlib (zlib licence) and Mbed TLS (Apache-2.0
or GPL-2.0-or-later, the Mbed TLS Contributors).

## Archipelago logo — https://github.com/ArchipelagoMW/Archipelago
`port2/runtime/tomba_ap_icon.inc` is a 24x24 rendition of the Archipelago logo, Copyright (c) 2022 by Krista Corkos and
Christopher Wilson, under the Creative Commons Attribution-NonCommercial 4.0 International licence. It marks the pickups
that hold another player's item.

## Toolchain (not redistributed, downloaded by the setup scripts)
- decompals/old-gcc (`gcc-2.7.2-psx`), mkst/maspsx, GNU binutils.

## mkpsxiso / dumpsxiso — https://github.com/Lameguy64/mkpsxiso
GPL-2.0. Not stored in the repo: `.github/workflows/text-exe.yml` downloads the v2.30 Windows release and bundles
`mkpsxiso.exe` and `dumpsxiso.exe`, unmodified, inside `tombi-text.exe` (release asset) (used by its "Generar ISO"). Source and license at the link above.

## SDL2 — https://github.com/libsdl-org/SDL
zlib licence. Not stored in the repo: `.github/workflows/port2-exe.yml` downloads the `SDL2-devel-2.30.x-mingw` release
and links `port2/runtime/sdl.c` (tombi2.exe) against it; `SDL2.dll`, unmodified, is bundled inside `tombi-port.exe` (release asset)
(the native port's launcher, docs/PORT.md) next to our `tombi.exe` / `tombi-view.exe`. Its licence text travels with
the artifact as `SDL2-LICENSE.txt`. No game data is bundled: the player supplies their own disc image.

## LZMA SDK — https://www.7-zip.org/sdk.html
Public domain (Igor Pavlov). The C sources of the 7z container reader and its decoders (7-Zip 26.02's `C/` folder) are
in `port2/third_party/lzma-7z/` (`VENDORED.txt`) and built into the Android app's `libtombidisc.so`, which reads the
disc image inside a `.7z` the player adds (`port2/android/un7z.c`). The PC launcher reads `.7z` with Python's own
`lzma` module (`tools/disc_archive.py`).
