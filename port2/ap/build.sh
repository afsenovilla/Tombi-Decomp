#!/usr/bin/env bash
# The randomizer library (CMakeLists.txt): tombi_ap.dll + libAPCpp.dll (win) or libtombi_ap.so + libAPCpp.so (linux),
# 32-bit like the game, copied to OUTDIR (the folder of the tombi-pc binaries).
#
#   port2/ap/build.sh win|linux OUTDIR [BUILDDIR]
#
# APCpp (LGPL-2.1, https://github.com/N00byKing/APCpp) is fetched at a fixed commit with its submodules, unless
# APCPP_SRC names a checkout; ixwebsocket.patch is applied to a copy (Linux: the system's CA certificates; MinGW on
# Linux: a library name's case).  Needs cmake, ninja and g++-mingw-w64-i686-posix (win) or g++-multilib (linux).
set -euo pipefail
TARGET=${1:?win or linux}; OUT=${2:?output folder}; BUILD=${3:-build/ap-$TARGET}
HERE=$(cd "$(dirname "$0")" && pwd)
COMMIT=26545e3180850c10f8e7b3736fe9f5c4d08eb9e9
mkdir -p "$OUT" "$BUILD"
OUT=$(cd "$OUT" && pwd); BUILD=$(cd "$BUILD" && pwd)
SRC=$BUILD/APCpp
if [ ! -f "$SRC/.ready" ]; then
  rm -rf "$SRC"
  if [ -n "${APCPP_SRC:-}" ]; then cp -r "$APCPP_SRC" "$SRC"
  else
    git clone -q https://github.com/N00byKing/APCpp "$SRC"
    git -C "$SRC" checkout -q "$COMMIT"
    git -C "$SRC" submodule update -q --init --recursive
  fi
  [ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { echo "APCpp is not at $COMMIT" >&2; exit 1; }
  (cd "$SRC/IXWebSocket" && patch -p1 --forward < "$HERE/ixwebsocket.patch")
  touch "$SRC/.ready"
fi
ARGS=(-DCMAKE_BUILD_TYPE=Release "-DAPCPP_DIR=$SRC")
if [ "$TARGET" = win ]; then ARGS+=("-DCMAKE_TOOLCHAIN_FILE=$HERE/mingw-i686-posix.cmake")
else   # everything bundled and static but libc: the 32-bit OpenSSL / zlib are not on every desktop
  ARGS+=("-DCMAKE_C_FLAGS=-m32 -march=i686" "-DCMAKE_CXX_FLAGS=-m32 -march=i686" -DUSE_MBED_TLS=ON -DBUNDLED_JSONCPP=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON)
fi
cmake -S "$HERE" -B "$BUILD/out" -G Ninja "${ARGS[@]}" > "$BUILD/cmake.log" 2>&1 || { tail -40 "$BUILD/cmake.log"; exit 1; }
ninja -C "$BUILD/out" tombi_ap > "$BUILD/ninja.log" 2>&1 || { tail -40 "$BUILD/ninja.log"; exit 1; }
if [ "$TARGET" = win ]; then cp "$BUILD/out/tombi_ap.dll" "$BUILD/out/apcpp/libAPCpp.dll" "$OUT/"
else cp "$BUILD/out/libtombi_ap.so" "$BUILD/out/apcpp/libAPCpp.so" "$OUT/"; fi
cp "$SRC/LICENSE" "$OUT/APCpp-LICENSE.txt"
