<p align="center"><img src="docs/logo.png" alt="Tombi!" width="250">&nbsp;<img src="docs/logo_us.png" alt="Tomba!" width="250">&nbsp;<img src="docs/logo_jp.png" alt="Ore! Tomba" width="250"></p>

# Tombi! (Tomba!) decomp + native PC port

[![Report](https://github.com/afsenovilla/Tombi-Decomp/actions/workflows/report.yml/badge.svg)](https://github.com/afsenovilla/Tombi-Decomp/actions/workflows/report.yml)
[![Platform](https://img.shields.io/badge/platform-PlayStation-003791)](#for-contributors)
[![Compiler](https://img.shields.io/badge/compiler-GCC%20%2B%20maspsx-orange)](#for-contributors)
[![License](https://img.shields.io/github/license/afsenovilla/Tombi-Decomp)](LICENSE)

A **matching decompilation** and **native port** of *Tombi!* (*Tomba!* in North America, *Ore! Tomba* in Japan) for
the original PlayStation.

- **Decompilation:** the game's code rewritten as C that compiles, with the original compiler, into the same machine
  code as the disc. One source tree builds every release: PAL, USA, Japan and the demos.
- **Native port:** the same C built as a Windows, Linux, Android and Nintendo 3DS program (`port2/`; Nintendo Switch, experimental), with OpenGL or software
  rendering, controllers, the original music, voices and movies, saves, all nine PAL languages and a launcher with
  mods. You supply your own disc image.

> 🏆 **Milestone (2026-11-09): the three retail releases are fully matched.** Every function of PAL *Tombi!*
> (SCES-01331), USA *Tomba!* (SCUS-94236) and Japanese *Ore! Tomba* (SLPS-01144) compiles back to exactly the bytes
> of the disc: engine, all 20 area overlays, the SYSTEM overlays (menus, sub-screens, memory card, info screens) and
> Sony's Psy-Q library code. PAL 1,530,244 / 1,530,244 B of game code, USA 3,681 / 3,681 functions, Japan 3,528 /
> 3,528 functions. What is left is in the demos and prototypes ([docs/REMAINING.md](docs/REMAINING.md)).

> This repository contains no game data, executables, disc images or Sony SDK files.
> You need your own legally obtained copy of the game.

## Play the port

**Website: [afsenovilla.github.io/Tombi-Decomp](https://afsenovilla.github.io/Tombi-Decomp/)** ([en español](https://afsenovilla.github.io/Tombi-Decomp/es/)): downloads, a step-by-step
guide, every feature with where to find it, controls and the FAQ.

| System | Download from the [latest release](https://github.com/afsenovilla/Tombi-Decomp/releases/latest) | Notes |
|---|---|---|
| Windows | `tombi-port-<ver>-windows-x64.exe` | one file, no installer |
| Linux | `tombi-port-<ver>-linux-x64.tar.gz` | the game is a 32-bit program: `libc6:i386 libsdl2-2.0-0:i386` ([details](https://afsenovilla.github.io/Tombi-Decomp/getting-started.html)) |
| Android | `tombi-port-<ver>-android.apk` | Android 6.0 or newer, arm64 and 32-bit ARM in one APK |
| Nintendo 3DS | `tombi-port-<ver>-3ds.zip` (the `.cia` and the `.3dsx`) | New 3DS recommended; see below |
| Nintendo Switch (**experimental**) | `tombi-port-<ver>-switch-experimental.zip` | homebrew (Atmosphere); not tried on a real console yet; instructions in its `README.txt` |
| Steam (*Tomba! Special Edition*) | `tombi-port-<ver>-steam-patcher.zip` | Windows; plays the Steam game in the port, see below |

Open the launcher and add your own disc image: Tombi! PAL Rev 1 (`SCES-01331` or `SCES-01330`; both hold all nine
languages: EN FR DE IT NL ES PT SV DA), Tomba! USA (`SCUS-94236`) or Ore! Tomba Japan
(`SLPS-01144`). It is recognised by its boot program and
extracted once. Reference for every option and command-line switch: [docs/PORT.md](docs/PORT.md).

**What the port adds**

- **Widescreen** (16:9, 21:9, 32:9, auto), with the rooms widened and reviewed one by one.
- **High frame rates** (up to 144 fps or unlimited), 50 Hz PAL or 60 Hz speed, 2x-8x internal resolution with OpenGL (6x for 1440p, 8x for 4K).
- **Nine languages** from either PAL disc, Polish, Armenian and Russian in testing, an **improved Spanish translation**, and your own translation loaded from
  a file made with the translation editor.
- **Second-screen touch panel** (status, events, map, items) on dual-screen Android handhelds and the Nintendo 3DS.
- **Saves**: import memory cards from emulators; one `tombi_mc0.mcd` moves between PC, Android and 3DS; a save editor.
- **Mods and cut content**: cheats, the debug area select, restored lines, signs and event titles, three rebuilt towns.
- **Randomizer** (PC, Tomba! USA): solo seeds, an Archipelago client and a check tracker, by Fuzzyness, with a
  heavily modified version of T4g1's original Archipelago world.
- **Tools** (run from this repository, `tools/`): translation editor, graphics editor, assets extractor.

### Steam: Tomba! Special Edition

> 🎮 **Milestone (2026-12-10): the Steam release plays in the native port.** If you own Limited Run Games' *Tomba!
> Special Edition* on Steam, the **Tomba! Special Edition Patcher** makes it run in this port, started from Steam as
> usual, with the Steam achievements.

- **Steam's Play button still opens Limited Run's menu.** When you start the game from it, the native port runs in
  place of Limited Run's emulator, full screen, on the game's own disc images from the Steam folder (the American one
  for English, the European one for the other languages).
- **Options in the patcher:** widescreen (your screen's shape), internal resolution (up to 8x), the improved Spanish
  translation, the game's graphics with words redrawn in each European language, and the button icons in the texts.
  The widescreen pictures of the rooms are prepared once on your PC, with a progress bar, right after patching.
- **More languages:** Limited Run's language menu gains English (Europe), Dutch, Swedish and Danish, the four of the
  European disc's nine languages that Limited Run's menu leaves out, and the Russian fan translation (in blue, with
  arrows when the list scrolls).
- **Achievements** unlock in Steam as you play in the port.
- **Nothing of the game is changed:** the patcher adds `version.dll` and a `TombiPort` folder next to `Tomba.exe`;
  Tomba.exe and the disc images stay as they are, and "Restore the original" takes it all away. Hold Shift while the
  game starts to play in Limited Run's emulator instead; the Japanese game always plays there.
- Limited Run's saves and save states stay Limited Run's; the port keeps its own memory card next to them, in `Saved Games\Limited Run Games\Tomba\TombiPort`, so Steam Cloud keeps it too.

Questions and bug reports: the Steam Community guide ([English](https://steamcommunity.com/sharedfiles/filedetails/?id=3853886523), [Spanish](https://steamcommunity.com/sharedfiles/filedetails/?id=3853896811)); paste the text of `TombiPort\tombi-port.log` and `TombiPort\steam_hook.log` (rewritten at every start) with what happened.

How it works: [docs/STEAM.md](docs/STEAM.md) section 7.

### Nintendo 3DS

The port runs natively on the 3DS family as homebrew (New 3DS / New 2DS XL recommended; the Old 3DS / 2DS runs it
too, with a few things turned down).

**Install**
- **FBI**: copy the `.cia` of `tombi-port-<ver>-3ds.zip` to the SD card and install it; the title then sits on the
  HOME Menu.
- **Homebrew Launcher**: copy the `.3dsx` of `tombi-port-<ver>-3ds.zip` to `sdmc:/3ds/`.
- Then copy your own disc image (Tombi! PAL, `SCES-01331` / `SCES-01330`; `.bin`+`.cue`, `.iso` or `.chd`) to
  `sdmc:/3ds/tombi/`. The port takes the image it finds there (or lets you pick one from the SD card when there is
  none) and remembers it; hold SELECT at boot to pick another.

**What is special on the 3DS**
- **Stereoscopic 3D** (experimental): the game's own picture for one eye, the same scene drawn again for the other
  with each polygon at its depth (taken from the PlayStation's geometry unit), so the world goes into the screen and
  things in front of the camera come out of it. The 3D slider sets the depth; flat screens (menus, maps) stay flat.
- **Two screens**: the top screen is the game with nothing over it; the bottom screen is a touch panel drawn with
  the game's own graphics (vitality, AP and lives, the event list, the items to look at and use), the
  same panel as on dual-screen Android handhelds.
- **Widescreen 5:3**: the whole 400-pixel top screen, with the same widescreen work as the PC (side strips of
  pre-rendered rooms, widened scenery and culls, the top-down maps filled to the edge).
- **The start screen** (the first time, or with L held at boot): language, movies, speed (60 Hz / the PAL 50 Hz) and
  picture (4:3, wide, 3D), drawn like the game's own OPTIONS screen with its graphics, music and cursor sound, all
  read from your disc at run time. The improved Spanish translation is built in and prepared on the SD card once.
- **Saves**: the game's memory card is `sdmc:/3ds/tombi/tombi_mc0.mcd`, the same file as on PC and Android, so a
  save moves between them by copying it; it stays on the SD card when the title is uninstalled.
- **New vs Old 3DS**: on a New 3DS everything is on (its faster clock and L2 cache, 44.1 kHz sound with reverb). An Old 3DS
  mixes the sound at 22 kHz without reverb on its second core and draws fewer frames when it falls behind, so the game keeps its speed.

## Progress

| Release | Progress (decomp.dev: code, data, functions) | Notes |
|---|---|---|
| Europe, language set 2 EN ES PT SV DA (`SCES_013.31`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=SCES_013.31&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.31) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=SCES_013.31&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.31) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=SCES_013.31&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.31) | reference version, **100 %** |
| Europe, language set 1 EN FR DE IT NL (`SCES_013.30`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=SCES_013.30&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.30) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=SCES_013.30&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.30) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=SCES_013.30&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCES_013.30) | own report built from its own disc (every game file byte-identical to `SCES_013.31`, only the boot menu differs), **100 %**; the port plays all nine languages from either disc |
| USA, *Tomba!* (`SCUS_942.36`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=SCUS_942.36&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCUS_942.36) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=SCUS_942.36&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCUS_942.36) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=SCUS_942.36&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/SCUS_942.36) | **100 %**, [docs/USA.md](docs/USA.md) |
| Japan, *Ore! Tomba* (`SLPS_011.44`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=SLPS_011.44&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPS_011.44) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=SLPS_011.44&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPS_011.44) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=SLPS_011.44&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPS_011.44) | **100 %**, [docs/JP.md](docs/JP.md) |
| Japan demo, taikenban (`SLPM_801.65`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=SLPM_801.65&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPM_801.65) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=SLPM_801.65&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPM_801.65) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=SLPM_801.65&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/SLPM_801.65) | shared C + automatic sweep, [docs/JPDEMO.md](docs/JPDEMO.md) |
| Beta 1998-02-03 (`BETA_980203`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=BETA_980203&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/BETA_980203) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=BETA_980203&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/BETA_980203) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=BETA_980203&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/BETA_980203) | shared C reuse, [docs/BETA_980203.md](docs/BETA_980203.md) |
| PrePre 8 demo (`PCPX_960.84`) | [![Code](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=code&version=PCPX_960.84&label=Code)](https://decomp.dev/afsenovilla/Tombi-Decomp/PCPX_960.84) [![Data](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=data&version=PCPX_960.84&label=Data)](https://decomp.dev/afsenovilla/Tombi-Decomp/PCPX_960.84) [![Functions](https://decomp.dev/afsenovilla/Tombi-Decomp.svg?mode=shield&measure=functions&version=PCPX_960.84&label=Functions)](https://decomp.dev/afsenovilla/Tombi-Decomp/PCPX_960.84) | symbol pairing, [docs/PREPRE8.md](docs/PREPRE8.md) |

Each release is counted on its own; one function is "done" when it compiles to exactly the bytes of that disc.

Per-part tables for every version, how the versions share one source tree, the build, the checkers, the target files
and the tools: **[docs/DECOMP.md](docs/DECOMP.md)**. What is left (demos and prototypes):
[docs/REMAINING.md](docs/REMAINING.md).

## For contributors

Start with [AGENTS.md](AGENTS.md) (how to check and install a function, compiler tricks) and [CLAUDE.md](CLAUDE.md)
(project rules); the decompilation guide is [docs/DECOMP.md](docs/DECOMP.md), the port's reference
[docs/PORT.md](docs/PORT.md). The website's sources are `site/` and `tools/site_build.py`.

## Unused content

[docs/unused/index.html](docs/unused/index.html) is a browsable index of everything the discs hold and the game never uses: sprites with their
palettes, items, events, rooms, text, sound and code. Download the repository and open it in a browser. It ships no game graphics:
`python3 tools/unused_gfx.py` draws them from your own disc.

## Related projects

- [psx_tomba](https://github.com/hansbonini/psx_tomba) — decompilation of the NTSC-U release
  (`SCUS_942.36`) with a full splat/objdiff build. Its headers, names and some functions are reused here
  and re-verified against the PAL executable; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

Source code and documentation are released under the [MIT License](LICENSE). The licence covers the source code and documentation of this repository only; it grants no rights to the game Tombi!/Tomba!, its data, or the Sony PSY-Q SDK. Third-party material is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
Third-party material is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Legal

This project contains only original source code written to reproduce the behaviour of the game, plus
documentation. *Tombi!* is © Whoopee Camp / Sony Computer Entertainment. No copyrighted game data or
SDK files are distributed.
