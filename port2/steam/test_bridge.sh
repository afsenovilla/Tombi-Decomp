#!/bin/bash
# Runs the Steam bridge (port2/steam/tomba_bridge.c, the patched Tomba.exe) in a made-up game folder with a stand-in
# steam_api64.dll and launcher (port2/steam/test/), and checks what reaches "Steam": the ids the port writes become
# Limited Run's achievement names, one already unlocked is not set again, the port's platinum ("all") is not sent,
# the game started by the launcher is followed after the launcher exits, Steam's arguments and the Steam discs reach
# the launcher, and TombiPort\use_original starts the original exe instead.
#   port2/steam/test_bridge.sh BRIDGE_EXE        (Windows: Git bash; Linux: needs wine and x86_64-w64-mingw32-gcc)
set -euo pipefail
BRIDGE=$(realpath "$1")
HERE=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
CC=${CC:-x86_64-w64-mingw32-gcc}
if [ "${OS:-}" = Windows_NT ]; then RUN=(); CC=${CC_WIN:-gcc}; else RUN=(${WINE:-wine}); fi
G="$T/Tomba!"
mkdir -p "$G/TombiPort" "$G/assets/data" "$T/log"
"$CC" -O2 -shared -o "$G/steam_api64.dll" "$HERE/test/mock_steam_api.c"
"$CC" -O2 -o "$G/TombiPort/tombi-port.exe" "$HERE/test/mock_launcher.c"
cp "$G/TombiPort/tombi-port.exe" "$G/Tomba_LRG.exe"
cp "$BRIDGE" "$G/Tomba.exe"
: > "$G/assets/data/t_data_u.car"
winpath() { if [ "${OS:-}" = Windows_NT ]; then cygpath -w "$1"; else echo "Z:${1//\//\\}"; fi; }
export MOCK_LOG_DIR=$(winpath "$T/log")
fail() { echo "FAIL: $*"; echo "--- bridge log"; cat "$G/TombiPort/steam_bridge.log" || true; echo "--- steam"; cat "$T/log/steam.log" || true; echo "--- launcher"; cat "$T/log/launcher.log" || true; exit 1; }

(cd "$G" && SteamAppId=4242 timeout 60 "${RUN[@]}" ./Tomba.exe -steamarg) || fail "bridge exit status"
sed -i 's/\r$//' "$T/log/"*.log
S="$T/log/steam.log"
grep -qx "Init 4242" "$S" || fail "SteamAPI_Init"
for a in ACH_BLOW_AWAY_THE_THICK_FOG ACH_SHRED_THREADS ACH_CAPTURE_REAL_EVIL_PIG; do
  [ "$(grep -cx "Set $a" "$S")" = 1 ] || fail "$a set once"; done
grep -q "Set ACH_FROG_FRIEND" "$S" && fail "an unlocked one set again"
[ "$(grep -c '^Set ' "$S")" = 3 ] || fail "only the three new ones"
grep -qx "Shutdown " "$S" || fail "SteamAPI_Shutdown"
grep -q "^Store" "$S" || fail "StoreStats"
grep -q "arg -steamarg" "$T/log/launcher.log" || fail "Steam's arguments"
grep -qx "arg --steam" "$T/log/launcher.log" || fail "--steam"
grep -A1 -x "arg --steam-lang" "$T/log/launcher.log" | grep -qx "arg spanish" || fail "--steam-lang spanish"
grep -q 'arg .*assets\\data\\t_data_u.car' "$T/log/launcher.log" || fail "--add-game t_data_u.car"
grep -q "child done" "$T/log/launcher.log" || fail "the game outlived the bridge"

rm -f "$T/log/"*.log
touch "$G/TombiPort/use_original"
(cd "$G" && timeout 60 "${RUN[@]}" ./Tomba.exe -orig) || fail "bridge exit status (original)"
sed -i 's/\r$//' "$T/log/"*.log
grep -q "arg -orig" "$T/log/launcher.log" || fail "the original started"
grep -q "Tomba_LRG.exe" "$G/TombiPort/steam_bridge.log" || fail "the original started"
[ ! -f "$T/log/steam.log" ] || fail "Steam API opened for the original"
rm -rf "$T"
echo "bridge test OK"
