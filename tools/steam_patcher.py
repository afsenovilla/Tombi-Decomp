#!/usr/bin/env python3
"""Patcher for the Steam "Tomba! Special Edition" (docs/STEAM.md section 7): a separate app, run once. Steam's Play
button still opens Limited Run's Tomba.exe and its menu; when a game is started from that menu, the native port runs
in place of Limited Run's emulator, full screen, with the options chosen here, and the achievements it unlocks reach
Steam.

What it adds to the game folder (steamapps/common/Tomba!); no file of the game is changed:

- version.dll (port2/steam/lrg_hook.c): Windows loads it from the game folder for Limited Run's SDL2.dll and it
  passes every call to the system's version.dll. Inside Tomba.exe it sees the menu start a language's game and runs
  the port on the same Steam disc image (t_data_u.car for English, t_data_e.car for French, German, Italian,
  Spanish and Portuguese; Japanese stays Limited Run's). Shift held when the game starts: Limited Run's emulator.
- TombiPort/: the port's game programs (tombi-pc-usa.exe, tombi-pc-rev0.exe and their SDL2.dll), the improved Spanish
  translation, the options (steam_hook.ini), the port's memory cards and logs.
- Restore removes version.dll (TombiPort/ is kept unless asked: it holds the port's saves). A Tomba.exe replaced by
  the earlier bridge (Tomba_LRG.exe beside it) is put back by both.

    steam_patcher.py                     the window
    steam_patcher.py --status [DIR]      the found install(s) and their state, no change
    steam_patcher.py --patch DIR [--options wide,spanish,gfx,res=4,prompts=xbox]   patch (no window)
    steam_patcher.py --restore DIR [--remove-port]
    --payload DIR                        where version.dll and TombiPort/ are (default: bundled payload/)
"""
import ctypes, os, re, shutil, subprocess, sys

HOOK = "version.dll"
HOOK_MARK = b"TOMBI_STEAM_HOOK "              # port2/steam/lrg_hook.c tombi_hook_mark
BRIDGE_MARK = b"TOMBI_STEAM_BRIDGE "          # the earlier Tomba.exe bridge (removed): undone when found
ORIGINAL = "Tomba_LRG.exe"
PORT_DIR = "TombiPort"
INI = "steam_hook.ini"
GAMES = ("tombi-pc-usa.exe", "tombi-pc-rev0.exe")
PACKAGE = 'packageName="Tomba! Special Edition"'
PROMPTS = ("auto", "playstation", "xbox", "nintendo")   # port2/shims/prompts.c --prompts

TEXT = {   # English only (the user, 2026-12-09)
    "title": "Tomba! patcher (Steam)",
    "intro": "Steam's Play button still opens Limited Run's menu. When you start the game from it, the native Tombi "
             "port runs in place of Limited Run's emulator, full screen, with the options below, and its achievements "
             "reach Steam. No game file is changed. Hold Shift while the game starts to play Limited Run's emulator; "
             "the Japanese game always does.",
    "folder": "Game folder", "change": "Change…", "patch": "Patch", "repatch": "Patch again",
    "restore": "Restore the original", "removeport": "Also delete the port's folder (TombiPort, with its saves)",
    "none": "Tomba! Special Edition was not found in the Steam libraries. Pick its folder with \"Change…\".",
    "notgame": "This folder is not Tomba! Special Edition's (no gamedef.xml or Tomba.exe).",
    "st.original": "Not patched: the game plays in Limited Run's emulator.",
    "st.patched": "Patched: games started from Limited Run's menu play in the port (hook version {0}).",
    "st.legacy": "An earlier version of this patcher replaced Tomba.exe. Patch again or restore to put it back.",
    "st.broken": "Patched, but {0} is missing. Patch again.",
    "st.foreign": "There is a version.dll in the game folder that is not this patcher's (another mod?). "
                  "Remove it first.",
    "ok.patch": "Done. Start Tomba! from Steam and pick the language in Limited Run's menu as usual.",
    "ok.restore": "Restored: the game plays in Limited Run's emulator again.",
    "err.busy": "Cannot write {0}: close the game and try again.",
    "err.perm": "No permission to write in the game folder. Run the patcher as administrator.",
    "err.payload": "Files of the patcher are missing ({0}). Download it again.",
    "err.other": "Error: {0}",
    "pick": "Pick the Tomba! folder (steamapps/common/Tomba!)",
    "options": "Options",
    "o.wide": "Widescreen (your screen's shape)",
    "o.es": "Improved Spanish translation (Spanish game)",
    "o.gfx": "Redrawn graphics in the game's language (European languages)",
    "o.res": "Internal resolution:",
    "o.prompts": "Button icons in the texts:",
    "p.auto": "Auto (from the controller)", "p.playstation": "PlayStation", "p.xbox": "Xbox", "p.nintendo": "Nintendo",
    "o.note": "Your Limited Run saves and save states stay Limited Run's; the port keeps its own memory cards "
              "(TombiPort\\saves).",
}


def _text(path, n=-1, enc="utf-8"):
    with open(path, encoding=enc, errors="replace") as f:
        return f.read(n)


def tr(key, *a):
    return TEXT[key].format(*a)


class PatchError(Exception):
    pass


# ---- finding the install
def steam_roots():
    roots = []
    if os.name == "nt":
        import winreg
        for hive, key, val in ((winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
                               (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
                               (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath")):
            try:
                with winreg.OpenKey(hive, key) as k:
                    roots.append(os.path.normpath(winreg.QueryValueEx(k, val)[0]))
            except OSError:
                pass
        roots.append(os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Steam"))
    else:
        roots += [os.path.expanduser(p) for p in ("~/.steam/steam", "~/.local/share/Steam")]
    out = []
    for r in roots:
        if os.path.isdir(r) and os.path.normcase(r) not in map(os.path.normcase, out):
            out.append(r)
    return out


def libraries(root):
    """The library folders of a Steam install (steamapps/libraryfolders.vdf "path" entries, and the install itself)."""
    libs = [root]
    try:
        vdf = _text(os.path.join(root, "steamapps", "libraryfolders.vdf"))
        for m in re.finditer(r'"path"\s+"([^"]+)"', vdf):
            libs.append(os.path.normpath(m.group(1).replace("\\\\", "\\")))
    except OSError:
        pass
    return libs


def is_game_dir(d):
    try:
        return os.path.isfile(os.path.join(d, "Tomba.exe")) and \
            PACKAGE in _text(os.path.join(d, "gamedef.xml"), 400, "utf-8-sig")
    except OSError:
        return False


def app_id(d):
    """The Steam AppID of the game in folder d: the appmanifest of its library naming installdir 'Tomba!'."""
    apps = os.path.dirname(os.path.dirname(os.path.abspath(d)))     # .../steamapps
    name = os.path.basename(os.path.abspath(d))
    try:
        for f in os.listdir(apps):
            m = re.match(r"appmanifest_(\d+)\.acf$", f)
            if not m:
                continue
            txt = _text(os.path.join(apps, f))
            if re.search(r'"installdir"\s+"%s"' % re.escape(name), txt, re.I):
                return int(m.group(1))
    except OSError:
        pass
    return 0


def find_installs():
    seen, out = set(), []
    for root in steam_roots():
        for lib in libraries(root):
            d = os.path.join(lib, "steamapps", "common", "Tomba!")
            if os.path.normcase(d) not in seen and is_game_dir(d):
                seen.add(os.path.normcase(d))
                out.append(d)
    return out


# ---- state
def _mark_version(path, mark):
    """The version number after mark in the file, None when the file lacks it (or is missing)."""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError:
        return None
    i = data.find(mark)
    if i < 0:
        return None
    m = re.match(rb"(\d+)", data[i + len(mark):i + len(mark) + 8])
    return int(m.group(1)) if m else 0


def state(d):
    """('original' | 'patched' | 'legacy' | 'broken' | 'foreign', detail)."""
    if _mark_version(os.path.join(d, "Tomba.exe"), BRIDGE_MARK) is not None:
        return "legacy", ""
    hook = os.path.join(d, HOOK)
    if not os.path.isfile(hook):
        return "original", ""
    v = _mark_version(hook, HOOK_MARK)
    if v is None:
        return "foreign", ""
    if not any(os.path.isfile(os.path.join(d, PORT_DIR, g)) for g in GAMES):
        return "broken", os.path.join(PORT_DIR, GAMES[1])
    return "patched", str(v)


def describe(d):
    st, detail = state(d)
    return tr("st." + st, detail)


# ---- patching
def payload_dir():
    return os.path.join(getattr(sys, "_MEIPASS", os.path.dirname(os.path.abspath(__file__))), "payload")


def _copy(src, dst):
    """src -> dst through a temporary name, so a half-written dst never stays."""
    tmp = dst + ".new"
    try:
        shutil.copyfile(src, tmp)
        os.replace(tmp, dst)
    except PermissionError as e:
        try:
            os.remove(tmp)
        except OSError:
            pass
        if os.path.exists(dst) and os.access(os.path.dirname(dst), os.W_OK):
            raise PatchError(tr("err.busy", os.path.basename(dst))) from e
        raise PatchError(tr("err.perm")) from e


def _let_users_write(folder):
    """TombiPort/ must be writable by the player (settings, data, saves) even when the patcher ran elevated."""
    if os.name == "nt":
        subprocess.run(["icacls", folder, "/grant", "*S-1-5-32-545:(OI)(CI)M", "/Q"],
                       capture_output=True, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))


def _undo_bridge(d):
    """The earlier patcher replaced Tomba.exe with a bridge and kept Limited Run's as Tomba_LRG.exe: put it back."""
    exe, orig = os.path.join(d, "Tomba.exe"), os.path.join(d, ORIGINAL)
    if _mark_version(exe, BRIDGE_MARK) is not None:
        if not os.path.isfile(orig):
            raise PatchError(tr("st.broken", ORIGINAL))
        _copy(orig, exe)
    if os.path.isfile(orig) and _mark_version(exe, BRIDGE_MARK) is None:
        try:
            os.remove(orig)
        except OSError:
            pass
    for f in ("tombi-port.exe", "steam_appid.txt"):   # the bridge's launcher: not used any more
        try:
            os.remove(os.path.join(d, PORT_DIR, f))
        except OSError:
            pass


def patch(d, payload=None, options=None):
    payload = payload or payload_dir()
    hook, port_src = os.path.join(payload, HOOK), os.path.join(payload, PORT_DIR)
    if _mark_version(hook, HOOK_MARK) is None:
        raise PatchError(tr("err.payload", HOOK))
    if not any(os.path.isfile(os.path.join(port_src, g)) for g in GAMES):
        raise PatchError(tr("err.payload", PORT_DIR))
    if not is_game_dir(d):
        raise PatchError(tr("notgame"))
    if state(d)[0] == "foreign":
        raise PatchError(tr("st.foreign"))
    options = options or get_options(d)
    _undo_bridge(d)
    port = os.path.join(d, PORT_DIR)
    for root, _dirs, files in os.walk(port_src):
        dst = os.path.join(port, os.path.relpath(root, port_src))
        try:
            os.makedirs(dst, exist_ok=True)
        except PermissionError as e:
            raise PatchError(tr("err.perm")) from e
        for f in files:
            _copy(os.path.join(root, f), os.path.join(dst, f))
    set_options(d, **options)
    _let_users_write(port)
    _copy(hook, os.path.join(d, HOOK))       # last: until here the game plays as before


# ---- options: TombiPort/steam_hook.ini, read by the hook each time a game starts
def _ini(d):
    out = {}
    try:
        with open(os.path.join(d, PORT_DIR, INI), encoding="utf-8") as f:
            for line in f:
                k, _, v = line.partition("=")
                out[k.strip()] = v.strip()
    except OSError:
        pass
    return out


def get_options(d):
    """{'wide', 'spanish', 'gfx', 'res', 'prompts'}: the ini's, or the defaults before the first patch."""
    s = _ini(d)
    res = s.get("internal_res", "4")
    return {"wide": s.get("aspect", "auto") != "4:3",
            "spanish": s.get("spanish", "1") != "0",
            "gfx": s.get("gfx", "1") != "0",
            "res": int(res) if res in ("1", "2", "3", "4") else 4,
            "prompts": s.get("prompts") if s.get("prompts") in PROMPTS else "auto"}


def set_options(d, wide=True, spanish=True, gfx=True, res=4, prompts=None):
    path = os.path.join(d, PORT_DIR, INI)
    text = ("# written by the Steam patcher (tools/steam_patcher.py), read by version.dll (port2/steam/lrg_hook.c)\n"
            "mode=port\naspect=%s\ninternal_res=%d\nspanish=%d\ngfx=%d\nprompts=%s\n"
            % ("auto" if wide else "4:3", res if res in (1, 2, 3, 4) else 4, bool(spanish), bool(gfx),
               prompts if prompts in PROMPTS else "auto"))
    try:
        with open(path + ".new", "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(path + ".new", path)
    except PermissionError as e:
        raise PatchError(tr("err.busy", INI)) from e


def restore(d, remove_port=False):
    hook = os.path.join(d, HOOK)
    if _mark_version(hook, HOOK_MARK) is not None:
        try:
            os.remove(hook)
        except PermissionError as e:
            raise PatchError(tr("err.busy", HOOK) if os.access(d, os.W_OK) else tr("err.perm")) from e
    _undo_bridge(d)
    if remove_port:
        shutil.rmtree(os.path.join(d, PORT_DIR), ignore_errors=True)


def is_admin():
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())
    except (AttributeError, OSError):
        return True


def relaunch_elevated(args):
    """Windows: the same patcher again, elevated (UAC prompt), with args; True if it started."""
    exe = sys.executable
    params = " ".join('"%s"' % a for a in ([] if getattr(sys, "frozen", False) else [os.path.abspath(__file__)]) + args)
    return ctypes.windll.shell32.ShellExecuteW(None, "runas", exe, params, None, 1) > 32


# ---- the window
def gui(start_dir=None):
    from PySide6.QtCore import Qt
    from PySide6.QtGui import QFont, QFontDatabase
    from PySide6.QtWidgets import (QApplication, QCheckBox, QComboBox, QFileDialog, QHBoxLayout, QLabel, QLineEdit,
                                   QMessageBox, QPushButton, QStyleFactory, QVBoxLayout, QWidget)
    app = QApplication.instance() or QApplication(sys.argv)
    app.setStyle(QStyleFactory.create("Fusion"))
    f = QFont(app.font())
    if os.name == "nt":
        fams = set(QFontDatabase.families())
        for fam in ("Segoe UI Variable Text", "Segoe UI"):
            if fam in fams:
                f.setFamily(fam)
                break
    f.setPointSizeF(10)
    app.setFont(f)

    w = QWidget()
    w.setWindowTitle(tr("title"))
    w.setFixedWidth(620)
    v = QVBoxLayout(w)
    v.setContentsMargins(22, 20, 22, 20)
    v.setSpacing(12)
    head = QLabel(tr("title"))
    hf = QFont(f)
    hf.setPointSizeF(15)
    hf.setBold(True)
    head.setFont(hf)
    v.addWidget(head)
    intro = QLabel(tr("intro"))
    intro.setWordWrap(True)
    intro.setMinimumHeight(intro.heightForWidth(620 - 44) + 4)   # a wrapped label in a top-level layout: its height
    v.addWidget(intro)
    v.addWidget(QLabel(tr("folder")))
    row = QHBoxLayout()
    path = QLineEdit()
    path.setReadOnly(True)
    change = QPushButton(tr("change"))
    row.addWidget(path, 1)
    row.addWidget(change)
    v.addLayout(row)
    status = QLabel()
    status.setWordWrap(True)
    status.setTextInteractionFlags(Qt.TextSelectableByMouse)
    v.addWidget(status)
    ot = QLabel(tr("options"))
    of = QFont(f)
    of.setBold(True)
    ot.setFont(of)
    v.addSpacing(4)
    v.addWidget(ot)
    cw, ces, cgfx = QCheckBox(tr("o.wide")), QCheckBox(tr("o.es")), QCheckBox(tr("o.gfx"))
    for c in (cw, ces, cgfx):
        v.addWidget(c)
    rrow = QHBoxLayout()
    rrow.addWidget(QLabel(tr("o.res")))
    cres = QComboBox()
    for k in (4, 3, 2, 1):
        cres.addItem("%dx" % k, k)
    rrow.addWidget(cres)
    rrow.addStretch(1)
    v.addLayout(rrow)
    prow = QHBoxLayout()
    prow.addWidget(QLabel(tr("o.prompts")))
    cprompt = QComboBox()
    for k in PROMPTS:
        cprompt.addItem(tr("p." + k), k)
    prow.addWidget(cprompt)
    prow.addStretch(1)
    v.addLayout(prow)
    note = QLabel(tr("o.note"))
    note.setWordWrap(True)
    note.setStyleSheet("color: #6b6b6b;")
    note.setMinimumHeight(note.heightForWidth(620 - 44))
    v.addWidget(note)
    v.addSpacing(4)
    remove = QCheckBox(tr("removeport"))
    v.addWidget(remove)
    btns = QHBoxLayout()
    bpatch, brestore = QPushButton(tr("patch")), QPushButton(tr("restore"))
    bpatch.setMinimumHeight(36)
    brestore.setMinimumHeight(36)
    btns.addStretch(1)
    btns.addWidget(brestore)
    btns.addWidget(bpatch)
    v.addLayout(btns)

    def refresh(msg=None):
        d = path.text()
        ok = bool(d) and is_game_dir(d)
        st = state(d)[0] if ok else ""
        status.setText(msg or (describe(d) if ok else tr("notgame") if d else tr("none")))
        colour = {"patched": "#2e7d32", "original": ""}.get(st, "#b26a00")
        status.setStyleSheet("font-weight: 600; color: %s;" % colour if colour else "font-weight: 600;")
        status.setMinimumHeight(status.heightForWidth(620 - 44))
        bpatch.setEnabled(ok)
        bpatch.setText(tr("repatch") if st == "patched" else tr("patch"))
        bpatch.setDefault(True)
        brestore.setEnabled(ok and st in ("patched", "broken", "legacy"))
        remove.setVisible(ok and os.path.isdir(os.path.join(d, PORT_DIR)))
        if ok and not msg:
            o = get_options(d)
            cw.setChecked(o["wide"])
            ces.setChecked(o["spanish"])
            cgfx.setChecked(o["gfx"])
            cres.setCurrentIndex(max(cres.findData(o["res"]), 0))
            i = cprompt.findData(o["prompts"])
            cprompt.setCurrentIndex(max(i, 0))
        for c in (cw, ces, cgfx, cres, cprompt):
            c.setEnabled(ok)

    def pick():
        d = QFileDialog.getExistingDirectory(w, tr("pick"), path.text() or "")
        if d:
            path.setText(os.path.normpath(d))
            refresh()

    def run(action):
        d = path.text()
        try:
            if action == "patch":
                patch(d, options={"wide": cw.isChecked(), "spanish": ces.isChecked(), "gfx": cgfx.isChecked(),
                                  "res": cres.currentData(), "prompts": cprompt.currentData()})
            else:
                restore(d, remove.isChecked())
        except PatchError as e:
            if str(e) == tr("err.perm") and os.name == "nt" and not is_admin():
                args = ["--" + action, d] + (["--remove-port"] if action == "restore" and remove.isChecked() else [])
                if action == "patch":
                    args += ["--options", ",".join([k for k, c in (("wide", cw), ("spanish", ces), ("gfx", cgfx))
                                                    if c.isChecked()] + ["res=%d" % cres.currentData(),
                                                                         "prompts=" + cprompt.currentData()])]
                if relaunch_elevated(args + ["--then-window"]):
                    app.quit()
                    return
            QMessageBox.warning(w, tr("title"), str(e))
            refresh()
            return
        except OSError as e:
            QMessageBox.warning(w, tr("title"), tr("err.other", e))
            refresh()
            return
        refresh()
        QMessageBox.information(w, tr("title"), tr("ok." + action))

    change.clicked.connect(pick)
    bpatch.clicked.connect(lambda: run("patch"))
    brestore.clicked.connect(lambda: run("restore"))
    found = [start_dir] if start_dir else find_installs()
    path.setText(found[0] if found else "")
    refresh()
    w.show()
    return app.exec()


def main(argv=None):
    a = list(sys.argv[1:] if argv is None else argv)
    payload = None
    if "--payload" in a:
        i = a.index("--payload")
        payload = a[i + 1]
        del a[i:i + 2]
    options = None
    if "--options" in a:                  # --options wide,spanish,gfx,res=4,prompts=xbox (the ones named on)
        i = a.index("--options")
        on = set(a[i + 1].split(",")) if i + 1 < len(a) else set()
        options = {k: k in on for k in ("wide", "spanish", "gfx")}
        res = next((x[4:] for x in on if x.startswith("res=")), "4")
        options["res"] = int(res) if res in ("1", "2", "3", "4") else 4
        options["prompts"] = next((x[8:] for x in on if x.startswith("prompts=")), None)
        del a[i:i + 2]
    then_window = "--then-window" in a
    if then_window:
        a.remove("--then-window")
    if a and a[0] == "--status":
        for d in a[1:] or find_installs():
            print("%s: %s" % (d, describe(d) if is_game_dir(d) else tr("notgame")))
        return 0
    if a and a[0] in ("--patch", "--restore") and len(a) >= 2:
        d = a[1]
        try:
            if a[0] == "--patch":
                patch(d, payload, options)
            else:
                restore(d, "--remove-port" in a)
        except (PatchError, OSError) as e:
            print(e, file=sys.stderr)
            if not then_window:
                return 1
        else:
            print(tr("ok." + a[0][2:]))
        return gui(d) if then_window else 0
    return gui()


if __name__ == "__main__":
    sys.exit(main())
