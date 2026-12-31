#!/bin/bash
# Runs the hook (port2/steam/lrg_hook.c, version.dll) in a made-up game folder with a stand-in Tomba.exe, port and
# steam_api64.dll (port2/steam/test/), and checks: version.dll calls still reach the system's version.dll; the Spanish
# start state starts the Rev 0 port on t_data_e.car with the ini's options (full screen, 4x, 16:9, improved Spanish,
# no redraws when off) while Limited Run's window is hidden; the ids the port writes reach "Steam" with Limited Run's
# names (one already unlocked not set again, the port's platinum not sent); Tomba.exe closes with the port; the
# English one starts the USA port; the Japanese one, Shift-less "mode=log" and use_original leave Limited Run's
# emulator running (and the Japanese image's Map page load list is corrected in what it reads); a forced language (ini language=) picks the disc and --lang whatever the menu started; Steam's
# overlay in Tomba.exe makes the port load the 32-bit one of the same folder (not with steam_overlay=0 or without it);
# with Steam's steamclient64.dll in Tomba.exe the port unlocks the achievements itself through steamclient.dll (so
# Steam's pop-up shows in its overlay) and the hook sets none of them (it does only with hook_achievements=1); the
# port's own pop-up gets each new one's name, icon and Steam's language, and Steam's sound; achievement_popup=0 turns it
# off.
#   port2/steam/test_hook.sh VERSION_DLL    (Windows: Git bash; Linux: needs wine and x86_64-w64-mingw32-gcc)
set -euo pipefail
DLL=$(realpath "$1")
HERE=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
CC=${CC:-x86_64-w64-mingw32-gcc}
if [ "${OS:-}" = Windows_NT ]; then RUN=(); CC=${CC_WIN:-gcc}; else RUN=(${WINE:-wine}); export WINEDLLOVERRIDES="version=n,b"; fi
G="$T/Tomba!"
mkdir -p "$G/TombiPort/patches" "$G/assets/data" "$G/assets/game" "$T/log"
"$CC" -O2 -shared -o "$G/steam_api64.dll" "$HERE/test/mock_steam_api.c" -Wl,--out-implib,"$T/libsteam.a"
"$CC" -O2 -o "$G/Tomba.exe" "$HERE/test/mock_lrg.c" "$T/libsteam.a" -lversion
"$CC" -O2 -I"$HERE/../include" -o "$G/TombiPort/tombi-pc-rev0.exe" "$HERE/test/mock_port.c" "$HERE/../runtime/host_win32.c" "$HERE/../runtime/steam_win32.c" -lwinmm
mkdir -p "$T/Steam"
"$CC" -O2 -shared -o "$T/Steam/GameOverlayRenderer64.dll" "$HERE/test/mock_overlay.c"
cp "$T/Steam/GameOverlayRenderer64.dll" "$T/Steam/GameOverlayRenderer.dll"   # (the real one is 32-bit, as the port)
"$CC" -O2 -shared -o "$T/Steam/steamclient64.dll" "$HERE/test/mock_steamclient.c"
cp "$T/Steam/steamclient64.dll" "$T/Steam/steamclient.dll"
mkdir -p "$T/Steam/steamui/sounds"; printf 'RIFF0000WAVEfake' > "$T/Steam/steamui/sounds/deck_ui_achievement_toast.wav"
cp "$G/TombiPort/tombi-pc-rev0.exe" "$G/TombiPort/tombi-pc-usa.exe"
cp "$DLL" "$G/version.dll"
: > "$G/assets/data/t_data_u.car"; : > "$G/assets/data/t_data_e.car"
for l in u es jp; do : > "$G/assets/game/t_start_$l.stt"; done
: > "$G/TombiPort/patches/es_mejorada.tombipatch.json"
printf 'mode=port\naspect=16:9\ninternal_res=4\nspanish=1\ngfx=0\nprompts=xbox\nhook_achievements=1\ncrt=tv\naa=fxaa\ntexture_filter=off\nshader=crt/crt 1tap.glslp\nshader_preset=shaders\\glsl\\crt\\crt 1tap.glslp\nshader_params=CURV=0.5;bad\"x=1;MASK=-1.25e-2\n' > "$G/TombiPort/steam_hook.ini"
mkdir -p "$G/TombiPort/shaders/glsl/crt"; : > "$G/TombiPort/shaders/glsl/crt/crt 1tap.glslp"
winpath() { if [ "${OS:-}" = Windows_NT ]; then cygpath -w "$1"; else echo "Z:${1//\//\\}"; fi; }
export MOCK_LOG_DIR=$(winpath "$T/log") SteamAppId=2851150 SteamGameId=2851150 TOMBI_STEAM_WAIT_MS=0   # (Steam sets the ids for its games; the port's
# first unlock waits 15 s for its window otherwise)
fail() { echo "FAIL: $*"; for f in "$G/TombiPort/steam_hook.log" "$T/log/"*.log "$G/TombiPort/tombi-port.log"; do echo "--- $f"; cat "$f" || true; done; exit 1; }
run() { rm -f "$T/log/"*.log; (cd "$G" && timeout 60 "${RUN[@]}" ./Tomba.exe "$1") || true; sed -i 's/\r$//' "$T/log/"*.log "$G/TombiPort/"*.log 2>/dev/null || true; }

# the port's saves: Steam Cloud's folder (<Saved Games>\Limited Run Games\Tomba\TombiPort\<game>), an old card of the
# game folder moved there once; the widescreen cache stays in the game folder (--cache-dir)
mkdir -p "$G/TombiPort/saves/rev0"; echo old-card > "$G/TombiPort/saves/rev0/tombi_mc0.mcd"
if [ "${OS:-}" != Windows_NT ]; then
  CLOUD="${WINEPREFIX:-$HOME/.wine}/drive_c/users"
  find "$CLOUD" -path '*Limited Run Games/Tomba/TombiPort' -prune -exec rm -rf {} + 2>/dev/null || true
fi
run es
L="$T/log/lrg.log"; P="$T/log/port.log"; S="$T/log/steam.log"
grep -q "version info size [1-9]" "$L" || fail "version.dll forwarding"
grep -qx "window 1" "$L" || fail "the stand-in window"
grep -q "lrg emulator" "$L" && fail "Limited Run's emulator went on (Spanish)"
grep -qx "lrg window visible 0" "$P" || fail "Limited Run's window hidden"
grep -q 'arg .*TombiPort\\tombi-pc-rev0.exe' "$P" || fail "Rev 0 binary"
for a in --fullscreen --window --skip-intro "--internal-res" 4 "--aspect" 16:9 "--lang" 5 --no-gfx-es --prompts xbox --text-patch; do
  grep -qx -- "arg $a" "$P" || fail "argument $a"; done
for a in --crt tv --aa fxaa; do grep -qx -- "arg $a" "$P" || fail "argument $a"; done
grep -A1 -x -- "arg --shader" "$P" | grep -q 'TombiPort\\shaders\\glsl\\crt\\crt 1tap.glslp$' || fail "--shader (the preset, a path with a space)"
[ "$(grep -A1 -x -- "arg --shader-param" "$P" | grep -cE '^arg (CURV=0.5|MASK=-1.25e-2)$')" = 2 ] || fail "--shader-param NAME=VALUE"
[ "$(grep -cx -- "arg --shader-param" "$P")" = 2 ] || fail "a bad shader parameter passed on"
grep -qx -- "arg --texture-filter" "$P" && fail "texture_filter=off passed on"
grep -A1 -x -- "arg --fps" "$P" | grep -qx "arg auto" || fail "--fps auto by default (an ini without fps=)"
grep -qx -- "arg --pixels" "$P" && fail "--pixels passed without square_pixels=1"
grep -qx -- "arg --vsync" "$P" && fail "--vsync passed without vsync=0"
grep -qx -- "arg --fast-load" "$P" && fail "--fast-load passed without fast_load=1"
grep -q 'arg .*assets\\data\\t_data_e.car' "$P" || fail "the European disc"
grep -q 'arg .*es_mejorada.tombipatch.json' "$P" || fail "the improved Spanish"
grep -A1 -x 'arg --save-dir' "$P" | grep -q 'Saved Games\\Limited Run Games\\Tomba\\TombiPort\\rev0$' || fail "save folder in Steam Cloud's"
grep -A1 -x 'arg --cache-dir' "$P" | grep -q 'TombiPort\\saves\\rev0$' || fail "cache folder in the game folder"
[ ! -f "$G/TombiPort/saves/rev0/tombi_mc0.mcd" ] || fail "old card not moved"
if [ "${OS:-}" != Windows_NT ]; then
  M=$(find "$CLOUD" -path '*Limited Run Games/Tomba/TombiPort/rev0/tombi_mc0.mcd' | head -1)
  [ -n "$M" ] && grep -q old-card "$M" || fail "old card in the cloud folder"
  find "$CLOUD" -path '*Limited Run Games/Tomba/TombiPort' -prune -exec rm -rf {} + 2>/dev/null || true
fi
grep -q 'cwd .*TombiPort' "$P" || fail "working folder"
grep -q 'started ach=.*steam_achievements.txt' "$P" || fail "TOMBI_STEAM_ACH"
grep -q "port stdout line" "$G/TombiPort/tombi-port.log" || fail "port log"
grep -q "port closed (exit code 7)" "$G/TombiPort/steam_hook.log" || fail "port followed to its end"
for a in ACH_BLOW_AWAY_THE_THICK_FOG ACH_SHRED_THREADS ACH_CAPTURE_REAL_EVIL_PIG; do
  [ "$(grep -cx "Set $a" "$S")" = 1 ] || fail "$a set once"; done
grep -q "Set ACH_FROG_FRIEND" "$S" && fail "an unlocked one set again"
[ "$(grep -c '^Set ' "$S")" = 3 ] || fail "only the three new ones"
grep -q "^Store" "$S" || fail "StoreStats"
grep -qx "overlay (none)" "$P" || fail "an overlay passed while Tomba.exe has none"
[ ! -f "$T/log/steamclient.log" ] || fail "the port reached a steamclient.dll while Tomba.exe has none"

# Steam's steamclient64.dll in Tomba.exe: the port unlocks them itself (Steam's pop-up in its window); without
# hook_achievements=1 (the default) the hook sets none
sed -i '/^hook_achievements=/d' "$G/TombiPort/steam_hook.ini"
export MOCK_STEAMCLIENT64=$(winpath "$T/Steam/steamclient64.dll")
run es
C="$T/log/steamclient.log"
grep -qx "Pipe 2851150" "$C" || fail "port's Steam line: pipe with the game's SteamAppId"
grep -qx "UserStats STEAMUSERSTATS_INTERFACE_VERSION012" "$C" || fail "port's Steam line: ISteamUserStats v012"
for a in ACH_BLOW_AWAY_THE_THICK_FOG ACH_SHRED_THREADS ACH_CAPTURE_REAL_EVIL_PIG; do
  [ "$(grep -cx "Set $a" "$C")" = 1 ] || fail "port's Steam line: $a set once"; done
[ "$(grep -c '^Set ' "$C")" = 3 ] || fail "port's Steam line: only the three new ones"
grep -q "^Store" "$C" || fail "port's Steam line: StoreStats"
grep -q "CLEAR\|WRONG SLOT" "$C" && fail "port's Steam line: a wrong vtable slot"
grep -q '^Set ' "$S" && fail "the hook set one without hook_achievements=1"
grep -q "\[steam\] unlocked ACH_SHRED_THREADS" "$G/TombiPort/tombi-port.log" || fail "port's Steam line: its log"
# the port's own pop-up: name, description (in place of a title since 2026-12-17) and icon from Steam, Steam's sound
grep -qx "toast Desc of ACH_BLOW_AWAY_THE_THICK_FOG|Despejar la Niebla|64x64" "$P" || fail "pop-up: name / description / icon"
grep -qx "toast Desc of ACH_CAPTURE_REAL_EVIL_PIG|Name of ACH_CAPTURE_REAL_EVIL_PIG|64x64" "$P" || fail "pop-up: the later one"
[ "$(grep -c '^toast ' "$P")" = 3 ] || fail "pop-up: one per new achievement"
grep -q "^sound 16 bytes" "$P" || fail "pop-up: Steam's sound read"
grep -qx -- "arg --no-achievement-popup" "$P" && fail "pop-up: turned off without achievement_popup=0"
printf "achievement_popup=0\nvsync=0\nsquare_pixels=1\n" >> "$G/TombiPort/steam_hook.ini"; run es
grep -A1 -x -- "arg --vsync" "$P" | grep -qx "arg off" || fail "--vsync off (vsync=0)"
grep -A1 -x -- "arg --pixels" "$P" | grep -qx "arg square" || fail "--pixels square (square_pixels=1)"
grep -qx -- "arg --no-achievement-popup" "$T/log/port.log" || fail "pop-up: achievement_popup=0"
sed -i '/^achievement_popup=/d; /^vsync=/d; /^square_pixels=/d' "$G/TombiPort/steam_hook.ini"
unset MOCK_STEAMCLIENT64

# Steam's overlay: in Tomba.exe (as Steam starts it), so the port loads the one beside it, with Steam's game id
export MOCK_OVERLAY=$(winpath "$T/Steam/GameOverlayRenderer64.dll")
run es
grep -qx "overlay in Tomba.exe game 2851150" "$T/log/overlay.log" || fail "overlay: the stand-in in Tomba.exe"
grep -qx "overlay in tombi-pc-rev0.exe game 2851150" "$T/log/overlay.log" || fail "overlay: loaded by the port"
grep -q "Steam overlay: loaded .*Steam.GameOverlayRenderer.dll" "$G/TombiPort/tombi-port.log" || fail "overlay: the port's log"
echo "steam_overlay=0" >> "$G/TombiPort/steam_hook.ini"; run es
grep -q "overlay in tombi-pc" "$T/log/overlay.log" && fail "overlay: loaded with steam_overlay=0"
grep -qx "overlay (none)" "$T/log/port.log" || fail "overlay: passed with steam_overlay=0"
sed -i '/^steam_overlay=/d' "$G/TombiPort/steam_hook.ini"
unset MOCK_OVERLAY

run u
grep -q 'arg .*TombiPort\\tombi-pc-usa.exe' "$T/log/port.log" || fail "USA binary"
grep -q 'arg .*t_data_u.car' "$T/log/port.log" || fail "the USA disc"
grep -qx "arg --lang" "$T/log/port.log" && fail "--lang on USA"
grep -q "lrg emulator" "$T/log/lrg.log" && fail "Limited Run's emulator went on (English)"
# Limited Run's music switch (carbon.cfg's currentOSTOverride in the Saved Games folder; the live byte only exists in
# the real Tomba.exe): "true" and assets\ost.pak there -> --music-pak
: > "$G/assets/ost.pak"; run u
grep -qx -- "arg --music-pak" "$T/log/port.log" && fail "--music-pak without Limited Run's switch"
if [ "${OS:-}" = Windows_NT ]; then LRGCFG="$USERPROFILE/Saved Games/Limited Run Games/Tomba"
else LRGCFG=$(find "$CLOUD" -type d -path '*Limited Run Games/Tomba' | head -1); fi
[ -d "$LRGCFG" ] || fail "Limited Run's Saved Games folder"
printf '<Root>\n    <carbonConfig currentLanguage="4" currentOSTOverride="true" currentSelectedGame="4"/>\n</Root>\n' > "$LRGCFG/carbon.cfg"
run u
grep -A1 -x -- "arg --music-pak" "$T/log/port.log" | grep -q 'assets\\ost.pak$' || fail "--music-pak assets\\ost.pak"
sed -i 's/currentOSTOverride="true"/currentOSTOverride="false"/' "$LRGCFG/carbon.cfg"; run u
grep -qx -- "arg --music-pak" "$T/log/port.log" && fail "--music-pak with Limited Run's original music"
rm "$LRGCFG/carbon.cfg" "$G/assets/ost.pak"

# the Japanese image's Map page load list (docs/STEAM.md): its sector as Limited Run made it (a sparse stand-in), the
# same 16 bytes in the next sector, which must stay as they are
python3 - "$G/assets/data/t_data_j.car" <<'PY'
import sys
rec = bytes.fromhex("2700fff0000000009c8f020000000000")
with open(sys.argv[1], "wb") as f:
    for k in (0, 1):
        f.seek((96128 + k) * 2352 + 24 + 864); f.write(rec)
    f.seek(280494816 - 1); f.write(b"\0")
PY
run jp
grep -q "lrg emulator" "$T/log/lrg.log" || fail "Japanese: Limited Run's emulator"
[ ! -f "$T/log/port.log" ] || fail "Japanese started the port"
grep -qx "car sector 0: c0c80300" "$T/log/lrg.log" || fail "Japanese image: the Map page list size not corrected"
grep -qx "car sector 1: 9c8f0200" "$T/log/lrg.log" || fail "Japanese image: another sector changed"
echo "fix_jp_lists=0" >> "$G/TombiPort/steam_hook.ini"; run jp
grep -qx "car sector 0: 9c8f0200" "$T/log/lrg.log" || fail "fix_jp_lists=0: the list size changed"
sed -i '/^fix_jp_lists=/d' "$G/TombiPort/steam_hook.ini"

echo "language=sv" >> "$G/TombiPort/steam_hook.ini"; run es       # Force language: Swedish, from the European disc
grep -q 'arg .*TombiPort\\tombi-pc-rev0.exe' "$T/log/port.log" || fail "forced Swedish: Rev 0 binary"
grep -qx -- "arg 7" "$T/log/port.log" || fail "forced Swedish: --lang 7"
grep -q 'es_mejorada' "$T/log/port.log" && fail "forced Swedish: the Spanish patch"
sed -i 's/^language=.*/language=ru/' "$G/TombiPort/steam_hook.ini"; run u    # Russian without its files: what the menu started
grep -q 'arg .*TombiPort\\tombi-pc-usa.exe' "$T/log/port.log" || fail "Russian without its files: the menu's game"
grep -q 'ru_test' "$T/log/port.log" && fail "Russian without its files: passed on"
: > "$G/TombiPort/patches/ru_test_rev0.tpatch"; : > "$G/TombiPort/patches/ru_test_rev0.tbtr"; run u   # the European disc's English + them
grep -q 'arg .*TombiPort\\tombi-pc-rev0.exe' "$T/log/port.log" || fail "Russian: Rev 0 binary"
grep -A1 -x -- "arg --lang" "$T/log/port.log" | grep -qx "arg 0" || fail "Russian: --lang 0"
grep -A1 -x -- "arg --text-patch" "$T/log/port.log" | grep -q 'patches\\ru_test_rev0.tpatch$' || fail "Russian: its text"
grep -A1 -x -- "arg --gfx-recipe" "$T/log/port.log" | grep -q 'patches\\ru_test_rev0.tbtr$' || fail "Russian: its letters"
grep -qx -- "arg --gfx-loc" "$T/log/port.log" || fail "Russian: --gfx-loc"
sed -i 's/^language=.*/language=en/' "$G/TombiPort/steam_hook.ini"; run u    # European English: --lang 0
grep -q 'arg .*t_data_e.car' "$T/log/port.log" || fail "forced European English: the European disc"
grep -qx -- "arg 0" "$T/log/port.log" || fail "forced European English: --lang 0"
grep -q 'ru_test' "$T/log/port.log" && fail "forced European English: the Russian files"
sed -i 's/^language=.*/language=us/' "$G/TombiPort/steam_hook.ini"; run jp   # forced: the Japanese start too
grep -q 'arg .*TombiPort\\tombi-pc-usa.exe' "$T/log/port.log" || fail "forced USA from the Japanese start"
grep -qx "arg --lang" "$T/log/port.log" && fail "--lang on forced USA"
sed -i '/^language=/d' "$G/TombiPort/steam_hook.ini"

touch "$G/TombiPort/use_original"; run es; rm "$G/TombiPort/use_original"
grep -q "lrg emulator" "$T/log/lrg.log" || fail "use_original: Limited Run's emulator"
[ ! -f "$T/log/port.log" ] || fail "use_original started the port"

sed -i 's/mode=port/mode=log/' "$G/TombiPort/steam_hook.ini"; run es
grep -q "lrg emulator" "$T/log/lrg.log" || fail "mode=log: Limited Run's emulator"
grep -q "open assets.game.t_start_es.stt" "$G/TombiPort/steam_hook.log" || fail "mode=log: the opens logged"
rm -rf "$T"
echo "hook test OK"
