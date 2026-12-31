"""Tests of tools/shader_presets.py on a small made-up pack (no download): python3 tools/test_shader_presets.py"""
import os, pathlib, re, sys, tempfile, unittest, zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shader_presets as S

SHADER_A = """#pragma parameter GLOW "Glow strength" 0.5 0.0 1.0 0.05
#pragma parameter dummy " === HEADING === " 0.0 0.0 0.0 0.0
void main() {}
"""
SHADER_B = """#pragma parameter SCANLINE_WEIGHT "Scanline Amount" 9.0 0.0 15.0 0.5
#pragma parameter GLOW "Glow strength (again)" 0.9 0.0 1.0 0.05
void main() {}
"""


def put(path, data):
    """Writes a file."""
    with open(path, "wb" if isinstance(data, bytes) else "w") as f:
        f.write(data)


def make_pack(app):
    """Creates a small shader pack."""
    root = S.pack_dir(app)
    for d in ("crt/shaders", "blurs/shaders", "pixel-art-scaling", "interpolation"):
        os.makedirs(os.path.join(root, d), exist_ok=True)
    put(os.path.join(root, "blurs/shaders/a.glsl"), SHADER_A)
    put(os.path.join(root, "crt/shaders/b.glsl"), SHADER_B)
    put(os.path.join(root, "crt/shaders/mask.png"), b"png")
    put(os.path.join(root, "blurs/kawase_glow.glslp"), 
        'shaders = 2\nshader0 = shaders/a.glsl\nsrgb_framebuffer0 = true\nshader1 = "shaders/a.glsl"\n'
        'filter_linear1 = "true" # a comment\nparameters = "GLOW"\nGLOW = 0.25\n')
    put(os.path.join(root, "crt/zfast_crt_geo_svideo.glslp"), 
        'shaders = "1"\nshader0 = "shaders/b.glsl"\nfilter_linear0 = "true"\ntextures = "MASK"\nMASK = shaders/mask.png\n'
        'MASK_linear = true\n')
    put(os.path.join(root, "crt/crt-1tap.glslp"), 'shaders = 1\nshader0 = shaders/b.glsl\n')
    put(os.path.join(root, "crt/ref.glslp"), '#reference "crt-1tap.glslp"\nSCANLINE_WEIGHT = 3.0\n')
    return root


class Test(unittest.TestCase):
    """Tests of the shader presets."""
    def setUp(self):
        """Creates the test's folder."""
        self.tmp = tempfile.TemporaryDirectory()
        self.app = self.tmp.name

    def tearDown(self):
        """Deletes the test's folder."""
        self.tmp.cleanup()

    def test_ready_and_list(self):
        """The pack is found and listed."""
        self.assertFalse(S.pack_ready(self.app))
        make_pack(self.app)
        self.assertTrue(S.pack_ready(self.app))
        self.assertEqual(S.list_presets(self.app), ["blurs/kawase_glow.glslp", "crt/crt-1tap.glslp", "crt/ref.glslp",
                                                    "crt/zfast_crt_geo_svideo.glslp"])

    def test_parameters(self):
        """The shaders' values are read."""
        make_pack(self.app)
        p = S.parameters([os.path.join(S.pack_dir(self.app), "blurs/kawase_glow.glslp")])
        self.assertEqual([x[0] for x in p], ["GLOW", "dummy"])
        self.assertEqual(p[0][2], 0.25)                      # the preset's own value over the #pragma default
        p = S.parameters(S.resolve(self.app, "blurs/kawase_glow.glslp")[0] + S.resolve(self.app, "cur:zfast")[0])
        self.assertEqual([x[0] for x in p], ["GLOW", "dummy", "SCANLINE_WEIGHT"])   # the first GLOW wins
        p = S.parameters([os.path.join(S.pack_dir(self.app), "crt/ref.glslp")])   # through #reference
        self.assertEqual(p, [("SCANLINE_WEIGHT", "Scanline Amount", 3.0, 0.0, 15.0, 0.5),
                             ("GLOW", "Glow strength (again)", 0.9, 0.0, 1.0, 0.05)])

    def test_join_and_port_preset(self):
        """Paths are joined and a preset is written for the port."""
        root = make_pack(self.app)
        self.assertEqual(S.port_preset(self.app, "off"), (None, []))
        self.assertEqual(S.port_preset(self.app, "crt/crt-1tap.glslp", {"SCANLINE_WEIGHT": 4}),
                         (os.path.join(root, "crt", "crt-1tap.glslp"), ["--shader-param", "SCANLINE_WEIGHT=4"]))
        preset, args = S.port_preset(self.app, "cur:zfast", {"MASK_DARK": 0.1})
        self.assertEqual(preset, os.path.join(root, "crt", "zfast_crt_geo_svideo.glslp"))
        self.assertEqual(args, ["--shader-param", "MASK_DARK=0.1"])   # the user's values
        # two presets joined into one (RetroArch's "append"; no curated pick needs it since 2026-12-16)
        preset = S.join_presets(S.resolve(self.app, "blurs/kawase_glow.glslp")[0] + S.resolve(self.app, "cur:zfast")[0],
                                {}, os.path.join(self.app, "shaders", "joined", "glow_zfast.glslp"))
        text = open(preset).read()
        self.assertIn("shaders = 3", text)
        self.assertIn('shader2 = "%s"' % os.path.join(root, "crt/shaders/b.glsl").replace("\\", "/"), text)
        self.assertIn('filter_linear1 = "true"', text)
        self.assertIn('filter_linear2 = "true"', text)
        self.assertIn('srgb_framebuffer0 = "true"', text)
        self.assertIn('textures = "MASK"', text)
        self.assertIn('MASK_linear = "true"', text)
        self.assertIn('GLOW = "0.25"', text)
        self.assertEqual(S.port_preset(self.app, "cur:royale"), (None, []))   # not in this pack

    def test_download_unpacks(self):
        """A downloaded pack is unpacked."""
        src = tempfile.mkdtemp(dir=self.app)
        make_pack(src)
        z = os.path.join(self.app, "pack.zip")
        with zipfile.ZipFile(z, "w") as f:
            for d, _, files in os.walk(S.pack_dir(src)):
                for n in files:
                    full = os.path.join(d, n)
                    f.write(full, os.path.relpath(full, S.pack_dir(src)))
            f.writestr("../evil.txt", "x")
        seen = []
        S.download_pack(self.app, lambda done, total: seen.append(done), url=pathlib.Path(z).as_uri())
        self.assertTrue(S.pack_ready(self.app))
        self.assertTrue(seen)
        self.assertFalse(os.path.exists(os.path.join(self.app, "shaders", "evil.txt")))

    def test_commands(self):
        """The previews' commands are right."""
        self.assertEqual(S.preview_cmd("t", ["--data", "d"], None, [], "s.png", "o.png", (64, 48))[-2:],
                         ["--shader-preview", "s.png:o.png:64x48"])
        c = S.preview_cmd("t", ["--data", "d"], "p.glslp", ["--shader-param", "A=1"], "s.png", "o.png")
        self.assertEqual(c[:8], ["t", "--data", "d", "--headless", "--renderer", "gl", "--shader", "p.glslp"])
        self.assertIn("--dump-frames", S.source_frame_cmd("t", [], "out"))
        self.assertNotEqual(S.preview_key("cur:zfast", {}), S.preview_key("cur:zfast", {"A": 1}))

    def test_slang_preset(self):
        """a slang preset: the first of a key twice in one file, a parameter in an #include, a heading, the parts hidden"""
        with tempfile.TemporaryDirectory() as app:
            def put(rel, txt):
                """Writes a file of the pack."""
                f = os.path.join(S.pack_dir(app), rel)
                os.makedirs(os.path.dirname(f), exist_ok=True)
                with open(f, "w") as fh:
                    fh.write(txt)
            put("shaders_slang/a/one.slang", '#version 450\n#include "inc/p.h"\n#pragma parameter bogus_x "[ HEAD ]:" 0.0 0.0 1.0 1.0\n')
            put("shaders_slang/a/inc/p.h", '#pragma parameter gamma "Gamma" 2.0 0.0 4.0 0.1\n')
            put("hari/base/b.slangp", 'shaders = 1\nshader0 = ../../shaders_slang/a/one.slang\ngamma = 1.0\n')
            put("hari/base/v.params", 'gamma = "1.25"\ngamma = "3.5"\n')
            put("hari/01 - Standard/x.slangp", '#reference "../base/b.slangp"\n#reference "../base/v.params"\n')
            put("hari/01 - Standard/broken.slangp", '#reference "../base/b.slangp"\n#reference "../base/none.params"\n')
            self.assertEqual(S.list_presets(app), ["hari/01 - Standard/broken.slangp", "hari/01 - Standard/x.slangp"])
            x = os.path.join(S.pack_dir(app), "hari/01 - Standard/x.slangp")
            self.assertEqual(S.parameters([x]), [("gamma", "Gamma", 1.25, 0.0, 4.0, 0.1), ("bogus_x", "[ HEAD ]:", 0.0, 0.0, 0.0, 1.0)])
            self.assertFalse(S._missing_files(x))
            self.assertTrue(S._missing_files(os.path.join(os.path.dirname(x), "broken.slangp")))

    def test_android_copy(self):
        """Shaders.java has the same picks and the same files to download"""
        with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "port2", "android", "app", "src", "main", "java",
                               "io", "github", "tombi", "port", "Shaders.java"), encoding="utf-8") as fh:
            j = fh.read()
        self.assertEqual(re.findall(r'new Pick\("(\w+)"', j), S.CURATED_IDS)
        for name, want in (("HARI_KEEP", S.HARI_KEEP), ("SLANG_FILES", S.SLANG_FILES)):
            self.assertEqual(re.findall(r'"([^"]+)"', re.search(name + r" = \{(.*?)\};", j, re.S).group(1)), list(want))
        for name in ("HARI_URL", "SLANG_URL", "HARI_CHECK"):
            self.assertIn('%s = "%s"' % (name, getattr(S, name)), j)
        self.assertEqual(set(S.HARI_TEXTS["es"]), set(S.HARI_TEXTS["en"]))


if __name__ == "__main__":
    unittest.main()
