#!/usr/bin/env python3
"""Tests of tools/steam_patcher.py on a made-up game folder (no Steam, no game files):

    python3 tools/test_steam_patcher.py
"""
import os, sys, tempfile, unittest, warnings

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import steam_patcher as SP

GAMEDEF = '﻿<?xml version="1.0" encoding="utf-8"?>\n<carbon version="1" packageName="Tomba! Special Edition">\n'


class Patcher(unittest.TestCase):
    """Tests of the Steam patcher."""
    def setUp(self):
        """Creates a test game."""
        warnings.simplefilter("ignore", ResourceWarning)   # the one-line writes of this made-up folder
        self.tmp = tempfile.TemporaryDirectory()
        t = self.tmp.name
        self.lib = os.path.join(t, "lib")
        self.game = os.path.join(self.lib, "steamapps", "common", "Tomba!")
        os.makedirs(self.game)
        open(os.path.join(self.game, "gamedef.xml"), "w", encoding="utf-8").write(GAMEDEF)
        self.lrg = b"MZ carbon engine"
        open(os.path.join(self.game, "Tomba.exe"), "wb").write(self.lrg)
        open(os.path.join(self.lib, "steamapps", "appmanifest_4242.acf"), "w").write(
            '"AppState"\n{\n\t"appid"\t\t"4242"\n\t"installdir"\t\t"Tomba!"\n}\n')
        self.payload = os.path.join(t, "payload")
        os.makedirs(os.path.join(self.payload, "TombiPort", "patches"))
        self.hook = b"MZ hook \0TOMBI_STEAM_HOOK 1\0"
        open(os.path.join(self.payload, "version.dll"), "wb").write(self.hook)
        for f in ("tombi-pc-rev0.exe", "tombi-pc-usa.exe", "SDL2.dll"):
            open(os.path.join(self.payload, "TombiPort", f), "wb").write(b"MZ " + f.encode())
        open(os.path.join(self.payload, "TombiPort", "patches", "es_mejorada.tombipatch.json"), "w").write("{}")

    def tearDown(self):
        """Deletes the test game."""
        self.tmp.cleanup()

    def read(self, *p):
        """Reads a file of the test game."""
        with open(os.path.join(self.game, *p), "rb") as f:
            return f.read()

    def test_patch_restore(self):
        """The game is patched and restored."""
        self.assertEqual(SP.state(self.game), ("original", ""))
        self.assertEqual(SP.app_id(self.game), 4242)
        SP.patch(self.game, self.payload)
        self.assertEqual(SP.state(self.game), ("patched", "1"))
        self.assertEqual(self.read("Tomba.exe"), self.lrg)                 # Limited Run's exe untouched
        self.assertEqual(self.read("version.dll"), self.hook)
        self.assertEqual(self.read("TombiPort", "tombi-pc-rev0.exe"), b"MZ tombi-pc-rev0.exe")
        self.assertEqual(self.read("TombiPort", "patches", "es_mejorada.tombipatch.json"), b"{}")
        self.assertIn(b"mode=port", self.read("TombiPort", "steam_hook.ini"))
        open(os.path.join(self.game, "TombiPort", "saves.mcd"), "wb").write(b"card")
        SP.restore(self.game)
        self.assertEqual(SP.state(self.game), ("original", ""))
        self.assertFalse(os.path.exists(os.path.join(self.game, "version.dll")))
        self.assertEqual(self.read("Tomba.exe"), self.lrg)
        self.assertTrue(os.path.exists(os.path.join(self.game, "TombiPort", "saves.mcd")))   # saves kept
        SP.patch(self.game, self.payload)
        SP.restore(self.game, remove_port=True)
        self.assertFalse(os.path.exists(os.path.join(self.game, "TombiPort")))

    def test_options(self):
        """The options are saved."""
        o = {"wide": True, "spanish": True, "gfx": True, "videos": "subs", "res": 4, "prompts": "xbox", "lang": "sv", "fixvid": True, "ach": False, "fastload": False,
             "crt": "tv", "aa": "ssaa", "tf": "3d", "fps": "off", "shader": "off", "vsync": False, "sqpix": True}
        SP.patch(self.game, self.payload, o)
        self.assertEqual(SP.get_options(self.game), o)
        ini = self.read("TombiPort", "steam_hook.ini").decode()
        for line in ("aspect=auto", "internal_res=4", "spanish=1", "gfx=1", "videos=subs", "fix_videos=1", "mode=port", "prompts=xbox", "language=sv", "achievement_popup=0", "fast_load=0", "crt=tv",
                     "aa=ssaa", "texture_filter=3d", "fps=off", "vsync=0", "square_pixels=1"):
            self.assertIn(line + "\n", ini)
        SP.main(["--patch", self.game, "--payload", self.payload, "--options", "res=2,videos=disc,prompts=nintendo,crt=scanlines"])
        o2 = {"wide": False, "spanish": False, "gfx": False, "videos": "disc", "res": 2, "prompts": "nintendo", "lang": "sv", "fixvid": False, "ach": False, "fastload": False,
              "crt": "scanlines", "aa": "off", "tf": "off", "fps": "auto", "shader": "off", "vsync": True, "sqpix": False}   # language: the menu's, kept
        self.assertEqual(SP.get_options(self.game), o2)
        self.assertIn("aspect=4:3\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.patch(self.game, self.payload)                      # no options given: the current ones stay
        self.assertEqual(SP.get_options(self.game), o2)

    def test_fixed_video_job(self):
        """The corrected video is prepared."""
        SP.patch(self.game, self.payload, {"wide": False, "videos": "hd", "fixvid": True})
        self.assertEqual(SP.pregen_jobs(self.game), [])               # no Limited Run movie in this folder
        os.makedirs(os.path.join(self.game, "assets", "videos"))
        open(os.path.join(self.game, "assets", "videos", "new_100_us.ogv"), "wb").write(b"OggS")
        jobs = SP.pregen_jobs(self.game)
        self.assertEqual(len(jobs), 1)
        self.assertIn("--fix-lrg-video", jobs[0][1])
        self.assertTrue(jobs[0][3][1].endswith(os.path.join("TombiPort", "videos", "new_100_us.ogv")))
        self.assertIn("fix_videos=1\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.patch(self.game, self.payload, {"wide": True, "fixvid": False})
        self.assertEqual(SP.pregen_jobs(self.game), [])               # (no port exe here for the rooms either)

    def test_earlier_bridge_undone(self):
        """An earlier patch is removed."""
        open(os.path.join(self.game, "Tomba_LRG.exe"), "wb").write(self.lrg)
        open(os.path.join(self.game, "Tomba.exe"), "wb").write(b"MZ bridge \0TOMBI_STEAM_BRIDGE 1\0")
        os.makedirs(os.path.join(self.game, "TombiPort"))
        open(os.path.join(self.game, "TombiPort", "tombi-port.exe"), "wb").write(b"MZ launcher")
        self.assertEqual(SP.state(self.game)[0], "legacy")
        SP.patch(self.game, self.payload)
        self.assertEqual(SP.state(self.game)[0], "patched")
        self.assertEqual(self.read("Tomba.exe"), self.lrg)
        self.assertFalse(os.path.exists(os.path.join(self.game, "Tomba_LRG.exe")))
        self.assertFalse(os.path.exists(os.path.join(self.game, "TombiPort", "tombi-port.exe")))

    def test_broken_and_refusals(self):
        """A damaged or wrong folder is refused."""
        SP.patch(self.game, self.payload)
        for f in ("tombi-pc-rev0.exe", "tombi-pc-usa.exe"):
            os.remove(os.path.join(self.game, "TombiPort", f))
        self.assertEqual(SP.state(self.game)[0], "broken")
        SP.patch(self.game, self.payload)
        self.assertEqual(SP.state(self.game)[0], "patched")
        with self.assertRaises(SP.PatchError):
            SP.patch(self.payload, self.payload)                # not the game folder
        open(os.path.join(self.game, "version.dll"), "wb").write(b"MZ someone else's mod")
        self.assertEqual(SP.state(self.game)[0], "foreign")
        with self.assertRaises(SP.PatchError):                 # never overwrite another mod's version.dll
            SP.patch(self.game, self.payload)
        SP.restore(self.game)                                  # nor delete it
        self.assertEqual(self.read("version.dll"), b"MZ someone else's mod")
        os.remove(os.path.join(self.game, "version.dll"))
        os.remove(os.path.join(self.payload, "version.dll"))
        with self.assertRaises(SP.PatchError):
            SP.patch(self.game, self.payload)

    def test_tidy(self):
        """Old files are deleted."""
        port = os.path.join(self.game, "TombiPort")
        for sub in ("data-scus94236", "data-sces01330rev0", "library", "saves/rev0", "saves/saves_rev0"):
            os.makedirs(os.path.join(port, sub))
        for f in ("tombi-port.json", "steam_bridge.log", "patches/pl_test_usa.tpatch", "saves/rev0/tombi_mc0.mcd",
                  "saves/saves_rev0/tombi_mc0.mcd", "tombi-port.log", "steam_hook.log"):
            os.makedirs(os.path.dirname(os.path.join(port, f)), exist_ok=True)
            open(os.path.join(port, f), "w").write("x")
        SP.patch(self.game, self.payload)
        left = sorted(os.path.relpath(os.path.join(r, f), port).replace(os.sep, "/")
                      for r, _d, fs in os.walk(port) for f in fs)
        self.assertEqual(left, ["SDL2.dll", "patches/es_mejorada.tombipatch.json", "saves/rev0/tombi_mc0.mcd",
                                "saves/saves_rev0/tombi_mc0.mcd", "steam_hook.ini", "steam_hook.log",
                                "tombi-pc-rev0.exe", "tombi-pc-usa.exe", "tombi-port.log"])   # saves and logs kept

    def test_rooms_match_the_port(self):
        """The list of rooms is the port's."""
        src = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "port2", "runtime", "ws_backdrop.c")
        if not os.path.isfile(src):
            self.skipTest("no port2/runtime/ws_backdrop.c")
        import re
        text = open(src, encoding="utf-8").read()
        body = text[text.index("static const Room ROOMS[] = {"):]
        body = body[:body.index("\n};")]
        rooms = re.findall(r"^\s*\{ *(\d+), *(\d+), *[A-Z0-9_]+, *[01], *\{", body, re.M)
        want = list(dict.fromkeys((int(a), int(s)) for a, s in rooms))
        self.assertEqual(list(SP.WS_ROOMS), want)

    @unittest.skipIf(os.name == "nt", "a shell script stands in for the port")
    def test_pregenerate(self):
        """The files are prepared."""
        SP.patch(self.game, self.payload, {"wide": True, "spanish": True, "gfx": True, "res": 4, "prompts": "auto"})
        os.makedirs(os.path.join(self.game, "assets", "data"))
        open(os.path.join(self.game, "assets", "data", "t_data_e.car"), "wb").write(b"disc")
        log = os.path.join(self.tmp.name, "runs.txt")
        exe = os.path.join(self.game, "TombiPort", "tombi-pc-rev0.exe")
        open(exe, "w").write("#!/bin/sh\necho \"$SDL_VIDEODRIVER $*\" >> %s\n" % log)
        os.chmod(exe, 0o755)
        seen = []
        failed, total = SP.pregenerate(self.game, progress=lambda k, n: seen.append((k, n)), workers=3)
        self.assertEqual((failed, total), (0, len(SP.WS_ROOMS) + 1))   # the USA disc is missing: Rev 0 only (+1: the
                                                                        # achievements' scene pictures)
        self.assertEqual(seen[0], (0, total))
        self.assertEqual(seen[-1], (total, total))
        runs = open(log).read().splitlines()
        self.assertEqual(len(runs), total)
        scenes = [r for r in runs if r.endswith("--ach-scenes-make")]
        self.assertEqual(len(scenes), 1)
        self.assertTrue("--lang 5" in scenes[0] and "--headless" in scenes[0] and "--cache-dir" in scenes[0])
        self.assertTrue(all(r.startswith("dummy ") and "--ws-as-gl" in r and "--lang 5" in r and "--headless" in r
                            for r in runs if r not in scenes))
        self.assertTrue(any("1250:GAME:13:2 --poke 1250:GAME+2:1:2" in r for r in runs))   # AREA19 s1, hex
        self.assertTrue(os.path.isdir(os.path.join(self.game, "TombiPort", "saves", "rev0")))
        old = os.path.join(self.game, "TombiPort", "saves", "rev0", "ach_scenes")
        os.makedirs(old, exist_ok=True)
        open(os.path.join(old, "scene_04.rgba"), "wb").write(b"old")
        SP.set_options(self.game, wide=False)
        self.assertEqual(SP.pregenerate(self.game), (0, 1))             # 4:3: only the achievements' pictures
        self.assertFalse(os.path.exists(os.path.join(old, "scene_04.rgba")))   # (the old ones deleted first)

    def test_libraries(self):
        """Steam's libraries are read."""
        root = os.path.join(self.tmp.name, "steam")
        os.makedirs(os.path.join(root, "steamapps"))
        open(os.path.join(root, "steamapps", "libraryfolders.vdf"), "w").write(
            '"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"%s"\n\t}\n}\n' % self.lib.replace("\\", "\\\\"))
        self.assertIn(os.path.normpath(self.lib), SP.libraries(root))
        self.assertTrue(SP.is_game_dir(self.game))


    def test_shader_switch(self):
        """the Shaders tab's switch, apart from the picker (2026-12-22): off writes "off" and keeps the chosen preset"""
        os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
        from PySide6.QtWidgets import QApplication, QGridLayout, QLabel, QLineEdit, QWidget
        app = QApplication.instance() or QApplication([])
        w = QWidget()
        g = QGridLayout(w)
        path = QLineEdit(self.game)
        sh = SP.ShadersTab(g, path, QLabel(), w)
        self.assertNotIn("off", sh.tiles)                     # (no "None" tile any more)
        sh.load("cur:crt_1tap")
        self.assertTrue(sh.on_box.isChecked() or not sh.body.isVisible())
        self.assertEqual(sh.choice(), "cur:crt_1tap")
        self.assertTrue(sh.dl_row.isVisibleTo(w))
        sh.switch(False)
        self.assertEqual(sh.choice(), "off")
        self.assertEqual(sh.cur, "cur:crt_1tap")
        self.assertFalse(sh.dl_row.isVisibleTo(w))            # (off: only the switch and its hint)
        self.assertFalse(sh.body.isVisibleTo(w))
        self.assertTrue(sh.on_box.isVisibleTo(w))
        sh.pick("cur:zfast")                                  # choosing one turns it on and is remembered
        self.assertEqual(sh.choice(), "cur:zfast")
        sh.switch(False)
        sh.load("off")                                        # (the ini says off: the settings file keeps the pick)
        self.assertEqual((sh.cur, sh.choice()), ("cur:zfast", "off"))
        sh.switch(True)
        self.assertEqual(sh.choice(), "cur:zfast")
        os.remove(os.path.join(self.game, "TombiPort", SP.SHADER_SETTINGS))
        sh.load("off")
        sh.switch(True)                                       # nothing chosen yet: the first recommended one
        self.assertEqual(sh.choice(), "cur:" + SP.SHP.CURATED_IDS[0])
        w.deleteLater()
        app.processEvents()

    def test_shader(self):
        """the Shaders tab's choice: the preset relative to TombiPort and its parameters in the ini (for the hook's
        --shader / --shader-param), the favourites and per-preset values in shader_settings.json; bad choices off"""
        SP.patch(self.game, self.payload)
        crt = os.path.join(self.game, "TombiPort", "shaders", "glsl", "crt")
        os.makedirs(os.path.join(crt, "shaders"))
        open(os.path.join(crt, "crt-1tap.glslp"), "w").write('shaders = 1\nshader0 = "shaders/crt-1tap.glsl"\n')
        open(os.path.join(crt, "shaders", "crt-1tap.glsl"), "w").write('#pragma parameter CURV "Curvature" 0.1 0.0 1.0 0.01\n')
        self.assertIn("shader=off\nshader_preset=\nshader_params=\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.save_shader_settings(self.game, {"favs": ["crt/crt-1tap.glslp", "../x.glslp"], "params": {"crt/crt-1tap.glslp": {"CURV": 0.25}}})
        st = SP.shader_settings(self.game)
        self.assertEqual(st["favs"], ["crt/crt-1tap.glslp"])
        o = dict(SP.get_options(self.game), shader="crt/crt-1tap.glslp")
        SP.set_options(self.game, **o)
        ini = self.read("TombiPort", "steam_hook.ini").decode()
        self.assertIn("shader=crt/crt-1tap.glslp\n", ini)
        self.assertIn("shader_preset=%s\n" % os.path.join("shaders", "glsl", "crt", "crt-1tap.glslp"), ini)
        self.assertIn("shader_params=CURV=0.25\n", ini)
        self.assertEqual(SP.get_options(self.game)["shader"], "crt/crt-1tap.glslp")
        SP.set_options(self.game, **dict(o, shader="cur:crt_1tap"))   # a curated pick: the same preset
        self.assertIn("shader_preset=%s\n" % os.path.join("shaders", "glsl", "crt", "crt-1tap.glslp"),
                      self.read("TombiPort", "steam_hook.ini").decode())
        for bad in ("../../x.glslp", "cur:nope", "C:/x.glslp", 'a"b.glslp', "crt/x.glsl"):
            self.assertFalse(SP.shader_valid(bad), bad)
            SP.set_options(self.game, **dict(o, shader=bad))
            self.assertIn("shader=off\nshader_preset=\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.set_options(self.game, **dict(o, shader="crt/missing.glslp"))   # (not in the pack: no preset for the hook)
        self.assertIn("shader_preset=\nshader_params=\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.main(["--patch", self.game, "--payload", self.payload, "--no-pregen", "--options", "res=4,shader=cur:crt_1tap"])
        self.assertEqual(SP.get_options(self.game)["shader"], "cur:crt_1tap")


class Texts(unittest.TestCase):
    """Tests of the texts."""
    def test_translations(self):
        """every language has the English keys (brand names apart) and the same placeholders; the pick follows
        TOMBA_PATCHER_LANG and falls back to English"""
        import re
        import steam_patcher_text as T
        same = {"title", "p.playstation", "p.xbox", "p.nintendo"} | {"sh." + c for c in SP.SHP.CURATED_IDS}
        for lang, d in T.TEXTS.items():
            self.assertEqual(set(SP.TEXT) - same - set(d), set(), lang)
            self.assertEqual(set(d) - set(SP.TEXT), set(), lang)
            for k, v in d.items():
                self.assertEqual(sorted(re.findall(r"\{\d\}", v)), sorted(re.findall(r"\{\d\}", SP.TEXT[k])), (lang, k))
        old = os.environ.get("TOMBA_PATCHER_LANG")
        try:
            for code, want in (("es", "es"), ("ja", "ja"), ("xx", "en")):
                os.environ["TOMBA_PATCHER_LANG"] = code
                self.assertEqual(SP.ui_language(), want)
        finally:
            if old is None:
                os.environ.pop("TOMBA_PATCHER_LANG", None)
            else:
                os.environ["TOMBA_PATCHER_LANG"] = old


if __name__ == "__main__":
    unittest.main()
