#!/bin/bash
# Downloads Monocraft (https://github.com/IdreesInc/Monocraft, SIL Open Font License 1.1) to tools/fonts/, where
# tools/wfm_py.py looks for it: the pixel font the Armenian test patch takes its 8 px letters from (item names, short
# notices). The file is not kept in the repository (tools/fonts/ is git-ignored); the compiled .tpatch already holds
# the letters, so only rebuilding the patch needs it.
set -e
dir="$(cd "$(dirname "$0")" && pwd)/fonts"
mkdir -p "$dir"
if [ -s "$dir/Monocraft.ttc" ]; then echo "already there: $dir/Monocraft.ttc"; exit 0; fi
curl -fL --retry 3 -o "$dir/Monocraft.ttc.part" "https://github.com/IdreesInc/Monocraft/releases/latest/download/Monocraft.ttc"
mv "$dir/Monocraft.ttc.part" "$dir/Monocraft.ttc"
echo "saved $dir/Monocraft.ttc"
