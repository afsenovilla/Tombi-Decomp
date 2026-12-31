#!/usr/bin/env python3
"""Make port2/shims/sound_remaster_table.inc: which song of Tomba! Special Edition's remastered soundtrack (Limited Run
Games, Steam: assets/ost.pak, a zip of 16-bit 48 kHz WAVs) replaces which music sequence of the game, and where it loops.

    python3 -I tools/remaster_music.py DATA_DIR OST_PAK > port2/shims/sound_remaster_table.inc

DATA_DIR is an extracted disc (data/, game_usa/fs, game_rev0/fs: the 36 SOUND/S_*.SEQ are the same on all of them).
OST_PAK is read from the player's own Steam install; nothing of it is copied anywhere.

How the songs were matched (2026-12-10): the WAVs carry LRG's song names and Tomba.exe picks them by area and section
(a table per area), and the sequences are named by area and section too (S_AR<area><section>[X].SEQ, X = the purified
version), so each sequence has the song LRG plays where the game plays that sequence.  The lengths confirm it: 25 of
the 36 WAVs are exactly as long as the game's sequence up to its loop end (to the millisecond).

How the loops were found ("mode" below):
  seq     the WAV is the sequence's length: the loop starts at the sequence's own loop start (NRPN 20) and ends at the
          WAV's end (the sequence's loop end, NRPN 30)
  whole   LRG's arrangement has another length and the sequence loops from its start: the whole WAV loops
  scaled  another length (a slower or faster tempo) and an intro: the loop start scaled by the WAV's length
  at N    the loop start found in the audio: the WAV's last second matches, sample for sample, the second before frame
          N (correlation 0.997), and the loop it gives (12.52 s) is the sequence's
  once    the sequence does not loop: the song plays once
"""
import struct
import sys
import zipfile

MAP = """
S_TITLE  01_TitleScreen                whole     (the WAV is two passes of the sequence's 8.35 s loop)
S_SYS00  02_Options                    seq
S_AR000  04_Village_Of_All_Beginnings  seq
S_AR003  07_100_Year_Old_Mans_Hut      seq       (also the 1000 year old man's room of the mansion)
S_AR010  09_Dwarf_Forest               seq
S_AR010X 41_Flower_Forest              whole
S_AR020  10_Dwarf_Village              seq
S_AR023  45_Underground_Maze           whole
S_AR030  14_Phoenix_Mountain           seq
S_AR030X 25_Phoenix_Mountain_Purified  seq
S_AR032  20_Lava_Caves                 seq
S_AR032X 20_Lava_Caves                 seq
S_AR040  17_Haunted_Mansion_1          whole
S_AR040X 33_Haunted_Mansion_2          seq
S_AR044  19_Underground_Sewers         seq
S_AR050  16_Baccus_Village             scaled
S_AR060  35_Dirt_Motocross             whole
S_AR062  36_The_Mermaids_Singing_Rock  at 1502488
S_AR080  18_Baccus_Lake                seq
S_AR090  12_Mushroom_Forest            seq
S_AR091  13_Mansion                    seq
S_AR096  23_Leaf_Slider                once
S_AR100  27_Deep_Jungle                whole
S_AR100X 38_Deep_Jungle_Purified       whole
S_AR103  37_Trick_Village              whole
S_AR103X 39_Karakuri_Village           seq
S_AR110  30_Lumberjack_Factory         seq
S_AR130  44_Top_of_the_Million_Tower   seq
S_AR140  21_Evil_Pig_Boss              seq
S_AR147  46_Final_Evil_Pig_Boss        seq
S_AR160  29_Clock_Tower                scaled
S_AR170  31_Iron_Castle                whole
S_AR1802 34_Witch_Mizuno               seq
S_AR181  28_Village_Of_Civilization    seq
S_AR192  42_Dwarf_Village_Purified     seq
S_END    48_Tombas_Farewell            whole
"""


def vlq(b, p):
    """Reads a variable length number."""
    v = 0
    while True:
        c = b[p]
        p += 1
        v = v << 7 | c & 0x7F
        if not c & 0x80:
            return v, p


def seq_times(b):
    """(end, loop start, loop end) in seconds, following the tempo events"""
    res, tempo = b[8] << 8 | b[9], b[10] << 16 | b[11] << 8 | b[12]
    p, t, st, ls, le = 15, 0.0, 0, None, None
    d, p = vlq(b, p)
    t += d * tempo / res / 1e6
    while True:
        c = b[p]
        if c == 0xFF:
            ty, ln = b[p + 1], b[p + 2]
            body = b[p + 3:p + 3 + ln]
            p += 3 + ln
            if ty == 0x51:
                tempo = body[0] << 16 | body[1] << 8 | body[2]
            if ty == 0x2F:
                return t, ls, le
        else:
            if c & 0x80:
                st = c
                p += 1
            hi = st >> 4
            a, v = b[p], (b[p + 1] if hi not in (0xC, 0xD) else 0)
            p += 1 if hi in (0xC, 0xD) else 2
            if hi == 0xB and a == 99:
                if v == 20 and ls is None:
                    ls = t
                if v == 30:
                    le = t
        d, p = vlq(b, p)
        t += d * tempo / res / 1e6


def fnv(b):
    """the hash sound_remaster.inc looks the sequences up by: FNV-1a of the first 256 bytes"""
    h = 0x811C9DC5
    for c in b[:256]:
        h = (h ^ c) * 0x01000193 & 0xFFFFFFFF
    return h


def main():
    """Pairs the remastered tracks with the game's sequences."""
    data, pak = sys.argv[1], sys.argv[2]
    z = zipfile.ZipFile(pak)

    def frames(name):
        """Length of a track."""
        with z.open(name + ".wav") as f:
            head = f.read(4096)
        p = head.find(b"data")
        return struct.unpack("<I", head[p + 4:p + 8])[0] // 4

    import os
    sound = next(os.path.join(data, d) for d in os.listdir(data) if d.upper() == "SOUND")
    files = {f.upper(): os.path.join(sound, f) for f in os.listdir(sound)}
    print("/* made by tools/remaster_music.py: { sequence hash, ost.pak entry, loop start, loop end, once } */")
    for line in MAP.strip().splitlines():
        seq, wav, mode, *rest = line.split()
        b = open(files[seq + ".SEQ"], "rb").read()
        end, ls, le = seq_times(b)
        n = frames(wav)
        if mode == "seq":
            s, e = round((ls or 0) * 48000), n
        elif mode == "scaled":
            s, e = round(ls * n / le), n
        elif mode == "whole":
            s, e = 0, n
        elif mode == "at":
            s, e = int(rest[0]), n
        elif mode == "once":
            s, e = 0, 0
        else:
            raise SystemExit("unknown mode " + mode)
        print('    { 0x%08Xu, "%s.wav", %d, %d, %d },   /* %s: loop %.3f-%.3f s of %.3f; the WAV %.3f s */'
              % (fnv(b), wav, s, e, mode == "once", seq, ls or 0, le or end, end, n / 48000))


if __name__ == "__main__":
    main()
