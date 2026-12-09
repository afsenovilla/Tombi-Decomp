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
        os.makedirs(self.payload)
        self.bridge = b"MZ bridge \0TOMBI_STEAM_BRIDGE 1\0"
        open(os.path.join(self.payload, "Tomba.exe"), "wb").write(self.bridge)
        open(os.path.join(self.payload, "tombi-port.exe"), "wb").write(b"MZ launcher")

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
        self.assertEqual(self.read("Tomba.exe"), self.bridge)
        self.assertEqual(self.read("Tomba_LRG.exe"), self.lrg)
        self.assertEqual(self.read("TombiPort", "tombi-port.exe"), b"MZ launcher")
        self.assertEqual(self.read("TombiPort", "steam_appid.txt").strip(), b"4242")
        SP.patch(self.game, self.payload)                    # again: the original stays the original
        self.assertEqual(self.read("Tomba_LRG.exe"), self.lrg)
        open(os.path.join(self.game, "TombiPort", "save.mcd"), "wb").write(b"card")
        SP.restore(self.game)
        self.assertEqual(SP.state(self.game), ("original", ""))
        self.assertEqual(self.read("Tomba.exe"), self.lrg)
        self.assertFalse(os.path.exists(os.path.join(self.game, "Tomba_LRG.exe")))
        self.assertTrue(os.path.exists(os.path.join(self.game, "TombiPort", "save.mcd")))   # saves kept
        SP.patch(self.game, self.payload)
        SP.restore(self.game, remove_port=True)
        self.assertFalse(os.path.exists(os.path.join(self.game, "TombiPort")))

    def test_options(self):
        SP.patch(self.game, self.payload, {"wide": True, "spanish": True, "gfx": True, "direct": True, "prompts": "xbox"})
        self.assertEqual(SP.get_options(self.game), {"wide": True, "spanish": True, "gfx": True, "direct": True, "prompts": "xbox"})
        s = SP._settings(self.game)
        self.assertEqual((s["aspect"], s["lang"], s["patch_on"], s["steam_direct"]), ("auto", 5, True, True))
        s["scale"] = 3                                         # a launcher setting the patcher does not own: kept
        with open(os.path.join(self.game, "TombiPort", SP.SETTINGS), "w") as f:
            import json
            json.dump(s, f)
        SP.main(["--patch", self.game, "--payload", self.payload, "--options", "direct,prompts=nintendo"])
        self.assertEqual(SP.get_options(self.game), {"wide": False, "spanish": False, "gfx": False, "direct": True, "prompts": "nintendo"})
        s = SP._settings(self.game)
        self.assertEqual((s["aspect"], s["lang"], s["scale"]), ("tv", 0, 3))
        SP.patch(self.game, self.payload)                      # no options given: the current ones stay
        self.assertEqual(SP.get_options(self.game), {"wide": False, "spanish": False, "gfx": False, "direct": True, "prompts": "nintendo"})

    def test_steam_put_back_a_new_exe(self):
        SP.patch(self.game, self.payload)
        new = b"MZ carbon engine, updated"
        open(os.path.join(self.game, "Tomba.exe"), "wb").write(new)      # verify files / an update
        self.assertEqual(SP.state(self.game)[0], "reverted")
        SP.patch(self.game, self.payload)
        self.assertEqual(self.read("Tomba_LRG.exe"), new)
        self.assertEqual(SP.state(self.game)[0], "patched")

    def test_broken_and_refusals(self):
        SP.patch(self.game, self.payload)
        os.remove(os.path.join(self.game, "Tomba_LRG.exe"))
        self.assertEqual(SP.state(self.game)[0], "broken")
        with self.assertRaises(SP.PatchError):                 # no original to keep: never overwrite with the bridge
            SP.patch(self.game, self.payload)
        with self.assertRaises(SP.PatchError):
            SP.restore(self.game)
        with self.assertRaises(SP.PatchError):
            SP.patch(self.payload, self.payload)                # not the game folder
        os.remove(os.path.join(self.payload, "tombi-port.exe"))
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
