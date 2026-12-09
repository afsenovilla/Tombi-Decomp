#!/usr/bin/env python3
"""Patcher for the Steam "Tomba! Special Edition" (docs/STEAM.md "Patcher"): a separate app, run once, that makes
Steam's Play button start the native port, with the Steam achievements still unlocking.

What it does to the game folder (steamapps/common/Tomba!):

- Tomba.exe (Limited Run's Carbon Engine) is kept as Tomba_LRG.exe, and Tomba.exe becomes the bridge
  (port2/steam/tomba_bridge.c): it starts TombiPort/tombi-port.exe (the port's launcher, which adds Steam's own disc
  images to its library) and passes the achievements the port unlocks to Steam with Limited Run's names. Holding
  Shift while the game starts opens the original instead.
- TombiPort/ holds the launcher, its settings, the extracted game data and the port's memory cards.
- Restore puts Limited Run's Tomba.exe back (TombiPort/ is kept unless asked: it holds the port's saves).

Steam's "Verify integrity of game files" or a game update brings Limited Run's Tomba.exe back: the patcher sees it
(Tomba_LRG.exe present, Tomba.exe not the bridge) and patching again keeps the new exe as Tomba_LRG.exe. No game
file is shipped: the payload is the bridge and the launcher (both built from this repository).

    steam_patcher.py                     the window
    steam_patcher.py --status [DIR]      the found install(s) and their state, no change
    steam_patcher.py --patch DIR [--options wide,spanish,direct,prompts=xbox]   patch (no window)
    steam_patcher.py --restore DIR [--remove-port]
    --payload DIR                        where Tomba.exe (the bridge) and tombi-port.exe are (default: bundled payload/)
"""
import ctypes, json, locale, os, re, shutil, subprocess, sys

BRIDGE_MARK = b"TOMBI_STEAM_BRIDGE "          # port2/steam/tomba_bridge.c tombi_bridge_mark
ORIGINAL = "Tomba_LRG.exe"
PORT_DIR = "TombiPort"
PACKAGE = 'packageName="Tomba! Special Edition"'
PROMPTS = ("auto", "playstation", "xbox", "nintendo")   # the launcher's prompts_style (port2/shims/prompts.c)

TEXT = {
    "es": {
        "title": "Parcheador de Tomba! (Steam)",
        "intro": "Hace que el botón Jugar de Steam abra el port de Tombi, con los logros de Steam. Se ejecuta una "
                 "vez; el juego se sigue abriendo desde Steam como siempre. Mantén pulsado Mayús al iniciarlo para "
                 "abrir la versión original de Limited Run, o Ctrl para abrir el launcher del port.",
        "folder": "Carpeta del juego", "change": "Cambiar…", "patch": "Parchear", "repatch": "Volver a parchear",
        "restore": "Restaurar el original", "removeport": "Borrar también la carpeta del port (TombiPort, con sus partidas)",
        "none": "No he encontrado Tomba! Special Edition en las bibliotecas de Steam. Elige su carpeta con «Cambiar…».",
        "notgame": "Esta carpeta no es la de Tomba! Special Edition (falta gamedef.xml o Tomba.exe).",
        "st.original": "Sin parchear: Steam abre la versión de Limited Run.",
        "st.patched": "Parcheado: Steam abre el port (versión del puente {0}).",
        "st.reverted": "Steam ha restaurado el Tomba.exe original (al verificar archivos o actualizar). Vuelve a parchear.",
        "st.broken": "Parcheado, pero falta {0}. Vuelve a parchear.",
        "ok.patch": "Listo. Abre Tomba! desde Steam: la primera vez el launcher añade los discos de Steam y extrae sus datos.",
        "ok.restore": "Restaurado: Steam abre de nuevo la versión de Limited Run.",
        "err.busy": "No puedo escribir {0}: cierra el juego (y el launcher) y vuelve a intentarlo.",
        "err.perm": "No tengo permiso para escribir en la carpeta del juego. Ejecuta el parcheador como administrador.",
        "err.payload": "Faltan archivos del parcheador ({0}). Descárgalo de nuevo.",
        "err.other": "Error: {0}",
        "pick": "Elige la carpeta de Tomba! (steamapps/common/Tomba!)",
        "options": "Opciones",
        "o.wide": "Pantalla ancha (16:9 o la forma de tu pantalla)",
        "o.es": "Traducción mejorada al español (en el disco europeo; el de EE. UU. solo trae inglés)",
        "o.direct": "Entrar directo al juego al darle a Jugar, sin la ventana del launcher",
        "o.prompts": "Iconos de botones en los textos:",
        "p.auto": "Auto (según el mando)", "p.playstation": "PlayStation", "p.xbox": "Xbox", "p.nintendo": "Nintendo",
        "o.note": "El resto de opciones (renderizador, mandos…) están en el launcher: Ctrl al iniciar el juego.",
    },
    "en": {
        "title": "Tomba! patcher (Steam)",
        "intro": "Makes Steam's Play button open the Tombi port, with the Steam achievements. Run it once; the game "
                 "still starts from Steam as usual. Hold Shift while it starts to open Limited Run's original instead, "
                 "or Ctrl to open the port's launcher.",
        "folder": "Game folder", "change": "Change…", "patch": "Patch", "repatch": "Patch again",
        "restore": "Restore the original", "removeport": "Also delete the port's folder (TombiPort, with its saves)",
        "none": "Tomba! Special Edition was not found in the Steam libraries. Pick its folder with \"Change…\".",
        "notgame": "This folder is not Tomba! Special Edition's (no gamedef.xml or Tomba.exe).",
        "st.original": "Not patched: Steam opens Limited Run's version.",
        "st.patched": "Patched: Steam opens the port (bridge version {0}).",
        "st.reverted": "Steam put the original Tomba.exe back (file check or update). Patch again.",
        "st.broken": "Patched, but {0} is missing. Patch again.",
        "ok.patch": "Done. Start Tomba! from Steam: the first time, the launcher adds Steam's discs and extracts their data.",
        "ok.restore": "Restored: Steam opens Limited Run's version again.",
        "err.busy": "Cannot write {0}: close the game (and the launcher) and try again.",
        "err.perm": "No permission to write in the game folder. Run the patcher as administrator.",
        "err.payload": "Files of the patcher are missing ({0}). Download it again.",
        "err.other": "Error: {0}",
        "pick": "Pick the Tomba! folder (steamapps/common/Tomba!)",
        "options": "Options",
        "o.wide": "Widescreen (16:9 or your screen's shape)",
        "o.es": "Improved Spanish translation (on the European disc; the US one is English only)",
        "o.direct": "Start the game directly from Play, without the launcher window",
        "o.prompts": "Button icons in the texts:",
        "p.auto": "Auto (from the controller)", "p.playstation": "PlayStation", "p.xbox": "Xbox", "p.nintendo": "Nintendo",
        "o.note": "The other options (renderer, controls...) are in the launcher: hold Ctrl when the game starts.",
    },
}


def _text(path, n=-1, enc="utf-8"):
    with open(path, encoding=enc, errors="replace") as f:
        return f.read(n)


def lang():
    try:
        if os.name == "nt":
            code = locale.windows_locale.get(ctypes.windll.kernel32.GetUserDefaultUILanguage(), "")
        else:
            code = (locale.getlocale()[0] or os.environ.get("LANG", ""))
    except (AttributeError, OSError, ValueError):
        code = ""
    return "es" if code.lower().startswith(("es", "ca", "gl", "eu")) else "en"


L = lang()


def tr(key, *a):
    return TEXT[L][key].format(*a)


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
def bridge_version(path):
    """The bridge's version number when path is the bridge, else None."""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError:
        return None
    i = data.find(BRIDGE_MARK)
    if i < 0:
        return None
    m = re.match(rb"(\d+)", data[i + len(BRIDGE_MARK):i + len(BRIDGE_MARK) + 8])
    return int(m.group(1)) if m else 0


def state(d):
    """('original' | 'patched' | 'reverted' | 'broken', detail)."""
    exe, orig = os.path.join(d, "Tomba.exe"), os.path.join(d, ORIGINAL)
    v = bridge_version(exe)
    if v is None:
        return ("reverted", "") if os.path.isfile(orig) else ("original", "")
    for need in (orig, os.path.join(d, PORT_DIR, "tombi-port.exe")):
        if not os.path.isfile(need):
            return "broken", os.path.relpath(need, d)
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


def patch(d, payload=None, options=None):
    payload = payload or payload_dir()
    bridge, launcher = os.path.join(payload, "Tomba.exe"), os.path.join(payload, "tombi-port.exe")
    for f in (bridge, launcher):
        if not os.path.isfile(f):
            raise PatchError(tr("err.payload", os.path.basename(f)))
    if bridge_version(bridge) is None:
        raise PatchError(tr("err.payload", "Tomba.exe"))
    if not is_game_dir(d):
        raise PatchError(tr("notgame"))
    exe, orig = os.path.join(d, "Tomba.exe"), os.path.join(d, ORIGINAL)
    if bridge_version(exe) is None:              # Limited Run's exe (first time, or put back by Steam): keep it
        _copy(exe, orig)
    elif not os.path.isfile(orig):
        raise PatchError(tr("st.broken", ORIGINAL))
    port = os.path.join(d, PORT_DIR)
    try:
        os.makedirs(port, exist_ok=True)
    except PermissionError as e:
        raise PatchError(tr("err.perm")) from e
    _copy(launcher, os.path.join(port, "tombi-port.exe"))
    aid = app_id(d)
    if aid:
        with open(os.path.join(port, "steam_appid.txt"), "w") as f:
            f.write("%d\n" % aid)
    set_options(d, **(options or get_options(d)))
    _let_users_write(port)
    _copy(bridge, exe)                           # last: until here Steam still opens a working game


# ---- options: written into the launcher's settings (TombiPort/tombi-port.json, tools/port_launcher.py)
SETTINGS = "tombi-port.json"


def _settings(d):
    try:
        with open(os.path.join(d, PORT_DIR, SETTINGS), encoding="utf-8") as f:
            s = json.load(f)
        return s if isinstance(s, dict) else {}
    except (OSError, ValueError):
        return {}


def get_options(d):
    """{'wide', 'spanish', 'direct', 'prompts'}: what the launcher's settings say, or the defaults before the first patch."""
    s = _settings(d)
    if not s:
        return {"wide": True, "spanish": L == "es", "direct": True, "prompts": "auto"}
    return {"wide": s.get("aspect") not in (None, "tv", "square", "4:3"),
            "spanish": str(s.get("lang")) == "5" and bool(s.get("patch_on")),
            "direct": bool(s.get("steam_direct")),
            "prompts": s.get("prompts_style") or "auto"}


def set_options(d, wide=True, spanish=False, direct=True, prompts=None):
    """The options in the launcher's settings (the rest of the file is kept; prompts None: left as it is)."""
    s = _settings(d)
    if prompts in PROMPTS:
        s["prompts_style"] = prompts
    s["aspect"] = "auto" if wide else "tv"
    if spanish:
        s["lang"], s["patch_on"] = 5, True
        s.pop("patch", None)            # the launcher puts back its bundled improved translation
    elif str(s.get("lang")) == "5":
        s["lang"], s["patch_on"] = 0, False
    s["steam_direct"] = bool(direct)
    path = os.path.join(d, PORT_DIR, SETTINGS)
    try:
        with open(path + ".new", "w", encoding="utf-8") as f:
            json.dump(s, f, indent=1)
        os.replace(path + ".new", path)
    except PermissionError as e:
        raise PatchError(tr("err.busy", SETTINGS)) from e


def restore(d, remove_port=False):
    exe, orig = os.path.join(d, "Tomba.exe"), os.path.join(d, ORIGINAL)
    if bridge_version(exe) is not None:
        if not os.path.isfile(orig):
            raise PatchError(tr("st.broken", ORIGINAL))
        _copy(orig, exe)
    if os.path.isfile(orig) and bridge_version(exe) is None:
        try:
            os.remove(orig)
        except OSError:
            pass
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
    cw, ces, cdir = QCheckBox(tr("o.wide")), QCheckBox(tr("o.es")), QCheckBox(tr("o.direct"))
    for c in (cw, ces, cdir):
        v.addWidget(c)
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
        brestore.setEnabled(ok and st in ("patched", "broken", "reverted"))
        remove.setVisible(ok and os.path.isdir(os.path.join(d, PORT_DIR)))
        if ok and not msg:
            o = get_options(d)
            cw.setChecked(o["wide"])
            ces.setChecked(o["spanish"])
            cdir.setChecked(o["direct"])
            i = cprompt.findData(o["prompts"])
            cprompt.setCurrentIndex(max(i, 0))
        for c in (cw, ces, cdir, cprompt):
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
                patch(d, options={"wide": cw.isChecked(), "spanish": ces.isChecked(), "direct": cdir.isChecked(),
                                  "prompts": cprompt.currentData()})
            else:
                restore(d, remove.isChecked())
        except PatchError as e:
            if str(e) == tr("err.perm") and os.name == "nt" and not is_admin():
                args = ["--" + action, d] + (["--remove-port"] if action == "restore" and remove.isChecked() else [])
                if action == "patch":
                    args += ["--options", ",".join([k for k, c in (("wide", cw), ("spanish", ces), ("direct", cdir))
                                                    if c.isChecked()] + ["prompts=" + cprompt.currentData()])]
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
    if "--options" in a:                  # --options wide,spanish,direct (the ones on; the others off)
        i = a.index("--options")
        on = set(a[i + 1].split(",")) if i + 1 < len(a) else set()
        options = {k: k in on for k in ("wide", "spanish", "direct")}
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
