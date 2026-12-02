import sys, struct, os
S = sys.argv[1]; out = sys.argv[2]
sys.path.insert(0, "tools"); sys.path.insert(0, "tools/gfx_preview")
import newlangs as N, gfx_es
from gfx_es import cargando as C
g = N.loading(N.LANGS['pl']['loading'])
xs = [x for r in g for x, v in enumerate(r) if v]; ys = [y for y, r in enumerate(g) if any(r)]
x0, y0 = min(xs), min(ys); w = (max(xs) - x0 + 1 + 3) // 4 * 4; h = max(ys) - y0 + 1
g = [[r[x0 + x] if x0 + x < len(r) else 0 for x in range(w)] for r in g[y0:y0 + h]]
words = [r[x] | r[x+1] << 4 | r[x+2] << 8 | r[x+3] << 12 for r in g for x in range(0, w, 4)]
raw = open("data/SYSTEM/A00900.000", "rb").read()
kx, ky, kw, kh, kwords = C.key(raw)
b = bytearray(b"TBTK" + struct.pack("<I", 1))
b += struct.pack("<8HI", C.VRAM_X, C.VRAM_Y, w // 4, h, kx, ky, kw, kh, gfx_es.fnv1a(struct.pack("<%dH" % len(kwords), *kwords)))
b += struct.pack("<%dH" % len(words), *words)
open(out, "wb").write(b); print(w, h)
