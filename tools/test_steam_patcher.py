#!/usr/bin/env python3
"""Tests of tools/steam_patcher.py on a made-up game folder (no Steam, no game files):

    python3 tools/test_steam_patcher.py
"""
import os, sys, tempfile, unittest, warnings

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import steam_patcher as SP

GAMEDEF = '﻿<?xml version="1.0" encoding="utf-8"?>\n<carbon version="1" packageName="Tomba! Special Edition">\n'


class Patcher(unittest.TestCase):
    def setUp(self):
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
        self.tmp.cleanup()

    def read(self, *p):
        with open(os.path.join(self.game, *p), "rb") as f:
            return f.read()

    def test_patch_restore(self):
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
        o = {"wide": True, "spanish": True, "gfx": True, "res": 4, "prompts": "xbox"}
        SP.patch(self.game, self.payload, o)
        self.assertEqual(SP.get_options(self.game), o)
        ini = self.read("TombiPort", "steam_hook.ini").decode()
        for line in ("aspect=auto", "internal_res=4", "spanish=1", "gfx=1", "prompts=xbox"):
            self.assertIn(line + "\n", ini)
        SP.main(["--patch", self.game, "--payload", self.payload, "--options", "res=2,prompts=nintendo"])
        o2 = {"wide": False, "spanish": False, "gfx": False, "res": 2, "prompts": "nintendo"}
        self.assertEqual(SP.get_options(self.game), o2)
        self.assertIn("aspect=4:3\n", self.read("TombiPort", "steam_hook.ini").decode())
        SP.patch(self.game, self.payload)                      # no options given: the current ones stay
        self.assertEqual(SP.get_options(self.game), o2)

    def test_earlier_bridge_undone(self):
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

    def test_libraries(self):
        root = os.path.join(self.tmp.name, "steam")
        os.makedirs(os.path.join(root, "steamapps"))
        open(os.path.join(root, "steamapps", "libraryfolders.vdf"), "w").write(
            '"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"%s"\n\t}\n}\n' % self.lib.replace("\\", "\\\\"))
        self.assertIn(os.path.normpath(self.lib), SP.libraries(root))
        self.assertTrue(SP.is_game_dir(self.game))


if __name__ == "__main__":
    unittest.main()
