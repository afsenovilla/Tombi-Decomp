#!/usr/bin/env python3
"""A TrueType font as a C array for the port (port2/third_party/fonts/*.inc), with its sha1 in the header comment.

  python3 tools/embed_font.py FONT.ttf NAME "first lines of the comment" > port2/third_party/fonts/NAME.inc

Used for Luckiest Guy (Apache License 2.0), the font of the movie subtitles (port2/runtime/movie_subs.c):
  python3 tools/embed_font.py LuckiestGuy-Regular.ttf font_luckiest_guy \\
      "Luckiest Guy Regular 1.001 (Astigmatic, Apache License 2.0, LICENSE.txt here)..." > port2/third_party/fonts/luckiest_guy.inc
"""
import hashlib
import sys


def main():
    """Writes a font file as a C array."""
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    d = open(sys.argv[1], "rb").read()
    name = sys.argv[2]
    note = sys.argv[3] if len(sys.argv) > 3 else sys.argv[1]
    out = ["/* %s" % note, " * sha1 %s, %d bytes.  Made by tools/embed_font.py. */" % (hashlib.sha1(d).hexdigest(), len(d)),
           "static const unsigned char %s[%d] = {" % (name, len(d))]
    for i in range(0, len(d), 24):
        out.append("    " + ",".join("%d" % b for b in d[i:i + 24]) + ",")
    out.append("};")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
