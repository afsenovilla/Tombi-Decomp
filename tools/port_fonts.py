"""Where the free fonts the tools draw new letters from are found (the DejaVu family: Bitstream Vera licence, free to
redistribute).  Nothing of them is kept in the repository: `bash tools/fetch_fonts.sh` downloads them to tools/fonts/
(git-ignored), the launcher's exe carries them in fonts/, and a Linux system usually has them installed."""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))


def dirs():
    """Folders that may hold the fonts."""
    out = []
    if getattr(sys, "_MEIPASS", None):
        out.append(os.path.join(sys._MEIPASS, "fonts"))
    out += [os.path.join(HERE, "fonts"), "/usr/share/fonts/truetype/dejavu", "/usr/share/fonts/dejavu",
            "/usr/share/fonts/TTF", "/usr/share/fonts/dejavu-sans-fonts", "/usr/share/fonts/dejavu-sans-mono-fonts",
            os.path.expanduser("~/.fonts"), os.path.expanduser("~/.local/share/fonts"), "/Library/Fonts",
            os.path.expanduser("~/Library/Fonts"), os.path.join(os.environ.get("WINDIR", r"C:\Windows"), "Fonts")]
    return out


def dejavu(name):
    """The path of a DejaVu face ("DejaVuSans-Bold.ttf", "DejaVuSansMono.ttf", ...); OSError when it is nowhere."""
    for d in dirs():
        p = os.path.join(d, name)
        if os.path.isfile(p):
            return p
    raise OSError("font %s not found (bash tools/fetch_fonts.sh)" % name)
