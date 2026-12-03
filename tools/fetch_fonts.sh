#!/bin/bash
# Downloads the DejaVu fonts (https://dejavu-fonts.github.io, free to redistribute) the testing languages' graphics are
# drawn from (tools/gfx_preview/lang_tbtx.py, found by tools/port_fonts.py) to tools/fonts/ (git-ignored).  The exe
# workflow runs it and packs the four faces into the launcher (fonts/); a Linux checkout with the fonts installed
# (fonts-dejavu-core) does not need it.  Version 2.37, the one the packs were checked with.
#   bash tools/fetch_fonts.sh [DIR]
set -e
dir="${1:-$(cd "$(dirname "$0")" && pwd)/fonts}"
mkdir -p "$dir"
faces="DejaVuSans.ttf DejaVuSans-Bold.ttf DejaVuSansMono.ttf DejaVuSansMono-Bold.ttf"
missing=0; for f in $faces; do [ -s "$dir/$f" ] || missing=1; done
if [ $missing = 0 ]; then echo "already there: $dir/DejaVu*.ttf"; exit 0; fi
curl -fL --retry 3 -o "$dir/dejavu.zip.part" "https://github.com/dejavu-fonts/dejavu-fonts/releases/download/version_2_37/dejavu-fonts-ttf-2.37.zip"
py=python3; command -v python3 >/dev/null 2>&1 || py=python
"$py" - "$dir" $faces <<'PY'
import sys, zipfile, os
d = sys.argv[1]
with zipfile.ZipFile(os.path.join(d, "dejavu.zip.part")) as z:
    for face in sys.argv[2:]:
        name = next(n for n in z.namelist() if n.endswith("/ttf/" + face))
        with open(os.path.join(d, face), "wb") as f:
            f.write(z.read(name))
PY
rm -f "$dir/dejavu.zip.part"
echo "saved $dir/DejaVu*.ttf"
