#!/usr/bin/env python3
"""The launcher's pictures (launcher_skin.py): the drawn set is always the same (Skin.java unpacks the same bytes: its test
prints these checksums), and the set cut from an extracted game (data/, when it is there) is the menu's."""
import hashlib, os, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import game_library as GL
import launcher_skin as LS

DRAWN = "b58823fd80037240540aae979646a340c88a2441"


def checksum(pics):
    h = hashlib.sha1()
    for n in LS.PIECES:
        h.update(b"%s %d %d\n" % (n.encode(), pics[n].w, pics[n].h) + pics[n].rgba())
    return h.hexdigest()


class TestSkin(unittest.TestCase):
    def test_drawn(self):
        self.assertEqual(checksum(LS.fallback()), DRAWN)

    def test_cache(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertFalse(LS.cached(d))
            LS.save(LS.fallback(), d)
            self.assertTrue(LS.cached(d))
            os.unlink(os.path.join(d, "leaf.png"))
            self.assertFalse(LS.cached(d))

    def test_not_a_disc(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertFalse(LS.make(GL.DirSource(d), GL.PAL_SHA1, os.path.join(d, "skin")))
            self.assertFalse(LS.make(GL.DirSource(d), "?", os.path.join(d, "skin")))

    @unittest.skipUnless(os.path.isfile(os.path.join(HERE, "..", "data", "SYSTEM", "A10301.000")), "no extracted PAL disc")
    def test_cut(self):
        pics = LS.cut(GL.DirSource(os.path.join(HERE, "..", "data")), GL.PAL_SHA1)
        drawn = LS.fallback()
        for n in LS.PIECES:
            self.assertEqual((pics[n].w, pics[n].h), (drawn[n].w, drawn[n].h))
            self.assertNotEqual(pics[n].rgba(), drawn[n].rgba())
        self.assertFalse([c for c in pics["leaf"].px if c[3] and c[2] > 120])       # no letter left on the blank button


if __name__ == "__main__":
    unittest.main()
