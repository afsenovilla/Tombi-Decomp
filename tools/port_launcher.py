#!/usr/bin/env python3
"""Launcher of the native-pointer port (tombi-port.exe, docs/PORT.md "M3 phase 3" / "Mods" / "Game library"): a window
with a library of the player's own disc images (.bin/.cue/.iso/.chd of Tombi! PAL SCES-01331 / SCES-01330 or Tomba!
USA SCUS-94236; tools/game_library.py identifies them and runs each with the port binary of its version), a save
folder, the window options and
the mods, and a Play button that runs tombi-pc.exe --window with those options.  Qt (PySide6) like the save editor
(tools/tombi_save_editor.py, opened from it with Edit save...), the tools/i18n.py catalogs of tombi-gfx / tombi-text.  No game data is bundled: the disc is checked (MAIN0.EXE extracted next to
tombi-port.json, the saved settings, and compared by sha1) before the first run, and the disc is then extracted
once into data/ next to the launcher (tools/extract_data.py): the game runs with --data and no longer needs the
image (the disc field is optional while data/ is valid for the same MAIN0.EXE).

  python3 tools/port_launcher.py             # from a checkout: uses build/port2-win/tombi2.exe (Windows) or build/port2/tombi2 (Linux)
  pyinstaller --onefile --windowed --name tombi-port ... tools/port_launcher.py   (.github/workflows/port2-exe.yml)
"""
import hashlib, re, json, os, shutil, struct, subprocess, sys, threading

try:
    from PySide6.QtCore import Qt, QTimer, QObject, Signal, QEvent, QSize, QRect, QRectF, QPointF, QUrl
    from PySide6.QtGui import QIcon, QPixmap, QPainter, QColor, QPen, QFont, QFontMetricsF, QFontDatabase, QPainterPath, \
        QPalette, QGuiApplication, QImage, QLinearGradient, QDesktopServices
    from PySide6.QtWidgets import QApplication, QMainWindow, QWidget, QFrame, QLabel, QPushButton, QToolButton, QAbstractButton, \
        QHBoxLayout, QVBoxLayout, QGridLayout, QLineEdit, QComboBox, QCheckBox, QRadioButton, QButtonGroup, QSpinBox, \
        QAbstractSpinBox, QProgressBar, QPlainTextEdit, QScrollArea, QStackedWidget, QFileDialog, QMessageBox, \
        QInputDialog, QDialog, QColorDialog, QSizePolicy, QStyleFactory, QLayout, QSlider, QProgressDialog
except ImportError as _e:       # running from source without Qt
    sys.exit("tombi-port launcher: PySide6 is needed (pip install PySide6-Essentials): %s" % _e)

import i18n
from i18n import tr
# the port launcher speaks English unless the player picked a language in it (i18n.selector saves the choice)
if i18n.load_settings().get("language") not in i18n.LANGS:
    i18n.set_language("en", save=False)
import port_mods as M
import prompt_custom as PC
import extract_data as X
import data_patch as DP
import game_library as GL
import launcher_look as LL
import launcher_skin as LS
import disc_archive as DA
import shader_presets as SHP

MAIN0_SHA1 = "bec8dc5f4116f5e497f2337eef8c523ff6dee8fc"     # EXE/MAIN0.EXE of SCES-01331 / SCES-01330 Rev 1 (August 1998; .github/workflows/report.yml)
REV0_SHA1 = "118459cef9b3747f57b13a498c475ffb8ab512ec"      # EXE/MAIN0.EXE of SCES-01331 / SCES-01330 Rev 0 (July 1998; Steam's image): tombi-pc-rev0
# the languages of the disc's boot menu: EXE/MAINn.EXE (tombi2 --lang N, docs/PORT.md "Languages")
GAME_LANGS = [(0, "English"), (5, "Español"), (1, "Français"), (2, "Deutsch"), (3, "Italiano"), (4, "Nederlands"),
              (6, "Português"), (7, "Svenska"), (8, "Dansk")]   # the nine MAINn.EXE of the PAL disc (1..4 are not in its boot menu)


# Languages the disc does not have, in testing (docs/PORT.md "Testing languages"): the English game (--lang 0) with a
# bundled text patch tombi-pc applies in memory (--text-patch patches/<name>.tpatch), the recipe of its graphics, which
# tombi-pc rebuilds from the disc at startup (--gfx-recipe patches/<name>.tbtr, tools/tbtx_recipe.py) and --gfx-loc.
# A language with a dubbed intro also brings patches/<key>_intro.wav, played in place of the audio of the old man's
# intro movie (--movie-audio 100_B=FILE on PAL Rev 1 / Rev 0, 100US=FILE on USA: the same English audio on the three
# discs, docs/PORT.md "Testing languages").
# (key of the "test_lang" setting, name shown, patch name)
TEST_LANGS = [("pl", "Polski", "pl_test"), ("hy", "Հայերեն", "hy_test"), ("ru", "Русский", "ru_test")]

UI_TO_GAME_LANG = {"en": 0, "fr": 1, "de": 2, "it": 3, "nl": 4, "es": 5, "pt": 6, "sv": 7, "da": 8}
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

i18n.add({
    "es": {
        "l.lang": "Idioma del juego:",
        "title": "Tombi! - port nativo", "tab.play": "Jugar", "tab.mods": "Mods", "tab.controls": "Controles",
        "l.disc": "Imagen del disco (.bin / .cue / .iso / .chd / .zip / .7z; se extrae una vez a la carpeta data/):", "b.browse": "Elegir...", "l.savedir": "Carpeta de partidas guardadas:", "b.saveimp": "Importar partida…", "b.saveexp": "Exportar partida…", "s.saverun": "Cierra el juego antes de importar o exportar partidas.", "s.saveimpok": "Partida importada", "s.saveexpok": "Tarjeta exportada a {}", "s.saveerr": "No se pudo importar/exportar: {}", "s.saveask": "¿Importar este archivo en la tarjeta del port ({})?\nUna tarjeta completa sustituye a la actual (se guarda una copia en backup/).\nSi ya hay una partida con el mismo nombre, se pregunta si reemplazarla.", "s.saveexpq": "¿Exportar solo una partida como .mcs? (No = tarjeta completa .mcd)",
        "l.scale": "Tamaño de la ventana:", "l.fullscreen": "Pantalla completa (F11 en el juego)", "l.hz": "Velocidad:",
        "l.ires": "Resolución interna (solo OpenGL):", "r.ires1": "1x (original)",
        "l.renderer": "Dibujado:", "r.gl": "OpenGL (tarjeta gráfica)", "r.soft": "Software (CPU, más lento)", "l.aspect": "Imagen:", "a.tv": "4:3 (como en la tele)", "a.sq": "Píxeles cuadrados", "a.w16": "16:9 panorámica", "a.w21": "21:9", "a.w32": "32:9", "a.auto": "Auto (llena la pantalla)", "l.zoom": "Alejar cámara", "l.zoomhint": "Más imagen por arriba y por los lados, como si la cámara estuviera más lejos; la pantalla sigue llena. 1 a 4: cuánto. En la partida, L2 (o la tecla A) lo activa y lo quita; si aquí está apagado, usa el nivel 4. En unas pocas salas la cámara no puede alejarse y se ven franjas negras arriba y abajo.",
        "ft.image": "Imágenes",
        "c.texpack": "Pack de texturas (HD) · experimental", "l.texpack": "Carpeta del pack (déjalo vacío para usar las texturas originales). Solo con OpenGL.",
        "b.dumpall": "Volcar todas las texturas", "b.openfolder": "Abrir carpeta",
        "l.texpack.d": "Pulsa «Volcar todas las texturas» para exportar las texturas del juego a la carpeta texture_dump. Edítalas o reescálalas (2x, 4x…) manteniendo el nombre del archivo y elige esa carpeta como pack.",
        "s.dumpall": "Volcando texturas… {}%", "s.dumpallok": "Listo: {} texturas en {}", "s.dumpallfail": "No se pudo volcar: {}",
        "l.pad": "Mando: cualquier mando compatible con SDL2 (Xbox, PS4/PS5, Switch Pro) se usa automáticamente; teclado: cursores, X = Cruz, Z = Cuadrado, S = Triángulo, D = Círculo, Q/W = L1/R1, A/E = L2/R2, Intro = Start, Retroceso = Select.",
        "b.play": "Jugar", "b.extracting": "Extrayendo... {0}%", "l.extracting": "Extrayendo los archivos del disco (solo la primera vez). Espera a que termine para jugar.", "b.stop": "Cerrar el juego", "b.copylog": "Copiar el registro", "s.copied": "Registro copiado al portapapeles ({0} líneas).", "l.autostart": "Empezar partida nueva automáticamente (pulsa Start en el título)",
        "s.nodisc": "Elige tu imagen del disco.", "s.checking": "Comprobando el disco...", "s.ok": "Disco compatible: {0}, MAIN0.EXE verificado (sha1).",
        "s.extracting": "Extrayendo el disco a {0}... {1}% ({2})", "s.dataok": "Datos del juego listos en {0} ({1} archivos): la imagen del disco ya no hace falta.",
        "s.extractfail": "No se pudo extraer el disco: {0}", "s.nodata": "Elige tu imagen del disco: se extrae una vez a la carpeta data/ y el juego ya no la necesita.",
        "s.badsha": "Disco NO compatible: {0} (sha1 de MAIN0.EXE {1}). El port solo funciona con Tombi! PAL Rev 1 (SCES-01331 o SCES-01330, agosto de 1998); puede fallar.",
        "s.noexe": "No se encuentra EXE/MAIN0.EXE en la imagen: no es un disco de Tombi! PAL.", "s.notiso": "No es una imagen ISO9660: {0}",
        "s.running": "Jugando... (cerrar la ventana del juego termina)", "s.ended": "El juego terminó (código {0}). Registro: {1}",
        "s.nobin": "No se encuentra el binario del port ({0}). Compílalo (docs/PORT.md) o usa el exe distribuido.",
        "l.log": "Últimas líneas del registro del port:", "l.modshelp": "Cada mod es una opción del port (--poke, --hz...); se guardan en tombi-port.json.",
        "l.key": "Tecla", "b.defaults": "Valores por defecto", "l.cmd": "Comando:",
        "l.patch": "Parche de texto:", "b.nopatch": "Quitar",
        "l.patchhelp": "Un parche *.tombipatch.json (tombi-text, «Generar parche») se aplica a la carpeta data/ al pulsar Jugar; los originales se guardan en data/.orig/ y se restauran al quitarlo o cambiarlo. Incluido: {0}.",
        "l.patchnone": "ninguno", "s.patching": "Aplicando el parche de texto «{0}» a data/...",
        "s.patchok": "Parche de texto «{0}» aplicado ({1} archivos de data/; {2}).", "s.patchon": "Parche de texto activo: «{0}».",
        "s.patchoff": "Parche de texto quitado: data/ vuelve a tener los archivos originales ({0}).",
        "s.patchfail": "No se pudo aplicar el parche de texto: {0}", "s.patchmissing": "No se encuentra el parche de texto: {0}",
        "s.patchnodata": "El parche de texto se aplica cuando el disco está extraído en data/ (elige la imagen del disco).",
        "s.patchchk.disc": "sha1 del disco comprobado", "s.patchchk.main0": "comprobado MAIN0.EXE de data/; elige la imagen .bin para comprobar también el sha1 del disco",
        "s.patchmoved": "{0} archivos crecieron más que su sitio en el disco y se movieron al final (se leen con la tabla de archivos del idioma)",
    },
    "en": {
        "l.lang": "Game language:",
        "title": "Tombi! - native port", "tab.play": "Play", "tab.mods": "Mods", "tab.controls": "Controls",
        "l.disc": "Disc image (.bin / .cue / .iso / .chd / .zip / .7z; extracted once into the data/ folder):", "b.browse": "Browse...", "l.savedir": "Save folder (memory cards):", "b.saveimp": "Import save…", "b.saveexp": "Export save…", "s.saverun": "Close the game before importing or exporting saves.", "s.saveimpok": "Save imported", "s.saveexpok": "Card exported to {}", "s.saveerr": "Import/export failed: {}", "s.saveask": "Import this file into the port's memory card ({})?\nA whole card replaces the current one (a copy is kept in backup/).\nIf a save with the same name is there, you are asked whether to replace it.", "s.saveexpq": "Export a single save as .mcs? (No = whole card .mcd)",
        "l.scale": "Window size:", "l.fullscreen": "Fullscreen (F11 in game)", "l.hz": "Speed:",
        "l.ires": "Internal resolution (OpenGL only):", "r.ires1": "1x (original)",
        "l.renderer": "Renderer:", "r.gl": "OpenGL (graphics card)", "r.soft": "Software (CPU, slower)", "l.aspect": "Picture:", "a.tv": "4:3 (as on a TV)", "a.sq": "Square pixels", "a.w16": "16:9 widescreen", "a.w21": "21:9", "a.w32": "32:9", "a.auto": "Auto (fill the display)", "l.zoom": "Zoom out", "l.zoomhint": "More picture above and at the sides, as if the camera were further away; the screen stays filled. 1 to 4: how much. In the game, L2 (or the A key) turns it on and off; with it off here, it uses level 4. In a few rooms the camera cannot move back and black bars show above and below.",
        "ft.image": "Images",
        "c.texpack": "Texture pack (HD) · experimental", "l.texpack": "Pack folder (leave empty for the original textures). OpenGL only.",
        "b.dumpall": "Dump all textures", "b.openfolder": "Open folder",
        "l.texpack.d": "Press “Dump all textures” to export the game's textures to the texture_dump folder. Edit or upscale them (2x, 4x…) keeping the file names, then choose that folder as the pack.",
        "s.dumpall": "Dumping textures… {}%", "s.dumpallok": "Done: {} textures in {}", "s.dumpallfail": "Could not dump: {}",
        "l.pad": "Controller: any SDL2-compatible pad (Xbox, PS4/PS5, Switch Pro) is used automatically; keyboard: arrows, X = Cross, Z = Square, S = Triangle, D = Circle, Q/W = L1/R1, A/E = L2/R2, Enter = Start, Backspace = Select.",
        "b.play": "Play", "b.extracting": "Extracting... {0}%", "l.extracting": "Extracting the disc files (first time only). Wait for it to finish to play.", "b.stop": "Close the game", "b.copylog": "Copy log", "s.copied": "Log copied to the clipboard ({0} lines).", "l.autostart": "Start a new game automatically (presses Start on the title)",
        "s.nodisc": "Pick your disc image.", "s.checking": "Checking the disc...", "s.ok": "Compatible disc: {0}, MAIN0.EXE verified (sha1).",
        "s.extracting": "Extracting the disc into {0}... {1}% ({2})", "s.dataok": "Game data ready in {0} ({1} files): the disc image is no longer needed.",
        "s.extractfail": "Could not extract the disc: {0}", "s.nodata": "Pick your disc image: it is extracted once into the data/ folder and the game no longer needs it.",
        "s.badsha": "NOT a compatible disc: {0} (MAIN0.EXE sha1 {1}). The port only runs Tombi! PAL Rev 1 (SCES-01331 or SCES-01330, August 1998); it may fail.",
        "s.noexe": "EXE/MAIN0.EXE not found in the image: not a Tombi! PAL disc.", "s.notiso": "Not an ISO9660 image: {0}",
        "s.running": "Playing... (closing the game window ends it)", "s.ended": "The game ended (code {0}). Log: {1}",
        "s.nobin": "Port binary not found ({0}). Build it (docs/PORT.md) or use the distributed exe.",
        "l.log": "Last lines of the port's log:", "l.modshelp": "Each mod is a port option (--poke, --hz...); they are saved in tombi-port.json.",
        "l.key": "Key", "b.defaults": "Defaults", "l.cmd": "Command:",
        "l.patch": "Text patch:", "b.nopatch": "Clear",
        "l.patchhelp": "A *.tombipatch.json patch (tombi-text, \"Make patch\") is applied to the data/ folder when you press Play; the originals are kept in data/.orig/ and put back when it is cleared or changed. Bundled: {0}.",
        "l.patchnone": "none", "s.patching": "Applying the text patch \"{0}\" to data/...",
        "s.patchok": "Text patch \"{0}\" applied ({1} files of data/; {2}).", "s.patchon": "Text patch active: \"{0}\".",
        "s.patchoff": "Text patch removed: data/ has the original files again ({0}).",
        "s.patchfail": "Could not apply the text patch: {0}", "s.patchmissing": "Text patch not found: {0}",
        "s.patchnodata": "The text patch is applied once the disc is extracted into data/ (pick the disc image).",
        "s.patchchk.disc": "disc sha1 checked", "s.patchchk.main0": "MAIN0.EXE of data/ checked; pick the .bin image to check the disc sha1 too",
        "s.patchmoved": "{0} files grew beyond their place on the disc and were moved to its end (read through the language's own file table)",
    },
})


# ---------------------------------------------------------------------------------------------- files
i18n.add({   # Edit save... (the save editor in a window of the launcher); the other languages: port_launcher_lang.py
    "es": {"b.saveedit": "Editar partida…", "s.editnocard": "Todavía no hay tarjeta de memoria del port:\n{}\nJuega y guarda una vez (o importa una partida) antes de editarla.",
           "s.editnoqt": "El editor de partidas necesita PySide6 (pip install PySide6-Essentials): {}", "s.editrun": "cierra el juego antes de guardar",
           "s.editopen": "Cierra el editor de partidas antes de jugar."},
    "en": {"b.saveedit": "Edit save…", "s.editnocard": "There is no port memory card yet:\n{}\nPlay and save once (or import a save) before editing it.",
           "s.editnoqt": "The save editor needs PySide6 (pip install PySide6-Essentials): {}", "s.editrun": "close the game before saving",
           "s.editopen": "Close the save editor before playing."},
})
i18n.add({   # Import save...: a save with the same name already on the card (save_import.Conflict)
    "es": {"t.savedup": "Ya existe la partida", "b.savereplace": "Reemplazar", "b.saveslot": "Guardar en otra ranura",
           "b.savecancel": "Cancelar"},
    "en": {"t.savedup": "Save already there", "b.savereplace": "Replace", "b.saveslot": "Save to another slot",
           "b.savecancel": "Cancel"},
})
i18n.add({   # a disc inside a .zip / .7z (tools/disc_archive.py), or a file that is no disc image
    "es": {"s.unpacking": "Descomprimiendo {0}… {1} %",
           "s.a.notimage": "«{0}» no es una imagen de disco de PlayStation. Elige la imagen de tu disco: .bin (con su .cue), .iso, .chd, o un .zip / .7z que la contenga.",
           "s.a.rar": "«{0}» es un archivo .rar, y el lanzador no puede abrirlo. Descomprímelo antes (o usa un .zip / .7z) y elige la imagen del disco.",
           "s.a.noimage": "«{0}» no contiene ninguna imagen de disco (.bin, .iso, .img o .chd).",
           "s.a.nested": "«{0}» contiene otro archivo comprimido, no una imagen de disco. Descomprímelo antes y elige la imagen.",
           "s.a.files": "«{0}» contiene los archivos sueltos del disco ({1}), no su imagen. El juego necesita la imagen completa: .bin con su .cue, .iso o .chd (también dentro de un .zip / .7z).",
           "s.a.cue": "«{0}» contiene el .cue, pero no la pista de datos que nombra ({1}).",
           "s.a.bad": "No se puede leer «{0}»: {1}. Descomprímelo y elige la imagen del disco.",
           "s.a.space": "No hay espacio libre suficiente para descomprimir «{0}»: hacen falta {1} MB, hay {2} MB."},
    "en": {"s.unpacking": "Unpacking {0}… {1} %",
           "s.a.notimage": "“{0}” is not a PlayStation disc image. Pick the image of your disc: .bin (with its .cue), .iso, .chd, or a .zip / .7z holding one.",
           "s.a.rar": "“{0}” is a .rar archive, which the launcher cannot open. Extract it first (or use a .zip / .7z) and pick the disc image.",
           "s.a.noimage": "“{0}” holds no disc image (.bin, .iso, .img or .chd).",
           "s.a.nested": "“{0}” holds another archive, not a disc image. Extract it first and pick the image.",
           "s.a.files": "“{0}” holds the disc’s loose files ({1}), not its image. The game needs the whole image: .bin with its .cue, .iso or .chd (inside a .zip / .7z too).",
           "s.a.cue": "“{0}” holds the .cue sheet but not the data track it names ({1}).",
           "s.a.bad": "“{0}” cannot be read: {1}. Extract it and pick the disc image.",
           "s.a.space": "Not enough free space to unpack “{0}”: {1} MB needed, {2} MB free."},
    "fr": {"s.unpacking": "Décompression de {0}… {1} %",
           "s.a.notimage": "« {0} » n'est pas une image de disque PlayStation. Choisissez l'image de votre disque : .bin (avec son .cue), .iso, .chd, ou un .zip / .7z qui la contient.",
           "s.a.rar": "« {0} » est une archive .rar, que le lanceur ne sait pas ouvrir. Décompressez-la d'abord (ou utilisez un .zip / .7z) et choisissez l'image du disque.",
           "s.a.noimage": "« {0} » ne contient aucune image de disque (.bin, .iso, .img ou .chd).",
           "s.a.nested": "« {0} » contient une autre archive, pas une image de disque. Décompressez-la d'abord et choisissez l'image.",
           "s.a.files": "« {0} » contient les fichiers du disque ({1}), pas son image. Le jeu a besoin de l'image complète : .bin avec son .cue, .iso ou .chd (aussi dans un .zip / .7z).",
           "s.a.cue": "« {0} » contient le .cue, mais pas la piste de données qu'il désigne ({1}).",
           "s.a.bad": "Impossible de lire « {0} » : {1}. Décompressez-le et choisissez l'image du disque.",
           "s.a.space": "Pas assez d'espace libre pour décompresser « {0} » : {1} Mo nécessaires, {2} Mo libres."},
    "de": {"s.unpacking": "{0} wird entpackt… {1} %",
           "s.a.notimage": "„{0}“ ist kein PlayStation-Disc-Image. Wähle das Image deiner Disc: .bin (mit ihrer .cue), .iso, .chd oder ein .zip / .7z, das es enthält.",
           "s.a.rar": "„{0}“ ist ein .rar-Archiv, das der Launcher nicht öffnen kann. Entpacke es zuerst (oder nimm ein .zip / .7z) und wähle das Disc-Image.",
           "s.a.noimage": "„{0}“ enthält kein Disc-Image (.bin, .iso, .img oder .chd).",
           "s.a.nested": "„{0}“ enthält ein weiteres Archiv, kein Disc-Image. Entpacke es zuerst und wähle das Image.",
           "s.a.files": "„{0}“ enthält die einzelnen Dateien der Disc ({1}), nicht ihr Image. Das Spiel braucht das ganze Image: .bin mit ihrer .cue, .iso oder .chd (auch in einem .zip / .7z).",
           "s.a.cue": "„{0}“ enthält die .cue, aber nicht den Datentrack, den sie nennt ({1}).",
           "s.a.bad": "„{0}“ kann nicht gelesen werden: {1}. Entpacke es und wähle das Disc-Image.",
           "s.a.space": "Nicht genug freier Speicher zum Entpacken von „{0}“: {1} MB nötig, {2} MB frei."},
    "it": {"s.unpacking": "Decompressione di {0}… {1} %",
           "s.a.notimage": "«{0}» non è un'immagine di disco PlayStation. Scegli l'immagine del tuo disco: .bin (con il suo .cue), .iso, .chd, oppure un .zip / .7z che la contiene.",
           "s.a.rar": "«{0}» è un archivio .rar, che il launcher non sa aprire. Estrailo prima (o usa un .zip / .7z) e scegli l'immagine del disco.",
           "s.a.noimage": "«{0}» non contiene nessuna immagine di disco (.bin, .iso, .img o .chd).",
           "s.a.nested": "«{0}» contiene un altro archivio, non un'immagine di disco. Estrailo prima e scegli l'immagine.",
           "s.a.files": "«{0}» contiene i file sciolti del disco ({1}), non la sua immagine. Il gioco ha bisogno dell'immagine completa: .bin con il suo .cue, .iso o .chd (anche dentro un .zip / .7z).",
           "s.a.cue": "«{0}» contiene il .cue, ma non la traccia dati che indica ({1}).",
           "s.a.bad": "Impossibile leggere «{0}»: {1}. Estrailo e scegli l'immagine del disco.",
           "s.a.space": "Spazio libero insufficiente per decomprimere «{0}»: servono {1} MB, liberi {2} MB."},
    "nl": {"s.unpacking": "{0} uitpakken… {1} %",
           "s.a.notimage": "‘{0}’ is geen PlayStation-disc-image. Kies de image van je disc: .bin (met de .cue), .iso, .chd, of een .zip / .7z waarin die zit.",
           "s.a.rar": "‘{0}’ is een .rar-archief, dat de launcher niet kan openen. Pak het eerst uit (of gebruik een .zip / .7z) en kies de disc-image.",
           "s.a.noimage": "‘{0}’ bevat geen disc-image (.bin, .iso, .img of .chd).",
           "s.a.nested": "‘{0}’ bevat nog een archief, geen disc-image. Pak het eerst uit en kies de image.",
           "s.a.files": "‘{0}’ bevat de losse bestanden van de disc ({1}), niet de image. De game heeft de hele image nodig: .bin met de .cue, .iso of .chd (ook in een .zip / .7z).",
           "s.a.cue": "‘{0}’ bevat de .cue, maar niet het datatrack dat die noemt ({1}).",
           "s.a.bad": "‘{0}’ kan niet worden gelezen: {1}. Pak het uit en kies de disc-image.",
           "s.a.space": "Niet genoeg vrije ruimte om ‘{0}’ uit te pakken: {1} MB nodig, {2} MB vrij."},
    "pt": {"s.unpacking": "A descomprimir {0}… {1} %",
           "s.a.notimage": "«{0}» não é uma imagem de disco de PlayStation. Escolhe a imagem do teu disco: .bin (com o seu .cue), .iso, .chd, ou um .zip / .7z que a contenha.",
           "s.a.rar": "«{0}» é um arquivo .rar, que o lançador não consegue abrir. Descomprime-o primeiro (ou usa um .zip / .7z) e escolhe a imagem do disco.",
           "s.a.noimage": "«{0}» não contém nenhuma imagem de disco (.bin, .iso, .img ou .chd).",
           "s.a.nested": "«{0}» contém outro arquivo comprimido, não uma imagem de disco. Descomprime-o primeiro e escolhe a imagem.",
           "s.a.files": "«{0}» contém os ficheiros soltos do disco ({1}), não a sua imagem. O jogo precisa da imagem completa: .bin com o seu .cue, .iso ou .chd (também dentro de um .zip / .7z).",
           "s.a.cue": "«{0}» contém o .cue, mas não a pista de dados que ele indica ({1}).",
           "s.a.bad": "Não é possível ler «{0}»: {1}. Descomprime-o e escolhe a imagem do disco.",
           "s.a.space": "Não há espaço livre suficiente para descomprimir «{0}»: são precisos {1} MB, há {2} MB."},
    "sv": {"s.unpacking": "Packar upp {0}… {1} %",
           "s.a.notimage": "”{0}” är ingen PlayStation-skivavbild. Välj avbilden av din skiva: .bin (med sin .cue), .iso, .chd eller en .zip / .7z som innehåller den.",
           "s.a.rar": "”{0}” är ett .rar-arkiv, som startprogrammet inte kan öppna. Packa upp det först (eller använd en .zip / .7z) och välj skivavbilden.",
           "s.a.noimage": "”{0}” innehåller ingen skivavbild (.bin, .iso, .img eller .chd).",
           "s.a.nested": "”{0}” innehåller ett annat arkiv, ingen skivavbild. Packa upp det först och välj avbilden.",
           "s.a.files": "”{0}” innehåller skivans lösa filer ({1}), inte dess avbild. Spelet behöver hela avbilden: .bin med sin .cue, .iso eller .chd (även i en .zip / .7z).",
           "s.a.cue": "”{0}” innehåller .cue-filen men inte dataspåret den anger ({1}).",
           "s.a.bad": "”{0}” kan inte läsas: {1}. Packa upp den och välj skivavbilden.",
           "s.a.space": "Inte tillräckligt med ledigt utrymme för att packa upp ”{0}”: {1} MB behövs, {2} MB ledigt."},
    "da": {"s.unpacking": "Pakker {0} ud… {1} %",
           "s.a.notimage": "“{0}” er ikke et PlayStation-diskaftryk. Vælg aftrykket af din disk: .bin (med dens .cue), .iso, .chd eller en .zip / .7z, der indeholder det.",
           "s.a.rar": "“{0}” er et .rar-arkiv, som starteren ikke kan åbne. Pak det ud først (eller brug en .zip / .7z) og vælg diskaftrykket.",
           "s.a.noimage": "“{0}” indeholder intet diskaftryk (.bin, .iso, .img eller .chd).",
           "s.a.nested": "“{0}” indeholder et andet arkiv, ikke et diskaftryk. Pak det ud først og vælg aftrykket.",
           "s.a.files": "“{0}” indeholder diskens løse filer ({1}), ikke dens aftryk. Spillet skal bruge hele aftrykket: .bin med dens .cue, .iso eller .chd (også i en .zip / .7z).",
           "s.a.cue": "“{0}” indeholder .cue-filen, men ikke det datanummer, den nævner ({1}).",
           "s.a.bad": "“{0}” kan ikke læses: {1}. Pak det ud og vælg diskaftrykket.",
           "s.a.space": "Ikke nok ledig plads til at pakke “{0}” ud: {1} MB kræves, {2} MB ledigt."},
})
i18n.add({   # the update check at start (newer_release); the other languages: port_launcher_lang.py
    "es": {"l.update": "Nueva versión {0}: descargar", "l.updatetip": "Abre la página de la versión en GitHub.",
           "l.checkupdates": "Buscar actualizaciones al abrir"},
    "en": {"l.update": "New version {0}: download", "l.updatetip": "Opens the release page on GitHub.",
           "l.checkupdates": "Check for updates at start"},
})
i18n.add({   # the game library (tools/game_library.py); the other languages: port_launcher_lang.py
    "es": {"c.library": "Juegos", "b.addgame": "Añadir juego…", "b.steamimport": "Importar de Steam",
           "l.steamimport": "Tomba! Special Edition",
           "l.library": "Añade la imagen de cada disco que tengas (.bin / .cue / .iso / .chd / .zip / .7z). Se reconoce por su ejecutable de "
                        "arranque y se extrae una vez a su propia carpeta; el logotipo sale de tu propio disco.",
           "l.addgame": "Tombi! PAL o Tomba! USA",
           "c.options": "Opciones del juego", "l.onlylang": "{0} (el único idioma de este disco)",
           "l.testlang": "{0} (en pruebas)",
           "l.testhint": "Idioma en pruebas: solo están traducidos algunos textos y gráficos, el resto sale en inglés. Se juega sobre el inglés (mismas partidas) y sin parche de texto.",
           "l.unsupported": "{0}: disco reconocido, pero el port todavía no lo ejecuta.",
           "l.unsupported2": "Puedes dejarlo en la biblioteca: se podrá jugar cuando el port lo admita. Las versiones que "
                             "funcionan ahora son Tombi! PAL (SCES-01331 / SCES-01330, revisión de agosto de 1998) y Tomba! USA (SCUS-94236).",
           "l.nopatches": "Todavía no hay traducciones ni parches de texto para la versión {0}.",
           "l.ntscopts": "Los idiomas, la traducción mejorada, los 50 Hz, el contenido cortado y los trucos son de la versión PAL.",
           "lib.unchecked": "Sin comprobar", "lib.unsupported": "Aún no compatible", "lib.ready": "Listo para jugar",
           "lib.toextract": "Falta extraerlo", "lib.noimage": "No se encuentra la imagen", "lib.unknown": "no es un disco de Tombi!",
           "rg.PAL": "PAL", "rg.USA": "USA", "rg.Japan": "Japón",
           "s.busyextract": "Espera a que termine la extracción del disco.",
           "s.notgame": "{0} ({1}, {2}): el port no lo reconoce. Añade un disco de Tombi! PAL o de Tomba! USA.",
           "q.removegame": "¿Quitar {0} de la biblioteca?", "b.removegame": "Quitar de la biblioteca…",
           "q.removedata": "¿Borrar también los archivos extraídos?\n{0}\n(Se vuelven a extraer si añades el disco otra vez.)",
           "s.ok2": "Disco compatible: {0}, {1} verificado (sha1).", "s.pickgame": "Elige un juego de la biblioteca.",
           "s.noimage": "No se encuentra la imagen del disco: {0}", "l.speedntsc": "60 Hz: la velocidad de este juego (NTSC).",
           "l.nomods": "La entrada DEBUG del título solo existe en la versión PAL por ahora."},
    "en": {"c.library": "Games", "b.addgame": "Add game…", "b.steamimport": "Import from Steam",
           "l.steamimport": "Tomba! Special Edition",
           "l.library": "Add the image of each disc you own (.bin / .cue / .iso / .chd / .zip / .7z). It is recognised by its boot "
                        "executable and extracted once into a folder of its own; the logo comes from your own disc.",
           "l.addgame": "Tombi! PAL or Tomba! USA",
           "c.options": "Game options", "l.onlylang": "{0} (the only language of this disc)",
           "l.testlang": "{0} (testing)",
           "l.testhint": "A language in testing: only some texts and graphics are translated, the rest shows in English. It plays over the English game (the same saves), with no text patch.",
           "l.unsupported": "{0}: disc recognised, but the port does not run it yet.",
           "l.unsupported2": "You can keep it in the library: it becomes playable once the port supports it. The versions that "
                             "run now are Tombi! PAL (SCES-01331 / SCES-01330, August 1998 revision) and Tomba! USA (SCUS-94236).",
           "l.nopatches": "No translations or text patches for the {0} version yet.",
           "l.ntscopts": "The languages, the improved translation, 50 Hz, the cut content and the cheats are for the PAL version.",
           "lib.unchecked": "Not checked yet", "lib.unsupported": "Not supported yet", "lib.ready": "Ready to play",
           "lib.toextract": "Needs extracting", "lib.noimage": "Disc image not found", "lib.unknown": "not a Tombi! disc",
           "rg.PAL": "PAL", "rg.USA": "USA", "rg.Japan": "Japan",
           "s.busyextract": "Wait for the disc extraction to finish.",
           "s.notgame": "{0} ({1}, {2}): the port does not know this disc. Add a Tombi! PAL or Tomba! USA disc.",
           "q.removegame": "Remove {0} from the library?", "b.removegame": "Remove from the library…",
           "q.removedata": "Delete the extracted files too?\n{0}\n(They are extracted again if you add the disc again.)",
           "s.ok2": "Compatible disc: {0}, {1} verified (sha1).", "s.pickgame": "Pick a game of the library.",
           "s.noimage": "Disc image not found: {0}", "l.speedntsc": "60 Hz: this game's own speed (NTSC).",
           "l.nomods": "The title DEBUG entry is PAL-only for now."},
})


def app_dir():
    """Folder of the launcher: next to the exe when frozen (settings, MAIN0.EXE, log), else the repo's build/."""
    if getattr(sys, "frozen", False):
        return os.path.dirname(os.path.abspath(sys.executable))
    d = os.path.join(ROOT, "build", "launcher")
    os.makedirs(d, exist_ok=True)
    return d


def bin_dir():
    """Where tombi2(.exe) and SDL2.dll live: the PyInstaller bundle, else the build tree."""
    if getattr(sys, "_MEIPASS", None):
        return sys._MEIPASS
    if os.name == "nt":
        return os.path.join(ROOT, "build", "port2-win")
    return os.path.join(ROOT, "build", "port2")


def game_binary(sha1=None):
    """The port binary of the selected game's version (game_library.VERSIONS "binary": tombi-pc for PAL, tombi-pc-usa for
    USA; + .exe on Windows) in the bundle, else the checkout's CMake tree of that version (build/port2[-win] for PAL,
    build/port2-scus94236[-win] for USA: tombi2)."""
    v = GL.version_of(sha1 or current_sha1()) or GL.VERSIONS[GL.PAL_SHA1]
    pal = v is GL.VERSIONS[GL.PAL_SHA1]
    name = v["binary"] or "tombi-pc"
    if not pal and not getattr(sys, "_MEIPASS", None) \
            and not os.path.isfile(os.path.join(bin_dir(), name + (".exe" if os.name == "nt" else ""))):
        tree = os.path.join(ROOT, "build", v["build_dir"] + ("-win" if os.name == "nt" else ""))
        return os.path.join(tree, "tombi2.exe" if os.name == "nt" else "tombi2")
    if os.name == "nt":         # tombi-pc.exe: the game (the CMake target is still called tombi2); older bundles: tombi2.exe
        p = os.path.join(bin_dir(), name + ".exe")
        return p if os.path.isfile(p) or not pal else os.path.join(bin_dir(), "tombi2.exe")
    p = os.path.join(bin_dir(), name)     # the Linux bundle (release asset tombi-port); the build tree: tombi2
    if not os.path.isfile(p):
        return p if not pal else os.path.join(bin_dir(), "tombi2")
    if not os.access(p, os.X_OK):               # (PyInstaller extraction may drop the exec bit)
        try:
            os.chmod(p, 0o755)
        except OSError:
            pass
    return p


def settings_file():
    """Path of the launcher's settings."""
    return os.path.join(app_dir(), "tombi-port.json")


# The selected game of the library (App.select_game): its data folder (next to the launcher) and the sha1 of its game
# executable (game_library.VERSIONS). Before any game is known: data/ and the PAL version (an older launcher's setup).
CURRENT = {"data": "data", "sha1": ""}


def current_sha1():
    """SHA-1 of the current game's executable."""
    return CURRENT.get("sha1") or GL.PAL_SHA1


def has(feature):
    """The selected game's version offers this launcher option (game_library FEATURES: lang, patch, hz, cut, ...)."""
    return GL.has(current_sha1(), feature)


def data_dir():
    """Where the selected game's disc is extracted once (tools/extract_data.py): data/ next to the launcher for the
    first PAL disc (as always), data-<serial>/ for the others; tombi2 reads it with --data."""
    return os.path.join(app_dir(), CURRENT.get("data") or "data")


def version_save_dir(savedir):
    """The folder of the selected game's memory card: the save folder as set (empty = the port's default, next to
    data/) for PAL; the version's own subfolder of it for another release (game_library VERSIONS "save_sub": USA
    saves_usa/, as files/saves_usa on Android), so each game keeps its own tombi_mc0.mcd.  "" = the port's default."""
    sub = (GL.version_of(current_sha1()) or {}).get("save_sub") or ""
    if not sub:
        return savedir
    return os.path.join(savedir or app_dir(), sub)


def art_cache(serial):
    """The card art rebuilt from the player's own disc (game_library.make_art): library/<serial>/ next to the launcher."""
    return os.path.join(app_dir(), "library", serial or "unknown")


def civ_dir():
    """Cache of the rebuilt cut towns (--civ-town / --civ-route): maps/ (tools/civ_rebuild.py) and wfm/
    (tools/civ_test_data.py), generated from data/ by the launcher; next to data/, never in the repo.  One per data
    folder: civ_cache/ for data/, civ_cache-<serial>/ for data-<serial>/ (PAL Rev 0)."""
    d = CURRENT.get("data") or "data"
    return os.path.join(app_dir(), "civ_cache" + (d[4:] if d.startswith("data-") else ""))


CIV_SOURCES = ("civ_rebuild.py", "civ_rebuild_layout.json", "civ_test_data.py", "area000.py", "topdown.py")


def civ_stamp():
    """What the cache was built from: the generator sources (bundled layout + build id when frozen) and data/'s MAIN0."""
    h = hashlib.sha1(b"civ-cache 3")   # 2: one WFM bank per language (civ_MFNTnn0<letter>.WFM); 3: AREA16/17 scene lines
    here = getattr(sys, "_MEIPASS", None) or os.path.dirname(os.path.abspath(__file__))
    for n in CIV_SOURCES:
        p = os.path.join(here, n)
        if os.path.isfile(p):
            h.update(open(p, "rb").read())
    if getattr(sys, "frozen", False):
        h.update(BUILD_ID.encode())
    return "%s %s" % (h.hexdigest(), X.manifest_sha1(data_dir()) or "")


def civ_ready():
    """Tells whether the Village of Civilization files are made and up to date."""
    d = civ_dir()
    try:
        ok = open(os.path.join(d, "stamp.txt"), encoding="utf-8").read().strip() == civ_stamp()
    except OSError:
        return False
    need = [os.path.join(d, "maps", "AREA%d" % a, f) for a in (11, 16, 17) for f in ("map8F.tim", "map8E.bin", "map8F_in.tim")]
    need += [os.path.join(d, "wfm", "civ_MFNT%d0%s.WFM" % (a, L)) for a in (11, 16, 17) for L in "BFGIHSPWD"]
    return ok and all(os.path.isfile(p) for p in need)


def civ_generate(log):
    """Builds civ_dir() from data/ in this process (the frozen launcher has no python to run the scripts with)."""
    import contextlib
    d, data = civ_dir(), data_dir()
    os.environ["TOMBI_FS"] = data              # tools/area000.py reads the extracted disc from here (no image needed:
    os.environ["TOMBI_IMG"] = ""               # the ISO layout comes from data/manifest.txt, the movie from data/MOVIE)
    import area000, topdown, civ_rebuild, civ_test_data
    area000.FS = topdown.FS = data
    area000.IMG = ""
    area000._REC = area000._LISTS = None

    class W:              # print() writes its pieces separately: one log line per newline
        buf = ""

        def write(self, t):
            """Sends the complete lines to the log."""
            self.buf += t
            *lines, self.buf = self.buf.split("\n")
            for line in lines:
                if line.strip():
                    log(line)

        def flush(self):
            """Nothing to do; print() expects it."""
            pass
    with contextlib.redirect_stdout(W()):
        maps, wfm = os.path.join(d, "maps"), os.path.join(d, "wfm")
        os.makedirs(wfm, exist_ok=True)
        try:
            os.remove(os.path.join(d, "stamp.txt"))
        except OSError:
            pass
        civ_test_data.build_all_wfm(data, wfm)     # one bank per language letter (Spanish S, English elsewhere)
        layout = json.load(open(civ_rebuild.LAYOUT, encoding="utf-8"))
        for a in (17, 11, 16):
            civ_rebuild.build(a, layout, {}, maps)
    open(os.path.join(d, "stamp.txt"), "w", encoding="utf-8").write(civ_stamp() + "\n")


def data_ready():
    """sha1 of the game executable (MAIN0.EXE for PAL, the boot exe of the others) of a complete extraction in
    data_dir(), else None."""
    return GL.data_complete(data_dir())


def bundled_patch(name="es_mejorada.tombipatch.json"):
    """patches/<name> (es_mejorada.tombipatch.json by default): bundled in the exe (copied next to it, so the saved path stays
    valid) or in the checkout."""
    src = os.path.join(getattr(sys, "_MEIPASS", None) or ROOT, "patches", name)
    if not os.path.isfile(src):
        return None
    if not getattr(sys, "frozen", False):
        return src
    dst = os.path.join(app_dir(), "patches", name)
    try:
        data = open(src, "rb").read()
        if not os.path.isfile(dst) or open(dst, "rb").read() != data:
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            open(dst, "wb").write(data)
        return dst
    except OSError:
        return src


# The player's own translation (tombi-text "Install in the game" / "Import translation..." below): fixed names next to the
# launcher, the folder tombi2 runs in (cwd); tombi2 loads it by itself and it wins over the bundled improved translation
# (docs/PORT.md "Your own translation file").  With data/ the launcher applies the JSON like any text patch.
TRANSLATION_JSON = "translation.tombipatch.json"
TRANSLATION_TPATCH = "translation.tpatch"


def translation_files(d=None):
    """(json, tpatch) of the installed translation in d (default app_dir()); None for a missing one."""
    d = d or app_dir()
    j, t = os.path.join(d, TRANSLATION_JSON), os.path.join(d, TRANSLATION_TPATCH)
    return (j if os.path.isfile(j) else None), (t if os.path.isfile(t) else None)


def translation_title(d=None):
    """The title of the installed translation (from the JSON, else the .tpatch header), or None."""
    j, t = translation_files(d)
    try:
        if j:
            return json.load(open(j, encoding="utf-8")).get("title") or TRANSLATION_JSON
        if t:
            b = open(t, "rb").read(4096)
            if b[:4] == b"TPCH":
                n = struct.unpack_from("<H", b, 56)[0]
                return b[58:58 + n].decode("utf-8", "replace") or TRANSLATION_TPATCH
    except (OSError, ValueError, struct.error):
        pass
    return None


def import_translation(src, d=None):
    """Copies a translation file (*.tombipatch.json, with its compiled .tpatch twin when it sits beside it, or a .tpatch)
    to the fixed names in d; returns the path the launcher selects. Raises ValueError for a file that is neither."""
    d = d or app_dir()
    j, t = os.path.join(d, TRANSLATION_JSON), os.path.join(d, TRANSLATION_TPATCH)
    if src.lower().endswith(".tpatch"):
        if open(src, "rb").read(4) != b"TPCH":
            raise ValueError("not a .tpatch file (tools/tpatch_build.py)")
        if os.path.abspath(src) != os.path.abspath(t):
            shutil.copyfile(src, t)
        if os.path.isfile(j):
            os.remove(j)            # an older JSON would win over the new .tpatch
        return t
    try:
        p = json.load(open(src, encoding="utf-8"))
    except (OSError, ValueError) as e:
        raise ValueError(str(e))
    if not isinstance(p, dict) or p.get("format") != "tombi-text-patch":
        raise ValueError("not a Tombi translation file (*.tombipatch.json)")
    if os.path.abspath(src) != os.path.abspath(j):
        shutil.copyfile(src, j)
    twin = src[:-len(".tombipatch.json")] + ".tpatch" if src.endswith(".tombipatch.json") else os.path.splitext(src)[0] + ".tpatch"
    if os.path.isfile(twin):
        if os.path.abspath(twin) != os.path.abspath(t):
            shutil.copyfile(twin, t)
    elif os.path.isfile(t):
        os.remove(t)                # compiled from another JSON: tombi2 would refuse it anyway
    return j


def remove_translation(d=None):
    """Deletes the translation made with the disc's texts."""
    for f in translation_files(d):
        if f:
            os.remove(f)


def test_lang_suffix():
    """What the selected game's version adds to the names of the testing languages' files: "" for the PAL disc, "_usa"
    for the USA one (patches/pl_test_usa.tpatch, made by tools/usa_text.py and tools/gfx_preview/usa_tbtx.py); None for
    a version that has no testing languages; "_rev0" for PAL Rev 0 (its own compile of the same files, other disc bytes)."""
    key = (GL.version_of(current_sha1()) or {}).get("key")
    if key == "pal-rev0":
        return "_rev0"
    if has("lang"):
        return ""
    return "_usa" if key == "usa" else None


def rev0_selected():
    """True when the selected game is the PAL Rev 0 disc (Steam's t_data_e.car)."""
    return (GL.version_of(current_sha1()) or {}).get("key") == "pal-rev0"


def steam_videos(s=None):
    """Tomba! Special Edition's HD movies (assets/videos of a Steam install, the one of steam_ost_pak), None without."""
    op = steam_ost_pak(s)
    d = os.path.join(os.path.dirname(op), "videos") if op else None
    return d if d and os.path.isfile(os.path.join(d, "tomba_intro.ogv")) else None


def steam_ost_pak(s=None):
    """Tomba! Special Edition's remastered soundtrack (assets/ost.pak of a Steam install), None without one: next to the
    selected disc when it is a Steam .car (assets/data/t_data_*.car), else in the Steam installs the patcher finds."""
    disc = bin_of_cue((s or {}).get("disc") or "")
    if disc.lower().endswith(".car"):
        p = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(disc))), "ost.pak")
        if os.path.isfile(p):
            return p
    global _OST_PAKS
    if _OST_PAKS is None:
        _OST_PAKS = []
        try:
            import steam_patcher as SP
            _OST_PAKS = [p for p in (os.path.join(d, "assets", "ost.pak") for d in SP.find_installs()) if os.path.isfile(p)]
        except Exception:          # (no Steam, an unreadable registry or library file)
            pass
    return _OST_PAKS[0] if _OST_PAKS else None


_OST_PAKS = None


def rev0_text_patch(s):
    """PAL Rev 0: the text patch tombi-pc applies in memory (--text-patch), None for none. A .tombipatch.json is made
    against Rev 1's files, so data/ of a Rev 0 disc stays original and tombi-pc loads the JSON's Rev 0 compile
    (NAME_rev0.tpatch next to it, docs/REV0.md); the same choices as sync_patch makes for data/ of a Rev 1 disc."""
    if not rev0_selected() or test_lang(s):
        return None
    want = s.get("patch_on") and (s.get("patch") or "").strip()
    if want and str(s.get("lang")) != "5" and want == bundled_patch():
        want = ""            # the bundled translation is for the Spanish game only
    if not want and set(cut_items(s)) & {"boatman", "letter", "board"} and str(s.get("lang") or 0) == "0":
        want = bundled_patch("en_cut_content.tombipatch.json") or ""
    if not want or not want.endswith(".tombipatch.json"):
        return None
    bundled_patch(os.path.basename(want)[:-len(".tombipatch.json")] + "_rev0.tpatch")   # next to the bundled JSON
    return want


def test_lang(s):
    """The key of the testing language chosen ("pl", "hy"), "" for a language of the disc."""
    k = s.get("test_lang") or ""
    return k if test_lang_suffix() is not None and k in [t[0] for t in TEST_LANGS] else ""


def test_lang_files(key):
    """(tpatch, tbtr) of a testing language: its bundled text patch and graphics recipe; None for a missing file."""
    name = dict((t[0], t[2]) for t in TEST_LANGS)[key] + (test_lang_suffix() or "")
    return bundled_patch(name + ".tpatch"), bundled_patch(name + ".tbtr")


def test_lang_intro(key):
    """--movie-audio's value for the dubbed intro of a testing language (patches/<key>_intro.wav played in place of the
    audio of the old man's intro movie: 100_B.STR on PAL Rev 1 and Rev 0, 100US.STR on USA, whose English audio is the
    same on the three discs), None when the language has none or the version has no testing languages."""
    suffix = test_lang_suffix()
    if suffix is None:
        return None
    wav = bundled_patch(key + "_intro.wav")
    if not wav:
        return None
    return ("100US=" if suffix == "_usa" else "100_B=") + wav


def translation_native(s):
    """True when tombi2 should load the installed translation by itself: chosen, and not applied to data/ by the launcher
    (no data/, or only the compiled .tpatch was imported)."""
    if test_lang(s):
        return False        # a testing language brings its own text patch
    j, t = translation_files()
    if not (s.get("patch_on") and (s.get("patch") or "") in (j or "", t or "") and (j or t)):
        return False
    return bool(t) and not (j and data_ready())


def load_settings():
    """Reads the settings, with defaults for what is missing."""
    s = M.default_settings()
    s.update({"disc": "", "savedir": "", "scale": 2, "fullscreen": False, "renderer": "gl", "patch_on": False, "patch": bundled_patch() or ""})
    try:
        s.update(json.load(open(settings_file(), encoding="utf-8")))
    except (OSError, ValueError):
        pass
    if not s.get("hz60_default"):     # 60 Hz became the default: settings saved before (always with hz60) move to it once
        s["hz60"], s["hz60_default"] = True, True
    old = [bool(s.pop(k)) for k in ("tomba3d", "pigs3d", "birds3d") if k in s]
    if old and "models3d" not in s:   # each 3D model had its own switch up to 0.9.18b: one for all of them, on if any was
        s["models3d"] = any(old)
    return s


def save_settings(s):
    """Writes the settings."""
    try:
        json.dump(s, open(settings_file(), "w", encoding="utf-8"), indent=1)
    except OSError:
        pass


def region_name(region):
    """A version's region for the card title: "PAL Rev 0" (Steam's PAL disc) is the region word translated plus the
    revision (no "rg.PAL Rev 0" key: it showed as the raw key)."""
    head, _, rest = (region or "").partition(" ")
    return tr("rg." + head) + (" " + rest if rest else "")


def bin_of_cue(path):
    """The data track file named by a .cue sheet (next to it)."""
    if not path.lower().endswith(".cue"):
        return path
    try:
        for line in open(path, encoding="utf-8", errors="replace"):
            line = line.strip()
            if line.upper().startswith("FILE "):
                name = line[5:].rsplit(" ", 1)[0].strip().strip('"')
                return os.path.join(os.path.dirname(path), name)
    except OSError:
        pass
    return path


def iso_dir(image):
    """The ISO9660 directory of a raw (2352) or cooked (2048) image (or a .chd): (f, sec, found, serial) with
    found = {"DIR/NAME": (lba, size)} (upper case, no ';1') and serial the boot file of SYSTEM.CNF (SCES-01331...).
    Raises ValueError(s.notiso) when the image is no ISO; the caller closes f."""
    f = X.open_image(image)
    f.seek(16 * 2352 + 25)
    raw = f.read(5) == b"CD001"
    ss, uo = (2352, 24) if raw else (2048, 0)

    def sec(n, cnt=1):
        """Reads sectors of the disc image."""
        b = []
        for i in range(cnt):
            f.seek((n + i) * ss + uo)
            b.append(f.read(2048))
        return b"".join(b)
    pvd = sec(16)
    if pvd[1:6] != b"CD001":
        f.close()
        raise ValueError(tr("s.notiso", os.path.basename(image)))
    found = {}

    def walk(lba, size, pre):
        """Lists the files of a disc folder, going into its subfolders."""
        data = sec(lba, (size + 2047) // 2048)
        p = 0
        while p < size:
            n = data[p]
            if n == 0:
                p = (p // 2048 + 1) * 2048
                continue
            r = data[p:p + n]
            p += n
            elba, esz = struct.unpack("<I", r[2:6])[0], struct.unpack("<I", r[10:14])[0]
            nm = r[33:33 + r[32]]
            if nm in (b"\0", b"\1"):
                continue
            nm = nm.decode(errors="replace")
            if r[25] & 2:
                walk(elba, esz, pre + nm + "/")
            else:
                found[(pre + nm.split(";")[0]).upper()] = (elba, esz)
    root = pvd[156:190]
    walk(struct.unpack("<I", root[2:6])[0], struct.unpack("<I", root[10:14])[0], "")
    serial = None                   # the boot file named by SYSTEM.CNF: BOOT = cdrom:\\SCES_013.31;1 -> SCES-01331
    if "SYSTEM.CNF" in found:
        lba, size = found["SYSTEM.CNF"]
        m = re.search(r"([A-Z]{4})[_-](\d{3})\.?(\d{2})", sec(lba)[:size].decode("latin-1").upper())
        if m:
            serial = "%s-%s%s" % m.groups()
    return f, sec, found, serial


def extract_main0(image, out):
    """EXE/MAIN0.EXE from the ISO9660 directory of a raw (2352) or cooked (2048) image (or a .chd) -> out; returns its sha1."""
    f, sec, found, serial = iso_dir(image)
    if "EXE/MAIN0.EXE" not in found:
        f.close()
        raise ValueError(tr("s.noexe"))
    lba, size = found["EXE/MAIN0.EXE"]
    data = sec(lba, (size + 2047) // 2048)[:size]
    f.close()
    with open(out, "wb") as o:
        o.write(data)
    return hashlib.sha1(data).hexdigest(), serial


# ---- the demo discs of the Charity Wings glide (--cut-content --wings-glide / --wings-pre9, port2/runtime/wings.c):
# the launcher pulls just these files out of the user's images into .wings/<key>/ and passes the folders to the port
WINGS_DISCS = {"jpdemo": ("SLPM-80165", ["AREA08/D002.000", "AREA08/D003.GAM", "SYSTEM/A00000.GAM"]),
               "pre9": ("PCPX-96093", ["TOMBA/A00002.GAM", "TOMBA/AREA01/A007.000", "TOMBA/AREA01/A008.GAM"]),
               # --tomba3d, --pigs3d, --birds3d (port2/runtime/tomba3d.c, pigs3d.c, birds3d.c): any release of Tombi! 2 has these files
               "tomba2": (None, ["MAIN.EXE", "CD/TOMBA2.IDX", "CD/TOMBA2.DAT", "CD/TOMBA2.IMG", "BIN/A00.BIN", "BIN/A04.BIN", "BIN/A07.BIN"])}


def extract_disc_files(image, names, out_dir):
    """Copies the files names (DIR/NAME) of the image into out_dir; returns (serial, missing names)."""
    f, sec, found, serial = iso_dir(image)
    missing = []
    try:
        for n in names:
            if n.upper() not in found:
                missing.append(n)
                continue
            lba, size = found[n.upper()]
            data = sec(lba, (size + 2047) // 2048)[:size]
            dst = os.path.join(out_dir, *n.split("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, "wb") as o:
                o.write(data)
    finally:
        f.close()
    return serial, missing


def extract_archive_files(path, names, out_dir):
    """The loose disc files inside a .zip / .7z (no image): the members whose path ends with DIR/NAME are copied into
    out_dir; returns (serial from SYSTEM.CNF when the archive holds one, missing names).  Raises DA.ArchiveError."""
    a = DA.Archive(path)
    try:
        mem = [n for n, _s in a.members()]
        pick, missing = {}, []
        for n in names:
            hit = [m for m in mem if m.upper().replace("\\", "/").endswith("/" + n.upper()) or m.upper() == n.upper()]
            if hit:
                pick[min(hit, key=len)] = n
            else:
                missing.append(n)
        cnf = sorted((m for m in mem if m.upper().replace("\\", "/").split("/")[-1] == "SYSTEM.CNF"), key=lambda m: m.count("/"))[:1]
        bufs = {m: [] for m in list(pick) + cnf}
        if bufs:
            a.read_members(list(bufs), lambda m, b: bufs[m].append(b))
        for m, n in pick.items():
            dst = os.path.join(out_dir, *n.split("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, "wb") as o:
                o.write(b"".join(bufs[m]))
        serial = None
        if cnf:
            m = re.search(r"([A-Z]{4})[_-](\d{3})\.?(\d{2})", b"".join(bufs[cnf[0]]).decode("latin-1").upper())
            if m:
                serial = "%s-%s%s" % m.groups()
        return serial, missing
    finally:
        a.close()


def wings_dir(key):
    """Folder for the character wings of a disc."""
    return os.path.join(app_dir(), ".wings", key)


def wings_dirs(s):
    """(jpdemo folder, pre9 folder) for --wings-glide / --wings-pre9 when both images are set and their files were
    extracted, else None."""
    if not (s.get("wings_glide") and s.get("wings_pre9")):
        return None
    for k in ("jpdemo", "pre9"):
        names = WINGS_DISCS[k][1]
        if not all(os.path.isfile(os.path.join(wings_dir(k), *n.split("/"))) for n in names):
            return None
    return wings_dir("jpdemo"), wings_dir("pre9")


def tomba2_dir(s, key="tomba3d"):
    """The folder for --tomba3d / --pigs3d / --birds3d (key), when the 3D models are on ("models3d", one switch for all of
    them) and the files of the player's Tombi! 2 disc are there; else None.
    (BIN/A00.BIN is the pigs' alone and BIN/A04.BIN the birds': a folder extracted before them still gives the others;
    BIN/A07.BIN is for the birds' parrot, which stays a sprite without it.)"""
    own = {"pigs3d": "BIN/A00.BIN", "birds3d": "BIN/A04.BIN"}
    names = [n for n in WINGS_DISCS["tomba2"][1] if not n.startswith("BIN/") or n == own.get(key)]
    ok = s.get("models3d") and all(os.path.isfile(os.path.join(wings_dir("tomba2"), *n.split("/"))) for n in names)
    return wings_dir("tomba2") if ok else None


# (the releases the launcher knows, their names and options: tools/game_library.py VERSIONS / OTHER_DISCS)


def build_id():
    """Short git sha of the build: build_id.txt bundled by port2-exe.yml, else `git rev-parse` of the checkout."""
    for d in (getattr(sys, "_MEIPASS", None), ROOT):
        if d and os.path.isfile(os.path.join(d, "build_id.txt")):
            return open(os.path.join(d, "build_id.txt"), encoding="utf-8", errors="replace").read().strip() or "unknown"
    try:
        return subprocess.check_output(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"], text=True,
                                       stderr=subprocess.DEVNULL).strip() or "unknown"
    except Exception:
        return "unknown"


BUILD_ID = build_id()


def app_version():
    """Release number (VERSION at the repo root, bundled next to build_id.txt by port2-exe.yml)."""
    for d in (getattr(sys, "_MEIPASS", None), ROOT):
        if d and os.path.isfile(os.path.join(d, "VERSION")):
            v = open(os.path.join(d, "VERSION"), encoding="utf-8", errors="replace").read().strip()
            if v:
                return v
    return ""


APP_VERSION = app_version()
RELEASES_API = "https://api.github.com/repos/afsenovilla/Tombi-Decomp/releases/latest"


def _ver_tuple(v):
    """(major, minor, patch, letter) of "0.9.13" / "v0.9.13a" (a quick fix's letter: 0.9.13 < 0.9.13a < 0.9.14)"""
    m = re.match(r"v?(\d+)\.(\d+)\.(\d+)([a-z]?)$", (v or "").strip())
    return tuple(int(x) for x in m.groups()[:3]) + (ord(m.group(4)) if m.group(4) else 0,) if m else None


def newer_release(current=None, timeout=6):
    """(version, page URL) of the latest published release when it is newer than this one, None when it is not (or for
    a checkout without a VERSION), False when the check failed (offline, any error). One request to the GitHub API, no data sent but the request."""
    cur = _ver_tuple(current if current is not None else APP_VERSION)
    if not cur:
        return None
    try:
        import urllib.request
        req = urllib.request.Request(RELEASES_API, headers={"Accept": "application/vnd.github+json", "User-Agent": "tombi-port-launcher"})
        with urllib.request.urlopen(req, timeout=timeout) as r:
            j = json.loads(r.read().decode("utf-8", "replace"))
        tag = j.get("tag_name") or ""
        new = _ver_tuple(tag)
        if new and new > cur and not j.get("draft") and not j.get("prerelease"):
            return tag.strip().lstrip("v"), j.get("html_url") or "https://github.com/afsenovilla/Tombi-Decomp/releases/latest"
    except Exception:
        return False
    return None


VERSION_TAG = ("v" + APP_VERSION + " · " if APP_VERSION else "") + "build " + BUILD_ID


def icon_file(name):
    """A file of tools/icons: bundled under icons/ by port2-exe.yml (--add-data ...;icons), else the checkout's."""
    for d in ([os.path.join(sys._MEIPASS, "icons")] if getattr(sys, "_MEIPASS", None) else []) + [os.path.join(ROOT, "tools", "icons")]:
        p = os.path.join(d, name)
        if os.path.isfile(p):
            return p
    return None


# ---------------------------------------------------------------------------------------------- window
# --cut-content (port/fixes.txt): text cut from the game, recovered from the Japanese release
i18n.add({
    "es": {"l.cutcontent": "Contenido recortado: elige qué restaurar",
           "l.cut.boatman": "El barquero (AREA00): sus tres frases que faltan", "l.cut.letter": "La carta de Ciudad Baco en la Montaña del Fénix (AREA03): segundo cartel junto al de guardar",
           "l.cut.board": "El tablón de anuncios de Ciudad Baco (AREA05), legible desde el suelo, y el punto de guardado «La roca de la sirena» (AREA06)",
           "l.cut.berries": "Bayas plateadas y doradas en lo que sueltan enemigos y cofres (2 de vida)", "l.cut.bubble": "El bocadillo grande «?» al repetir una conversación (escenas desde arriba)",
           "l.cut.titles": "Títulos de evento que la versión PAL dejó vacíos (de la versión japonesa)",
           "l.cut.funga": "El escenario Funga sin usar de la Colina del árbol viejo (Jungla profunda): la puerta de la empalizada se abre",
           "i.cutcontent": "Textos que se quitaron del juego y que se han encontrado en la versión japonesa (Ore! Tomba). "
                           "Se activan cuatro:\n\n"
                           "• El barquero de la Ciudad de todo principio (AREA00): en el estanque al que llegas sobre la tortuga, "
                           "tras su «¡Hasta luego... o hasta nunca!» dice tres frases más (una puerta cerrada con llave, la cerradura "
                           "de los hombres de hierro y su barca en la playa del Bosque de las setas).\n"
                           "• Una carta de Ciudad Baco en la Montaña del Fénix (AREA03): un segundo cartel a la izquierda del de guardar "
                           "partida, al principio de la zona; se lee igual que este (arriba y hablar).\n"
                           "• El tablón de anuncios de Ciudad Baco (AREA05): estaba fuera del alcance de Tombi; ahora se lee desde el suelo, "
                           "bajo el tablón (ratón desaparecido, luego «¡Enhorabuena!» y «¡Se necesita aventurero!»).\n"
                           "• Un punto de guardado «La roca de la sirena» en la playa de la meta de la carrera (AREA06), junto al tablón de récords.\n\n"
                           "Mencionan lugares y cosas que no existen en el juego final (el País de la Civilización, esa cerradura, "
                           "la barca).\n\n"
                           "Además, dos cosas que el juego tiene pero nunca usa:\n"
                           "• Bayas plateadas y doradas: la fruta que sueltan enemigos y cofres sale a veces plateada (1 de cada 8) "
                           "o dorada (1 de cada 32); dan 2 de vida en vez de 1 (y 100 AP, como la normal).\n"
                           "• El bocadillo grande «?»: aparece sobre Tombi cuando vuelves a hablar con alguien que no tiene nada "
                           "nuevo que decir (personajes que repiten su frase), en las escenas vistas desde arriba.\n"
                           "La frecuencia de las bayas y el momento del «?» los hemos elegido nosotros: el juego tiene el "
                           "código y los gráficos, pero no dice cuándo debían salir.\n\n"
                           "Los textos están en español con el parche «Traducción mejorada»; en los demás idiomas, o sin el parche, "
                           "esos huecos del disco solo contienen un relleno («!!!!!!!!!!», «..........???»). En inglés (sin otro parche de texto) se aplica solo el texto inglés incluido (en_cut_content).",
           "l.wingsglide": "Imagen de la demo japonesa SLPM-80165 (.bin / .cue / .iso / .chd / .zip / .7z; solo se extraen 3 archivos):",
           "l.wingspre9": "Imagen del disco PrePre Vol. 9 (PCPX-96093; se extrae 1 archivo):",
           "cut.c.wings": "Animación perdida: planeo con las Alas de la caridad", "l.wingson": "Activar el planeo de la demo japonesa",
           "cut.wings.d": "En las zonas cenitales, al usar las Alas de la caridad, Tomba sube con la pluma girando en la mano (frames de la demo japonesa + pluma de la PrePre 9; reconstrucción, ver docs/CUT_CONTENT.md). Hacen falta las dos imágenes; se comprueban y se extraen 4 archivos la primera vez.",
           "s.wingsok": "{0}: disco {1} comprobado, {2} archivo(s) extraídos y listos.", "s.wingsbad": "{0} no es el disco {1} (serie {2}; archivos que faltan: {3}).", "s.wingsfail": "No se pudo leer {0}: {1}", "s.wingsbusy": "Comprobando {0} y extrayendo sus archivos...", "s.wingsnofile": "No existe: {0}", "s.wingsnotyet": "Sin comprobar: elige la imagen con Elegir... o pulsa Intro en el campo."},
    "en": {"l.cutcontent": "Cut content: pick what to restore",
           "l.cut.boatman": "The boatman (AREA00): his three missing lines", "l.cut.letter": "The Baccus Village letter at Phoenix Mountain (AREA03): a second sign next to the save sign",
           "l.cut.board": "The Baccus Village notice board (AREA05), readable from the ground, and the \"Mermaid's rock\" save point (AREA06)",
           "l.cut.berries": "Silver and golden berries in enemy and chest drops (2 HP)", "l.cut.bubble": "The big \"?\" bubble when a talk repeats (top-down scenes)",
           "l.cut.titles": "Event titles the PAL release left empty (from the Japanese release)",
           "l.cut.funga": "The unused Funga stage on Old Tree Hill (Deep Jungle): the palisade gate opens",
           "i.cutcontent": "Text that was removed from the game and found in the Japanese release (Ore! Tomba). "
                           "Four pieces are enabled:\n\n"
                           "• The boatman in the Village of All Beginnings (AREA00): at the pond you reach on the turtle, after his "
                           "farewell he says three more lines (a locked door, a lock made by the Iron Men, his boat on the Mushroom "
                           "Forest beach).\n"
                           "• A letter from Baccus Village on Phoenix Mountain (AREA03): a second sign to the left of the save sign at "
                           "the start of the area, read the same way (Up, then talk).\n"
                           "• The Baccus Village notice board (AREA05): it was out of Tombi's reach; now it is read from the ground below it "
                           "(missing mouse, then 'Congratulations!' and 'Adventurer wanted!').\n"
                           "• A 'Mermaid's Singing Rock' save point on the race finish beach (AREA06), next to the record board.\n\n"
                           "They mention places and things that do not exist in the final game (the Land of Civilization, that lock, "
                           "the boat).\n\n"
                           "Also two things the game has but never uses:\n"
                           "• Silver and golden berries: fruit dropped by enemies and chests is sometimes silver (1 in 8) or golden "
                           "(1 in 32); they restore 2 vitality instead of 1 (and give 100 AP like the normal one).\n"
                           "• The big '?' bubble: it shows over Tombi when you talk again to someone who has nothing new to say "
                           "(characters that repeat their line), in the top-down scenes.\n"
                           "How often the berries show up and when the '?' appears are our choice: the game has the code and the "
                           "graphics but never says when they were meant to appear.\n\n"
                           "The texts are in Spanish with the 'Improved translation' patch; in the other languages, or without the "
                           "patch, those slots of the disc only hold filler ('!!!!!!!!!!', '..........???'). With the game in English (and no other text patch) the bundled English text (en_cut_content) is applied.",
           "l.wingsglide": "Image of the Japanese demo SLPM-80165 (.bin / .cue / .iso / .chd / .zip / .7z; only 3 files are extracted):",
           "l.wingspre9": "Image of the PrePre Vol. 9 disc (PCPX-96093; 1 file is extracted):",
           "cut.c.wings": "Lost animation: Charity Wings glide", "l.wingson": "Enable the Japanese demo's glide",
           "cut.wings.d": "In the top-down areas, using the Charity Wings makes Tomba rise with the feather spinning in the raised hand (frames of the Japanese demo + the feather of PrePre 9; a reconstruction, see docs/CUT_CONTENT.md). Both images are needed; they are checked and 4 files extracted the first time.",
           "s.wingsok": "{0}: disc {1} checked, {2} file(s) extracted and ready.", "s.wingsbad": "{0} is not disc {1} (serial {2}; missing files: {3}).", "s.wingsfail": "Could not read {0}: {1}", "s.wingsbusy": "Checking {0} and extracting its files...", "s.wingsnofile": "Not found: {0}", "s.wingsnotyet": "Not checked yet: pick the image with Browse... or press Enter in the field."},
})

# the strings of the sidebar layout (the older keys above stay: status messages, options, mods)
i18n.add({
    "es": {"l.experimental": "Funciones experimentales", "l.fps60": "60 fps (experimental)", "nav.play": "Jugar", "nav.gfx": "Gráficos y rendimiento", "nav.fx": "Filtros", "nav.controls": "Controles", "nav.mods": "Parches y mods", "nav.cut": "Contenido recortado", "nav.log": "Registro", "c.fuzzymods": "Mods de Fuzzyness", "l.fuzzymods": "Creados por Fuzzyness para Tomba! (USA).", "l.fuzzymods.usa": "Cuatro mods de Fuzzyness (pasar los textos con X, texto instantáneo, viajar desde cualquier sitio y Tomba rápido) aparecen aquí al elegir el disco Tomba! (USA) en la página Jugar.", "rd.c.credits": "Créditos", "rd.cr.fuzzy": "Fuzzyness: el Randomizer, el rastreador de objetivos y el cliente de Archipelago dentro del juego.", "rd.cr.t4g1": "Tomba! Randomizer, de T4g1: el mundo original de Archipelago, para BizHawk; el de aquí es una versión muy modificada. Con contribuciones de bosshunter y pruebas de TombaDT, El rey mono, Tristan Un-Chained y muchos más.", "rd.cr.ap": "Archipelago, el Randomizer multijuego: archipelago.gg.", "nav.rando": "Randomizer", "rd.c.mode": "Randomizer", "rd.mode.d": "Por ahora solo Tomba! (USA). Una partida aleatoria empieza desde Nueva partida; cada partida guardada sigue con su semilla.", "rd.off": "Apagado", "rd.solo": "Randomizer en solitario", "rd.ap": "Archipelago", "rd.notusa": "El Randomizer necesita Tomba! (USA): elige ese disco en la página Jugar.", "rd.c.solo": "Randomizer en solitario", "rd.solo.d": "Todos los objetos y recompensas se mezclan con la lógica del mundo de Archipelago, así que la semilla siempre se puede terminar. No hace falta servidor.", "rd.o.open": "Mundo abierto (las puertas y eventos que cierran el paso empiezan abiertos)", "rd.o.baron": "Empezar con Barón", "rd.o.parasol": "Empezar con la Sombrilla Funky", "rd.seed": "Semilla:", "rd.seedph": "vacío = una semilla aleatoria nueva", "rd.gen": "Generar", "rd.rand": "Semilla aleatoria", "rd.clear": "Borrar", "rd.folder": "Abrir carpeta", "rd.none": "Sin semilla: cada partida nueva crea la suya (su registro de spoilers se escribe al empezar).", "rd.set": "La próxima partida nueva usa la semilla {0} ({1}).", "rd.noopts": "sin opciones", "rd.bad": "La semilla es un número de 1 a 999999999.", "rd.fail": "La semilla {0} no se puede completar con estas opciones: prueba otra.", "rd.c.spoiler": "Registro de spoilers", "rd.c.ap": "Archipelago", "rd.ap.d": "Se conecta a un multimundo desde el propio juego. Genéralo con el mundo de Tomba! Recomp (tomba_recomp.apworld), de github.com/FuzzynessUK/TombaRecomp.", "rd.server": "Servidor:", "rd.slot": "Nombre del jugador:", "rd.pw": "Contraseña:", "rd.pwkeep": "Recordar la contraseña (se guarda en el archivo de ajustes del lanzador; si no, solo hasta cerrarlo)", "rd.pwnote": "La contraseña se pasa al juego en privado, nunca en su línea de comandos.", "rd.c.tracker": "Rastreador de objetivos", "rd.tracker.d": "Todos los eventos, cofres y objetos del juego, por zonas, con colores según el progreso: gris sin encontrar o inalcanzable, blanco encontrado pero falta algo, amarillo se puede hacer ya, verde hecho. Sigue la zona en la que está Tomba. Funciona con o sin Randomizer (Tomba! USA).", "rd.t.on": "Rastreador de objetivos (F2 en el juego)", "rd.t.show": "Visible al empezar el juego", "rd.t.events": "Eventos", "rd.t.chests": "Cofres", "rd.t.items": "Objetos (recogibles, vidas, recompensas)", "rd.t.hidedone": "Ocultar lo hecho", "rd.t.window": "En su propia ventana (otro monitor, captura para directo)", "rd.t.size": "Tamaño del texto:", "rd.t.big": "Grande", "rd.t.medium": "Mediano", "rd.t.small": "Pequeño", "rd.tracker.keys": "En el juego: F2 lo muestra u oculta, Re Pág / Av Pág o la rueda del ratón mueven la selección, Inicio vuelve a la zona de Tomba, F3 muestra lo que necesita lo seleccionado, F4 cambia entre todo, ocultar lo hecho y solo esta zona.", "rd.sp.show": "Mostrar registro de spoilers", "rd.sp.hide": "Ocultar registro de spoilers", "rd.sp.open": "Abrir archivo de spoilers",
           "l.uilang": "Idioma del launcher", "l.starting": "Iniciando el juego...", "c.disc": "Disco", "c.saves": "Partidas", "c.game": "Idioma del juego",
           "c.patch": "Parche de texto", "c.speed": "Velocidad", "c.quick": "Opciones rápidas", "l.skipintro": "Saltar logos e intro",
           "l.remastered": "Música remasterizada (Steam)", "l.subtitles": "Subtítulos en los vídeos", "l.achievements": "Logros", "l.achmake": "Generando los logros, espera…", "l.achhint": "Cada logro desbloqueado sale en un aviso, y el menú de Select gana una pantalla con todos. Son de la partida que juegas: una partida nueva los gana otra vez.",
           "l.lrgvideos": "Vídeos en HD (Steam)",
           "l.lrgvideoshint": "Los vídeos en alta definición de Limited Run, de tu Tomba! Special Edition de Steam "
                              "(con sus subtítulos).",
           "l.remasteredhint": "La banda sonora remasterizada de Limited Run, de tu Tomba! Special Edition de Steam "
                               "(assets/ost.pak), en lugar de la música original. Los vídeos conservan su sonido.",
           "l.autostart2": "Empezar partida automáticamente", "l.sublabels": "Rótulos del menú Select (juego en español)",
           "l.sublabelshint": "item=Objetos,event=Eventos,status=Estado,exit=Salir,map=Mapa,use=Usar|objeto,view=Ver,sort=Ordenar: las pestañas y los botones de hoja, con las letras del propio disco (| parte la línea del botón; acentos y ñ permitidos). Vacío: Objetos / Usar objeto con la traducción mejorada.", "p.none": "Ninguno (texto original)", "l.patchhint": "Recomendado con el juego en español: Traducción mejorada (incluida).", "p.bundled": "Traducción mejorada (incluida)",
           "p.custom": "Otro archivo...", "p.translation": "Tu traducción (translation.tombipatch.json)",
           "b.importtr": "Importar traducción…", "b.removetr": "Quitar traducción",
           "q.removetr": "¿Borrar la traducción importada (translation.tombipatch.json / translation.tpatch) de la carpeta del juego?",
           "l.tractive": "Traducción activa: «{0}» (en {1}). Tiene prioridad sobre la traducción mejorada incluida.",
           "l.trinstalled": "Hay una traducción importada («{0}»): elígela arriba como «Tu traducción» para usarla.",
           "l.trnone": "«Importar traducción…» copia un archivo de traducción (.tombipatch.json o .tpatch, hecho con tombi-text) junto al juego y lo activa.",
           "s.trimported": "Traducción importada: «{0}» (copiada en {1}).", "s.trbad": "No es un archivo de traducción válido: {0}",
           "sum.window": "{0}x ventana", "sum.full": "pantalla completa",
           "sum.ires": "{0}x interna", "c.renderer": "Dibujado", "c.window": "Ventana", "c.aspect": "Imagen", "c.ires": "Resolución interna",
           "l.iresoff": "Solo con OpenGL: el dibujado por software usa siempre la resolución original.",
           "c.fx": "Efectos de imagen", "l.crt": "Filtro CRT", "l.aa": "Antialiasing", "l.tf": "Filtrado de texturas",
           "fx.off": "No", "crt.scan": "Líneas", "crt.aperture": "Rejilla", "crt.tv": "TV",
           "tf.off": "Original", "tf.all": "Suavizado", "tf.3d": "Solo 3D",
           "l.fxhint": "Líneas: líneas de barrido de un monitor. Rejilla: con la máscara de colores de un Trinitron. TV: televisor doméstico, con máscara y pantalla curva. FXAA suaviza los bordes del 3D con resolución interna de 2x o más; SSAA dibuja al doble de la resolución interna y la promedia (más pesado). Solo 3D deja nítidos los sprites 2D.",
           "l.fxoff": "El filtro CRT, el suavizado de bordes, el filtrado de texturas y los shaders de RetroArch necesitan OpenGL. Con el renderizador Software no hacen nada: cámbialo a OpenGL en «Gráficos y rendimiento» para usarlos.",
           "c.shaders": "Shaders de RetroArch", "l.shhint": "Los mismos filtros que RetroArch: el pack GLSL oficial de libretro, que se descarga aparte (unos 27 MB). Solo con OpenGL; el shader elegido sustituye al filtro CRT y al FXAA de arriba.",
           "b.shdl": "Descargar shaders", "b.shredl": "Volver a descargar", "s.shdl": "Descargando los shaders… {0}", "s.shunzip": "Descomprimiendo…",
           "s.shok": "{0} shaders listos.", "s.shfail": "No se han podido descargar: {0}", "l.shcur": "Selección recomendada", "l.shall": "Todos los shaders", "l.shfav": "Favoritos", "l.shfavnone": "Aún no tienes favoritos: elige un shader y pulsa «☆ Añadir a favoritos».", "b.shfav": "☆ Añadir a favoritos", "b.shunfav": "★ Quitar de favoritos",
           "l.shallpick": "Otro de los {0} shaders…", "l.shprev": "Vista previa con tu juego", "l.shparams": "Ajustes del shader",
           "b.shreset": "Valores por defecto", "l.shnoparams": "Este shader no tiene ajustes.", "l.shbusy": "Generando la vista previa…",
           "l.shnoprev": "Sin vista previa: hace falta el juego extraído y el port.", "l.shprevfail": "No se ha podido generar la vista previa.",
           "sh.off": "Ninguno", "shd.off": "La imagen sin shader.",
           "sh.pixel_aa": "pixel_aa_fast", "shd.pixel_aa": "Píxeles nítidos sin dientes de sierra. La elección de Retro Game Corps para PlayStation.",
           "sh.bandlimit": "bandlimit-pixel", "shd.bandlimit": "Píxeles suavizados, sin parpadeo al moverse.",
           "sh.crt_1tap": "crt-1tap", "shd.crt_1tap": "CRT ligero: líneas de barrido simples.",
           "sh.zfast": "zfast-crt", "shd.zfast": "CRT ligero con pantalla curva y convergencia (S-Video).",
           "sh.royale_pal": "crt-royale PAL", "shd.royale_pal": "crt-royale con la señal de un televisor PAL (r57shell): colores y sangrado de color del vídeo compuesto PAL. Muy pesado.",
           "sh.blurpi": "crt-blurPi", "shd.blurpi": "CRT suave, pensado para equipos modestos.",
           "sh.consumer": "crt-consumer", "shd.consumer": "Televisor doméstico, con máscara y curvatura. Pesado.",
           "sh.royale": "crt-royale", "shd.royale": "El CRT más completo. Muy pesado: solo para tarjetas gráficas potentes.",
           "heavy.1": "Ligero", "heavy.2": "Medio", "heavy.3": "Pesado",
           "c.keys": "Teclado", "c.pad": "Mando", "c.mods": "Mods", 
           "c.cmd": "Línea de comandos", "c.log": "Últimas líneas del registro", "c.status": "Estado"},
    "en": {"l.experimental": "Experimental features", "l.fps60": "60 fps (experimental)", "nav.play": "Play", "nav.gfx": "Graphics & performance", "nav.fx": "Filters", "nav.controls": "Controls", "nav.mods": "Patches and mods", "nav.cut": "Cut content", "nav.log": "Log", "c.fuzzymods": "Mods by Fuzzyness", "l.fuzzymods": "Made by Fuzzyness for Tomba! (USA).", "l.fuzzymods.usa": "Four mods by Fuzzyness (hold X to skip text, instant text, warp anywhere and Fast Tomba) appear here when the Tomba! (USA) disc is picked on the Play page.", "rd.c.credits": "Credits", "rd.cr.fuzzy": "Fuzzyness: the Randomizer, the Check Tracker and the Archipelago client inside the game.", "rd.cr.t4g1": "Tomba! Randomizer by T4g1: the original Archipelago world, for BizHawk; the one used here is a heavily modified version. With contributions from bosshunter, testing by TombaDT, El rey mono, Tristan Un-Chained and many others.", "rd.cr.ap": "Archipelago, the multi-game Randomizer: archipelago.gg.", "nav.rando": "Randomizer", "rd.c.mode": "Randomizer", "rd.mode.d": "Tomba! (USA) only for now. A randomized game starts from New Game; a save keeps playing the seed it was started with.", "rd.off": "Off", "rd.solo": "Solo Randomizer", "rd.ap": "Archipelago", "rd.notusa": "The Randomizer needs Tomba! (USA): pick that disc on the Play page.", "rd.c.solo": "Solo Randomizer", "rd.solo.d": "Every item and event reward is shuffled using the Archipelago world's logic, so a seed can always be finished. No server needed.", "rd.o.open": "Open world (the gates and events that block the way start open)", "rd.o.baron": "Start with Baron", "rd.o.parasol": "Start with Funky Parasol", "rd.seed": "Seed:", "rd.seedph": "empty = a new random seed", "rd.gen": "Generate", "rd.rand": "Random seed", "rd.clear": "Clear", "rd.folder": "Open folder", "rd.none": "No seed set: each new game rolls its own (its spoiler log is written when it starts).", "rd.set": "The next new game plays seed {0} ({1}).", "rd.noopts": "no options", "rd.bad": "The seed is a number from 1 to 999999999.", "rd.fail": "Seed {0} could not be filled with these options: try another.", "rd.c.spoiler": "Spoiler log", "rd.c.ap": "Archipelago", "rd.ap.d": "Connects to a multiworld from inside the game. Generate it with the Tomba! Recomp world (tomba_recomp.apworld), from github.com/FuzzynessUK/TombaRecomp.", "rd.server": "Server:", "rd.slot": "Slot name:", "rd.pw": "Password:", "rd.pwkeep": "Remember the password (kept in the launcher's settings file; otherwise only until the launcher closes)", "rd.pwnote": "The password is handed to the game privately, never on its command line.", "rd.c.tracker": "Check Tracker", "rd.tracker.d": "Every event, chest and item of the game, area by area, coloured by progress: grey not found or not reachable yet, white found but something is missing, yellow can be done now, green done. It follows the area Tomba is in. Works with or without a Randomizer (Tomba! USA).", "rd.t.on": "Check Tracker (F2 in game)", "rd.t.show": "Shown when the game starts", "rd.t.events": "Events", "rd.t.chests": "Chests", "rd.t.items": "Items (pickups, 1Ups, rewards)", "rd.t.hidedone": "Hide what is done", "rd.t.window": "In a window of its own (another monitor, a stream capture)", "rd.t.size": "Text size:", "rd.t.big": "Big", "rd.t.medium": "Medium", "rd.t.small": "Small", "rd.tracker.keys": "In game: F2 shows or hides it, Page Up / Page Down or the mouse wheel move the selection, Home goes back to Tomba's area, F3 shows what the selected one needs, F4 switches between all, hide done and only this area.", "rd.sp.show": "Show spoiler log", "rd.sp.hide": "Hide spoiler log", "rd.sp.open": "Open spoiler file",
           "l.uilang": "Launcher language", "l.starting": "Starting the game...", "c.disc": "Disc", "c.saves": "Saves", "c.game": "Game language",
           "c.patch": "Text patch", "c.speed": "Speed", "c.quick": "Quick options", "l.skipintro": "Skip logos and intro",
           "l.remastered": "Remastered music (Steam)", "l.subtitles": "Subtitles in movies", "l.achievements": "Achievements", "l.achmake": "Generating the achievements, please wait…", "l.achhint": "Each unlock pops up over the game, and the Select menu gets a screen with all of them. They belong to the game being played: a new game earns them again.",
           "l.lrgvideos": "HD movies (Steam)",
           "l.lrgvideoshint": "Limited Run's high definition movies, from your Steam copy of Tomba! Special Edition "
                              "(with their subtitles).",
           "l.remasteredhint": "Limited Run's remastered soundtrack, from your Steam copy of Tomba! Special Edition "
                               "(assets/ost.pak), instead of the original music. The movies keep their own sound.",
           "l.autostart2": "Start a new game automatically", "l.sublabels": "Select menu labels (game in Spanish)",
           "l.sublabelshint": "item=Objetos,event=Eventos,status=Estado,exit=Salir,map=Mapa,use=Usar|objeto,view=Ver,sort=Ordenar: the tabs and the leaf buttons, in the disc's own lettering (| breaks the button's line; accents and ñ allowed). Empty: Objetos / Usar objeto with the improved translation.", "p.none": "None (original text)", "l.patchhint": "Recommended with the game in Spanish: Improved translation (bundled).", "p.bundled": "Improved translation (bundled)",
           "p.custom": "Other file...", "p.translation": "Your translation (translation.tombipatch.json)",
           "b.importtr": "Import translation…", "b.removetr": "Remove translation",
           "q.removetr": "Delete the imported translation (translation.tombipatch.json / translation.tpatch) from the game folder?",
           "l.tractive": "Active translation: \"{0}\" (in {1}). It wins over the bundled improved translation.",
           "l.trinstalled": "An imported translation is there (\"{0}\"): pick \"Your translation\" above to use it.",
           "l.trnone": "\"Import translation…\" copies a translation file (.tombipatch.json or .tpatch, made with tombi-text) next to the game and selects it.",
           "s.trimported": "Translation imported: \"{0}\" (copied to {1}).", "s.trbad": "Not a valid translation file: {0}",
           "sum.window": "{0}x window", "sum.full": "fullscreen",
           "sum.ires": "{0}x internal", "c.renderer": "Renderer", "c.window": "Window", "c.aspect": "Picture", "c.ires": "Internal resolution",
           "l.iresoff": "OpenGL only: the software renderer always draws at the original resolution.",
           "c.fx": "Picture effects", "l.crt": "CRT filter", "l.aa": "Anti-aliasing", "l.tf": "Texture filtering",
           "fx.off": "Off", "crt.scan": "Scanlines", "crt.aperture": "Aperture", "crt.tv": "TV",
           "tf.off": "Original", "tf.all": "Smooth", "tf.3d": "3D only",
           "l.fxhint": "Scanlines: a monitor's scan lines. Aperture: with a Trinitron's colour stripes. TV: a home TV, with slot mask and a curved screen. FXAA smooths the 3D's edges at an internal resolution of 2x or more; SSAA draws at twice the internal resolution and averages it down (heavier). 3D only keeps the 2D sprites sharp.",
           "l.fxoff": "The CRT filter, anti-aliasing, texture filtering and RetroArch shaders need OpenGL. With the Software renderer they do nothing: switch it to OpenGL in “Graphics & performance” to use them.",
           "c.shaders": "RetroArch shaders", "l.shhint": "The same filters as RetroArch: libretro's official GLSL pack, downloaded separately (about 27 MB). OpenGL only; the chosen shader replaces the CRT filter and FXAA above.",
           "b.shdl": "Download shaders", "b.shredl": "Download again", "s.shdl": "Downloading the shaders… {0}", "s.shunzip": "Unpacking…",
           "s.shok": "{0} shaders ready.", "s.shfail": "Could not download them: {0}", "l.shcur": "Recommended", "l.shall": "All shaders", "l.shfav": "Favourites", "l.shfavnone": "No favourites yet: choose a shader and press “☆ Add to favourites”.", "b.shfav": "☆ Add to favourites", "b.shunfav": "★ Remove from favourites",
           "l.shallpick": "Another of the {0} shaders…", "l.shprev": "Preview with your game", "l.shparams": "Shader settings",
           "b.shreset": "Defaults", "l.shnoparams": "This shader has no settings.", "l.shbusy": "Making the preview…",
           "l.shnoprev": "No preview: it needs the extracted game and the port.", "l.shprevfail": "Could not make the preview.",
           "sh.off": "None", "shd.off": "The picture without a shader.",
           "sh.pixel_aa": "pixel_aa_fast", "shd.pixel_aa": "Sharp pixels without jagged edges. Retro Game Corps' pick for the PlayStation.",
           "sh.bandlimit": "bandlimit-pixel", "shd.bandlimit": "Smoothed pixels that do not shimmer in motion.",
           "sh.crt_1tap": "crt-1tap", "shd.crt_1tap": "Light CRT: simple scan lines.",
           "sh.zfast": "zfast-crt", "shd.zfast": "Light CRT with a curved screen and convergence (S-Video).",
           "sh.royale_pal": "crt-royale PAL", "shd.royale_pal": "crt-royale fed a PAL TV signal (r57shell): the colours and colour bleed of PAL composite video. Very heavy.",
           "sh.blurpi": "crt-blurPi", "shd.blurpi": "Soft CRT, made for modest hardware.",
           "sh.consumer": "crt-consumer", "shd.consumer": "Home TV, with mask and curvature. Heavy.",
           "sh.royale": "crt-royale", "shd.royale": "The most complete CRT. Very heavy: powerful graphics cards only.",
           "heavy.1": "Light", "heavy.2": "Medium", "heavy.3": "Heavy",
           "c.keys": "Keyboard", "c.pad": "Controller", "c.mods": "Mods", 
           "c.cmd": "Command line", "c.log": "Last lines of the log", "c.status": "Status"},
})

# the Controls page: the drawn pad (App._pad_draw)
i18n.add({
    "es": {"c.controls": "Teclado y mando", "pad.hint": "Haz clic en un botón o en su tecla y pulsa la tecla nueva (Esc cancela). Cambiar una tecla activa las teclas personalizadas.",
           "pad.press": "Pulsa una tecla", "pad.nokey": "(ninguna)",
           "pad.note": "Mando: cualquier mando compatible con SDL2 (Xbox, PS4/PS5, Switch Pro) se usa automáticamente, con los botones en la misma posición del dibujo.",
           "btn.up": "Arriba", "btn.down": "Abajo", "btn.left": "Izquierda", "btn.right": "Derecha", "btn.cross": "Cruz", "btn.circle": "Círculo",
           "btn.square": "Cuadrado", "btn.triangle": "Triángulo", "btn.l1": "L1", "btn.r1": "R1", "btn.l2": "L2", "btn.r2": "R2",
           "btn.start": "Start", "btn.select": "Select"},
    "en": {"c.controls": "Keyboard and controller", "pad.hint": "Click a button or its key, then press the new key (Esc cancels). Changing a key turns custom keys on.",
           "pad.press": "Press a key", "pad.nokey": "(none)",
           "pad.note": "Controller: any SDL2-compatible pad (Xbox, PS4/PS5, Switch Pro) is used automatically, with the buttons where the drawing has them.",
           "btn.up": "Up", "btn.down": "Down", "btn.left": "Left", "btn.right": "Right", "btn.cross": "Cross", "btn.circle": "Circle",
           "btn.square": "Square", "btn.triangle": "Triangle", "btn.l1": "L1", "btn.r1": "R1", "btn.l2": "L2", "btn.r2": "R2",
           "btn.start": "Start", "btn.select": "Select"},
})

# the Controls page: the port's own actions (runtime/sdl.c A_*, shims/pad.c; docs/PORT.md "Port actions")
i18n.add({
    "es": {"act.title": "Acciones del port", "act.hint": "Funciones propias del port, que el mando de PlayStation no tiene. El juego no usa L2 ni R2, así que por defecto alejar y avanzar van en sus teclas y en los gatillos; rebobinar es opcional y no tiene botón hasta que se lo asignes. Rebobinar cierra en esa partida los logros de speedrun, sin daño y similares.",
           "btn.zoom": "Alejar cámara (pulsar: activar / quitar)", "btn.turbo": "Avance rápido (mantener)", "btn.rewind": "Rebobinar (mantener)"},
    "en": {"act.title": "Port actions", "act.hint": "The port's own functions, which the PlayStation pad does not have. The game does not use L2 or R2, so by default zoom and fast forward are on their keys and on the triggers; rewind is optional and has no button until you bind one. Rewinding closes the speedrun, no-hit and similar achievements for that game.",
           "btn.zoom": "Zoom out (press: on / off)", "btn.turbo": "Fast forward (hold)", "btn.rewind": "Rewind (hold)"},
    "fr": {"act.title": "Actions du portage", "act.hint": "Des fonctions propres au portage, que la manette PlayStation n'a pas. Le jeu n'utilise ni L2 ni R2 : par défaut, éloigner et avance rapide sont sur leurs touches et sur les gâchettes ; rembobiner est optionnel et n'a aucun bouton tant que vous ne lui en attribuez pas. Rembobiner ferme pour cette partie les succès de speedrun, sans dégâts et similaires.",
           "btn.zoom": "Éloigner la caméra (appui : oui / non)", "btn.turbo": "Avance rapide (maintenir)", "btn.rewind": "Rembobiner (maintenir)"},
    "de": {"act.title": "Aktionen der Portierung", "act.hint": "Eigene Funktionen der Portierung, die das PlayStation-Pad nicht hat. Das Spiel nutzt weder L2 noch R2, daher liegen Kamera und Vorlauf standardmäßig auf deren Tasten und auf den Triggern; Zurückspulen ist optional und hat keine Taste, bis du eine zuweist. Zurückspulen schließt für dieses Spiel die Speedrun-, Ohne-Treffer- und ähnliche Erfolge.",
           "btn.zoom": "Kamera weiter weg (drücken: an / aus)", "btn.turbo": "Schneller Vorlauf (halten)", "btn.rewind": "Zurückspulen (halten)"},
    "it": {"act.title": "Azioni del port", "act.hint": "Funzioni proprie del port, che il controller PlayStation non ha. Il gioco non usa L2 né R2, quindi di base telecamera e avanzamento sono sui loro tasti e sui grilletti; riavvolgi è facoltativo e non ha un tasto finché non ne assegni uno. Riavvolgere chiude per quella partita gli obiettivi di speedrun, senza danni e simili.",
           "btn.zoom": "Allontana la telecamera (premi: sì / no)", "btn.turbo": "Avanzamento veloce (tieni premuto)", "btn.rewind": "Riavvolgi (tieni premuto)"},
    "nl": {"act.title": "Acties van de port", "act.hint": "Eigen functies van de port, die de PlayStation-controller niet heeft. Het spel gebruikt L2 en R2 niet, dus standaard zitten camera en snel vooruit op hun toetsen en op de triggers; terugspoelen is optioneel en heeft geen knop tot je er een toewijst. Terugspoelen sluit voor dat spel de speedrun-, zonder-schade- en vergelijkbare prestaties.",
           "btn.zoom": "Camera verder weg (drukken: aan / uit)", "btn.turbo": "Snel vooruit (ingedrukt houden)", "btn.rewind": "Terugspoelen (ingedrukt houden)"},
    "pt": {"act.title": "Ações do port", "act.hint": "Funções próprias do port, que o comando PlayStation não tem. O jogo não usa L2 nem R2, por isso, por omissão, afastar e avançar estão nas suas teclas e nos gatilhos; rebobinar é opcional e não tem botão até lhe atribuíres um. Rebobinar fecha nesse jogo as conquistas de speedrun, sem dano e semelhantes.",
           "btn.zoom": "Afastar a câmara (premir: sim / não)", "btn.turbo": "Avanço rápido (manter premido)", "btn.rewind": "Rebobinar (manter premido)"},
    "sv": {"act.title": "Portens funktioner", "act.hint": "Portens egna funktioner, som PlayStation-handkontrollen saknar. Spelet använder varken L2 eller R2, så som standard ligger kamera och snabbspolning på deras tangenter och på avtryckarna; spola tillbaka är valfritt och har ingen knapp förrän du tilldelar en. Att spola tillbaka stänger speedrun-, utan-skada- och liknande prestationer för det spelet.",
           "btn.zoom": "Kameran längre bort (tryck: på / av)", "btn.turbo": "Snabbspolning (håll in)", "btn.rewind": "Spola tillbaka (håll in)"},
    "da": {"act.title": "Portens funktioner", "act.hint": "Portens egne funktioner, som PlayStation-controlleren ikke har. Spillet bruger hverken L2 eller R2, så som standard ligger kamera og fremspoling på deres taster og på aftrækkerne; spol tilbage er valgfrit og har ingen knap, før du tildeler en. At spole tilbage lukker speedrun-, uden-skade- og lignende præstationer for det spil.",
           "btn.zoom": "Kameraet længere væk (tryk: til / fra)", "btn.turbo": "Hurtig fremspoling (hold)", "btn.rewind": "Spol tilbage (hold)"},
})

# the Controls page: the controller card (--dualshock, --prompts; docs/PORT.md "DualShock" / "Button prompts")
i18n.add({
    "es": {"l.rumble": "Intensidad de vibración:", "rumble.off": "Apagada",
           "c.pad": "Mando", "l.dualshock": "Mando DualShock (analógico): stick izquierdo con velocidad y vibración",
           "l.prompts": "Iconos de botones en los textos:", "p.auto": "Auto (el mando o el teclado, lo último que uses)", "p.ps": "PlayStation",
           "p.xbox": "Xbox", "p.nin": "Nintendo", "pi.custom": "Personalizado", "b.custom": "Personalizar botones…",
           "pc.title": "Personalizar botones", "pc.preset": "Partir de:", "pc.sym": "Símbolos:", "pc.disc": "Disco", "pc.letter": "Letra",
           "pc.sym.xbox": "Letras Xbox", "pc.sym.nintendo": "Letras Nintendo", "pc.sym.ps": "Formas PlayStation",
           "pc.pos": "Abajo (A Xbox)|Derecha (B Xbox)|Izquierda (X Xbox)|Arriba (Y Xbox)", "pc.ok": "Usar", "pc.cancel": "Cancelar", "p.gen": "Genérico",
           "p.kb": "Teclado (las teclas asignadas)"},
    "en": {"l.rumble": "Vibration intensity:", "rumble.off": "Off",
           "c.pad": "Controller", "l.dualshock": "DualShock controller (analog): left stick with speed, and rumble",
           "l.prompts": "Button icons in the texts:", "p.auto": "Auto (the controller or the keyboard, whichever you used last)", "p.ps": "PlayStation",
           "p.xbox": "Xbox", "p.nin": "Nintendo", "pi.custom": "Custom", "b.custom": "Customise buttons…",
           "pc.title": "Customise buttons", "pc.preset": "Start from:", "pc.sym": "Symbols:", "pc.disc": "Disc", "pc.letter": "Letter",
           "pc.sym.xbox": "Xbox letters", "pc.sym.nintendo": "Nintendo letters", "pc.sym.ps": "PlayStation shapes",
           "pc.pos": "Bottom (Xbox A)|Right (Xbox B)|Left (Xbox X)|Top (Xbox Y)", "pc.ok": "Use", "pc.cancel": "Cancel", "p.gen": "Generic",
           "p.kb": "Keyboard (the keys in use)"},
})

# --fps (docs/PORT.md "High frame rates"): the Graphics page's frame-rate card
i18n.add({
    "es": {"c.perf": "Velocidad e imágenes por segundo", "c.fps": "Imágenes por segundo", "fps.off": "Igual que el juego", "fps.auto": "Auto (la frecuencia de la pantalla)", "fps.unl": "Sin límite (sin vsync)",
           "l.speedhint": "La velocidad del juego. 50 Hz es la original PAL; 60 Hz juega como las versiones americana y japonesa (la misma lógica, 60 veces por segundo).",
           "l.fpshint": "Por encima de la velocidad del juego, las imágenes intermedias se interpolan entre los pasos del juego, que mantiene su velocidad. Con el dibujado por software cada imagen intermedia cuesta lo que dibujar una.",
           "l.sqpix": "Píxeles cuadrados en panorámico", "l.sqpixhint": "Apagado, la imagen tiene la forma de una tele antigua, como en la PlayStation. Encendido, cada píxel del juego es cuadrado.", "l.vsync": "VSync", "l.vsynchint": "Espera a la pantalla antes de mostrar cada imagen, así no se ve partida. Desactivado responde algo antes, pero la imagen puede cortarse al moverse.", "l.fastload": "Carga rápida", "l.fastloadhint": "Las salas cargan en uno o dos fotogramas, sin la pantalla NOW LOADING (el juego original tardaba dos o tres segundos por sala)."},
    "en": {"c.perf": "Speed and frame rate", "c.fps": "Frame rate", "fps.off": "Same as the game", "fps.auto": "Auto (the display's refresh rate)", "fps.unl": "Unlimited (no vsync)",
           "l.speedhint": "How fast the game runs. 50 Hz is the original PAL speed; 60 Hz plays like the US and Japanese versions (the same game logic, 60 times a second).",
           "l.fpshint": "Above the game's speed, the in-between frames are interpolated between the game's steps; the game keeps its speed. With the software renderer each in-between frame costs as much as drawing one.",
           "l.sqpix": "Square pixels in widescreen", "l.sqpixhint": "Off, the picture has the shape it had on an old TV, as on the PlayStation. On, every pixel of the game is square.", "l.vsync": "VSync", "l.vsynchint": "Waits for the display before showing each picture, so it is never torn. Off answers a little sooner, but the picture can tear as it moves.", "l.fastload": "Fast loading", "l.fastloadhint": "Rooms load in a frame or two, without the NOW LOADING screen (the original game took two to three seconds a room)."},
})

# the Controls page redesign: icons combobox, keyboard table, controller table (docs/PORT.md "Launcher")
i18n.add({
    "es": {"l.showfps": "Mostrar FPS", "c.icons": "Iconos de botones", "c.keyboard": "Teclado", "b.restore": "Restaurar predeterminados",
           "kb.hint": "Haz clic en la tecla de un botón y pulsa la tecla nueva (Esc cancela).",
           "kb.clash": "Aviso: la tecla {0} está asignada a varios botones ({1}).",
           "gp.hint": "Cualquier mando compatible con SDL2 (Xbox, PS4/PS5, Switch Pro). Haz clic en un botón de la foto o elige en la lista qué botón del mando hace de cada botón de PS1.",
           "gp.clash": "Aviso: {0} está asignado a varios botones ({1}).", "p.gen": "Genérico"},
    "en": {"l.showfps": "Show FPS", "c.icons": "Button icons", "c.keyboard": "Keyboard", "b.restore": "Restore defaults",
           "kb.hint": "Click a button's key, then press the new key (Esc cancels).",
           "kb.clash": "Warning: the key {0} is bound to several buttons ({1}).",
           "gp.hint": "Any SDL2-compatible controller (Xbox, PS4/PS5, Switch Pro). Click a button on the photo or pick in the list which controller button acts as each PS1 button.",
           "gp.clash": "Warning: {0} is bound to several buttons ({1}).", "p.gen": "Generic"},
})

# --prompts on PC (the AYN Thor styles are only offered by the Android launcher; a saved thor style reads as auto)
PROMPT_STYLES = [("auto", "p.auto"), ("playstation", "p.ps"), ("xbox", "p.xbox"), ("nintendo", "p.nin"), ("generic", "p.gen"),
                 ("custom", "pi.custom"), ("keyboard", "p.kb")]
# --pad-map: the defaults of runtime/sdl.c cbind_defaults(), and the SDL GameController sources offered
PAD_DEFAULTS = {"up": "dpup", "down": "dpdown", "left": "dpleft", "right": "dpright", "cross": "a", "circle": "b", "square": "x",
                "triangle": "y", "l1": "leftshoulder", "r1": "rightshoulder", "l2": "", "r2": "",
                "start": "start", "select": "back", "zoom": "lefttrigger", "turbo": "righttrigger", "rewind": ""}


def saved_pad_map(pm):
    """The saved controller bindings with the defaults filled in; a save from before the port's actions (no "zoom")
    had the triggers on L2 / R2 as defaults, which are the actions' now (the game reads no L2 / R2)."""
    pm = dict(pm or {})
    if "zoom" not in pm:
        if pm.get("l2") == "lefttrigger":
            pm["l2"] = ""
        if pm.get("r2") == "righttrigger":
            pm["r2"] = ""
    return dict(PAD_DEFAULTS, **pm)
PAD_SOURCES = [   # SDL name, English label, Spanish label
    ("dpup", "D-pad up", "Cruceta arriba"), ("dpdown", "D-pad down", "Cruceta abajo"), ("dpleft", "D-pad left", "Cruceta izquierda"),
    ("dpright", "D-pad right", "Cruceta derecha"), ("a", "A (bottom)", "A (abajo)"), ("b", "B (right)", "B (derecha)"),
    ("x", "X (left)", "X (izquierda)"), ("y", "Y (top)", "Y (arriba)"), ("leftshoulder", "LB / L1", "LB / L1"),
    ("rightshoulder", "RB / R1", "RB / R1"), ("lefttrigger", "LT / L2", "LT / L2"), ("righttrigger", "RT / R2", "RT / R2"),
    ("start", "Start / Menu", "Start / Menú"), ("back", "Back / Select / View", "Back / Select / Vista"),
    ("guide", "Guide / Home / PS", "Guía / Home / PS"), ("leftstick", "L3 (left stick press)", "L3 (pulsar stick izq.)"),
    ("rightstick", "R3 (right stick press)", "R3 (pulsar stick der.)"), ("misc1", "Share / Capture", "Compartir / Captura"),
    ("touchpad", "Touchpad", "Panel táctil"), ("paddle1", "Paddle 1", "Paleta 1"), ("paddle2", "Paddle 2", "Paleta 2"),
    ("paddle3", "Paddle 3", "Paleta 3"), ("paddle4", "Paddle 4", "Paleta 4"),
    ("leftx-", "Left stick left", "Stick izq. izquierda"), ("leftx+", "Left stick right", "Stick izq. derecha"),
    ("lefty-", "Left stick up", "Stick izq. arriba"), ("lefty+", "Left stick down", "Stick izq. abajo"),
    ("rightx-", "Right stick left", "Stick der. izquierda"), ("rightx+", "Right stick right", "Stick der. derecha"),
    ("righty-", "Right stick up", "Stick der. arriba"), ("righty+", "Right stick down", "Stick der. abajo"),
    ("", "(none)", "(ninguno)")]
PAD_SRC_KEYS = [k for k, _, _ in PAD_SOURCES]
i18n.add({"en": {"src." + k: en for k, en, _es in PAD_SOURCES}, "es": {"src." + k: es for k, _en, es in PAD_SOURCES}})
# French, German, Italian, Dutch, Portuguese, Swedish and Danish: every key above (and port_mods.py's) in one file
import port_launcher_lang  # noqa: E402,F401
import port_launcher_rando_lang  # noqa: E402,F401
import port_launcher_fx_lang  # noqa: E402,F401  (the newer texts in the other nine languages)
i18n.add({k: v for k, v in SHP.HARI_TEXTS.items() if k in i18n.LANGS})   # (Hari's shaders)
import port_launcher_ru_lang  # noqa: E402,F401  (Russian: every text of the launcher)
import port_launcher_t3d_lang  # noqa: E402,F401  (--tomba3d, every language)
i18n.add({   # --rewilded-logo (port2/runtime/rewilded.c)
    "es": {"c.rewilded": "Logo nuevo y modelos 3D", "l.rewilded": "Logo nuevo en la pantalla de título (experimental)",
           "l.rewilded.d": "«Tombi! Rewilded» («Tomba! Rewilded» con el disco USA) en lugar del logo original en la pantalla de Press Start. El armenio y el ruso conservan su propio logo."},
    "en": {"c.rewilded": "New logo and 3D models", "l.rewilded": "New logo on the title screen (experimental)",
           "l.rewilded.d": "“Tombi! Rewilded” (“Tomba! Rewilded” with the USA disc) in place of the original logo on the Press Start screen. Armenian and Russian keep their own logo."},
    "fr": {"c.rewilded": "Nouveau logo et modèles 3D", "l.rewilded": "Nouveau logo sur l'écran titre (expérimental)",
           "l.rewilded.d": "« Tombi! Rewilded » (« Tomba! Rewilded » avec le disque USA) à la place du logo d'origine sur l'écran Press Start. L'arménien et le russe gardent leur propre logo."},
    "de": {"c.rewilded": "Neues Logo und 3D-Modelle", "l.rewilded": "Neues Logo im Titelbild (experimentell)",
           "l.rewilded.d": "„Tombi! Rewilded“ („Tomba! Rewilded“ mit der USA-Disc) statt des Originallogos auf dem Press-Start-Bildschirm. Armenisch und Russisch behalten ihr eigenes Logo."},
    "it": {"c.rewilded": "Nuovo logo e modelli 3D", "l.rewilded": "Nuovo logo nella schermata del titolo (sperimentale)",
           "l.rewilded.d": "«Tombi! Rewilded» («Tomba! Rewilded» con il disco USA) al posto del logo originale nella schermata Press Start. L'armeno e il russo mantengono il proprio logo."},
    "nl": {"c.rewilded": "Nieuw logo en 3D-modellen", "l.rewilded": "Nieuw logo op het titelscherm (experimenteel)",
           "l.rewilded.d": "‘Tombi! Rewilded’ (‘Tomba! Rewilded’ met de USA-disc) in plaats van het originele logo op het Press Start-scherm. Armeens en Russisch houden hun eigen logo."},
    "pt": {"c.rewilded": "Novo logótipo e modelos 3D", "l.rewilded": "Novo logótipo no ecrã de título (experimental)",
           "l.rewilded.d": "«Tombi! Rewilded» («Tomba! Rewilded» com o disco USA) em vez do logótipo original no ecrã Press Start. O arménio e o russo mantêm o seu próprio logótipo."},
    "sv": {"c.rewilded": "Ny logotyp och 3D-modeller", "l.rewilded": "Ny logotyp på titelskärmen (experimentell)",
           "l.rewilded.d": "”Tombi! Rewilded” (”Tomba! Rewilded” med USA-skivan) i stället för originallogotypen på Press Start-skärmen. Armeniska och ryska behåller sin egen logotyp."},
    "da": {"c.rewilded": "Nyt logo og 3D-modeller", "l.rewilded": "Nyt logo på titelskærmen (eksperimentel)",
           "l.rewilded.d": "»Tombi! Rewilded« (»Tomba! Rewilded« med USA-disken) i stedet for det originale logo på Press Start-skærmen. Armensk og russisk beholder deres eget logo."},
    "pl": {"c.rewilded": "Nowe logo i modele 3D", "l.rewilded": "Nowe logo na ekranie tytułowym (eksperymentalne)",
           "l.rewilded.d": "„Tombi! Rewilded” („Tomba! Rewilded” z płytą USA) zamiast oryginalnego logo na ekranie Press Start. Ormiański i rosyjski zachowują własne logo."},
    "hy": {"c.rewilded": "Նոր լոգո և 3D մոդելներ", "l.rewilded": "Նոր լոգո վերնագրի էկրանին (փորձնական)",
           "l.rewilded.d": "«Tombi! Rewilded» (ԱՄՆ-ի սկավառակով՝ «Tomba! Rewilded») բնօրինակ լոգոյի փոխարեն Press Start էկրանին։ Հայերենն ու ռուսերենը պահպանում են իրենց սեփական լոգոն։"},
    "ru": {"c.rewilded": "Новый логотип и 3D-модели", "l.rewilded": "Новый логотип на титульном экране (эксперимент)",
           "l.rewilded.d": "«Tombi! Rewilded» («Tomba! Rewilded» с диском USA) вместо исходного логотипа на экране Press Start. В армянском и русском переводах остаётся свой логотип."},
})
i18n.add({   # the short names on the tabs, where the page's own name (nav.*) is long
    "en": {"c.launcher": "Launcher", "a.autos": "Auto", "nt.gfx": "Graphics", "nt.mods": "Mods", "nt.cut": "Cut content"},
    "es": {"c.launcher": "Launcher", "a.autos": "Auto", "nt.gfx": "Gráficos", "nt.mods": "Mods", "nt.cut": "Recortado"},
    "fr": {"nt.gfx": "Graphismes", "nt.fx": "Filtres", "nt.mods": "Mods", "nt.cut": "Coupé"},
    "de": {"nt.gfx": "Grafik", "nt.fx": "Filter", "nt.mods": "Mods", "nt.cut": "Entfernt"},
    "it": {"nt.gfx": "Grafica", "nt.fx": "Filtri", "nt.mods": "Mod", "nt.cut": "Tagliato"},
    "nl": {"nt.gfx": "Graphics", "nt.fx": "Filters", "nt.mods": "Mods", "nt.cut": "Geschrapt"},
    "pt": {"nt.gfx": "Gráficos", "nt.fx": "Filtros", "nt.mods": "Mods", "nt.cut": "Cortado"},
    "sv": {"nt.gfx": "Grafik", "nt.fx": "Filter", "nt.mods": "Moddar", "nt.cut": "Bortklippt"},
    "da": {"nt.gfx": "Grafik", "nt.fx": "Filtre", "nt.mods": "Mods", "nt.cut": "Fjernet"},
    "pl": {"nt.gfx": "Grafika", "nt.fx": "Filtry", "nt.mods": "Mody", "nt.cut": "Wycięte"},
    "hy": {"nt.gfx": "Գրաֆիկա", "nt.fx": "Ֆիլտրեր", "nt.mods": "Մոդեր", "nt.cut": "Հանված"},
})
i18n.add({   # the update check: automatic (at start and every hour) or on request (2026-12-18)
    'en': {"l.checkupdates": 'Check for updates automatically', "b.checknow": 'Check for updates now', "l.updchecking": 'Checking…', "l.updlatest": 'You have the latest version ({0})', "l.updfail": 'Could not check (no connection?)'},
    'es': {"l.checkupdates": 'Buscar actualizaciones automáticamente', "b.checknow": 'Buscar actualizaciones ahora', "l.updchecking": 'Buscando…', "l.updlatest": 'Tienes la última versión ({0})', "l.updfail": 'No se ha podido comprobar (¿sin conexión?)'},
    'fr': {"l.checkupdates": 'Chercher des mises à jour automatiquement', "b.checknow": 'Chercher des mises à jour maintenant', "l.updchecking": 'Recherche…', "l.updlatest": 'Vous avez la dernière version ({0})', "l.updfail": 'Impossible de vérifier (pas de connexion ?)'},
    'de': {"l.checkupdates": 'Automatisch nach Updates suchen', "b.checknow": 'Jetzt nach Updates suchen', "l.updchecking": 'Suche…', "l.updlatest": 'Du hast die neueste Version ({0})', "l.updfail": 'Prüfung nicht möglich (keine Verbindung?)'},
    'it': {"l.checkupdates": 'Cerca aggiornamenti automaticamente', "b.checknow": 'Cerca aggiornamenti ora', "l.updchecking": 'Ricerca…', "l.updlatest": "Hai l'ultima versione ({0})", "l.updfail": 'Impossibile controllare (nessuna connessione?)'},
    'nl': {"l.checkupdates": 'Automatisch op updates controleren', "b.checknow": 'Nu op updates controleren', "l.updchecking": 'Bezig met zoeken…', "l.updlatest": 'Je hebt de nieuwste versie ({0})', "l.updfail": 'Controleren lukte niet (geen verbinding?)'},
    'pt': {"l.checkupdates": 'Procurar atualizações automaticamente', "b.checknow": 'Procurar atualizações agora', "l.updchecking": 'A procurar…', "l.updlatest": 'Tens a versão mais recente ({0})', "l.updfail": 'Não foi possível verificar (sem ligação?)'},
    'sv': {"l.checkupdates": 'Sök efter uppdateringar automatiskt', "b.checknow": 'Sök efter uppdateringar nu', "l.updchecking": 'Söker…', "l.updlatest": 'Du har den senaste versionen ({0})', "l.updfail": 'Kunde inte kontrollera (ingen anslutning?)'},
    'da': {"l.checkupdates": 'Søg efter opdateringer automatisk', "b.checknow": 'Søg efter opdateringer nu', "l.updchecking": 'Søger…', "l.updlatest": 'Du har den nyeste version ({0})', "l.updfail": 'Kunne ikke kontrollere (ingen forbindelse?)'},
    'pl': {"l.checkupdates": 'Sprawdzaj aktualizacje automatycznie', "b.checknow": 'Sprawdź aktualizacje teraz', "l.updchecking": 'Sprawdzanie…', "l.updlatest": 'Masz najnowszą wersję ({0})', "l.updfail": 'Nie udało się sprawdzić (brak połączenia?)'},
    'hy': {"l.checkupdates": 'Ավտոմատ ստուգել թարմացումները', "b.checknow": 'Ստուգել թարմացումները հիմա', "l.updchecking": 'Ստուգվում է…', "l.updlatest": 'Դուք ունեք վերջին տարբերակը ({0})', "l.updfail": 'Չհաջողվեց ստուգել (կապ չկա՞)'},
})
i18n.add({   # the shader on / off switch, apart from the shader picker (the user, 2026-12-22)
    'en': {"l.shon": 'Use a shader'},
    'es': {"l.shon": 'Usar un shader'},
    'fr': {"l.shon": 'Utiliser un shader'},
    'de': {"l.shon": 'Shader verwenden'},
    'it': {"l.shon": 'Usa uno shader'},
    'nl': {"l.shon": 'Shader gebruiken'},
    'pt': {"l.shon": 'Usar um shader'},
    'sv': {"l.shon": 'Använd en shader'},
    'da': {"l.shon": 'Brug en shader'},
    'pl': {"l.shon": 'Użyj shadera'},
    'hy': {"l.shon": 'Օգտագործել շեյդեր'},
})


def shader_on(s):
    """the RetroArch shader switch (setting shader_on; before 2026-12-22 a shader other than "off" meant on)"""
    return bool(s.get("shader_on", s.get("shader") not in (None, "", "off")))


PAD_SHORT = {"dpup": "D-pad \u2191", "dpdown": "D-pad \u2193", "dpleft": "D-pad \u2190", "dpright": "D-pad \u2192", "a": "A", "b": "B",
             "x": "X", "y": "Y", "leftshoulder": "LB", "rightshoulder": "RB", "lefttrigger": "LT", "righttrigger": "RT",
             "start": "Start", "back": "Back", "guide": "Guide", "leftstick": "L3", "rightstick": "R3", "misc1": "Share",
             "touchpad": "Touchpad", "leftx-": "LS \u2190", "leftx+": "LS \u2192", "lefty-": "LS \u2191", "lefty+": "LS \u2193",
             "rightx-": "RS \u2190", "rightx+": "RS \u2192", "righty-": "RS \u2191", "righty+": "RS \u2193"}


def pad_map_arg(pm):
    """--pad-map value: only the PS1 buttons that differ from runtime/sdl.c's defaults ("" = unbound), or None."""
    pm = saved_pad_map(pm)
    diff = [(b, pm[b]) for b in M.BUTTONS + M.ACTIONS if pm[b] != PAD_DEFAULTS[b]]
    return ",".join("%s=%s" % d for d in diff) or None


RUMBLE_STEPS = [0, 25, 50, 75, 100, 125, 150, 200]   # --rumble choices, percent

# Tk keysym -> SDL key name, kept for reference (the Qt launcher maps key events with QT_TO_SDL below; what --keys takes, SDL_GetScancodeFromName); letters, digits and F1..F24 map to themselves
# (letters upper-cased).  "," is left out: it separates the --keys entries.
TK_TO_SDL = {"Return": "Return", "BackSpace": "Backspace", "space": "Space", "Tab": "Tab", "Up": "Up", "Down": "Down",
             "Left": "Left", "Right": "Right", "Shift_L": "Left Shift", "Shift_R": "Right Shift", "Control_L": "Left Ctrl",
             "Control_R": "Right Ctrl", "Alt_L": "Left Alt", "Alt_R": "Right Alt", "Super_L": "Left GUI", "Super_R": "Right GUI",
             "Prior": "PageUp", "Next": "PageDown", "Home": "Home", "End": "End", "Insert": "Insert", "Delete": "Delete",
             "minus": "-", "equal": "=", "bracketleft": "[", "bracketright": "]", "backslash": "\\",
             "semicolon": ";", "apostrophe": "'", "grave": "`", "period": ".", "slash": "/", "KP_Enter": "Keypad Enter",
             "KP_Add": "Keypad +", "KP_Subtract": "Keypad -", "KP_Multiply": "Keypad *", "KP_Divide": "Keypad /",
             "KP_Decimal": "Keypad .", "KP_Delete": "Keypad .", "KP_Insert": "Keypad 0", "KP_End": "Keypad 1", "KP_Down": "Keypad 2",
             "KP_Next": "Keypad 3", "KP_Left": "Keypad 4", "KP_Begin": "Keypad 5", "KP_Right": "Keypad 6", "KP_Home": "Keypad 7",
             "KP_Up": "Keypad 8", "KP_Prior": "Keypad 9"}


def sdl_key_name(keysym):
    """SDL name of a key."""
    if keysym in TK_TO_SDL:
        return TK_TO_SDL[keysym]
    if len(keysym) == 1 and keysym.isascii() and keysym.isalnum():
        return keysym.upper()
    if re.fullmatch(r"F([1-9]|1[0-9]|2[0-4])", keysym):
        return keysym
    if re.fullmatch(r"KP_[0-9]", keysym):
        return "Keypad " + keysym[3]
    return None

# Qt key -> SDL key name (what --keys takes); the same names as TK_TO_SDL above.  Caps Lock is no game key (the
# user, 2026-12-13: it toggles): left out, so it cannot be bound.  The keypad keys come with
# Qt.KeypadModifier; left / right modifiers are told apart by the native key code (X11 keysym, Windows scan code).
def _qk(name):
    return Qt.Key[name].value


QT_TO_SDL = {_qk(k): v for k, v in (
    ("Key_Return", "Return"), ("Key_Enter", "Keypad Enter"), ("Key_Backspace", "Backspace"), ("Key_Space", "Space"),
    ("Key_Tab", "Tab"), ("Key_Up", "Up"), ("Key_Down", "Down"), ("Key_Left", "Left"), ("Key_Right", "Right"),
    ("Key_PageUp", "PageUp"), ("Key_PageDown", "PageDown"), ("Key_Home", "Home"), ("Key_End", "End"),
    ("Key_Insert", "Insert"), ("Key_Delete", "Delete"), ("Key_Minus", "-"),
    ("Key_Equal", "="), ("Key_BracketLeft", "["), ("Key_BracketRight", "]"), ("Key_Backslash", "\\"),
    ("Key_Semicolon", ";"), ("Key_Apostrophe", "'"), ("Key_QuoteLeft", "`"), ("Key_Period", "."), ("Key_Slash", "/"))}
QT_KEYPAD = {_qk(k): v for k, v in (
    ("Key_Enter", "Keypad Enter"), ("Key_Return", "Keypad Enter"), ("Key_Plus", "Keypad +"), ("Key_Minus", "Keypad -"),
    ("Key_Asterisk", "Keypad *"), ("Key_Slash", "Keypad /"), ("Key_Period", "Keypad ."), ("Key_Comma", "Keypad ."),
    ("Key_Delete", "Keypad ."), ("Key_Insert", "Keypad 0"), ("Key_End", "Keypad 1"), ("Key_Down", "Keypad 2"),
    ("Key_PageDown", "Keypad 3"), ("Key_Left", "Keypad 4"), ("Key_Clear", "Keypad 5"), ("Key_Right", "Keypad 6"),
    ("Key_Home", "Keypad 7"), ("Key_Up", "Keypad 8"), ("Key_PageUp", "Keypad 9"))}
QT_KEYPAD.update({_qk("Key_%d" % n): "Keypad %d" % n for n in range(10)})
QT_MODS = {_qk("Key_Shift"): "%s Shift", _qk("Key_Control"): "%s Ctrl", _qk("Key_Alt"): "%s Alt", _qk("Key_AltGr"): "%s Alt",
           _qk("Key_Meta"): "%s GUI", _qk("Key_Super_L"): "Left GUI", _qk("Key_Super_R"): "Right GUI"}
RIGHT_NATIVE = {0xffe2, 0xffe4, 0xffea, 0xffec, 0xffe8, 0xfe03,       # X11 keysyms Shift_R, Control_R, Alt_R, Super_R, Meta_R, AltGr
                0xA1, 0xA3, 0xA5, 0x5C}                                # Windows VK_RSHIFT, VK_RCONTROL, VK_RMENU, VK_RWIN
RIGHT_SCAN = {0x36, 0x11D, 0x138, 0x15C}                               # Windows scan codes (extended bit 0x100)


def sdl_key_from_qt(e):
    """The SDL name of a QKeyEvent's key, or None for one --keys cannot name ("," separates the --keys entries)."""
    k = e.key()
    if e.modifiers() & Qt.KeyboardModifier.KeypadModifier and k in QT_KEYPAD:
        return QT_KEYPAD[k]
    if k in QT_MODS:
        fmt = QT_MODS[k]
        if "%s" not in fmt:
            return fmt
        right = e.nativeVirtualKey() in RIGHT_NATIVE or (os.name == "nt" and e.nativeScanCode() in RIGHT_SCAN) \
            or k == _qk("Key_AltGr")
        return fmt % ("Right" if right else "Left")
    if k in QT_TO_SDL:
        return QT_TO_SDL[k]
    if _qk("Key_A") <= k <= _qk("Key_Z") or _qk("Key_0") <= k <= _qk("Key_9"):
        return chr(k)
    if _qk("Key_F1") <= k <= _qk("Key_F24"):
        return "F%d" % (k - _qk("Key_F1") + 1)
    return None


# ---------------------------------------------------------------------------------------------- look
# The game's own Select menu: cream windows on a pink field, wood and stone around (launcher_look.py; the pictures come
# from the player's disc, launcher_skin.py), over the Fusion style and a style sheet on the launcher window only (the save
# editor keeps its own).
THEME = dict(bg="#f8c8c0", side="#f3e0cf", card="#ffeede", line="#dcbba0", text="#281810", muted="#745040",
             faint="#a38877", accent="#3f7d16", accent_hi="#4c941c", accent_press="#2f6210", accent_soft="#e2edca",
             accent_t="#ffffff", input="#fffaf4", input_line="#8a4a2c", hover="#fff3e2", press="#f0d8c2",
             warn="#b3261e", code="#fffaf4", nav_hover="#fff3e2", track="#dfc8b4", title="#8a4a22", wood="#9a5a2c",
             wood_hi="#ae6a36", wood_press="#7c4520", wood_edge="#4a2612")
HINT_INDENT = 49           # a hint under a check box: in line with its text (switch 40 + spacing 9)
DOT = {"ok": "#1e9e4a", "bad": "#d13438", "busy": "#e08a00", "info": "#8a8f98"}
PAGES = ["play", "gfx", "fx", "controls", "mods", "rando", "cut", "log"]
# the shader previews: the still drawn at 3x (960 x 768, PAL 320 x 256), the tiles show a part of it at half size, the
# big preview another part at 1:1 (the text box and Tombi)
SH_PREVIEW_SIZE = (960, 768)
SH_TILE, SH_BIG = QRect(40, 420, 400, 320), QRect(0, 190, 640, 512)
_ART_DIR = None


def art_dir(t):
    """Check marks, radio dots and the combobox arrow as PNGs (drawn 3x: sharp at any DPI) in a temporary folder
    for the style sheet."""
    global _ART_DIR
    if _ART_DIR is None:
        import tempfile, atexit, shutil
        _ART_DIR = tempfile.mkdtemp(prefix="tombi-launcher-")
        atexit.register(shutil.rmtree, _ART_DIR, True)
    d = os.path.join(_ART_DIR, "look")
    if os.path.isdir(d):
        return d.replace("\\", "/")
    os.makedirs(d)
    S = 54

    def img(fn, draw, w=S, h=S):
        """Draws a small picture and saves it for the style sheet."""
        im = QImage(w, h, QImage.Format_ARGB32_Premultiplied)
        im.fill(Qt.transparent)
        p = QPainter(im)
        p.setRenderHint(QPainter.Antialiasing)
        draw(p)
        p.end()
        im.save(os.path.join(d, fn))

    def switch(fill, edge, knob, on):         # 40 x 22, square like the game's windows
        def draw(p):
            """Draws the check box."""
            p.setRenderHint(QPainter.Antialiasing, False)
            p.fillRect(0, 0, 120, 66, QColor(edge))
            p.fillRect(6, 6, 108, 54, QColor(fill))
            p.fillRect(66 if on else 12, 12, 42, 42, QColor(knob))
        return draw

    def radio(fill, edge, dot):
        """Creates the drawing of a radio button."""
        def draw(p):
            """Draws the radio button."""
            p.setPen(QPen(QColor(edge), 3.2))
            p.setBrush(QColor(fill))
            p.drawEllipse(QRectF(2.5, 2.5, S - 5, S - 5))
            if dot:
                p.setPen(Qt.NoPen)
                p.setBrush(QColor(dot))
                p.drawEllipse(QRectF(16, 16, S - 32, S - 32))
        return draw

    def arrow(col):
        """Creates the drawing of a list's arrow."""
        def draw(p):
            """Draws the arrow."""
            pen = QPen(QColor(col), 5)
            pen.setCapStyle(Qt.RoundCap)
            pen.setJoinStyle(Qt.RoundJoin)
            p.setPen(pen)
            path = QPainterPath(QPointF(15, 21))
            path.lineTo(27, 33)
            path.lineTo(39, 21)
            p.drawPath(path)
        return draw
    sw = lambda fn, *a: img(fn, switch(*a), 120, 66)
    sw("check_off.png", "#b39a8a", t["wood_edge"], "#fffaf4", False)
    sw("check_off_hover.png", "#c4a995", t["wood_edge"], "#ffffff", False)
    sw("check_on.png", "#3f9a1c", "#1f4a0c", "#fffaf4", True)
    sw("check_off_dis.png", t["track"], t["line"], t["side"], False)
    sw("check_on_dis.png", "#b9cfa4", t["line"], t["side"], True)
    img("radio_off.png", radio(t["input"], t["input_line"], None))
    img("radio_off_hover.png", radio(t["input"], t["accent"], None))
    img("radio_on.png", radio(t["input"], t["accent"], t["accent"]))
    img("radio_off_dis.png", radio(t["side"], t["line"], None))
    img("radio_on_dis.png", radio(t["side"], t["line"], t["faint"]))
    img("arrow.png", arrow(t["muted"]))
    img("arrow_up.png", lambda p: (p.translate(0, S), p.scale(1, -1), arrow(t["muted"])(p)))
    img("arrow_dis.png", arrow(t["faint"]))
    return d.replace("\\", "/")


def launcher_qss(t):
    """Style sheet of the launcher."""
    fam = LL.load_fonts()["title"]
    title = tr("c.library") + tr("c.quick")            # Luckiest Guy where it has the language's letters
    tfont = 'font-family: "%s"; font-weight: 400' % fam if fam and LL.has_title_glyphs(title) else "font-weight: 800"
    v = dict(t, art=art_dir(t), tfont=tfont,
             weight=600 if LL.has_title_glyphs(title) else 400)      # (the system's Armenian has no weight between)
    return """
#page, QScrollArea, #scrollBody { background: %(bg)s; }
QWidget { color: %(text)s; font-weight: %(weight)s; }
QToolTip { background: %(card)s; color: %(text)s; border: 1px solid %(line)s; padding: 4px 8px; }
#build { color: %(muted)s; font-size: 9pt; }
QScrollArea { border: none; }
QFrame#card QLabel, QFrame#card QCheckBox, QFrame#card QRadioButton { background: transparent; }
#cardTitle { font-size: 16pt; %(tfont)s; color: %(title)s; border-bottom: 2px solid %(line)s; padding: 2px 0px 3px 0px; }
#cellTitle { font-weight: 700; }
#muted { color: %(muted)s; }
#warn { color: %(warn)s; }
#okText { color: #1d7a33; }
#badText { color: #b3261e; }
#busyText { color: #a05c00; }
#accentText { color: %(accent)s; }
#nameSel { color: %(accent)s; font-weight: 600; }
#nameWarn { color: %(warn)s; }
QFrame#sep { background: %(line)s; border: none; min-height: 1px; max-height: 1px; }
#bar QLabel { color: #ffffff; background: transparent; }
#bar #tip { font-size: 11pt; font-weight: 700; }
#bar #summary { font-size: 9.5pt; color: #ffeed0; }
QPushButton { background: %(wood)s; color: #ffffff; font-weight: 700; border: 2px solid %(wood_edge)s;
    border-top-color: #c98a52; border-left-color: #c98a52; padding: 5px 13px; min-height: 18px; }
QPushButton:hover { background: %(wood_hi)s; }
QPushButton:pressed { background: %(wood_press)s; border-color: %(wood_edge)s; }
QPushButton:disabled { color: %(side)s; background: #c3a994; border-color: #b0937d; }
QPushButton:focus { border-color: #ffe060; }
QPushButton#update { background: %(accent)s; border-color: #1f4a0c; }
QPushButton#update:hover { background: %(accent_hi)s; }
QPushButton#seg, QPushButton#segL, QPushButton#segR, QPushButton#keycap, QPushButton#swatch { background: %(input)s;
    color: %(text)s; border: 2px solid %(input_line)s; padding: 5px 13px; }
QPushButton#seg, QPushButton#segR { margin-left: -2px; }
QPushButton#seg:hover, QPushButton#segL:hover, QPushButton#segR:hover, QPushButton#keycap:hover { background: %(press)s; }
QPushButton#seg:focus, QPushButton#segL:focus, QPushButton#segR:focus, QPushButton#keycap:focus,
QPushButton#swatch:focus { border-color: %(accent)s; }
QPushButton#seg:disabled, QPushButton#segL:disabled, QPushButton#segR:disabled, QPushButton#keycap:disabled {
    background: %(side)s; color: %(faint)s; border-color: %(line)s; }
QPushButton#seg:checked, QPushButton#segL:checked, QPushButton#segR:checked {
    background: %(accent)s; color: %(accent_t)s; }
QPushButton#seg:checked:disabled, QPushButton#segL:checked:disabled, QPushButton#segR:checked:disabled {
    background: %(track)s; color: %(muted)s; }
QPushButton#keycap { text-align: center; }
QPushButton#keycap:checked { background: %(accent)s; border-color: %(accent)s; color: %(accent_t)s; }
QPushButton#swatch { min-width: 64px; }
QToolButton#shTile { border: 2px solid %(line)s; padding: 6px; background: %(input)s; }
QToolButton#shTile:hover { background: %(nav_hover)s; }
QToolButton#shTile:checked { border: 2px solid %(accent)s; color: %(accent)s; font-weight: 700; }
QLabel#shPreview { background: #000000; color: #d0d0d0; }
QToolButton#info { border: none; background: transparent; color: %(accent)s; font-size: 13pt; font-weight: 700; padding: 0px 2px; }
QToolButton#info:hover { color: %(accent_hi)s; }
QLineEdit, QComboBox, QSpinBox { background: %(input)s; border: 2px solid %(input_line)s;
    padding: 4px 8px; min-height: 18px; selection-background-color: %(accent)s; selection-color: #ffffff; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: %(accent)s; }
QComboBox:hover, QLineEdit:hover, QSpinBox:hover { background: %(hover)s; }
QComboBox:disabled, QLineEdit:disabled { color: %(faint)s; background: %(side)s; border-color: %(line)s; }
QComboBox::drop-down { border: none; width: 26px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(%(art)s/arrow.png); width: 14px; height: 14px; }
QComboBox::down-arrow:disabled { image: url(%(art)s/arrow_dis.png); }
QComboBox QAbstractItemView { background: %(card)s; border: 2px solid %(input_line)s; padding: 2px;
    outline: none; selection-background-color: %(accent_soft)s; selection-color: %(text)s; }
QSpinBox::up-button, QSpinBox::down-button { width: 18px; border: none; background: transparent; }
QSpinBox::up-arrow { image: url(%(art)s/arrow_up.png); width: 10px; height: 10px; }
QSpinBox::down-arrow { image: url(%(art)s/arrow.png); width: 10px; height: 10px; }
QCheckBox, QRadioButton { spacing: 9px; padding: 2px 0px; }
QCheckBox::indicator { width: 40px; height: 22px; }
QRadioButton::indicator { width: 18px; height: 18px; }
QCheckBox::indicator:unchecked { image: url(%(art)s/check_off.png); }
QCheckBox::indicator:unchecked:hover { image: url(%(art)s/check_off_hover.png); }
QCheckBox::indicator:checked { image: url(%(art)s/check_on.png); }
QCheckBox::indicator:unchecked:disabled { image: url(%(art)s/check_off_dis.png); }
QCheckBox::indicator:checked:disabled { image: url(%(art)s/check_on_dis.png); }
QRadioButton::indicator:unchecked { image: url(%(art)s/radio_off.png); }
QRadioButton::indicator:unchecked:hover { image: url(%(art)s/radio_off_hover.png); }
QRadioButton::indicator:checked { image: url(%(art)s/radio_on.png); }
QRadioButton::indicator:unchecked:disabled { image: url(%(art)s/radio_off_dis.png); }
QRadioButton::indicator:checked:disabled { image: url(%(art)s/radio_on_dis.png); }
QCheckBox:disabled, QRadioButton:disabled { color: %(faint)s; }
QProgressBar { background: %(track)s; border: 2px solid %(wood_edge)s; min-height: 8px; max-height: 8px; }
QProgressBar::chunk { background: #58b02c; }
QPlainTextEdit#code { background: %(code)s; border: 2px solid %(input_line)s; padding: 4px;
    selection-background-color: %(accent)s; selection-color: #ffffff; }
QScrollBar:vertical { background: #e9b0a6; width: 14px; margin: 0px; }
QScrollBar::handle:vertical { background: %(wood)s; border: 2px solid %(wood_edge)s; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: %(wood_hi)s; }
QScrollBar:horizontal { background: #e9b0a6; height: 14px; margin: 0px; }
QScrollBar::handle:horizontal { background: %(wood)s; border: 2px solid %(wood_edge)s; min-width: 32px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QDialog, QMessageBox { background: %(card)s; }
""" % v


def launcher_palette(t):
    """Qt colours of the launcher."""
    p = QPalette()
    for role, key in ((QPalette.Window, "bg"), (QPalette.WindowText, "text"), (QPalette.Base, "input"),
                      (QPalette.AlternateBase, "card"), (QPalette.Text, "text"), (QPalette.Button, "input"),
                      (QPalette.ButtonText, "text"), (QPalette.Highlight, "accent"), (QPalette.ToolTipBase, "card"),
                      (QPalette.ToolTipText, "text"), (QPalette.PlaceholderText, "faint"), (QPalette.Mid, "line"),
                      (QPalette.Link, "accent")):
        p.setColor(role, QColor(t[key]))
    p.setColor(QPalette.HighlightedText, QColor("#ffffff"))
    for role, key in ((QPalette.Text, "faint"), (QPalette.WindowText, "faint"), (QPalette.ButtonText, "faint")):
        p.setColor(QPalette.Disabled, role, QColor(t[key]))
    return p


def flag_pixmap(n, w=24, h=16):
    """A small drawn flag for a game language (no files, no emoji), drawn at 2x for HiDPI."""
    k = 2
    pm = QPixmap(w * k, h * k)
    pm.fill(Qt.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.Antialiasing)
    p.scale(k, k)

    def fill(x0, y0, x1, y1, c):
        """Fills a rectangle."""
        p.fillRect(QRectF(x0, y0, x1 - x0, y1 - y0), QColor(c))
    if n == 0:        # United Kingdom (simplified)
        fill(0, 0, w, h, "#012169")
        p.setPen(QPen(QColor("white"), 3))
        p.drawLine(QPointF(0, 0), QPointF(w, h))
        p.drawLine(QPointF(w, 0), QPointF(0, h))
        p.setPen(QPen(QColor("#C8102E"), 1))
        p.drawLine(QPointF(0, 0), QPointF(w, h))
        p.drawLine(QPointF(w, 0), QPointF(0, h))
        fill(0, h / 2 - 3, w, h / 2 + 3, "white")
        fill(w / 2 - 3, 0, w / 2 + 3, h, "white")
        fill(0, h / 2 - 2, w, h / 2 + 2, "#C8102E")
        fill(w / 2 - 2, 0, w / 2 + 2, h, "#C8102E")
    elif n == 1:      # France
        fill(0, 0, w / 3, h, "#0055A4")
        fill(w / 3, 0, w * 2 / 3, h, "white")
        fill(w * 2 / 3, 0, w, h, "#EF4135")
    elif n == 2:      # Germany
        fill(0, 0, w, h / 3, "black")
        fill(0, h / 3, w, h * 2 / 3, "#DD0000")
        fill(0, h * 2 / 3, w, h, "#FFCE00")
    elif n == 3:      # Italy
        fill(0, 0, w / 3, h, "#009246")
        fill(w / 3, 0, w * 2 / 3, h, "white")
        fill(w * 2 / 3, 0, w, h, "#CE2B37")
    elif n == 4:      # Netherlands
        fill(0, 0, w, h / 3, "#AE1C28")
        fill(0, h / 3, w, h * 2 / 3, "white")
        fill(0, h * 2 / 3, w, h, "#21468B")
    elif n == 5:      # Spain
        fill(0, 0, w, h, "#AA151B")
        fill(0, h / 4, w, h - h / 4, "#F1BF00")
    elif n == 6:      # Portugal
        fill(0, 0, w * 2 / 5, h, "#006600")
        fill(w * 2 / 5, 0, w, h, "#FF0000")
        p.setPen(QPen(QColor("#FFE000"), 1.6))
        p.setBrush(Qt.NoBrush)
        p.drawEllipse(QPointF(w * 2 / 5, h / 2), h / 4, h / 4)
    elif n == 7:      # Sweden
        fill(0, 0, w, h, "#006AA7")
        fill(0, h / 2 - 2, w, h / 2 + 2, "#FECC02")
        fill(w * 3 / 8 - 2, 0, w * 3 / 8 + 2, h, "#FECC02")
    elif n == 8:      # Denmark
        fill(0, 0, w, h, "#C8102E")
        fill(0, h / 2 - 2, w, h / 2 + 2, "white")
        fill(w * 3 / 8 - 2, 0, w * 3 / 8 + 2, h, "white")
    elif n == 9:      # United States (simplified: the English of the USA disc)
        for i in range(7):
            fill(0, h * 2 * i / 13, w, h * (2 * i + 1) / 13, "#B22234")
            if i < 6:
                fill(0, h * (2 * i + 1) / 13, w, h * (2 * i + 2) / 13, "white")
        fill(0, 0, w * 0.42, h * 7 / 13, "#3C3B6E")
    elif n == "pl":   # Poland
        fill(0, 0, w, h / 2, "white")
        fill(0, h / 2, w, h, "#DC143C")
    elif n == "hy":   # Armenia
        fill(0, 0, w, h / 3, "#D90012")
        fill(0, h / 3, w, h * 2 / 3, "#0033A0")
        fill(0, h * 2 / 3, w, h, "#F2A800")
    elif n == "ru":   # Russia
        fill(0, 0, w, h / 3, "white")
        fill(0, h / 3, w, h * 2 / 3, "#0039A6")
        fill(0, h * 2 / 3, w, h, "#D52B1E")
    elif n == 10:     # Japan (the Japanese disc)
        fill(0, 0, w, h, "white")
        p.setPen(Qt.NoPen)
        p.setBrush(QColor("#BC002D"))
        p.drawEllipse(QPointF(w / 2, h / 2), h * 0.3, h * 0.3)
    p.setPen(QPen(QColor(0, 0, 0, 60), 0.6))
    p.setBrush(Qt.NoBrush)
    p.drawRect(QRectF(0.3, 0.3, w - 0.6, h - 0.6))
    p.end()
    pm.setDevicePixelRatio(k)
    return pm


def window_icon():
    """Icon of the window."""
    for d in (os.path.join(getattr(sys, "_MEIPASS", ""), "icons"), os.path.join(ROOT, "tools", "icons")):
        for name in ("launcher", "port", "gfx"):
            for ext in ((".ico", ".png") if os.name == "nt" else (".png", ".ico")):
                p = os.path.join(d, name + ext)
                if os.path.isfile(p):
                    ic = QIcon(p)
                    if not ic.isNull():
                        return ic
    return QIcon()


CUT_ITEMS = ["boatman", "letter", "board", "berries", "bubble", "titles", "funga"]     # --cut-content=LIST items (port/fixes.txt, runtime/main.c)


def cut_items(s):
    """The cut-content items switched on: the per-item keys of the pick list; settings saved before the list had one
    switch (cut_content), which meant every item."""
    if any(("cut_i_" + k) in s for k in CUT_ITEMS):
        return [k for k in CUT_ITEMS if s.get("cut_i_" + k)]
    return list(CUT_ITEMS) if s.get("cut_content") else []


def cut_offered():
    """The cut-content items the selected game's version has: all of them on PAL ("cut"), on the USA disc every one
    but the event titles ("cutitems": they read PAL's title table), none elsewhere."""
    if has("cut"):
        return list(CUT_ITEMS)
    return [k for k in CUT_ITEMS if k != "titles"] if has("cutitems") else []


def cut_args(s, offered=None):
    """Port options for the cut content that is on."""
    offered = list(CUT_ITEMS) if offered is None else offered
    items = [k for k in cut_items(s) if k in offered]
    if not items:
        return []
    return ["--cut-content"] if len(items) == len(CUT_ITEMS) else ["--cut-content=" + ",".join(items)]


def rando_usa():
    """The randomizer modes are in tombi-pc-usa only (runtime/fuzzy_ap.c and its hooks in port/fixes.txt)."""
    return (GL.version_of(current_sha1()) or {}).get("key") == "usa"


def tracker_options(s):
    """--check-tracker's options (runtime/fuzzy_tracker.c) from the Randomizer page."""
    o = [k for k, key, d in (("show", "tracker_show", True), ("events", "tracker_events", True), ("chests", "tracker_chests", True),
                             ("items", "tracker_items", True), ("hidedone", "tracker_hidedone", False), ("window", "tracker_window", False))
         if s.get(key, d)]
    if not any(k in o for k in ("events", "chests", "items")):
        o += ["events", "chests", "items"]
    o.append("size=%d" % (s.get("tracker_size") if s.get("tracker_size") in (1, 2, 3) else 2))
    return ",".join(o)


def build_command(s, civ_play=None):
    """The tombi-pc command line for the settings s (and a rebuilt town button's civ_play, never saved); returns
    (cmd, gfx_note), gfx_note telling the log why the Spanish redraws (--patch-tex) are or are not passed."""
    s = dict(s, civ_play=civ_play)
    tl = test_lang(s)
    if tl:
        s["lang"] = 0          # a testing language runs over the English game
    exe = game_binary()
    source = ["--data", data_dir()] if data_ready() else ["--disc", bin_of_cue(s["disc"])]
    cmd = [exe] + source + ["--window", "--scale", str(s.get("scale", 2)),
           "--log-fps", "2",      # the measured vblank rate and its histogram in the log (no counter on screen)
           "--renderer", "soft" if s.get("renderer") == "soft" else "gl",
           "--aspect", s.get("aspect", "auto") if s.get("aspect", "auto") in ("square", "16:9", "21:9", "32:9", "auto") else "4:3"]
    if s.get("zoom_out") in (16, 32, 48, 64):   # more picture above (docs/PORT.md "Zoom out")
        cmd += ["--zoom-out", str(s["zoom_out"])]
    else:   # the option off: level 4 set up but not shown until the zoom action (L2 / LT / A) turns it on
        cmd += ["--zoom-out", "64", "--zoom-start", "off"]
    # rewind is optional (the user, 2026-12-18): with no key or button bound to it the game keeps no history
    if not M.saved_keys(s.get("keys") if s.get("keys_on") else None).get("rewind") and not saved_pad_map(s.get("pad_map")).get("rewind"):
        cmd += ["--rewind-mb", "0"]
    if s.get("renderer") != "soft" and s.get("internal_res", 1) in (2, 3, 4, 6, 8):
        cmd += ["--internal-res", str(s["internal_res"])]
    if s.get("renderer") != "soft":        # the graphics options (OpenGL only; docs/PORT.md "Graphics options")
        if s.get("crt") in ("scanlines", "aperture", "tv"):
            cmd += ["--crt", s["crt"]]
        if s.get("aa") in ("fxaa", "ssaa"):
            cmd += ["--aa", s["aa"]]
        if s.get("texture_filter") in ("bilinear", "3d"):
            cmd += ["--texture-filter", s["texture_filter"]]
        if shader_on(s) and s.get("shader") not in (None, "", "off"):   # a RetroArch preset (tools/shader_presets.py)
            preset, pargs = SHP.port_preset(app_dir(), s["shader"], (s.get("shader_params") or {}).get(s["shader"]))
            if preset:
                cmd += ["--shader", preset] + pargs
    fps = s.get("fps") or ("auto" if s.get("fps60") and s.get("experimental") else "off")
    if fps != "off":                       # --fps: interpolated presents (both renderers; the old OpenGL-only 60 fps switch = auto)
        cmd += ["--fps", str(fps)]
    if s.get("square_pixels"):       # --pixels square: the wide frame with square pixels, not a TV's (runtime/main.c)
        cmd += ["--pixels", "square"]
    if not s.get("vsync", True):     # --vsync off: each frame at once, it may tear (runtime/sdl.c)
        cmd += ["--vsync", "off"]
    if s.get("fast_load"):           # --fast-load: the loader's steps in one go, no NOW LOADING (shims/psyq.c)
        cmd += ["--fast-load"]
    if tomba2_dir(s):                # --tomba3d: Tombi! 2's 3D Tomba (port2/runtime/tomba3d.c)
        cmd += ["--tomba3d", tomba2_dir(s)]
    if tomba2_dir(s, "pigs3d"):      # --pigs3d: its pigs in the place of the ordinary ones (port2/runtime/pigs3d.c)
        cmd += ["--pigs3d", tomba2_dir(s, "pigs3d")]
    if tomba2_dir(s, "birds3d"):     # --birds3d: and its Kokka bird (port2/runtime/birds3d.c)
        cmd += ["--birds3d", tomba2_dir(s, "birds3d")]
    if s.get("rewilded_logo") and (has("cut") or has("cutitems")):   # --rewilded-logo: PAL and USA (port2/runtime/rewilded.c)
        cmd += ["--rewilded-logo"]
    lang = has("lang")         # (the USA build is English only: no --lang, no Spanish redraws, no labels)
    if lang and s.get("lang"):
        cmd += ["--lang", str(s["lang"])]
    if lang and str(s.get("lang")) == "5" and (s.get("subscreen_labels") or "").strip():
        cmd += ["--subscreen-labels", s["subscreen_labels"].strip()]   # the Select tabs / leaf buttons, in the disc's lettering
    if has("cut") or has("cutitems"):
        cmd += cut_args(s, cut_offered())                             # the pick list (all items = the plain switch)
    if has("cutitems") and not has("cut") and not test_lang(s) and set(cut_items(s)) & {"boatman", "letter", "board"}:
        usa_cut = bundled_patch("en_cut_content_usa.tpatch")          # the English cut lines for the USA disc: tombi-pc
        if usa_cut:                                                   # picks the file from --patch-dir by itself
            cmd += ["--patch-dir", os.path.dirname(usa_cut)]
    if has("cut") and s.get("wings_on"):
        wd = wings_dirs(s)                                            # both demo discs are needed
        if wd:
            cmd += ["--wings-glide", wd[0], "--wings-pre9", wd[1]]    # its own switch, not part of --cut-content
    gfx = os.path.join(data_dir(), DP.GFX_TBTX)    # the Spanish redraws the text patch generated (tools/gfx_es)
    if not lang:
        note = "no (%s: English only)" % (GL.version_of(current_sha1()) or {}).get("region", "?")
    elif str(s.get("lang")) != "5":
        note = "no (language is not Spanish)"
    elif cmd[1] != "--data":
        note = "no (running from the disc image, not data/)"
    elif s.get("gfx_redraws", True) is False:
        note = "no (redrawn graphics off: gfx_redraws, the Steam patcher's option)"
    elif not os.path.isfile(gfx):
        note = "no (%s missing: text patch off, or its redraws were skipped)" % gfx
    else:
        cmd += ["--patch-tex", gfx]
        note = "yes (%s)" % gfx
    if tl:
        tp, recipe = test_lang_files(tl)
        if not (tp and recipe):
            note = "testing language %s: no (its text patch or graphics recipe is missing)" % tl
        else:
            cmd += ["--text-patch", tp, "--gfx-recipe", recipe, "--gfx-loc"]
            note = "testing language %s: yes (%s, %s)" % (tl, tp, recipe)
            intro = test_lang_intro(tl)
            if intro:
                cmd += ["--movie-audio", intro]      # the English game's intro movie, dubbed
                note += ", dubbed intro (%s)" % intro
    if lang and s.get("gfx_redraws", True) is False:
        cmd += ["--no-gfx-es"]               # the native redraws of --lang 1-8 off (the Steam patcher's option)
    rp = rev0_text_patch(s)
    if rp:
        cmd += ["--text-patch", rp]
    if not translation_native(s):
        cmd += ["--no-translation-file"]      # tombi2 would load translation.tpatch from its cwd: only when it is the choice
    sd = version_save_dir(s.get("savedir") or "")
    if sd:
        if sd != s.get("savedir"):         # (a version's own subfolder: the port does not create folders)
            os.makedirs(sd, exist_ok=True)
        cmd += ["--save-dir", sd]
    op = steam_ost_pak(s) if s.get("remastered_music") else None
    if op:
        cmd += ["--music-pak", op]       # Limited Run's remastered songs (port2/shims/sound_remaster.inc)
    if s.get("texpack") and os.path.isdir(s["texpack"]) and s.get("renderer") != "soft" and s.get("experimental"):
        cmd += ["--texture-pack", s["texpack"]]
    vd = steam_videos(s) if s.get("lrg_videos") else None
    if vd:
        cmd += ["--lrg-videos", vd]      # Limited Run's HD movies in place of the disc's (runtime/lrg_video.c)
    if s.get("subtitles"):
        cmd += ["--subtitles"]
    if has("ach") and s.get("achievements", True):
        cmd += ["--achievements"]        # the port's own pop-up and the Select menu's screen (docs/ACHIEVEMENTS.md)           # spoken movies (100 year old man) get subtitles (runtime/movie_subs.c)
    if s.get("fullscreen"):
        cmd += ["--fullscreen"]
    if s.get("show_fps"):
        cmd += ["--show-fps"]
    if s.get("dualshock"):
        cmd += ["--dualshock"]
    try:
        rumble = max(0, min(200, int(s.get("rumble", 100))))
    except (TypeError, ValueError):
        rumble = 100
    if rumble != 100:
        cmd += ["--rumble", str(rumble)]
    pm = pad_map_arg(s.get("pad_map"))
    if pm:
        cmd += ["--pad-map", pm]
    if has("prompts") and s.get("prompts_style", "auto") in ("playstation", "xbox", "nintendo", "generic", "custom", "keyboard"):
        cmd += ["--prompts", s["prompts_style"]]
    if has("prompts") and s.get("prompts_style") == "custom":
        cmd += ["--prompt-colors", s.get("prompt_colors") or PC.DEFAULT]
    # no --launcher-exit on PC: the Quit Game entries are for handhelds; here the window is simply closed
    # a version without the PAL-address mods gets the portable ones only (no --hz: an NTSC build runs at 60 by itself)
    cmd += M.mod_args(s, app_dir(), allowed=None if has("pokes") else M.PORTABLE_MODS, usa=rando_usa())
    if rando_usa() and s.get("rando_mode") in ("solo", "ap"):
        cmd += ["--solo-randomizer" if s["rando_mode"] == "solo" else "--archipelago"]
    if rando_usa() and s.get("tracker_on"):
        cmd += ["--check-tracker=" + tracker_options(s)]
    if has("cut"):
        cmd += M.civ_args(s, os.path.join(civ_dir(), "maps"), os.path.join(civ_dir(), "wfm"))
    return cmd, note


# ---------------------------------------------------------------------------------------------- settings
_TCL_TRUE, _TCL_FALSE = ("1", "true", "yes", "on"), ("0", "false", "no", "off")


def coerce(v, kind):
    """A saved value read as the launcher's widgets read it (bool / int / str), or ValueError when it cannot be
    (then the saved value is kept as it is, and the widget shows its default)."""
    if kind is bool:
        if isinstance(v, (bool, int, float)):
            return bool(v)
        t = str(v).strip().lower()
        if t in _TCL_TRUE or t in _TCL_FALSE:
            return t in _TCL_TRUE
        raise ValueError(v)
    if kind is int:
        if isinstance(v, bool):
            return int(v)
        if isinstance(v, int):
            return v
        try:
            return int(str(v).strip())
        except ValueError:
            return int(float(str(v).strip()))
    if isinstance(v, bool):
        return "1" if v else "0"
    return v if isinstance(v, str) else str(v)


class Bridge(QObject):
    """Runs callables on the GUI thread (the disc check / extraction / texture dump / town generation threads)."""
    call = Signal(object)

    def __init__(self):
        super().__init__()
        self.call.connect(lambda fn: fn())


class WheelGuard(QObject):
    """Comboboxes and spin boxes inside the scrolled pages change only when focused: a wheel over them scrolls the page."""

    def eventFilter(self, obj, e):
        """Stops the mouse wheel from changing lists by accident."""
        if e.type() == QEvent.Wheel and isinstance(obj, (QComboBox, QAbstractSpinBox)) and not obj.hasFocus() \
                and obj.window() is self.parent():         # (the save editor's widgets keep their own behaviour)
            w = obj.parentWidget()
            while w is not None and not isinstance(w, QScrollArea):
                w = w.parentWidget()
            if w is not None:
                QApplication.sendEvent(w.verticalScrollBar(), e)
            return True
        return False


class KeyButton(QPushButton):
    """A keyboard-table key: click, then the next key pressed is the new binding (Esc cancels; focus loss ends)."""

    def __init__(self, app, b):
        super().__init__()
        self.app, self.b = app, b
        self.setObjectName("keycap")
        self.setCheckable(True)
        self.clicked.connect(lambda: self.app._key_begin(self.b))

    def event(self, e):
        """Takes the key that is being assigned to a button."""
        if e.type() == QEvent.KeyPress and self.app.key_capture == self.b:
            self.app._key_press(self.b, e)
            return True
        return super().event(e)

    def focusOutEvent(self, e):
        """Stops waiting for a key when the focus leaves."""
        super().focusOutEvent(e)
        self.app._key_end(self.b)


class Swatch(QPushButton):
    """Button that shows a colour."""
    def set_color(self, rgb):
        """Changes the colour shown."""
        c = QColor("#%06x" % rgb)
        fg = "#000000" if c.lightness() > 140 else "#ffffff"
        self.setStyleSheet("QPushButton { background: %s; color: %s; border: 1px solid rgba(0,0,0,60); }" % (c.name(), fg))


class GlyphPreview(QWidget):
    """The four button prompts drawn as the game draws them (tools/prompt_custom.py = port2/shims/prompts.c)."""

    def __init__(self, st):
        super().__init__()
        self.st = st
        self.setFixedSize(12 * 7 * 3 + 40, 16 * 7 * 3 + 20)

    def paintEvent(self, _e):
        """Paints the flag with rounded corners."""
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        path = QPainterPath()
        path.addRoundedRect(QRectF(self.rect()), 10, 10)
        p.fillPath(path, QColor("#5a8a5a"))
        k = 6
        for i, (gx, gy) in enumerate([(1, 2), (2, 1), (0, 1), (1, 0)]):    # south, east, west, north on a 3 x 3 grid
            g = PC.glyph(i, self.st["sym"], *self.st["cols"][i])
            ox, oy = 10 + gx * 12 * k * 1.15, 10 + gy * 16 * k * 0.85
            for y, row in enumerate(g):
                for x, c in enumerate(row):
                    if c:
                        p.fillRect(QRectF(ox + x * k, oy + y * k, k, k), QColor(*c))
        p.end()


i18n.add({   # the controller photo: click a button, then press the controller button for it
    'en': {"pad.pressbtn": "Press a button", "gp.hint": "Any SDL2-compatible controller (Xbox, PS4/PS5, Switch Pro). Click a button on the photo and press the controller button you want for it (Esc or a click elsewhere cancels), or pick it in the list."},
    'es': {"pad.pressbtn": "Pulsa un botón", "gp.hint": "Cualquier mando compatible con SDL2 (Xbox, PS4/PS5, Switch Pro). Haz clic en un botón de la foto y pulsa el botón del mando que quieras para él (Esc o un clic fuera cancela), o elígelo en la lista."},
    'fr': {"pad.pressbtn": "Appuyez sur un bouton"}, 'de': {"pad.pressbtn": "Taste drücken"}, 'it': {"pad.pressbtn": "Premi un tasto"},
    'nl': {"pad.pressbtn": "Druk op een knop"}, 'pt': {"pad.pressbtn": "Carrega num botão"}, 'sv': {"pad.pressbtn": "Tryck på en knapp"},
    'da': {"pad.pressbtn": "Tryk på en knap"}, 'pl': {"pad.pressbtn": "Naciśnij przycisk"},
})


class PadListener:
    """The controllers, read through SDL2's GameController API (the names --pad-map takes) while a PS1 button on the
    Controls page waits for one.  SDL is loaded on first use; without it the page works as before (the list)."""
    BUTTONS, AXES = 21, 6

    def __init__(self):
        self.sdl, self.failed, self.pads, self.unnamed = None, False, {}, set()

    def _load(self):
        """Loads SDL to listen to the controllers."""
        if self.sdl or self.failed:
            return self.sdl
        import ctypes, ctypes.util
        try:
            if os.name == "nt":
                lib = ctypes.CDLL(os.path.join(bin_dir(), "sdl64", "SDL2.dll"))
            else:
                lib = ctypes.CDLL(ctypes.util.find_library("SDL2") or "libSDL2-2.0.so.0")
            vp, i = ctypes.c_void_p, ctypes.c_int
            lib.SDL_GameControllerOpen.restype = vp
            lib.SDL_GameControllerOpen.argtypes = [i]
            for f in ("SDL_GameControllerGetAttached", "SDL_GameControllerClose"):
                getattr(lib, f).argtypes = [vp]
            lib.SDL_GameControllerGetButton.argtypes = [vp, i]
            lib.SDL_GameControllerGetAxis.argtypes = [vp, i]
            lib.SDL_GameControllerGetAxis.restype = ctypes.c_int16
            lib.SDL_GameControllerGetStringForButton.restype = ctypes.c_char_p
            lib.SDL_GameControllerGetStringForAxis.restype = ctypes.c_char_p
            lib.SDL_JoystickOpen.restype = vp
            lib.SDL_JoystickOpen.argtypes = [i]
            for f in ("SDL_JoystickNumButtons", "SDL_JoystickNumAxes", "SDL_JoystickNumHats", "SDL_JoystickClose"):
                getattr(lib, f).argtypes = [vp]
            class Guid(ctypes.Structure):
                """SDL_JoystickGUID, which SDL returns by value."""
                _fields_ = [("data", ctypes.c_uint8 * 16)]
            lib.SDL_JoystickGetDeviceGUID.restype = Guid
            lib.SDL_GameControllerAddMapping.argtypes = [ctypes.c_char_p]
            lib.SDL_FlushEvents.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
            lib.SDL_SetHint(b"SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", b"1")   # no SDL window: the launcher checks its own focus
            lib.SDL_SetHint(b"SDL_GAMECONTROLLER_USE_BUTTON_LABELS", b"0")   # positions, as the game (runtime/sdl.c)
            if lib.SDL_Init(0x2000) != 0:                                    # SDL_INIT_GAMECONTROLLER
                raise OSError("SDL_Init")
            self.sdl = lib
        except (OSError, AttributeError):
            self.failed = True
        return self.sdl

    def available(self):
        """Tells whether the controllers can be read."""
        return self._load() is not None

    def close(self):
        """Let the controllers go (and SDL with them) once a binding is done, so the game finds them untouched."""
        lib = self.sdl
        if not lib:
            return
        for gc in self.pads.values():
            lib.SDL_GameControllerClose(gc)
        self.pads, self.unnamed = {}, set()
        lib.SDL_Quit()
        self.sdl = None

    def _name_buttons(self, d, iid):
        """A joystick SDL has no button names for gets a DirectInput pad's usual ones, as runtime/sdl.c
        joy_name_buttons gives it, so the button assigned here is the one the game reads."""
        lib = self.sdl
        if iid in self.unnamed or lib.SDL_JoystickGetDeviceType(d) not in (0, 1, 3, 5, 8):
            return
        self.unnamed.add(iid)
        j = lib.SDL_JoystickOpen(d)
        if not j:
            return
        buttons, axes, hats = lib.SDL_JoystickNumButtons(j), lib.SDL_JoystickNumAxes(j), lib.SDL_JoystickNumHats(j)
        lib.SDL_JoystickClose(j)
        if buttons < 4 or (axes < 2 and not hats):
            return
        guid = bytes(lib.SDL_JoystickGetDeviceGUID(d).data).hex()
        lib.SDL_GameControllerAddMapping((guid + ",Joystick,x:b0,a:b1,b:b2,y:b3,leftshoulder:b4,rightshoulder:b5,"
            "lefttrigger:b6,righttrigger:b7,back:b8,start:b9,leftstick:b10,rightstick:b11," +
            ("dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,leftx:a0,lefty:a1," if hats > 0 else
             "dpup:-a1,dpright:+a0,dpdown:+a1,dpleft:-a0,")).encode())

    def held(self):
        """The --pad-map sources held now on any controller: buttons, sticks pushed past 60 % (name + "-" / "+") and
        triggers past half."""
        lib = self._load()
        if not lib:
            return set()
        lib.SDL_GameControllerUpdate()
        lib.SDL_FlushEvents(0, 0xFFFFFFFF)
        for d in range(lib.SDL_NumJoysticks()):
            iid = lib.SDL_JoystickGetDeviceInstanceID(d)
            if iid not in self.pads and not lib.SDL_IsGameController(d):
                self._name_buttons(d, iid)
            if iid not in self.pads and lib.SDL_IsGameController(d):
                gc = lib.SDL_GameControllerOpen(d)
                if gc:
                    self.pads[iid] = gc
        out = set()
        for iid, gc in list(self.pads.items()):
            if not lib.SDL_GameControllerGetAttached(gc):
                lib.SDL_GameControllerClose(gc)
                del self.pads[iid]
                continue
            for b in range(self.BUTTONS):
                if lib.SDL_GameControllerGetButton(gc, b):
                    n = lib.SDL_GameControllerGetStringForButton(b)
                    if n:
                        out.add(n.decode())
            for a in range(self.AXES):
                v = lib.SDL_GameControllerGetAxis(gc, a)
                n = (lib.SDL_GameControllerGetStringForAxis(a) or b"").decode()
                if not n:
                    continue
                if n.endswith("trigger"):
                    if v > 16000:
                        out.add(n)
                elif v > 20000 or v < -20000:
                    out.add(n + ("+" if v > 0 else "-"))
        return out


PAD_LISTEN = PadListener()


class PadView(QWidget):
    """The PS1 pad photo (tools/icons/ps1_pad.png) with a leader line from each button to a chip showing the
    controller button bound to it; hovering highlights a button, clicking selects its row in the table below.
    Without the photo the same layout is drawn over a plain vector pad."""
    PAD_W, PAD_H = 660, 326
    # the photo (463x315, background removed) is drawn PHOTO_W base units wide with its top-left at PHOTO_XY; the
    # hotspots / line ends are in the photo's own pixels.  The photo looks at the pad from the front, so of each
    # shoulder only the top shows: L1/R1 are the light shoulder blocks, L2/R2 the dark ridge above them.
    PHOTO_XY, PHOTO_W, PHOTO_SIZE = (154, 34), 352, (463, 315)
    PHOTO_ROWS = {"l2": 26, "l1": 58, "up": 92, "left": 121, "down": 150, "right": 180,
                  "r2": 26, "r1": 58, "triangle": 92, "circle": 121, "cross": 150, "square": 180, "select": 306, "start": 306}
    PHOTO_SPOTS = {   # kind, box (photo px).  The pad is symmetric about x 231
        "l2": ("rect", 60, -4, 132, 10), "l1": ("rect", 50, 10, 140, 40),
        "r2": ("rect", 330, -4, 402, 10), "r1": ("rect", 322, 10, 412, 40),
        "up": ("rect", 77, 70, 109, 102), "down": ("rect", 77, 125, 109, 158),
        "left": ("rect", 48, 99, 79, 129), "right": ("rect", 105, 99, 137, 129),
        "triangle": ("oval", 349, 58, 387, 96), "circle": ("oval", 392, 97, 430, 135),
        "cross": ("oval", 349, 134, 387, 172), "square": ("oval", 306, 96, 344, 134),
        "select": ("rect", 186, 134, 215, 155), "start": ("rect", 245, 134, 276, 155),
    }
    # where each leader line ends (photo px); "v" routes go across to the x of their end, then straight up/down to it
    PHOTO_LINES = {"l2": (80, 5), "l1": (68, 26), "up": (82, 84), "left": (54, 114), "down": (82, 147), "right": ("v", 121, 125),
                   "r2": (382, 5), "r1": (394, 26), "triangle": (384, 72), "circle": (426, 116), "cross": (384, 158),
                   "square": ("v", 325, 131), "select": ("v", 201, 152), "start": ("v", 260, 152)}
    FACE = {"triangle": "#1fa67a", "circle": "#e0413c", "cross": "#4f7fd9", "square": "#d96bb0"}

    def __init__(self, app):
        super().__init__()
        self.app = app
        self.setMouseTracking(True)
        self.setMinimumHeight(300)
        self.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)
        p = icon_file("ps1_pad.png")
        self.photo = QPixmap(p) if p else QPixmap()
        self.spots = {}
        self.hot = None
        self._cache = None

    def sizeHint(self):
        """Qt: preferred size."""
        return QSize(660, 300)

    def _geom(self):
        """Scale and position of the controller's drawing."""
        cw, ch = self.width(), self.height()
        s = min(cw / self.PAD_W, ch / self.PAD_H, 1.3)
        return s, (cw - self.PAD_W * s) / 2, (ch - self.PAD_H * s) / 2

    def paintEvent(self, _e):
        """Paints the controller with its buttons."""
        t = self.app.t
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.setRenderHint(QPainter.SmoothPixmapTransform)
        s, ox, oy = self._geom()
        if s <= 0.05:
            return
        pw, ph = self.PHOTO_SIZE
        k = self.PHOTO_W / pw                      # photo px -> base units
        bx, by = self.PHOTO_XY
        X0, Y0 = ox + bx * s, oy + by * s
        f = k * s                                  # photo px -> widget px
        self.spots = {b: (kind, X0 + u0 * f, Y0 + v0 * f, X0 + u1 * f, Y0 + v1 * f)
                      for b, (kind, u0, v0, u1, v1) in self.PHOTO_SPOTS.items()}
        if not self.photo.isNull():
            dpr = self.devicePixelRatioF()
            w, h = max(1, round(pw * f * dpr)), max(1, round(ph * f * dpr))
            if self._cache is None or self._cache.size() != QSize(w, h):
                self._cache = self.photo.scaled(w, h, Qt.IgnoreAspectRatio, Qt.SmoothTransformation)
                self._cache.setDevicePixelRatio(dpr)
            p.drawPixmap(QPointF(X0, Y0), self._cache)
        else:
            self._draw_vector(p, X0, Y0, f)
        hot_set = {self.hot, self.app.pad_capture}
        acc = QColor(t["accent"])
        for b in M.BUTTONS:                        # the translucent ring of the hovered / selected button
            if b not in hot_set:
                continue
            kind, x0, y0, x1, y1 = self.spots[b]
            r = QRectF(x0, y0, x1 - x0, y1 - y0)
            fill = QColor(acc)
            fill.setAlpha(60)
            ring = QColor(acc)
            ring.setAlpha(235)
            p.setPen(QPen(ring, max(2.0, 2 * s)))
            p.setBrush(fill)
            if kind == "oval":
                p.drawEllipse(r)
            else:
                p.drawRoundedRect(r, 5 * s, 5 * s)
        pt = lambda u, v: (bx + u * k, by + v * k)
        R = self.PHOTO_ROWS
        lines = {}
        for b, end in self.PHOTO_LINES.items():
            if end[0] == "v":
                ex, ey = pt(*end[1:])
                lines[b] = [(ex, R[b]), (ex, ey)]
            else:
                lines[b] = [pt(*end)]
        nf, kf = QFont(self.font()), QFont(self.font())
        nf.setPixelSize(max(9, round(12.5 * s)))
        kf.setPixelSize(max(9, round(12.5 * s)))
        kf.setBold(True)
        nfm, kfm = QFontMetricsF(nf), QFontMetricsF(kf)
        P = lambda x, y: QPointF(ox + x * s, oy + y * s)
        cx = self.PAD_W / 2
        lx_in, rx_in = 150, self.PAD_W - 150
        chip_h, pad_x = 24, 9
        self.chips = {}
        for b, route in lines.items():
            y = R[b]
            left = b in ("l2", "l1", "up", "left", "down", "right", "select")
            edge_x = (cx - 38 if left else cx + 38) if b in ("select", "start") else (lx_in if left else rx_in)
            name = tr("btn." + b)
            key = tr("pad.pressbtn") + "…" if b == getattr(self.app, "pad_listen", None) else self.app._pad_key_text(b)
            room = (edge_x if left else self.PAD_W - edge_x) - 6 - (nfm.horizontalAdvance(name) / s + 8 if name else 0)
            maxw = max(40, room) * s - 2 * pad_x * s
            if kfm.horizontalAdvance(key) > maxw:
                while len(key) > 1 and kfm.horizontalAdvance(key + "…") > maxw:
                    key = key[:-1]
                key += "…"
            kw = kfm.horizontalAdvance(key) / s + 2 * pad_x
            x0, x1 = (edge_x - kw, edge_x) if left else (edge_x, edge_x + kw)
            hot = b in hot_set
            capt = b == self.app.pad_capture
            col = acc if hot else QColor(t["pad_line"])
            knee = edge_x + (12 if left else -12)
            pts = [(edge_x, y)] + ([(knee, y)] if b not in ("select", "start", "right", "square") else []) + route
            pen = QPen(col, max(1.0, (2 if hot else 1.2) * s))
            p.setPen(pen)
            p.setBrush(Qt.NoBrush)
            for (ax, ay), (bx2, by2) in zip(pts, pts[1:]):
                p.drawLine(P(ax, ay), P(bx2, by2))
            ex, ey = route[-1]
            p.setPen(QPen(QColor(t["card"]), max(1.0, s)))
            p.setBrush(col)
            p.drawEllipse(P(ex, ey), 2.6 * s + 0.5, 2.6 * s + 0.5)
            chip = QRectF(P(x0, y - chip_h / 2), P(x1, y + chip_h / 2))
            self.chips[b] = chip
            p.setPen(QPen(acc if (hot or capt) else QColor(t["chip_line"]), max(1.0, s)))
            p.setBrush(acc if capt else (QColor(t["accent_soft"]) if hot else QColor(t["chip"])))
            p.drawRoundedRect(chip, 6 * s, 6 * s)
            p.setFont(kf)
            p.setPen(QColor("#ffffff") if capt else QColor(t["text"]))
            p.drawText(chip, Qt.AlignCenter, key)
            p.setFont(nf)
            p.setPen(acc if hot else QColor(t["muted"]))
            if left:
                p.drawText(QRectF(P(0, y - 12), P(x0 - 7, y + 12)), Qt.AlignRight | Qt.AlignVCenter, name)
            else:
                p.drawText(QRectF(P(x1 + 7, y - 12), P(self.PAD_W, y + 12)), Qt.AlignLeft | Qt.AlignVCenter, name)
        p.end()

    def _draw_vector(self, p, X0, Y0, f):
        """A plain pad under the hotspots when the photo is missing."""
        t = self.app.t
        pw, ph = self.PHOTO_SIZE
        body = QPainterPath()
        body.addRoundedRect(QRectF(X0 + 20 * f, Y0 + 40 * f, (pw - 40) * f, 150 * f), 60 * f, 60 * f)
        for gx in (93, 369):
            body.addEllipse(QPointF(X0 + gx * f, Y0 + 200 * f), 75 * f, 100 * f)
        p.setPen(QPen(QColor(t["faint"]), 1.2))
        p.setBrush(QColor("#d7d8dc"))
        p.drawPath(body.simplified())
        for b, (kind, x0, y0, x1, y1) in self.spots.items():
            r = QRectF(x0, y0, x1 - x0, y1 - y0)
            p.setPen(QPen(QColor("#2c2e33"), 1))
            if kind == "oval":
                p.setBrush(QColor("#3f4148"))
                p.drawEllipse(r)
                p.setPen(QPen(QColor(self.FACE[b]), max(1.5, 2.2 * f)))
                p.setBrush(Qt.NoBrush)
                p.drawEllipse(r.adjusted(r.width() * .3, r.height() * .3, -r.width() * .3, -r.height() * .3))
            else:
                p.setBrush(QColor("#55585f") if b in ("up", "down", "left", "right") else QColor("#b9bbc1"))
                p.drawRoundedRect(r, 4, 4)

    def _button_at(self, pos):
        """Button at a position."""
        x, y = pos.x(), pos.y()
        for b, (kind, x0, y0, x1, y1) in self.spots.items():
            if kind == "oval":
                rx, ry = (x1 - x0) / 2, (y1 - y0) / 2
                if rx > 0 and ry > 0 and ((x - x0 - rx) / rx) ** 2 + ((y - y0 - ry) / ry) ** 2 <= 1:
                    return b
            elif x0 <= x <= x1 and y0 <= y <= y1:
                return b
        for b, r in getattr(self, "chips", {}).items():
            if r.contains(QPointF(x, y)):
                return b
        return None

    def mouseMoveEvent(self, e):
        """Highlights the button under the mouse."""
        b = self._button_at(e.position())
        if b != self.hot:
            self.hot = b
            self.setCursor(Qt.PointingHandCursor if b else Qt.ArrowCursor)
            self.update()

    def leaveEvent(self, _e):
        """Removes the highlight."""
        if self.hot:
            self.hot = None
            self.setCursor(Qt.ArrowCursor)
            self.update()

    def mousePressEvent(self, e):
        """Selects the button and waits for its new assignment."""
        b = self._button_at(e.position())
        if b:
            self.app._pad_select(b)
            self.app._pad_listen_begin(b)
        elif self.app.pad_capture:
            self.app._pad_listen_end()
            self.app.pad_capture = None
            self.app._padmap_sync()


def wrap_label(text, name=None, sel=False):
    """Creates a text that wraps."""
    lb = QLabel(text)
    lb.setWordWrap(True)
    if name:
        lb.setObjectName(name)
    if sel:
        lb.setTextInteractionFlags(Qt.TextSelectableByMouse)
    return lb


def hbox(*widgets, spacing=8, margins=(0, 0, 0, 0), stretch_last=False):
    """Puts some controls in a row."""
    w = QWidget()
    lay = QHBoxLayout(w)
    lay.setContentsMargins(*margins)
    lay.setSpacing(spacing)
    for x in widgets:
        if x is None:
            lay.addStretch(1)
        elif isinstance(x, int):
            lay.addSpacing(x)
        else:
            lay.addWidget(x)
    return w, lay


LIBRARY_VIEW = "frame"      # the library's default look (setting "library_view": frame, grid, list or banner)


class TileGrid(QWidget):
    """The grid view's cards in as many columns as the width takes (laid out again when the window is resized)."""
    GAP = 12

    def __init__(self, tiles):
        super().__init__()
        self.tiles, self.cols = tiles, 0
        self.g = QGridLayout(self)
        self.g.setContentsMargins(0, 4, 0, 4)
        self.g.setHorizontalSpacing(self.GAP)
        self.g.setVerticalSpacing(self.GAP)
        self.g.setSizeConstraint(QLayout.SetNoConstraint)
        self._place(4)

    def _place(self, cols):
        """Places the tiles in some columns."""
        cols = max(1, min(cols, len(self.tiles)))
        if cols == self.cols:
            return
        self.cols = cols
        for t in self.tiles:
            self.g.removeWidget(t)
        for i, t in enumerate(self.tiles):
            self.g.addWidget(t, i // cols, i % cols, Qt.AlignLeft | Qt.AlignTop)
        for c in range(len(self.tiles) + 1):
            self.g.setColumnStretch(c, 1 if c == cols else 0)

    def minimumSizeHint(self):        # one column is enough: the width never pushes the page wider
        m = self.g.minimumSize()
        return QSize(self.tiles[0].width() if self.tiles else 0, m.height())

    def resizeEvent(self, e):
        """Changes the number of columns with the width."""
        w = self.tiles[0].width() if self.tiles else 1
        cols = self.cols
        self._place((e.size().width() + self.GAP) // (w + self.GAP))
        super().resizeEvent(e)
        if cols != self.cols:
            self.updateGeometry()


# The Steam symbol for the "Import from Steam" tile: Font Awesome Free 6.7.2 "steam-symbol" (https://fontawesome.com,
# icon licensed CC BY 4.0, https://fontawesome.com/license/free; credited in THIRD_PARTY_NOTICES.md). Steam and the Steam logo are
# trademarks of Valve Corporation; the symbol only names Steam as the source of the files. Drawn as a path (viewBox
# 448x512), so the launcher needs no SVG module.
STEAM_SYMBOL = ("M395.5 177.5c0 33.8-27.5 61-61 61-33.8 0-61-27.3-61-61s27.3-61 61-61c33.5 0 61 27.2 61 61zm52.5.2c0 63-51 "
                "113.8-113.7 113.8L225 371.3c-4 43-40.5 76.8-84.5 76.8-40.5 0-74.7-28.8-83-67L0 358V250.7L97.2 290c15.1-9.2 "
                "32.2-13.3 52-11.5l71-101.7c.5-62.3 51.5-112.8 114-112.8C397 64 448 115 448 177.7zM203 363c0-34.7-27.8-62.5-"
                "62.5-62.5-4.5 0-9 .5-13.5 1.5l26 10.5c25.5 10.2 38 39 27.7 64.5-10.2 25.5-39.2 38-64.7 27.5-10.2-4-20.5-8.3-"
                "30.7-12.2 10.5 19.7 31.2 33.2 55.2 33.2 34.7 0 62.5-27.8 62.5-62.5zm207.5-185.3c0-42-34.3-76.2-76.2-76.2-42.3 "
                "0-76.5 34.2-76.5 76.2 0 42.2 34.3 76.2 76.5 76.2 41.9.1 76.2-33.9 76.2-76.2z")


def svg_path(d):
    """A QPainterPath from SVG path data (M L H V C S Z, absolute and relative; enough for STEAM_SYMBOL)."""
    import re
    toks = re.findall(r"[MmLlHhVvCcSsZz]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?", d)
    path, i, cmd = QPainterPath(), 0, None
    x = y = sx = sy = 0.0
    c2 = None                                   # last cubic's second control point (for S)

    def num():
        """Next number of the drawing's path."""
        nonlocal i
        i += 1
        return float(toks[i - 1])
    while i < len(toks):
        if toks[i].isalpha():
            cmd = toks[i]
            i += 1
            if cmd in "Zz":
                path.closeSubpath()
                x, y, c2 = sx, sy, None
                continue
        rel = cmd.islower()
        ox, oy = (x, y) if rel else (0.0, 0.0)
        C = cmd.upper()
        if C == "M":
            x, y = ox + num(), oy + num()
            sx, sy = x, y
            path.moveTo(x, y)
            cmd = "l" if rel else "L"           # further pairs are line-tos
            c2 = None
        elif C == "L":
            x, y = ox + num(), oy + num()
            path.lineTo(x, y)
            c2 = None
        elif C == "H":
            x = ox + num()
            path.lineTo(x, y)
            c2 = None
        elif C == "V":
            y = oy + num()
            path.lineTo(x, y)
            c2 = None
        elif C in "CS":
            if C == "C":
                a = (ox + num(), oy + num())
            else:
                a = (2 * x - c2[0], 2 * y - c2[1]) if c2 else (x, y)
            b = (ox + num(), oy + num())
            x, y = ox + num(), oy + num()
            path.cubicTo(a[0], a[1], b[0], b[1], x, y)
            c2 = b
        else:
            raise ValueError("svg_path: unsupported command " + cmd)
    path.setFillRule(Qt.OddEvenFill)
    return path


def draw_steam_symbol(p, cx, cy, h, color):
    """STEAM_SYMBOL filled in color, h pixels high, centred on (cx, cy)."""
    path = svg_path(STEAM_SYMBOL)
    b = path.boundingRect()
    k = h / b.height()
    p.save()
    p.setRenderHint(QPainter.Antialiasing)
    p.translate(cx - b.center().x() * k, cy - b.center().y() * k)
    p.scale(k, k)
    p.setPen(Qt.NoPen)
    p.setBrush(QColor(color))
    p.drawPath(path)
    p.restore()


class GameTile(QAbstractButton):
    """A game of the library drawn as a card: its title art (the title screen rebuilt from the player's disc,
    game_library.make_art) or its logo, the name, serial and languages, and its state (a coloured dot). Modes: "frame"
    (the selected game: its title screen in a gold frame, the texts below), "row" (the others under it), "grid"
    (cover cards), "list" (rows with the logo), "banner" (the selected game, wide) and "chip" (the small logo buttons
    under the banner). d["add"]: the Add game tile."""
    SIZES = {"frame": (0, 0), "row": (0, 62), "grid": (152, 206), "list": (0, 84), "banner": (0, 232), "chip": (148, 78)}

    def __init__(self, app, d, mode):
        super().__init__()
        self.a, self.d, self.mode = app, d, mode
        self.setCursor(Qt.PointingHandCursor)
        self.setAttribute(Qt.WA_Hover)
        self.setFocusPolicy(Qt.StrongFocus)
        w, h = self.SIZES[mode]
        if mode == "list" and d.get("add"):
            h = 52
        if mode == "frame":
            self.setFixedHeight(252)            # then by the width: resizeEvent
            self.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)
        elif w:
            self.setFixedSize(w, h)
        else:
            self.setFixedHeight(h)
            self.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)
        if mode == "banner":
            self.setCursor(Qt.ArrowCursor)
            self.setFocusPolicy(Qt.NoFocus)

    def resizeEvent(self, e):
        """Keeps the picture's proportions."""
        super().resizeEvent(e)
        if self.mode == "frame":
            self.setFixedHeight(int(self.width() * 0.58) + 78)

    def contextMenuEvent(self, e):
        """Opens the game's menu."""
        if self.d.get("add") or self.mode == "banner":
            return
        from PySide6.QtWidgets import QMenu
        m = QMenu(self.a)
        act = m.addAction(tr("b.removegame"))
        if m.exec(e.globalPos()) is act:      # after the menu: removing rebuilds the window (this card too)
            QTimer.singleShot(0, lambda s=self.d.get("serial", ""): self.a.remove_game(s))

    def _font(self, pt, weight=QFont.Normal):
        """Font of a size and weight."""
        f = QFont(self.font())
        f.setPointSizeF(pt)
        f.setWeight(weight)
        return f

    def _cover(self, p, pm, r, radius, top_only=False, middle=False):
        """pm scaled to fill r (cropped, centred horizontally, from the top or, middle=True, centred) inside a rounded clip."""
        path = QPainterPath()
        path.addRoundedRect(r, radius, radius)
        if top_only:                          # square bottom corners: the text area continues below
            path.addRect(QRectF(r.x(), r.y() + r.height() / 2, r.width(), r.height() / 2))
        p.save()
        path.setFillRule(Qt.WindingFill)
        p.setClipPath(path.simplified())
        s = max(r.width() / pm.width(), r.height() / pm.height())
        w, h = pm.width() * s, pm.height() * s
        p.setRenderHint(QPainter.SmoothPixmapTransform, True)
        y = r.y() + ((r.height() - h) / 2 if middle else 0)
        p.drawPixmap(QRectF(r.x() + (r.width() - w) / 2, y, w, h), pm, QRectF(pm.rect()))
        p.restore()

    def _logo(self, p, r, color):
        """The logo fitted in r, or the game's name in large letters when there is no art."""
        pm = self.d.get("art", {}).get("logo")
        if pm is not None:
            s = min(r.width() / pm.width(), r.height() / pm.height())
            w, h = pm.width() * s, pm.height() * s
            p.setRenderHint(QPainter.SmoothPixmapTransform, True)
            p.drawPixmap(QRectF(r.x() + (r.width() - w) / 2, r.y() + (r.height() - h) / 2, w, h), pm, QRectF(pm.rect()))
            return
        p.setPen(QColor(color))
        text = self.d.get("short") or self.d.get("title") or "?"
        size = max(13.0, r.height() / 2.4)
        f = LL.title_font(size, text)
        width = QFontMetricsF(f).horizontalAdvance(text)
        if width > r.width() * 0.92:          # one line, like the art: shrink a long name (オレっ！トンバ) to fit
            f = LL.title_font(size * r.width() * 0.92 / width, text)
        p.setFont(f)
        p.drawText(r, Qt.AlignCenter, text)

    _flag_cache = {}

    def _flags(self, p, x, y, h=11):
        """the disc's languages as small drawn flags in a row from x, centred on y, then "+" and the languages the port
        adds from the other PAL disc (game_library.PORT_EXTRA_FLAGS, same size); returns the right end"""
        w = round(h * 1.5)
        def row(ns):
            """Paints a row of flags."""
            nonlocal x
            for n in ns:
                pm = GameTile._flag_cache.get((n, w, h))
                if pm is None:
                    pm = GameTile._flag_cache[(n, w, h)] = flag_pixmap(n, w, h)
                p.drawPixmap(QPointF(x, y - h / 2), pm)
                x += w + 4
        row(self.d.get("flags") or ())
        extra = self.d.get("extra_flags") or ()
        if extra:
            p.setPen(QColor(self.a.t["muted"]))
            p.setFont(self._font(9, QFont.Bold))
            p.drawText(QPointF(x + 1, y + 4), "+")
            x += 15
            row(extra)
        return x

    def _status(self, p, x, y, t, color_text):
        """Paints the line with the game's state."""
        dot = DOT.get(self.d.get("level"), DOT["info"])
        p.setPen(Qt.NoPen)
        p.setBrush(QColor(dot))
        p.drawEllipse(QRectF(x, y - 4.5, 9, 9))
        p.setPen(QColor(color_text))
        p.setFont(self._font(9))
        p.drawText(QPointF(x + 15, y + 4), self.d.get("status", ""))

    def paintEvent(self, _e):
        """Paints the game's tile."""
        t = self.a.t
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        r = QRectF(self.rect()).adjusted(1.5, 1.5, -1.5, -1.5)
        sel, hover = self.d.get("selected"), self.underMouse() and self.mode != "banner"
        radius = 0
        if self.mode in ("frame", "row"):
            self._paint_frame(p, t, hover)
            p.end()
            return
        if self.d.get("add"):
            pen = QPen(QColor(t["accent"] if hover else t["input_line"]), 1.6, Qt.DashLine)
            p.setPen(pen)
            p.setBrush(QColor(t["hover"] if hover else t["card"]))
            p.drawRoundedRect(r, radius, radius)
            p.setPen(QColor(t["accent"]))
            if self.mode == "grid":
                if self.d.get("steam"):
                    draw_steam_symbol(p, r.center().x(), r.y() + 73, 30, t["accent"])
                else:
                    p.setFont(self._font(30, QFont.Light))
                    p.drawText(QRectF(r.x(), r.y() + 48, r.width(), 50), Qt.AlignCenter, "+")
                p.setFont(self._font(10.5, QFont.DemiBold))
                p.drawText(QRectF(r.x(), r.y() + 102, r.width(), 24), Qt.AlignCenter, self.d["title"])
                p.setPen(QColor(t["muted"]))
                p.setFont(self._font(8.5))
                p.drawText(QRectF(r.x() + 12, r.y() + 128, r.width() - 24, 60), Qt.AlignHCenter | Qt.AlignTop | Qt.TextWordWrap,
                           self.d.get("sub", ""))
            elif self.mode == "chip":
                if self.d.get("steam"):
                    draw_steam_symbol(p, r.center().x(), r.y() + 24, 20, t["accent"])
                else:
                    p.setFont(self._font(20, QFont.Light))
                    p.drawText(QRectF(r.x(), r.y() + 4, r.width(), 40), Qt.AlignCenter, "+")
                p.setFont(self._font(9, QFont.DemiBold))
                p.drawText(QRectF(r.x(), r.y() + 42, r.width(), 24), Qt.AlignCenter, self.d["title"])
            else:
                p.setFont(self._font(10.5, QFont.DemiBold))
                if self.d.get("steam"):         # the symbol, then the title, centred together
                    b = svg_path(STEAM_SYMBOL).boundingRect()
                    ih, gap = 18, 8
                    iw = ih * b.width() / b.height()
                    tw = QFontMetricsF(p.font()).horizontalAdvance(self.d["title"])
                    x0 = r.center().x() - (iw + gap + tw) / 2
                    draw_steam_symbol(p, x0 + iw / 2, r.center().y(), ih, t["accent"])
                    p.drawText(QRectF(x0 + iw + gap, r.y(), tw + 4, r.height()), Qt.AlignLeft | Qt.AlignVCenter,
                               self.d["title"])
                else:
                    p.drawText(r, Qt.AlignCenter, "+   " + self.d["title"])
            p.end()
            return
        edge = QColor(t["accent"]) if sel else QColor(t["faint"] if hover else t["line"])
        art = self.d.get("art", {})
        if self.mode == "grid":
            p.setPen(Qt.NoPen)
            p.setBrush(QColor(t["card"]))
            p.drawRoundedRect(r, radius, radius)
            ar = QRectF(r.x(), r.y(), r.width(), r.width() * 0.75)
            if art.get("title") is not None:
                self._cover(p, art["title"], ar, radius, top_only=True)
            else:
                self._fill_soft(p, ar, radius, t)
                self._logo(p, ar.adjusted(18, 18, -18, -18), t["accent"])
            y = ar.bottom() + 22
            p.setPen(QColor(t["text"]))
            p.setFont(self._fit(self.d["title"], 10.5, r.width() - 24, QFont.DemiBold))
            p.drawText(QPointF(r.x() + 12, y), self.d["title"])
            p.setPen(QColor(t["muted"]))
            line = self.d.get("sub", "")                                           # the serial, then the disc's languages (flags)
            p.setFont(self._fit(line, 8.5, r.width() - 24))
            p.drawText(QPointF(r.x() + 12, y + 18), line)
            self._flags(p, r.x() + 12, y + 29, 10)
            self._status(p, r.x() + 12, y + 52, t, t["muted"])
            p.setBrush(Qt.NoBrush)
            p.setPen(QPen(edge, 2.6 if sel else 1.2))
            p.drawRoundedRect(r, radius, radius)
            if sel:
                self._check(p, QPointF(r.right() - 18, r.y() + 18), t)
        elif self.mode == "list":
            p.setPen(QPen(edge, 2.2 if sel else 1.1))
            p.setBrush(QColor(t["accent_soft"] if sel else t["hover"] if hover else t["card"]))
            p.drawRoundedRect(r, radius, radius)
            lr = QRectF(r.x() + 12, r.y() + 10, 150, r.height() - 20)
            self._logo(p, lr, t["accent"])
            x = lr.right() + 18
            p.setPen(QColor(t["text"]))
            p.setFont(self._font(11, QFont.DemiBold))
            p.drawText(QPointF(x, r.y() + 28), self.d["title"])
            p.setPen(QColor(t["muted"]))
            p.setFont(self._font(9))
            sub = self.d.get("sub", "")
            p.drawText(QPointF(x, r.y() + 48), sub)
            self._flags(p, x + QFontMetricsF(self._font(9)).horizontalAdvance(sub) + 10, r.y() + 44, 11)
            self._status(p, x, r.y() + 66, t, t["muted"])
            if sel:
                self._check(p, QPointF(r.right() - 22, r.center().y()), t)
        elif self.mode == "chip":
            p.setPen(QPen(edge, 2.4 if sel else 1.1))
            p.setBrush(QColor(t["accent_soft"] if sel else t["hover"] if hover else t["card"]))
            p.drawRoundedRect(r, radius, radius)
            self._logo(p, r.adjusted(12, 8, -12, -24), t["accent"])
            p.setPen(QColor(t["muted"]))
            p.setFont(self._font(8))
            dot = DOT.get(self.d.get("level"), DOT["info"])
            label = self.d.get("sub", "")
            fm = QFontMetricsF(self._font(8))
            w = fm.horizontalAdvance(label) + 13
            x0 = r.center().x() - w / 2
            p.setPen(Qt.NoPen)
            p.setBrush(QColor(dot))
            p.drawEllipse(QRectF(x0, r.bottom() - 15, 7, 7))
            p.setPen(QColor(t["muted"]))
            p.drawText(QPointF(x0 + 13, r.bottom() - 8), label)
        else:                                  # banner: the selected game, wide
            if art.get("scene") is not None:     # the landscape behind, the logo crisp on it (not scaled up with it)
                self._cover(p, art["scene"], r, radius, middle=True)
            else:
                self._fill_soft(p, r, radius, t)
            self._logo(p, QRectF(r.x() + 22, r.y() + 16, r.width() * 0.5, r.height() - 106), t["accent"])
            g = QLinearGradient(r.x(), r.bottom() - 96, r.x(), r.bottom())
            g.setColorAt(0, QColor(0, 0, 0, 0))
            g.setColorAt(1, QColor(0, 0, 0, 170))
            path = QPainterPath()
            path.addRoundedRect(r, radius, radius)
            p.save()
            p.setClipPath(path)
            p.fillRect(QRectF(r.x(), r.bottom() - 96, r.width(), 96), g)
            p.restore()
            p.setPen(QColor("#ffffff"))
            p.setFont(self._font(15, QFont.Bold))
            p.drawText(QPointF(r.x() + 20, r.bottom() - 40), self.d["title"])
            p.setFont(self._font(9.5))
            p.setPen(QColor(255, 255, 255, 220))
            sub = self.d.get("sub", "")
            p.drawText(QPointF(r.x() + 20, r.bottom() - 18), sub)
            self._flags(p, r.x() + 20 + QFontMetricsF(self._font(9.5)).horizontalAdvance(sub) + 10, r.bottom() - 22, 12)
            fm = QFontMetricsF(self._font(9))
            sw = fm.horizontalAdvance(self.d.get("status", "")) + 34
            pill = QRectF(r.right() - 16 - sw, r.bottom() - 40, sw, 26)
            p.setPen(Qt.NoPen)
            p.setBrush(QColor(0, 0, 0, 120))
            p.drawRoundedRect(pill, 13, 13)
            self._status(p, pill.x() + 11, pill.center().y(), t, "#ffffff")
        if self.hasFocus() and self.mode != "banner":
            p.setBrush(Qt.NoBrush)
            p.setPen(QPen(QColor(t["accent"]), 1, Qt.DotLine))
            p.drawRoundedRect(r.adjusted(3, 3, -3, -3), radius - 2, radius - 2)
        p.end()

    def _paint_frame(self, p, t, hover):
        """the "frame" look's tiles, in whole pixels"""
        p.setRenderHint(QPainter.Antialiasing, False)
        r = self.rect()
        art = self.d.get("art", {})
        sub, sf = self.d.get("sub", ""), self._font(9)
        if self.mode == "frame":
            pic = QRect(0, 0, r.width(), r.height() - 78)
            for k, c in ((0, LL.INK), (2, "#e0a030"), (6, LL.INK)):
                p.fillRect(pic.adjusted(k, k, -k, -k), QColor(c))
            pic = QRectF(pic.adjusted(8, 8, -8, -8))
            if art.get("title") is not None:
                self._cover(p, art["title"], pic, 0, middle=True)
            else:
                p.fillRect(pic, QColor(t["accent_soft"]))
                self._logo(p, pic.adjusted(30, 24, -30, -24), t["title"])
            p.setRenderHint(QPainter.Antialiasing)
            y = r.height() - 78
            p.setPen(QColor(t["text"]))
            p.setFont(self._fit(self.d["title"], 12.5, r.width(), QFont.Bold))
            p.drawText(QPointF(0, y + 24), self.d["title"])
            p.setPen(QColor(t["muted"]))
            p.setFont(sf)
            p.drawText(QPointF(0, y + 45), sub)
            self._flags(p, QFontMetricsF(sf).horizontalAdvance(sub) + 10, y + 41, 11)
            self._status(p, 0, y + 65, t, t["text"])
        else:
            add = self.d.get("add")
            p.fillRect(r, QColor(t["hover"] if hover and add else t["press"] if hover else t["card"] if add else t["input"]))
            pen = QPen(QColor(t["input_line"] if hover or not add else "#b98a68"), 2, Qt.DashLine if add else Qt.SolidLine)
            pen.setJoinStyle(Qt.MiterJoin)
            p.setPen(pen)
            p.drawRect(r.adjusted(1, 1, -1, -1))
            p.setRenderHint(QPainter.Antialiasing)
            x = 50 if add else 118
            if self.d.get("steam"):
                draw_steam_symbol(p, 26, r.height() / 2, 20, t["title"])
            elif add:
                p.setRenderHint(QPainter.Antialiasing, False)
                cy = r.height() // 2
                p.fillRect(19, cy - 2, 14, 4, QColor(t["title"]))
                p.fillRect(24, cy - 7, 4, 14, QColor(t["title"]))
                p.setRenderHint(QPainter.Antialiasing)
            else:
                self._logo(p, QRectF(9, 8, 100, r.height() - 16), t["title"])
            w = r.width() - x - 10
            p.setPen(QColor(t["title"] if add else t["text"]))
            p.setFont(self._fit(self.d["title"], 10.5, w, QFont.Bold))
            p.drawText(QPointF(x, r.height() / 2 - 4 - (6 if not add else 0)), self.d["title"])
            p.setPen(QColor(t["muted"]))
            p.setFont(self._fit(sub, 9, w))
            p.drawText(QPointF(x, r.height() / 2 + (15 if add else 7)), sub)
            if not add:
                x1 = x + QFontMetricsF(sf).horizontalAdvance(sub) + 8
                n, extra = len(self.d.get("flags") or ()), len(self.d.get("extra_flags") or ())
                room = (r.width() - 8 - x1 - (15 if extra else 0)) / max(1, n + extra) - 4       # all of them fit
                self._flags(p, x1, r.height() / 2 + 3, max(6, min(10, int(room / 1.5))))
                self._status(p, x, r.height() / 2 + 20, t, t["muted"])
        if self.hasFocus():
            p.setRenderHint(QPainter.Antialiasing, False)
            p.setPen(QPen(QColor(t["accent"]), 2))
            p.drawRect(r.adjusted(1, 1, -1, -1) if self.mode == "row" else QRect(1, 1, r.width() - 2, r.height() - 80))

    def _fill_soft(self, p, r, radius, t):
        """Fills a rounded rectangle with a soft gradient."""
        g = QLinearGradient(r.topLeft(), r.bottomRight())
        g.setColorAt(0, QColor(t["accent_soft"]))
        g.setColorAt(1, QColor(t["card"]))
        path = QPainterPath()
        path.addRoundedRect(r, radius, radius)
        p.fillPath(path, g)

    def _check(self, p, c, t):
        """Paints the mark of the chosen game."""
        p.setPen(QPen(QColor("#ffffff"), 2))
        p.setBrush(QColor(t["accent"]))
        p.drawEllipse(c, 11, 11)
        pen = QPen(QColor("#ffffff"), 2.4)
        pen.setCapStyle(Qt.RoundCap)
        pen.setJoinStyle(Qt.RoundJoin)
        p.setPen(pen)
        path = QPainterPath(QPointF(c.x() - 5, c.y()))
        path.lineTo(c.x() - 1.5, c.y() + 3.5)
        path.lineTo(c.x() + 5, c.y() - 3.5)
        p.setBrush(Qt.NoBrush)
        p.drawPath(path)

    def _fit(self, text, pt, width, weight=QFont.Normal):
        """The font at pt, smaller (down to 7 pt) when text is wider than width: never cut with an ellipsis."""
        f = self._font(pt, weight)
        while pt > 7 and QFontMetricsF(f).horizontalAdvance(text) > width:
            pt -= 0.5
            f = self._font(pt, weight)
        return f
class App(QMainWindow):
    """The launcher's window."""
    def __init__(self):
        super().__init__()
        self.s = load_settings()
        if GL.migrate(self.s, app_dir()):          # an older launcher's single disc / data/ becomes the first game
            save_settings(self.s)
        self.extracting, self.ext_pct = False, None
        self._art_tried = set()
        self._apply_entry()
        self.proc = None
        self.editor = None           # the save editor window (edit_save), while open
        self.log_path = os.path.join(app_dir(), "tombi-port.log")   # the last run's log (Copy log works before a run too)
        self.page = "play"
        self.starting = False
        self._level = "info"
        self.status_msg = ""
        self.civ_play = None
        self.bridge = Bridge()
        self.wheel_guard = WheelGuard(self)
        QApplication.instance().installEventFilter(self.wheel_guard)
        self.poll_timer = QTimer(self)
        self.poll_timer.setSingleShot(True)
        self.poll_timer.timeout.connect(self.poll)
        self.setWindowIcon(window_icon())
        scr = QGuiApplication.primaryScreen().availableGeometry() if QGuiApplication.primaryScreen() else None
        w, h = 1010, 720
        if scr is not None:
            w, h = min(w, scr.width()), min(h, scr.height() - 40)
        self.resize(w, h)
        self.setMinimumSize(min(w, 860), min(h, 600))
        self._apply_theme()
        self.update_info = None      # (version, url) of a newer release (check_updates setting / "Check now")
        self.update_note = ""        # the result of the last "Check now"
        self._build()
        # automatic: at start, then every hour while the launcher is open (the user, 2026-12-18)
        self.upd_timer = QTimer(self)
        self.upd_timer.setInterval(3600 * 1000)
        self.upd_timer.timeout.connect(lambda: self.s.get("check_updates", True) and self._check_updates(False))
        self.upd_timer.start()
        if self.s.get("check_updates", True):
            self._check_updates(False)

    def _check_updates(self, manual):
        """Looks for a new version in the background."""
        if manual:
            self.update_note = tr("l.updchecking")
            self.rebuild()
        threading.Thread(target=lambda: self.later(self._got_update, newer_release(), manual), daemon=True).start()

    def _got_update(self, info, manual):
        """Shows the result of looking for a new version."""
        if info:
            self.update_info, self.update_note = info, ""
        elif manual:
            self.update_note = tr("l.updfail") if info is False else tr("l.updlatest", APP_VERSION or "?")
        else:
            return
        self.rebuild()

    # ---- helpers
    def after(self, ms, fn, *args):
        QTimer.singleShot(ms, lambda: fn(*args))

    def later(self, fn, *args):
        """fn(*args) on the GUI thread (from a worker thread)."""
        try:
            self.bridge.call.emit(lambda: fn(*args))
        except RuntimeError:  # window closed while the worker ran
            pass

    def _apply_theme(self):
        """Applies the launcher's colours."""
        self.t = THEME
        self.setPalette(launcher_palette(self.t))
        self.setStyleSheet(launcher_qss(self.t))

    def v(self, key, kind=str, default=""):
        """The setting key read as a widget of kind bool / int / str reads it, written back normalised (what the
        Tk launcher's variables did); a value that does not convert is kept and the widget shows default."""
        raw = self.s.get(key, default)
        try:
            val = coerce(raw, kind)
        except (ValueError, TypeError):
            return coerce(default, kind)
        self.s[key] = val
        return val

    def setv(self, key, val):
        """Changes a setting and saves it."""
        self.s[key] = val
        if key in ("renderer", "scale", "fullscreen", "internal_res", "aspect", "hz60", "fps"):
            self._refresh()

    def say(self, msg, level="info", short=None):
        """The status line of the bar and the log page, and Tombi's face beside it (ok, bad, busy, info); short: what the
        bar says when msg is long."""
        self._level = level
        self.status_msg, self._short = msg, short
        for lb, text in ((getattr(self, "status_lbl", None), short or msg), (getattr(self, "log_status", None), msg)):
            try:
                if lb is not None:
                    lb.setText(text)
                    lb.setToolTip(msg)
            except RuntimeError:
                pass
        try:
            self.face.set_level(level)
        except (RuntimeError, AttributeError):
            pass

    def info(self, text):
        """Shows a message."""
        QMessageBox.information(self, tr("title"), text)

    def error(self, text):
        """Shows an error message."""
        QMessageBox.critical(self, tr("title"), text)

    def warning(self, text):
        """Shows a warning."""
        QMessageBox.warning(self, tr("title"), text)

    def ask(self, text):
        """Asks a yes/no question."""
        return QMessageBox.question(self, tr("title"), text, QMessageBox.Yes | QMessageBox.No) == QMessageBox.Yes

    # ---- layout helpers
    def card(self, parent_lay, title=None, spacing=8):
        """A window (card) added to parent_lay; returns its inner vertical layout."""
        fr = LL.Card(self.skin)
        lay = QVBoxLayout(fr)
        lay.setContentsMargins(22, 16, 22, 20)
        lay.setSpacing(spacing)
        if title:
            t = QLabel(title)
            t.setObjectName("cardTitle")
            t.setIndent(0)
            t.setWordWrap(True)
            sp = QSizePolicy(QSizePolicy.Preferred, QSizePolicy.Maximum)
            sp.setHeightForWidth(True)
            t.setSizePolicy(sp)
            lay.addWidget(t)
        if parent_lay is not None:
            parent_lay.addWidget(fr)
        lay.frame = fr
        return lay

    def page_frame(self, name, title):
        """A page: a scrolled body (cards stacked from the top); its tab says title in full when pointed at."""
        page = QWidget()
        page.setObjectName("page")
        outer = QVBoxLayout(page)
        outer.setContentsMargins(0, 0, 0, 0)
        outer.setSpacing(0)
        area = QScrollArea()
        area.setWidgetResizable(True)
        area.setFrameShape(QFrame.NoFrame)
        area.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        body = QWidget()
        body.setObjectName("scrollBody")
        lay = QVBoxLayout(body)
        lay.setContentsMargins(14, 12, 14, 46)        # (the leaf button covers the page's last rows)
        lay.setSpacing(10)
        if name in self.nav:
            self.nav[name].setToolTip(title)
        area.setWidget(body)
        outer.addWidget(area)
        self.stack.addWidget(page)
        self.pages[name] = page
        self.page_areas[name] = area
        return lay

    def show_page(self, name):
        """Shows one of the pages."""
        self.page = name
        self.stack.setCurrentWidget(self.pages[name])
        for n, b in self.nav.items():
            b.setChecked(n == name)

    def check(self, key, text, default=False):
        """Creates a switch for a setting."""
        cb = LL.SwitchRow(text, art_dir(self.t), left=True)
        cb.setChecked(self.v(key, bool, default))
        cb.toggled.connect(lambda on, key=key: self.setv(key, on))
        return cb

    def switch(self, key, text, default=False):
        """check() as a full-width row, the switch at its right end"""
        cb = LL.SwitchRow(text, art_dir(self.t))
        cb.setChecked(self.v(key, bool, default))
        cb.toggled.connect(lambda on, key=key: self.setv(key, on))
        return cb

    def radios(self, lay, key, kind, default, items):
        """Creates a group of options for a setting."""
        cur = self.v(key, kind, default)
        grp = QButtonGroup(lay.parentWidget() or self)
        out = []
        for text, val in items:
            rb = QRadioButton(text)
            rb.setChecked(cur == val)
            rb.toggled.connect(lambda on, key=key, val=val: on and self.setv(key, val))
            grp.addButton(rb)
            lay.addWidget(rb)
            out.append(rb)
        grp.setExclusive(True)           # (an unknown saved value: none checked, the value kept until one is clicked)
        out[0]._grp = grp
        return out

    def segmented(self, key, kind, default, items, min_w=0):
        """A row of toggle buttons (one chosen, accent coloured) for key."""
        cur = self.v(key, kind, default)
        w, lay = hbox(spacing=0)
        grp = QButtonGroup(w)
        grp.setExclusive(False)
        for i, (text, val) in enumerate(items):
            b = QPushButton(text)
            b.setCheckable(True)
            b.setObjectName("segL" if i == 0 else "segR" if i == len(items) - 1 else "seg")
            b.setChecked(cur == val)
            b.setCursor(Qt.PointingHandCursor)
            if min_w:
                b.setMinimumWidth(min_w)

            def clicked(_=False, b=b, val=val):
                """Chooses the option that was clicked."""
                for x in grp.buttons():
                    x.setChecked(x is b)
                self.setv(key, val)
            b.clicked.connect(clicked)
            grp.addButton(b)
            lay.addWidget(b)
        lay.addStretch(1)
        w._grp = grp
        return w

    def browse_row(self, key, command):
        """Creates a field with a button to choose a file."""
        e = QLineEdit(self.v(key, str, ""))
        e.textChanged.connect(lambda t, key=key: self.setv(key, t))
        b = QPushButton(tr("b.browse"))
        b.clicked.connect(command)
        w, lay = hbox(e, b)
        lay.setStretch(0, 1)
        self.edits[key] = e
        return w

    def set_edit(self, key, text):
        """Changes a field and its setting."""
        self.s[key] = text
        e = self.edits.get(key)
        if e is not None:
            e.setText(text)

    def info_button(self, title, text):
        """Creates a button that explains an option."""
        b = QToolButton()
        b.setObjectName("info")
        b.setText("ⓘ")
        b.setCursor(Qt.PointingHandCursor)
        b.setToolTip(title)
        b.clicked.connect(lambda: QMessageBox.information(self, title, text))
        return b

    # ---- window
    def rebuild(self, check=True):
        """The window built again (launcher language, another game: its pages and options); check=False: the
        selected game's disc is not checked again (it just was)."""
        self.collect()
        msg, lvl, short = self.status_msg, self._level, getattr(self, "_short", None)
        old = self.centralWidget()
        self._build(check)
        if old is not None:
            old.deleteLater()
        if msg and lvl != "info":
            self.say(msg, lvl, short)
        if self.extracting:
            self._extracting(self.ext_pct)

    def _build(self, check=True):
        """Creates the window's pages."""
        self.setWindowTitle(tr("title") + "  [" + VERSION_TAG + "]")
        self.edits = {}
        self._load_skin()
        self._apply_theme()
        root = LL.StoneRoot(self.skin)
        root.setObjectName("root")
        grid = QVBoxLayout(root)
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setSpacing(0)
        # the top: the game's logo and a plank per page (nt.*: the short names; else the page's own, nav.*)
        logo = QLabel()
        pm = (self.game_art(self.cur_entry()) if self.cur_entry() else {}).get("logo")
        if pm is not None:
            dpr = self.devicePixelRatioF()
            pm = pm.scaled(QSize(round(118 * dpr), round(52 * dpr)), Qt.KeepAspectRatio, Qt.SmoothTransformation)
            pm.setDevicePixelRatio(dpr)
        else:
            pm = window_icon().pixmap(QSize(48, 48))
        logo.setPixmap(pm)
        logo.setAlignment(Qt.AlignCenter)
        self.nav = {}
        for i, n in enumerate(PAGES):
            short = tr("nt." + n)
            b = LL.PlankTab(self.skin, (tr("nav." + n) if short == "nt." + n else short).replace("&", "&&"), i)
            b.clicked.connect(lambda _=False, n=n: self.show_page(n))
            self.nav[n] = b
        cut_page = has("cut") or has("cutitems")    # PAL: everything; USA: the --cut-content items (no glide, no towns)
        self.nav["cut"].setVisible(cut_page)
        if self.page == "cut" and not cut_page:
            self.page = "play"
        head, hl = hbox(logo, LL.TabRow(list(self.nav.values())), spacing=10, margins=(12, 6, 10, 4))
        hl.setStretch(1, 1)
        hl.setAlignment(logo, Qt.AlignVCenter)
        grid.addWidget(head)
        self.experimental = bool(self.s.get("experimental"))

        self.stack = QStackedWidget()
        field, fl = hbox(self.stack, spacing=0, margins=(12, 4, 12, 10))
        grid.addWidget(field, 1)
        self.pages, self.page_areas = {}, {}
        self.patch_ui = []
        self._build_play(self.page_frame("play", tr("nav.play")))
        self._build_gfx(self.page_frame("gfx", tr("nav.gfx")))
        self._build_fx(self.page_frame("fx", tr("nav.fx")))
        self._build_controls(self.page_frame("controls", tr("nav.controls")))
        self._build_mods(self.page_frame("mods", tr("nav.mods")))
        self._build_rando(self.page_frame("rando", tr("nav.rando")))
        self._build_cut(self.page_frame("cut", tr("nav.cut")))
        self._build_log(self.page_frame("log", tr("nav.log")))
        bar = self._build_bar()
        grid.addWidget(bar)
        self.play_btn.setParent(root)               # over the page and the bar (StoneRoot.place)
        root.leaf, root.bar, root.field = self.play_btn, bar, self.stack
        self.setCentralWidget(root)
        self.show_page(self.page)
        self.play_btn.setFocus()
        self.say(tr("s.nodata") if not self.entries() else tr("s.pickgame"), "info")
        self._refresh()
        if self.proc and self.proc.poll() is None:
            self.play_btn.setEnabled(False)
            self.stop_btn.show()
            if self.starting:
                self._starting(True)
        e = self.cur_entry()
        v = GL.version_of(current_sha1()) if e is not None and e.get("sha1") else None
        if e is not None and e.get("sha1") and not (v and v["supported"]):
            self.say(tr("l.unsupported", self.game_name(e)), "bad")
            self.play_btn.setEnabled(False)
        elif data_ready() and (not check or not os.path.isfile(bin_of_cue(self.s.get("disc") or ""))):
            man = X.read_manifest(data_dir())
            self.say(tr("s.dataok", data_dir(), len(man["files"]) if man else 0), "ok", tr("lib.ready"))
        elif check and self.s.get("disc"):
            if os.path.isfile(bin_of_cue(self.s["disc"])):
                self.after(200, self.check_disc)
            else:
                self.say(tr("s.noimage", self.s["disc"]), "bad")

    def _load_skin(self):
        """self.skin: the pictures of the game picked, else of another one in the library (the Japanese disc has only some
        of them), else the drawn ones."""
        cur = self.cur_entry()
        es = sorted((e for e in self.entries() if e.get("serial") and e.get("sha1") in LS.SOURCES),
                    key=lambda e: (e.get("sha1") not in LS.FULL, e is not cur))
        folder = next((d for d in map(self._skin_dir, es) if d), None)
        if getattr(self, "skin", None) is None or self.skin.folder != folder:
            self.skin = LL.skin(folder)

    def _skin_dir(self, e):
        """library/<serial>/skin of a game, cut from its disc the first time; None when that cannot be done."""
        d = os.path.join(art_cache(e["serial"]), "skin")
        if LS.cached(d):
            return d
        src = self._art_source(e)
        if src is None or (d, "skin") in self._art_tried:
            return None
        self._art_tried.add((d, "skin"))
        try:
            return d if LS.make(src, e["sha1"], d) else None
        finally:
            if isinstance(src, GL.ImageSource):
                src.close()

    def _art_source(self, e):
        """where a game's files are read from: its extracted folder, else its disc image; None without either"""
        data, img = os.path.join(app_dir(), e.get("data") or "data"), bin_of_cue(e.get("image") or "")
        try:
            if GL.data_complete(data) == e.get("sha1"):
                return GL.DirSource(data)
            if img and os.path.isfile(img) and not DA.is_archive(img):
                return GL.ImageSource(img)
        except (OSError, ValueError, KeyError, struct.error):
            pass
        return None

    def _build_bar(self):
        """Bottom bar under every page: Tombi's face, the status and the options summary, a newer version, the launcher's
        language, Copy log, Close the game (while running); Play lies over its right end."""
        bar = LL.PlankBar(self.skin)
        h = QHBoxLayout(bar)
        h.setContentsMargins(18, 8, 26 + self.skin.leaf.width() + 12, 8)
        h.setSpacing(8)
        self.face = LL.Face(self.skin)
        h.addWidget(self.face)
        h.addSpacing(6)
        col = QWidget()
        v = QVBoxLayout(col)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(2)
        v.addStretch(1)
        self.status_lbl = wrap_label("", "tip")
        self.status_lbl.setMinimumWidth(60)
        v.addWidget(self.status_lbl)
        # shown from Play until the game prints "[port2] window ..." (port2/runtime/sdl.c) or exits
        lb = QLabel(tr("l.starting"))
        self.start_bar = QProgressBar()
        self.start_bar.setTextVisible(False)
        self.start_bar.setFixedWidth(120)
        self.start_box, _ = hbox(self.start_bar, lb, None, spacing=8)
        self.start_box.hide()
        v.addWidget(self.start_box)
        self.summary = wrap_label("", "summary")
        self.summary.setMinimumWidth(60)
        v.addWidget(self.summary)
        v.addStretch(1)
        h.addWidget(col, 1)
        if self.update_info:
            ub = QPushButton(tr("l.update", self.update_info[0]))
            ub.setObjectName("update")
            ub.setToolTip(tr("l.updatetip"))
            ub.setFocusPolicy(Qt.NoFocus)
            ub.clicked.connect(lambda: QDesktopServices.openUrl(QUrl(self.update_info[1])))
            self.summary.hide()                      # the offer takes its place
            v.insertWidget(v.count() - 1, ub, 0, Qt.AlignLeft)
        cb = QComboBox()
        codes = list(i18n.LANGS)
        cb.addItems([i18n.LANGS[k] for k in codes])
        cb.setCurrentIndex(codes.index(i18n.current()) if i18n.current() in codes else 0)
        cb.setToolTip(tr("l.uilang"))

        def chosen(i):
            """Changes the launcher's language."""
            code = codes[i]
            if code != i18n.current():
                i18n.set_language(code)
                QTimer.singleShot(0, self.rebuild)
        cb.activated.connect(chosen)
        h.addWidget(cb)
        copy = QPushButton(tr("b.copylog"))
        copy.clicked.connect(self.copy_log)
        h.addWidget(copy)
        self.stop_btn = QPushButton(tr("b.stop"))
        self.stop_btn.clicked.connect(self.stop)
        self.stop_btn.hide()
        h.addWidget(self.stop_btn)
        self.play_btn = LL.LeafButton(self.skin, tr("b.play"))
        self.play_btn.clicked.connect(self.play_normal)
        self.play_btn.setDefault(True)
        return bar

    def _build_app(self, f):
        """The launcher's own options: experimental features (texture dump / packs, hidden unless asked for), updates."""
        c = self.card(f, tr("c.launcher"), spacing=6)
        ex = LL.SwitchRow(tr("l.experimental"), art_dir(self.t))
        ex.setChecked(self.experimental)

        def toggled(on):
            """Shows or hides the experimental options."""
            self.s["experimental"] = on
            QTimer.singleShot(0, self.rebuild)
        ex.toggled.connect(toggled)
        c.addWidget(ex)
        self.upd_box = LL.SwitchRow(tr("l.checkupdates"), art_dir(self.t))
        self.upd_box.setChecked(bool(self.s.get("check_updates", True)))
        self.upd_box.toggled.connect(lambda on: self.s.__setitem__("check_updates", on))
        c.addWidget(self.upd_box)
        cn = QPushButton(tr("b.checknow"))
        cn.clicked.connect(lambda: self._check_updates(True))
        row, _ = hbox(cn, None, margins=(0, 4, 0, 0))
        c.addWidget(row)
        c.addWidget(wrap_label(self.update_note or VERSION_TAG, "build"))

    def _refresh(self):
        """Summary line ("OpenGL · 2x window · 3x internal · 16:9 · 50 Hz") and the internal resolution enabled for OpenGL only."""
        s = self.s
        gl = s.get("renderer") != "soft"
        parts = ["OpenGL" if gl else "Software",
                 tr("sum.full") if s.get("fullscreen") else tr("sum.window", s.get("scale", 2))]
        if gl and s.get("internal_res") in (2, 3, 4, 6, 8):
            parts.append(tr("sum.ires", s.get("internal_res")))
        a = s.get("aspect", "auto")
        parts.append({"square": "1:1 px", "16:9": "16:9", "21:9": "21:9", "32:9": "32:9", "auto": tr("a.autos").lower()}.get(a, "4:3"))
        parts.append("60 Hz" if s.get("hz60") or not has("hz") else "50 Hz")
        try:
            self.summary.setText("  ·  ".join(parts))
            for b in getattr(self, "ires_btns", []):
                b.setEnabled(gl)
            if hasattr(self, "ires_note"):
                self.ires_note.setVisible(not gl)
            if hasattr(self, "fx_note"):
                self.fx_note.setVisible(not gl)
                for w in self.fx_frame.findChildren(QPushButton):
                    w.setEnabled(gl)
            if hasattr(self, "sh_frame"):
                self.sh_frame.setEnabled(gl)
            if hasattr(self, "vsync_cb"):       # Unlimited never waits for the display: the switch shows off, the setting stays
                free = s.get("fps") == "unlimited"
                self.vsync_cb.blockSignals(True)
                self.vsync_cb.setChecked(bool(s.get("vsync", True)) and not free)
                self.vsync_cb.blockSignals(False)
                self.vsync_cb.setEnabled(not free)
        except (RuntimeError, AttributeError):
            pass

    def _build_play(self, f):
        # two columns: the library, the options
        page = f
        cols = QHBoxLayout()
        cols.setSpacing(10)
        page.addLayout(cols)
        left, f = QVBoxLayout(), QVBoxLayout()
        for x in (left, f):
            x.setSpacing(10)
            cols.addLayout(x, 1)
        c = self.card(left, tr("c.library"))          # (Add game... is the last card of the library)
        c.addWidget(self._library_view())
        if not self.entries():
            c.addWidget(wrap_label(tr("l.library"), "muted"))
        # shown only while the disc is extracted into data/ (check_disc): a message and a bar under the status
        self.ext_box = QWidget()
        el = QVBoxLayout(self.ext_box)
        el.setContentsMargins(0, 6, 0, 0)
        el.setSpacing(6)
        el.addWidget(wrap_label(tr("l.extracting"), "busyText"))
        self.ext_bar = QProgressBar()
        self.ext_bar.setRange(0, 100)
        self.ext_bar.setTextVisible(False)
        el.addWidget(self.ext_bar)
        self.ext_box.hide()
        c.addWidget(self.ext_box)
        self._build_app(left)
        left.addStretch(1)
        page.addStretch(1)

        e = self.cur_entry()
        v = GL.version_of(current_sha1()) if e is None or e.get("sha1") else None
        if e is not None and e.get("sha1") and not (v and v["supported"]):
            # recognised, but the port does not run it (JP retail, PAL Rev 0): what it is, no options
            c = self.card(f, tr("c.options"))
            c.addWidget(wrap_label(tr("l.unsupported", self.game_name(e)), "warn"))
            c.addWidget(wrap_label(tr("l.unsupported2"), "muted"))
            self._build_saves(f)
            f.addStretch(1)
            return

        c = self.card(f, tr("c.options"), spacing=12)

        def cell(title):
            """Creates a column with a title."""
            box = QWidget()
            lay = QVBoxLayout(box)
            lay.setContentsMargins(0, 0, 0, 0)
            lay.setSpacing(6)
            t = QLabel(title)
            t.setObjectName("cellTitle")
            lay.addWidget(t)
            c.addWidget(box)
            return lay
        lay = cell(tr("c.game"))
        usa_test = [t for t in TEST_LANGS if not has("lang") and test_lang_suffix() and all(test_lang_files(t[0]))]
        if usa_test:
            # the USA disc: English, and the languages in testing (their USA text patch and graphics recipe)
            ids = [""] + [k for k, _name, _patch in usa_test]
            self.lang_cb = QComboBox()
            self.lang_cb.setIconSize(QSize(24, 16))
            self.lang_cb.addItem(QIcon(flag_pixmap(9)), "English")
            for k, name, _patch in usa_test:
                self.lang_cb.addItem(QIcon(flag_pixmap(k)), tr("l.testlang", name))
            cur = test_lang(self.s)
            self.lang_cb.setCurrentIndex(ids.index(cur) if cur in ids else 0)
            self.test_hint = wrap_label(tr("l.testhint"), "muted")
            self.test_hint.setVisible(bool(cur))

            def pick_usa_lang(i):
                """Chooses the texts for the American game."""
                self.setv("test_lang", ids[i])
                self.test_hint.setVisible(bool(ids[i]))
            self.lang_cb.activated.connect(pick_usa_lang)
            lay.addWidget(self.lang_cb)
            lay.addWidget(self.test_hint)
        elif not has("lang"):
            # one language on the disc (USA: English, JP: Japanese): nothing to choose
            key = (v or {}).get("key")
            lb = QLabel()
            lb.setPixmap(flag_pixmap(10 if key == "jp" else 9 if key == "usa" else 0))
            row, rl = hbox(lb, QLabel(tr("l.onlylang", "日本語" if key == "jp" else "English")), None, spacing=8)
            lay.addWidget(row)
        else:
            # game language (the boot menu's MAINn.EXE): a combobox with the flags
            default_lang = UI_TO_GAME_LANG.get(i18n.current(), 0)     # the launcher's language, English otherwise
            cur = test_lang(self.s) or self.v("lang", int, default_lang)
            ids = [n for n, _name in GAME_LANGS] + [k for k, _name, _patch in TEST_LANGS]
            self.lang_cb = QComboBox()
            self.lang_cb.setIconSize(QSize(24, 16))
            for n, name in GAME_LANGS:
                self.lang_cb.addItem(QIcon(flag_pixmap(n)), name)
            for k, name, _patch in TEST_LANGS:      # after the disc's own: languages in testing
                self.lang_cb.addItem(QIcon(flag_pixmap(k)), tr("l.testlang", name))
            self.lang_cb.setCurrentIndex(ids.index(cur) if cur in ids else 0)
            self.test_hint = wrap_label(tr("l.testhint"), "muted")
            self.test_hint.setVisible(bool(test_lang(self.s)))

            def pick_lang(i):
                """Chooses the game's language."""
                test = isinstance(ids[i], str)
                self.setv("test_lang", ids[i] if test else "")
                self.setv("lang", 0 if test else ids[i])
                self.test_hint.setVisible(test)
                self._sync_patch_choice()
            self.lang_cb.activated.connect(pick_lang)
            lay.addWidget(self.lang_cb)
            lay.addWidget(self.test_hint)
        if has("patch"):
            # text patch: none / the bundled one / another file (keys patch_on + patch; no path shown unless "other")
            self._patch_widget(cell(tr("c.patch")))
        else:
            # the hook for per-version retranslations (game_library.VERSIONS "text_patches"): none for this version yet
            lay = cell(tr("c.patch"))
            lay.addWidget(wrap_label(tr("l.nopatches", (v or {}).get("region", "")), "muted"))
            lay.addWidget(wrap_label(tr("l.ntscopts"), "muted"))
        lay = self.card(f, tr("c.quick"), spacing=4)
        lay.addWidget(self.switch("skipintro", tr("l.skipintro"), True))
        lay.addWidget(self.switch("autostart", tr("l.autostart2"), False))
        lay.addWidget(self.switch("subtitles", tr("l.subtitles"), False))
        if has("ach"):   # --achievements (runtime/achievements.c): on by default, as the Android launcher's switch
            cb = self.switch("achievements", tr("l.achievements"), True)
            cb.setToolTip(tr("l.achhint"))
            cb.toggled.connect(lambda on: on and QTimer.singleShot(0, self.remake_ach_scenes))
            lay.addWidget(cb)
        if steam_ost_pak(self.s):
            # Limited Run's remastered songs (--music-pak), offered when a Steam copy of the game is found
            cb = self.switch("remastered_music", tr("l.remastered"), False)
            cb.setToolTip(tr("l.remasteredhint") + "\n" + steam_ost_pak(self.s))
            lay.addWidget(cb)
        if steam_videos(self.s):
            cb = self.switch("lrg_videos", tr("l.lrgvideos"), False)
            cb.setToolTip(tr("l.lrgvideoshint") + "\n" + steam_videos(self.s))
            lay.addWidget(cb)
        if has("lang"):
            # the Select sub-screen's labels (--subscreen-labels, Spanish only): item=..,event=..,status=..,exit=..,map=..,use=..|..,view=..,sort=..
            t = wrap_label(tr("l.sublabels"))
            t.setToolTip(tr("l.sublabelshint"))
            lay.addWidget(t)
            e = QLineEdit(self.v("subscreen_labels", str, ""))
            e.setPlaceholderText("item=Objetos,use=Usar|objeto")
            e.setToolTip(tr("l.sublabelshint"))
            e.textChanged.connect(lambda t: self.setv("subscreen_labels", t.strip()))
            self.edits["subscreen_labels"] = e
            lay.addWidget(e)
        self._build_saves(f)
        # (the speed, 50 / 60 Hz, is on the Graphics and performance page, next to the frame rate)
        f.addStretch(1)

    def _build_saves(self, f):
        """Creates the saves' options."""
        c = self.card(f, tr("c.saves"), spacing=6)
        c.addWidget(wrap_label(tr("l.savedir"), "muted"))
        c.addWidget(self.browse_row("savedir", self.pick_savedir))
        bi, be, bed = QPushButton(tr("b.saveimp")), QPushButton(tr("b.saveexp")), QPushButton(tr("b.saveedit"))
        bi.clicked.connect(self.import_save)
        be.clicked.connect(self.export_save)
        bed.clicked.connect(self.edit_save)
        c.addWidget(LL.flow(bi, be, bed))

    # ---- the game library (tools/game_library.py)
    def entries(self):
        g = self.s.get("games")
        if not isinstance(g, list):
            g = self.s["games"] = []
        return g

    def cur_entry(self):
        """Current game of the library."""
        es = self.entries()
        for e in es:
            if e.get("serial") == self.s.get("game"):
                return e
        return es[0] if es else None

    def _apply_entry(self):
        """CURRENT (data folder, version) and the "disc" setting from the selected entry."""
        e = self.cur_entry()
        if e is None:                         # an empty library (Add game... to start)
            CURRENT.update(data="data", sha1="")
            self.s["disc"] = ""
            return
        self.s["game"] = e.get("serial", "")
        CURRENT.update(data=e.get("data") or "data", sha1=e.get("sha1") or "")
        self.s["disc"] = e.get("image") or ""

    def game_name(self, e):
        """"Tombi! (PAL)", "Tomba! (USA)", "Ore! Tomba (Japan)": the card's title."""
        v = GL.version_of(e.get("sha1"))
        if not v:
            return os.path.basename(bin_of_cue(e.get("image") or "")) or "?"
        return "%s (%s)" % (v["title"], region_name(v["region"]))

    def game_sub(self, e):
        """"SCES-01331": the serial (the disc's languages are drawn as flags beside it: game_flags)."""
        return e.get("serial") or tr("lib.unchecked")

    def game_flags(self, e):
        """the flag_pixmap indices of the disc's languages (game_library.DISC_FLAGS)"""
        return GL.DISC_FLAGS.get(e.get("serial"), [])

    def game_extra_flags(self, e):
        """the languages the port adds to this disc (game_library.PORT_EXTRA_FLAGS: the other PAL disc's four)"""
        return GL.PORT_EXTRA_FLAGS.get(e.get("serial"), [])

    def game_status(self, e):
        """(text, level) of a library entry: ready / to extract / image missing / not supported yet."""
        v = GL.version_of(e.get("sha1"))
        img = bin_of_cue(e.get("image") or "")
        if not e.get("sha1"):
            return tr("lib.unchecked"), "busy"
        if not (v and v["supported"]):
            return tr("lib.unsupported"), "bad"
        if GL.data_complete(os.path.join(app_dir(), e.get("data") or "data")) == e["sha1"]:
            return tr("lib.ready"), "ok"
        if img and os.path.isfile(img):
            return tr("lib.toextract"), "info"
        return tr("lib.noimage"), "bad"

    def game_art(self, e):
        """{"logo": QPixmap, "title": QPixmap} rebuilt from the player's disc the first time (library/<serial>/), {}
        when there is nothing to build it from: the card then shows the name."""
        serial, sha = e.get("serial"), e.get("sha1")
        if not serial or not GL.version_of(sha):
            return {}
        d = art_cache(serial)
        files = {k: os.path.join(d, k + ".png") for k in GL.ART}
        if not all(os.path.isfile(p) for p in files.values()) and (serial, sha) not in self._art_tried:
            self._art_tried.add((serial, sha))
            src = self._art_source(e)
            try:
                if src is not None:
                    GL.make_art(src, sha, d)
            except (OSError, ValueError, KeyError, struct.error):
                pass
            finally:
                if isinstance(src, GL.ImageSource):
                    src.close()
        out = {}
        for k, p in files.items():
            if os.path.isfile(p):
                pm = QPixmap(p)
                if not pm.isNull():
                    out[k] = pm
        return out

    def _tile_data(self, e):
        """What a game's tile shows."""
        text, level = self.game_status(e)
        return dict(serial=e.get("serial", ""), title=self.game_name(e), short=(GL.version_of(e.get("sha1")) or {}).get("title") or self.game_name(e),
                    sub=self.game_sub(e), flags=self.game_flags(e), extra_flags=self.game_extra_flags(e), status=text, level=level, art=self.game_art(e),
                    selected=e is self.cur_entry())

    def _library_view(self):
        """The game cards in the chosen look (setting "library_view": frame, grid, list or banner; TOMBI_LIBRARY_VIEW forces one)."""
        mode = os.environ.get("TOMBI_LIBRARY_VIEW") or self.s.get("library_view") or LIBRARY_VIEW
        if mode not in ("frame", "grid", "list", "banner"):
            mode = LIBRARY_VIEW
        es = sorted(self.entries(), key=GL.sort_key)
        self.tiles = []
        box = QWidget()
        if mode == "frame":
            lay = QVBoxLayout(box)
            lay.setContentsMargins(0, 4, 0, 0)
            lay.setSpacing(8)
            cur = self.cur_entry()
            for e in es:
                t = self._tile(e, "frame" if e is cur else "row")
                if e is cur:
                    lay.insertWidget(0, t)
                else:
                    lay.addWidget(t)
            lay.addWidget(self._add_tile("row"))
            if self.steam_images():
                lay.addWidget(self._steam_tile("row"))
            return box
        if mode == "list":
            lay = QVBoxLayout(box)
            lay.setContentsMargins(0, 4, 0, 4)
            lay.setSpacing(8)
            for e in es:
                lay.addWidget(self._tile(e, "list"))
            lay.addWidget(self._add_tile("list"))
            if self.steam_images():
                lay.addWidget(self._steam_tile("list"))
            return box
        if mode == "banner":
            lay = QVBoxLayout(box)
            lay.setContentsMargins(0, 4, 0, 4)
            lay.setSpacing(10)
            cur = self.cur_entry()
            if cur is not None:
                b = GameTile(self, self._tile_data(cur), "banner")
                lay.addWidget(b)
            row, rl = hbox(spacing=10)
            for e in es:
                rl.addWidget(self._tile(e, "chip"))
            rl.addWidget(self._add_tile("chip"))
            if self.steam_images():
                rl.addWidget(self._steam_tile("chip"))
            rl.addStretch(1)
            lay.addWidget(row)
            return box
        return TileGrid([self._tile(e, "grid") for e in es] + [self._add_tile("grid")] +
                        ([self._steam_tile("grid")] if self.steam_images() else []))

    def _tile(self, e, mode):
        """Creates a game's tile."""
        t = GameTile(self, self._tile_data(e), mode)
        t.clicked.connect(lambda _=False, s=e.get("serial", ""): self.select_game(s))
        t.setToolTip("%s\n%s\n%s" % (self.game_name(e), e.get("image") or "", os.path.join(app_dir(), e.get("data") or "data")))
        self.tiles.append(t)
        return t

    def _add_tile(self, mode):
        """Creates the tile for adding a game."""
        t = GameTile(self, dict(add=True, title=tr("b.addgame"), sub=tr("l.addgame")), mode)
        t.clicked.connect(self.add_game)
        return t

    # ---- Import from Steam: the discs of the Steam "Tomba! Special Edition" (assets/data/t_data_u.car = SCUS-94236,
    # t_data_e.car = SCES-01330 Rev 0; docs/STEAM.md), found through Steam's own install and library list
    # (steam_patcher.find_installs). Read in place, never copied or changed. The tile shows while one of them is not in
    # the library yet; t_data_j.car is another version the port lacks (left out)
    STEAM_CARS = ("t_data_u.car", "t_data_e.car")

    def steam_images(self):
        """The Steam .car images not in the library yet (the Steam folders are looked up once per session)."""
        if getattr(self, "_steam_cars", None) is None:
            self._steam_cars = []
            try:
                import steam_patcher as SP
                for d in SP.find_installs():
                    for n in self.STEAM_CARS:
                        p = os.path.join(d, "assets", "data", n)
                        if os.path.isfile(p):
                            self._steam_cars.append(p)
            except Exception:          # (no Steam, an unreadable registry or library file: no tile)
                self._steam_cars = []
        known = {os.path.normcase(os.path.abspath(bin_of_cue(e.get("image") or ""))) for e in self.entries()}
        return [p for p in self._steam_cars if os.path.normcase(os.path.abspath(p)) not in known]

    def _steam_tile(self, mode):
        """Creates the tile for importing the Steam edition."""
        t = GameTile(self, dict(add=True, steam=True, title=tr("b.steamimport"), sub=tr("l.steamimport")), mode)
        t.clicked.connect(self.import_steam)
        t.setToolTip("\n".join(self.steam_images()))
        return t

    def import_steam(self):
        """Adds the discs of the Steam edition."""
        ps = self.steam_images()
        if not ps:
            return
        if self.extracting:
            self.warning(tr("s.busyextract"))
            return
        self.queue_images(ps)

    def select_game(self, serial):
        """Changes the current game."""
        if serial == self.s.get("game") and self.cur_entry() is not None and self.cur_entry().get("serial") == serial:
            return
        if self.extracting:
            self.warning(tr("s.busyextract"))
            return
        self.collect()
        self.s["game"] = serial
        self._apply_entry()
        save_settings(self.s)
        self.rebuild()

    def add_game(self):
        """Asks for a disc and adds it."""
        p = self._open_file(tr("b.addgame"), "Disc image (*.bin *.cue *.iso *.img *.chd *.car *.zip *.7z);;All (*)")
        if p:
            self.add_image(p)

    def add_image(self, p, wait=False):
        """Identifies the image (a thread; wait=True: here, for the tests), adds it to the library, selects it and
        extracts it (check_disc)."""
        if self.extracting:
            self.warning(tr("s.busyextract"))
            return
        self.say(tr("s.checking"), "busy")

        def work():
            """Worker thread: identifies the disc."""
            try:
                img = self.disc_image(p)
                info = GL.identify_image(img)
            except DA.ArchiveError as e:
                self.drop_unpacked(p)
                self.later(self.archive_error, p, e)
                return
            except (OSError, ValueError, struct.error) as e:
                self.drop_unpacked(p)
                self.later(self.say, tr("s.notiso", "%s (%s)" % (os.path.basename(p), e)), "bad")
                return
            if info["version"] and img != p:
                # a disc from a .zip / .7z: cut the card art now, while the unpacked image exists (a game that is not
                # extracted, such as the Japanese one, has nothing else to cut it from later)
                src = None
                try:
                    src = GL.ImageSource(img)
                    GL.make_art(src, info["game_sha1"], art_cache(info["serial"]))
                except (OSError, ValueError, KeyError, struct.error):
                    pass
                finally:
                    if src is not None:
                        src.close()
            if not (info["version"] and info["version"]["supported"]):
                self.drop_unpacked(p)        # (nothing to extract: the temporary image goes now)
            self.later(self._added, p, info)
        if wait:
            work()
            self.app_events()
        else:
            threading.Thread(target=work, daemon=True).start()

    def app_events(self):
        """Lets the window refresh during a long task."""
        QApplication.processEvents()

    # ---- a disc inside a .zip / .7z (tools/disc_archive.py): unpacked once next to the launcher (.unpack/), used by
    # the identification and the extraction that follows, then deleted
    def disc_image(self, p, progress=True):
        """The image to read for the picked file p: p itself (a .cue: its .bin), or for an archive the image inside it,
        unpacked into .unpack/ (once: kept until drop_unpacked). Raises DA.ArchiveError (a .rar, a file that is no disc
        image, an archive without one ...)."""
        k = DA.kind(p)
        if k == "notimage":
            raise DA.ArchiveError("notimage", "%s is not a disc image" % os.path.basename(p))
        if k not in ("zip", "7z", "rar"):
            return bin_of_cue(p)
        if not hasattr(self, "_unpacked"):
            self._unpacked = {}
        t = self._unpacked.get(p)
        if t and os.path.isfile(t):
            return t
        last = [-1]

        def prog(done, total):
            """Shows the progress."""
            pct = done * 100 // max(1, total)
            if progress and pct != last[0]:
                last[0] = pct
                self.later(self.say, tr("s.unpacking", os.path.basename(p), pct), "busy")
        t = DA.extract_image(p, os.path.join(app_dir(), ".unpack"), prog)
        self._unpacked[p] = t
        return t

    def drop_unpacked(self, p):
        """deletes the image disc_image unpacked from the archive p (and .unpack/ when empty)"""
        t = getattr(self, "_unpacked", {}).pop(p, None)
        if t:
            try:
                os.remove(t)
            except OSError:
                pass
        try:
            os.rmdir(os.path.join(app_dir(), ".unpack"))
        except OSError:
            pass

    def archive_error(self, p, e):
        """the message of a DA.ArchiveError, in the launcher's language"""
        nm = os.path.basename(p)
        if e.code == "files":
            lo = getattr(e, "loose", None) or {}
            v = GL.version_of(lo.get("sha1"))
            what = ("%s (%s)" % (v["title"], region_name(v["region"]))) if v else (lo.get("serial") or "?")
            msg = tr("s.a.files", nm, what)
        elif e.code == "cue":
            msg = tr("s.a.cue", nm, getattr(e, "track", "?"))
        elif e.code == "space":
            msg = tr("s.a.space", nm, getattr(e, "need", 0) >> 20, getattr(e, "free", 0) >> 20)
        elif e.code == "bad":
            msg = tr("s.a.bad", nm, str(e))
        elif e.code in ("notimage", "rar", "noimage", "nested"):
            msg = tr("s.a." + e.code, nm)
        else:
            msg = str(e)
        self.say(msg, "bad")
        if e.code != "cancelled":
            self.error(msg)

    # ---- discs named on the command line (--add-game, the Steam bridge: docs/STEAM.md "Patcher"): added once, quietly,
    # one after the other; an image the launcher cannot play yet (or that is no Tombi disc) is skipped without a message
    def queue_images(self, paths):
        known = {os.path.normcase(os.path.abspath(bin_of_cue(e.get("image") or ""))) for e in self.entries()}
        self.add_queue = [p for p in paths if os.path.isfile(p) and os.path.normcase(os.path.abspath(p)) not in known]
        if self.add_queue and not self.s.get("savedir"):
            self.s["savedir"] = os.path.join(app_dir(), "saves")
            os.makedirs(self.s["savedir"], exist_ok=True)
            save_settings(self.s)
        self._adding = False
        self._next_queued()

    def _next_queued(self):
        """Adds the next disc of the queue."""
        if not getattr(self, "add_queue", None):
            if getattr(self, "steam_lang", None) and not getattr(self, "direct", False):
                if self._adding or self.extracting:
                    self.after(500, self._next_queued)
                else:
                    self.apply_steam_lang(self.steam_lang)    # (direct start: _direct_try applies it)
                    self.steam_lang = None
            return
        if self.extracting or self._adding:
            self.after(500, self._next_queued)
            return
        p = self.add_queue.pop(0)
        self._adding = True

        def work():
            """Worker thread: identifies the disc."""
            try:
                info = GL.identify_image(p)
            except (OSError, ValueError, struct.error):
                info = None
            self.later(self._queued_identified, p, info)
        threading.Thread(target=work, daemon=True).start()

    def _queued_identified(self, p, info):
        """Adds a disc of the queue once it is identified."""
        self._adding = False
        if info and info["version"] and info["version"]["supported"]:
            self._added(p, info)
        self.after(500, self._next_queued)

    # ---- --steam-lang LANG (the Steam bridge: the game's language in Steam, ISteamApps::GetCurrentGameLanguage): the
    # game of the library and its language follow it, as Limited Run's menu picks a disc per language (docs/STEAM.md):
    # English the USA disc, the five European languages the PAL disc with --lang N; a language whose disc the library
    # has no playable copy of falls back to the USA one (then the PAL one, in English)
    STEAM_LANGS = {"english": ("USA", None), "french": ("PAL", 1), "german": ("PAL", 2), "italian": ("PAL", 3),
                   "spanish": ("PAL", 5), "latam": ("PAL", 5), "portuguese": ("PAL", 6), "brazilian": ("PAL", 6)}

    def apply_steam_lang(self, steam_lang):
        """Uses the language chosen in Steam."""
        want = self.STEAM_LANGS.get((steam_lang or "").lower())
        if not want:
            return
        def pick(region):   # "PAL": Rev 1 first, then Rev 0 (Steam's t_data_e.car, region "PAL Rev 0")
            found = [(e, GL.version_of(e.get("sha1"))) for e in self.entries()]
            found = [(e, v) for e, v in found if v and v["supported"] and v.get("region", "").split(" ")[0] == region]
            found.sort(key=lambda ev: ev[1].get("region") != region)
            return found[0][0] if found else None
        e = pick(want[0]) or pick("USA") or pick("PAL")
        if e is None:
            return
        self.collect()
        self.s["game"] = e.get("serial", "")
        self._apply_entry()
        if has("lang"):              # the PAL disc: the wanted language, English when the USA one was wanted
            self.s["lang"] = want[1] if want[1] is not None else 0
        save_settings(self.s)
        self.rebuild()

    # ---- --steam (the Steam bridge): with the "steam_direct" setting (the Steam patcher's "start the game directly")
    # the selected game starts without this window, and the launcher closes with the game; Ctrl held at start, a disc
    # still being extracted or anything that stops Play shows the window as usual
    def steam_direct_wanted(self):
        ctrl = bool(QGuiApplication.queryKeyboardModifiers() & Qt.ControlModifier)
        return bool(self.s.get("steam_direct")) and not ctrl

    def steam_direct(self):
        """Starts the game directly when Steam opens the launcher."""
        self.direct = True
        self._direct_try()

    def _direct_try(self):
        """Starts the game as soon as it is ready."""
        busy = getattr(self, "add_queue", None) or getattr(self, "_adding", False) or self.extracting
        if not busy and getattr(self, "steam_lang", None):
            self.apply_steam_lang(self.steam_lang)
            self.steam_lang = None
            busy = self.extracting
        if not busy and self.cur_entry() is not None and not data_ready() and not getattr(self, "_direct_checked", False):
            self._direct_checked = True   # a disc not extracted yet (the first start): extract it before playing
            self.check_disc()
            busy = True
        if busy:
            if self.extracting and not self.isVisible():
                self.show()               # the first start extracts the disc: show its progress
            self.after(300, self._direct_try)
            return
        if self.cur_entry() is not None:
            self.play()
        if self.proc is None:             # nothing to play, or Play said why not: the window, as without --steam
            self.direct = False
            if not self.isVisible():
                self.show()
        elif self.isVisible():
            self.showMinimized()

    def _added(self, p, info):
        """Adds an identified disc to the library."""
        if not info["version"]:
            msg = tr("s.notgame", os.path.basename(p), info["serial"] or "?", info["name"] or tr("lib.unknown"))
            self.say(msg, "bad")
            self.error(msg)
            return
        self.collect()
        for e in list(self.entries()):          # an older launcher's disc that was never identified: this one replaces it
            if not e.get("serial") and bin_of_cue(e.get("image") or "") == bin_of_cue(p):
                self.entries().remove(e)
        e = GL.add_entry(self.entries(), info, p)
        self.s["games"] = sorted(self.entries(), key=GL.sort_key)
        if not self.s.get("savedir"):
            self.s["savedir"] = os.path.dirname(os.path.abspath(p))
        self.s["game"] = e["serial"]
        self._apply_entry()
        save_settings(self.s)
        self.rebuild()               # checks the disc and extracts it (_build -> check_disc)

    def remove_game(self, serial=None):
        """Remove from the library... (a card's menu; serial None: the selected game), and its data folder if asked."""
        e = self.cur_entry() if serial is None else next((o for o in self.entries() if o.get("serial") == serial), None)
        if e is None:
            return
        if self.extracting or (self.proc and self.proc.poll() is None):
            self.warning(tr("s.busyextract") if self.extracting else tr("s.running"))
            return
        was_current = e is self.cur_entry()
        d = os.path.join(app_dir(), e.get("data") or "data")
        if not self.ask(tr("q.removegame", self.game_name(e))):
            return
        self.collect()
        if os.path.isdir(d) and self.ask(tr("q.removedata", d)):
            shutil.rmtree(d, ignore_errors=True)
        shutil.rmtree(art_cache(e.get("serial")), ignore_errors=True)
        self.entries().remove(e)
        if was_current:
            self.s["game"] = self.entries()[0].get("serial", "") if self.entries() else ""
        self._apply_entry()
        save_settings(self.s)
        self.rebuild()

    def _identified(self, e, info):
        """check_disc found what the selected entry's image is: the entry follows (serial, version, data folder)."""
        if e not in self.entries() or not info["version"]:
            return
        es = self.entries()
        for o in es:
            if o is not e and o.get("serial") == info["serial"]:
                es.remove(e)                   # the same disc twice: keep the older entry
                o["image"] = e.get("image") or o.get("image", "")
                e = o
                break
        changed = (e.get("serial"), e.get("sha1")) != (info["serial"], info["game_sha1"])
        e["serial"], e["sha1"] = info["serial"], info["game_sha1"]
        want = GL.data_name(info["serial"], [o for o in es if o is not e])
        if e.get("data") != want and not GL.data_complete(os.path.join(app_dir(), e.get("data") or "data")):
            e["data"] = want
            changed = True
        if changed:
            self.s["game"] = e["serial"]
            self._apply_entry()
            save_settings(self.s)

    def _patch_mode(self):
        """none / bundled / translation / custom from the saved patch_on + patch (an old saved path to the bundled file ->
        bundled; the installed translation.tombipatch.json / .tpatch -> translation)."""
        bp = bundled_patch()
        cur = (self.s.get("patch") or "").strip()
        if not self.s.get("patch_on"):
            return "none"
        if cur and cur in [f for f in translation_files() if f]:
            return "translation"
        if not cur or (bp and os.path.basename(cur) == os.path.basename(bp) and os.path.dirname(os.path.abspath(cur)).endswith("patches")):
            return "bundled" if bp else "none"
        return "custom"

    def _translation_auto(self):
        """A translation file that appeared (or changed) next to the launcher is selected: it wins over the bundled
        improved translation until the player picks something else (that choice holds until the file changes again)."""
        j, t = translation_files()
        f = j or t
        if not f:
            if self._patch_mode() == "translation" or (self.s.get("patch") or "").endswith((TRANSLATION_JSON, TRANSLATION_TPATCH)):
                self.s["patch_on"] = bool(bundled_patch()) and self.s.get("lang") == 5
                self.s["patch"] = bundled_patch() or ""
            return
        st = os.stat(f)
        stamp = [os.path.basename(f), st.st_size, int(st.st_mtime)]
        if self.s.get("translation_seen") != stamp:
            self.s["translation_seen"] = stamp
            self.s["patch"], self.s["patch_on"] = f, True
        elif self._patch_mode() == "translation" and self.s.get("patch") != f:
            self.s["patch"] = f

    def import_translation(self):
        """Import translation...: the file is copied next to the launcher under the fixed name tombi2 looks for, and chosen."""
        p = self._open_file(tr("b.importtr"), "Tombi translation (*.tombipatch.json *.tpatch);;All (*)")
        if not p:
            return
        try:
            f = import_translation(p)
        except (OSError, ValueError) as e:
            self.error(tr("s.trbad", e))
            return
        st = os.stat(f)
        self.s["translation_seen"] = [os.path.basename(f), st.st_size, int(st.st_mtime)]
        self.s["patch"], self.s["patch_on"] = f, True
        save_settings(self.s)
        self._sync_patch_choice()
        self.say(tr("s.trimported", translation_title() or os.path.basename(f), app_dir()), "ok")

    def remove_translation(self):
        """Asks and deletes the translation."""
        if QMessageBox.question(self, tr("b.removetr"), tr("q.removetr")) != QMessageBox.Yes:
            return
        try:
            remove_translation()
        except OSError as e:
            self.error(str(e))
            return
        self._translation_auto()
        save_settings(self.s)
        self._sync_patch_choice()

    def _patch_widget(self, lay):
        """Combobox None / Improved translation (bundled) / Your translation / Other file...; the path + Browse only for
        "other"; Import translation... / Remove and the line saying which translation is active."""
        self.v("patch_on", bool, False)
        self.v("patch", str, "")
        if self._patch_mode() == "bundled":        # migrate: the bundled file wherever this exe now lives
            self.s["patch"] = bundled_patch()
        self._translation_auto()
        modes = ["none"] + (["bundled"] if bundled_patch() else []) + ["translation", "custom"]
        cb = QComboBox()
        lay.addWidget(cb)
        e = QLineEdit(self.s.get("patch") or "")
        e.textChanged.connect(lambda t: self.s.__setitem__("patch", t))
        b = QPushButton(tr("b.browse"))
        b.clicked.connect(self.pick_patch)
        row, rl = hbox(e, b, margins=(0, 4, 0, 0))
        rl.setStretch(0, 1)
        lay.addWidget(row)
        hint = wrap_label(tr("l.patchhint"), "muted")
        lay.addWidget(hint)
        bi, br = QPushButton(tr("b.importtr")), QPushButton(tr("b.removetr"))
        bi.clicked.connect(self.import_translation)
        br.clicked.connect(self.remove_translation)
        lay.addWidget(LL.flow(bi, br))
        active = wrap_label("", "muted")
        lay.addWidget(active)

        def shown_modes():
            """Kinds of translation that can be chosen."""
            spanish = self.s.get("lang") == 5
            have = any(translation_files())
            return [x for x in modes if (x != "bundled" or spanish) and (x != "translation" or have)]

        def chosen(i):
            """Changes the translation used."""
            m = shown_modes()[i]
            if m == "none":
                self.s["patch_on"] = False
            elif m == "bundled":
                self.s["patch"] = bundled_patch() or ""
                self.s["patch_on"] = True
            elif m == "translation":
                j, t = translation_files()
                self.s["patch"], self.s["patch_on"] = j or t, True
            elif self._patch_mode() != "custom":
                old = self.s.get("patch"), self.s.get("patch_on")
                self.pick_patch()
                if self._patch_mode() != "custom":      # cancelled: back to what it was
                    self.s["patch"], self.s["patch_on"] = old
            self._sync_patch_choice()
        cb.activated.connect(chosen)
        self.patch_ui.append((cb, modes, row, hint, e, br, active))
        self._sync_patch_choice()

    def _sync_patch_choice(self):
        """Every patch combobox shown from the patch_on / patch settings."""
        m = self._patch_mode()
        spanish = self.s.get("lang") == 5
        have = any(translation_files())
        title = translation_title()
        for cb, modes, row, hint, e, br, active in getattr(self, "patch_ui", []):
            try:
                # the bundled Spanish translation only for the Spanish game (it does not touch the other languages)
                shown = [x for x in modes if (x != "bundled" or spanish) and (x != "translation" or have)]
                cb.blockSignals(True)
                cb.clear()
                cb.addItems([tr("p." + x) for x in shown])
                cb.setCurrentIndex(shown.index(m) if m in shown else 0)
                cb.blockSignals(False)
                if e.text() != (self.s.get("patch") or ""):
                    e.blockSignals(True)
                    e.setText(self.s.get("patch") or "")
                    e.blockSignals(False)
                row.setVisible(m == "custom")
                hint.setVisible(m == "none" and spanish and "bundled" in modes and not have)
                br.setVisible(have)
                if m == "translation":
                    active.setText(tr("l.tractive", title or "?", app_dir()))
                elif have:
                    active.setText(tr("l.trinstalled", title or "?"))
                else:
                    active.setText(tr("l.trnone"))
            except RuntimeError:
                pass

    def clear_patch(self):
        """Stops using a text patch."""
        self.s["patch_on"] = False
        self._sync_patch_choice()

    def custom_buttons(self):
        """The "Customise buttons" dialog: per position a disc and a letter colour, the symbols, presets, a preview
        drawn as the game draws it (tools/prompt_custom.py = port2/shims/prompts.c)."""
        sym, cols = PC.from_arg(self.v("prompt_colors", str, PC.DEFAULT))
        st = {"sym": sym, "cols": list(cols)}
        d = QDialog(self)
        d.setWindowTitle(tr("pc.title"))
        es = tr("pc.ok") == "Usar"
        top = QGridLayout(d)
        top.setContentsMargins(20, 18, 20, 18)
        top.setHorizontalSpacing(10)
        top.setVerticalSpacing(8)
        pcb = QComboBox()
        pcb.addItems([p[1] if es else p[2] for p in PC.PRESETS])
        pcb.setCurrentIndex(-1)
        scb = QComboBox()
        scb.addItems([tr("pc.sym." + k) for k in PC.SYMS])
        top.addWidget(QLabel(tr("pc.preset")), 0, 0)
        top.addWidget(pcb, 0, 1, 1, 2)
        top.addWidget(QLabel(tr("pc.sym")), 1, 0)
        top.addWidget(scb, 1, 1, 1, 2)
        preview = GlyphPreview(st)
        top.addWidget(preview, 0, 3, 6, 1, Qt.AlignCenter)
        top.setColumnMinimumWidth(3, preview.width() + 16)
        swatches = []

        def redraw():
            """Shows the chosen colours."""
            for i, (bd, bl) in enumerate(swatches):
                bd.set_color(st["cols"][i][0])
                bl.set_color(st["cols"][i][1])
            scb.blockSignals(True)
            scb.setCurrentIndex(PC.SYMS.index(st["sym"]))
            scb.blockSignals(False)
            preview.update()

        def pick(i, j):
            """Asks for one of the colours."""
            c = QColorDialog.getColor(QColor("#%06x" % st["cols"][i][j]), d)
            if c.isValid():
                cur = list(st["cols"][i])
                cur[j] = int(c.name()[1:], 16)
                st["cols"][i] = tuple(cur)
                redraw()
        names = tr("pc.pos").split("|")
        for i in range(4):
            top.addWidget(QLabel(names[i]), 2 + i, 0)
            bd, bl = Swatch(tr("pc.disc")), Swatch(tr("pc.letter"))
            bd.setObjectName("swatch")
            bl.setObjectName("swatch")
            bd.clicked.connect(lambda _=False, i=i: pick(i, 0))
            bl.clicked.connect(lambda _=False, i=i: pick(i, 1))
            top.addWidget(bd, 2 + i, 1)
            top.addWidget(bl, 2 + i, 2)
            swatches.append((bd, bl))

        def on_preset(i):
            """Uses a ready-made set of colours."""
            p = PC.PRESETS[i]
            st["sym"], st["cols"] = p[3], list(p[4])
            redraw()

        def on_sym(i):
            """Changes the kind of symbols."""
            st["sym"] = PC.SYMS[i]
            redraw()
        pcb.activated.connect(on_preset)
        scb.activated.connect(on_sym)

        def ok():
            """Saves the button symbols."""
            self.s["prompt_colors"] = PC.to_arg(st["sym"], st["cols"])
            self.v("prompts_style", str, "auto")
            self.s["prompts_style"] = "custom"
            self._prompts_sync()
            d.accept()
        okb, cancel = QPushButton(tr("pc.ok")), QPushButton(tr("pc.cancel"))
        okb.setObjectName("primary")
        okb.clicked.connect(ok)
        cancel.clicked.connect(d.reject)
        row, _ = hbox(None, okb, cancel, margins=(0, 10, 0, 0))
        top.addWidget(row, 6, 0, 1, 4)
        redraw()
        d.exec()

    def _build_gfx(self, f):
        """Creates the picture options."""
        g = QGridLayout()
        g.setHorizontalSpacing(14)
        g.setVerticalSpacing(14)
        g.setColumnStretch(0, 1)
        g.setColumnStretch(1, 1)
        f.addLayout(g)
        c = self.card(None, tr("c.renderer"))
        g.addWidget(c.frame, 0, 0)
        self.radios(c, "renderer", str, "gl", [(tr("r.gl"), "gl"), (tr("r.soft"), "soft")])
        c.addStretch(1)
        c = self.card(None, tr("c.window"))
        g.addWidget(c.frame, 0, 1)
        c.addWidget(self.segmented("scale", int, 2, [("%dx" % n, n) for n in (1, 2, 3)], min_w=56))
        c.addSpacing(4)
        c.addWidget(self.check("fullscreen", tr("l.fullscreen"), False))
        # --show-fps: the on-screen counter (--log-fps 2 always logs the rate)
        c.addWidget(self.check("show_fps", tr("l.showfps"), False))
        c.addStretch(1)
        c = self.card(None, tr("c.aspect"))
        g.addWidget(c.frame, 1, 0)
        w = self.segmented("aspect", str, "auto", [("4:3", "tv"), ("1:1", "square"), ("16:9", "16:9"), ("21:9", "21:9"),
                                                   ("32:9", "32:9"), (tr("a.autos"), "auto")])
        for b, k in zip(w._grp.buttons(), ("a.tv", "a.sq", "a.w16", "a.w21", "a.w32", "a.auto")):
            b.setToolTip(tr(k))
        c.addWidget(w)
        c.addSpacing(8)                       # --pixels square (docs/PORT.md "Widescreen")
        c.addWidget(self.check("square_pixels", tr("l.sqpix"), False))
        c.addWidget(wrap_label(tr("l.sqpixhint"), "muted"))
        c.addSpacing(8)                       # --zoom-out ROWS (docs/PORT.md "Zoom out")
        t = QLabel(tr("l.zoom")); t.setObjectName("cellTitle"); c.addWidget(t)
        c.addWidget(self.segmented("zoom_out", int, 0, [(tr("fx.off"), 0), ("1", 16), ("2", 32), ("3", 48), ("4", 64)], min_w=44))
        c.addWidget(wrap_label(tr("l.zoomhint"), "muted"))
        c.addStretch(1)
        c = self.card(None, tr("c.ires"))     # --internal-res: 3D drawn at N x (docs/PORT.md "HD"), OpenGL only
        g.addWidget(c.frame, 1, 1)
        w = self.segmented("internal_res", int, 1, [("%dx" % n, n) for n in (1, 2, 3, 4, 6, 8)], min_w=44)
        self.ires_btns = w._grp.buttons()
        self.ires_btns[0].setToolTip(tr("r.ires1"))
        c.addWidget(w)
        self.ires_note = wrap_label(tr("l.iresoff"), "muted")
        c.addWidget(self.ires_note)
        c.addStretch(1)
        # performance: the game's speed (--hz 60, the hz60 mod) and the frame rate (--fps: presents per second,
        # interpolated, both renderers) in one card, so it is clear which is which
        c = self.card(None, tr("c.perf"))
        g.addWidget(c.frame, 2, 0, 1, 2)
        t = QLabel(tr("c.speed")); t.setObjectName("cellTitle"); c.addWidget(t)
        if has("hz"):
            c.addWidget(self.segmented("hz60", bool, True, [("50 Hz (PAL)", False), ("60 Hz", True)], min_w=110))
            c.addWidget(wrap_label(tr("l.speedhint"), "muted"))
        else:                                   # an NTSC game: always 60 Hz
            c.addWidget(wrap_label(tr("l.speedntsc"), "muted"))
        c.addSpacing(10)
        t = QLabel(tr("c.fps")); t.setObjectName("cellTitle"); c.addWidget(t)
        default = "auto" if self.s.get("fps60") and self.experimental else "off"
        c.addWidget(self.segmented("fps", str, default, [(tr("fps.off"), "off"), (tr("a.autos"), "auto"), ("60", "60"), ("90", "90"),
                                                         ("120", "120"), ("144", "144"), (tr("fps.unl").split(" (")[0], "unlimited")]))
        c.addWidget(wrap_label(tr("fps.auto") + " · " + tr("fps.unl") + ". " + tr("l.fpshint"), "muted"))
        c.addSpacing(10)
        self.vsync_cb = self.check("vsync", tr("l.vsync"), True)        # --vsync (runtime/sdl.c)
        c.addWidget(self.vsync_cb)
        c.addWidget(wrap_label(tr("l.vsynchint"), "muted"))
        c.addSpacing(10)
        c.addWidget(self.check("fast_load", tr("l.fastload"), False))   # --fast-load (shims/psyq.c)
        c.addWidget(wrap_label(tr("l.fastloadhint"), "muted"))
        f.addStretch(1)

    def _build_fx(self, f):
        """The picture filters' own page (the user, 2026-12-16): CRT, anti-aliasing, texture filtering."""
        # --crt / --aa / --texture-filter (docs/PORT.md "Graphics options"), OpenGL only
        c = self.card(f, tr("c.fx"))
        self.fx_frame = c.frame
        self.fx_note = wrap_label(tr("l.fxoff"), "warn")   # (Software renderer: said first, in red; the user, 2026-12-17)
        c.addWidget(self.fx_note)
        for key, label, items in (("crt", "l.crt", [(tr("fx.off"), "off"), (tr("crt.scan"), "scanlines"),
                                                     (tr("crt.aperture"), "aperture"), (tr("crt.tv"), "tv")]),
                                  ("aa", "l.aa", [(tr("fx.off"), "off"), ("FXAA", "fxaa"), ("SSAA", "ssaa")]),
                                  ("texture_filter", "l.tf", [(tr("tf.off"), "off"), (tr("tf.all"), "bilinear"),
                                                               (tr("tf.3d"), "3d")])):
            t = QLabel(tr(label)); t.setObjectName("cellTitle"); c.addWidget(t)
            c.addWidget(self.segmented(key, str, "off", items, min_w=96))
        c.addWidget(wrap_label(tr("l.fxhint"), "muted"))
        self._build_shaders(f)
        f.addStretch(1)

    # ---- RetroArch shaders (tools/shader_presets.py; docs/PORT.md "RetroArch shaders"): the pack downloaded on
    # request, the curated picks as tiles with previews of the user's own game, every preset in a list, and the
    # chosen one's parameters as sliders (saved per preset: shader_params)
    def _build_shaders(self, f):
        c = self.card(f, tr("c.shaders"))
        self.sh_frame = c.frame
        # the switch first, on its own (the user, 2026-12-22): off hides everything else of the shaders and keeps
        # the chosen preset
        self.sh_on = LL.SwitchRow(tr("l.shon"), art_dir(self.t), left=True)
        self.sh_on.setFocusPolicy(Qt.NoFocus)
        self.sh_on.toggled.connect(self._sh_switch)
        c.addWidget(self.sh_on)
        self.sh_hint = wrap_label(tr("l.shhint"), "muted")
        c.addWidget(self.sh_hint)
        self.sh_dl_btn = QPushButton()
        self.sh_dl_btn.clicked.connect(self._sh_download)
        self.sh_dl_bar = QProgressBar()
        self.sh_dl_bar.setVisible(False)
        self.sh_dl_lbl = QLabel("")
        self.sh_dl_lbl.setObjectName("muted")
        row, _ = hbox(self.sh_dl_btn, self.sh_dl_lbl, None)
        self.sh_dl_row = row
        c.addWidget(row)
        # Hari's 1080p presets (the user, 2026-12-25): a small download of its own, once the pack is there
        self.sh_hari_btn = QPushButton(tr("hari.btn"))
        self.sh_hari_btn.clicked.connect(lambda: self._sh_download(hari=True))
        self.sh_hari_lbl = wrap_label(tr("hari.hint"), "muted")
        self.sh_hari_row, lay = hbox(self.sh_hari_btn, self.sh_hari_lbl)
        lay.setStretch(1, 1)
        c.addWidget(self.sh_hari_row)
        c.addWidget(self.sh_dl_bar)
        self.sh_body = QWidget()
        b = QVBoxLayout(self.sh_body)
        b.setContentsMargins(0, 6, 0, 0)
        b.setSpacing(10)
        t = QLabel(tr("l.shcur")); t.setObjectName("cellTitle"); b.addWidget(t)
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(10)
        self.sh_tiles = {}
        self.sh_tile_grp = QButtonGroup(self.sh_body)
        self.sh_tile_grp.setExclusive(True)
        for i, cid in enumerate(SHP.CURATED_IDS):
            choice = "cur:" + cid
            heavy = next((x["heavy"] for x in SHP.CURATED if x["id"] == cid), 0)
            tb = QToolButton()
            tb.setObjectName("shTile")
            tb.setCheckable(True)
            tb.setToolButtonStyle(Qt.ToolButtonTextUnderIcon)
            tb.setIconSize(QSize(SH_TILE.width() // 2, SH_TILE.height() // 2))
            tb.setText(tr("sh." + cid) + ("\n" + tr("heavy.%d" % heavy) if heavy else "\n "))
            tb.setToolTip(tr("shd." + cid))
            tb.setCursor(Qt.PointingHandCursor)
            tb.setMinimumWidth(SH_TILE.width() // 2 + 14)
            tb.clicked.connect(lambda _=False, ch=choice: self._sh_pick(ch))
            self.sh_tile_grp.addButton(tb)
            g.addWidget(tb, i // 3, i % 3)
            self.sh_tiles[choice] = tb
        # the favourites: their title and tiles in the same grid, under the curated ones (rebuilt by _sh_sync)
        self.sh_grid, self.sh_fav_row0 = g, (len(SHP.CURATED_IDS) + 2) // 3
        t = QLabel(tr("l.shfav")); t.setObjectName("cellTitle")
        g.addWidget(t, self.sh_fav_row0, 0, 1, 3)
        self.sh_fav_none = wrap_label(tr("l.shfavnone"), "muted")
        g.addWidget(self.sh_fav_none, self.sh_fav_row0 + 1, 0, 1, 3)
        self.sh_fav_tiles = {}
        b.addLayout(g)
        t = QLabel(tr("l.shall")); t.setObjectName("cellTitle"); b.addWidget(t)
        self.sh_all = QComboBox()
        self.sh_all.setMaxVisibleItems(24)
        self.sh_all.activated.connect(self._sh_all_picked)
        b.addWidget(self.sh_all)
        self.sh_desc = wrap_label("", "muted")
        self.sh_fav_btn = QPushButton()
        self.sh_fav_btn.clicked.connect(self._sh_fav_toggle)
        row, lay = hbox(self.sh_desc, self.sh_fav_btn)
        lay.setStretch(0, 1)
        b.addWidget(row)
        t = QLabel(tr("l.shprev")); t.setObjectName("cellTitle"); b.addWidget(t)
        self.sh_prev = QLabel()
        self.sh_prev.setFixedSize(SH_BIG.width(), SH_BIG.height())
        self.sh_prev.setAlignment(Qt.AlignCenter)
        self.sh_prev.setObjectName("shPreview")
        b.addWidget(self.sh_prev)
        t = QLabel(tr("l.shparams")); t.setObjectName("cellTitle"); b.addWidget(t)
        self.sh_params = QGridLayout()
        self.sh_params.setHorizontalSpacing(10)
        self.sh_params.setVerticalSpacing(4)
        self.sh_params.setColumnStretch(1, 1)
        b.addLayout(self.sh_params)
        rb = QPushButton(tr("b.shreset"))
        rb.clicked.connect(self._sh_reset)
        self.sh_reset_btn = rb
        row, _ = hbox(None, rb)
        b.addWidget(row)
        c.addWidget(self.sh_body)
        self.sh_prev_jobs, self.sh_prev_busy, self.sh_src_state = [], False, None
        self.sh_param_timer = QTimer(self)
        self.sh_param_timer.setSingleShot(True)
        self.sh_param_timer.timeout.connect(lambda: self._sh_preview_want(self._sh_eff(), big=True))
        self._sh_sync()

    def _sh_sync(self):
        """The card after a download or a pick: the download button, the tiles, the list, the parameters, previews."""
        ready = SHP.pack_ready(app_dir())
        on = shader_on(self.s) and self.v("shader", str, "off") != "off"
        self.sh_on.blockSignals(True)
        self.sh_on.setChecked(on)
        self.sh_on.blockSignals(False)
        self.sh_dl_btn.setText(tr("b.shredl" if ready else "b.shdl"))
        self.sh_dl_row.setVisible(on)   # (the hint stays: it says what the switch is for)
        self.sh_dl_bar.setVisible(on and not self.sh_dl_btn.isEnabled())
        self.sh_body.setVisible(ready and on)
        hari = ready and SHP.hari_ready(app_dir())
        self.sh_hari_row.setVisible(on and ready and not hari)
        if not (ready and on):
            return
        presets = SHP.list_presets(app_dir())
        cur = self.v("shader", str, "off")
        if cur.startswith("cur:") and cur[4:] not in SHP.CURATED_IDS:   # (a pick taken out: glow_crt, 2026-12-16)
            cur = self.s["shader"] = "off"
        self.sh_all.blockSignals(True)
        self.sh_all.clear()
        self.sh_all.addItem(tr("l.shallpick", len(presets)), "")
        for p in presets:
            self.sh_all.addItem(SHP.preset_name(p), p)
        i = self.sh_all.findData(cur)
        self.sh_all.setCurrentIndex(max(i, 0))
        self.sh_all.blockSignals(False)
        for ch, tb in self.sh_tiles.items():
            tb.setChecked(ch == cur)
            tb.setVisible(hari or not ch.startswith("cur:hari_"))
        self._sh_fav_build(cur)
        if cur.startswith("cur:") or cur == "off":
            self.sh_desc.setText(tr("shd." + (cur[4:] if cur != "off" else "off")))
        else:
            self.sh_desc.setText(cur)
        self._sh_build_params()
        for ch in list(self.sh_tiles) + list(self.sh_fav_tiles):
            if hari or not ch.startswith("cur:hari_"):
                self._sh_preview_want(ch, big=False)
        self._sh_preview_want(self._sh_eff(), big=True)

    def _sh_eff(self):
        """the preset the game will use: the chosen one with the switch on, else "off" (the big preview shows it)"""
        return self.v("shader", str, "off") if shader_on(self.s) else "off"

    # favourites (the user, 2026-12-16): any preset, curated or from the pack, kept as tiles with previews
    def _sh_favs(self):
        return [x for x in (self.s.get("shader_favs") or []) if isinstance(x, str) and x != "off"]

    def _sh_name(self, choice):
        """Name of a shader."""
        if choice.startswith("cur:"):
            return tr("sh." + choice[4:])
        return SHP.preset_name(choice.replace("\\", "/").rsplit("/", 1)[-1])

    def _sh_fav_build(self, cur):
        """Creates the tiles of the favourite shaders."""
        for tb in self.sh_fav_tiles.values():
            self.sh_grid.removeWidget(tb)
            tb.deleteLater()
        self.sh_fav_tiles = {}
        favs = [x for x in self._sh_favs() if SHP.resolve(app_dir(), x)[0]
                and all(os.path.isfile(p) for p in SHP.resolve(app_dir(), x)[0])]   # (still in the pack)
        for i, choice in enumerate(favs):
            tb = QToolButton()
            tb.setObjectName("shTile")
            tb.setCheckable(True)
            tb.setChecked(choice == cur)
            tb.setToolButtonStyle(Qt.ToolButtonTextUnderIcon)
            tb.setIconSize(QSize(SH_TILE.width() // 2, SH_TILE.height() // 2))
            tb.setText(self._sh_name(choice) + "\n ")
            tb.setToolTip(choice if not choice.startswith("cur:") else tr("shd." + choice[4:]))
            tb.setCursor(Qt.PointingHandCursor)
            tb.setMinimumWidth(SH_TILE.width() // 2 + 14)
            tb.clicked.connect(lambda _=False, ch=choice: self._sh_pick(ch))
            self.sh_grid.addWidget(tb, self.sh_fav_row0 + 1 + i // 3, i % 3)
            self.sh_fav_tiles[choice] = tb
        self.sh_fav_none.setVisible(not favs)
        self.sh_fav_btn.setVisible(cur != "off")
        self.sh_fav_btn.setText(tr("b.shunfav" if cur in favs else "b.shfav"))

    def _sh_fav_toggle(self):
        """Adds the shader to the favourites, or removes it."""
        cur = self.v("shader", str, "off")
        if cur == "off":
            return
        favs = self._sh_favs()
        if cur in favs:
            favs.remove(cur)
        else:
            favs.append(cur)
        self.s["shader_favs"] = favs
        self._sh_sync()

    def _sh_pick(self, choice):
        """Chooses a shader."""
        self.s["shader"] = choice
        self.s["shader_on"] = True     # (choosing one turns the switch on)
        self._sh_sync()

    def _sh_switch(self, on):
        """Turns the shader on or off."""
        self.s["shader_on"] = bool(on)
        if on and self.v("shader", str, "off") == "off":   # nothing chosen yet: the first recommended one
            self.s["shader"] = "cur:" + SHP.CURATED_IDS[0]
        self._sh_sync()

    def _sh_all_picked(self, i):
        """Chooses a shader from the full list."""
        p = self.sh_all.itemData(i)
        if p:
            self._sh_pick(p)

    def _sh_user_params(self, choice=None):
        """Values that the user changed in a shader."""
        choice = choice or self.v("shader", str, "off")
        return dict((self.s.get("shader_params") or {}).get(choice) or {})

    def _sh_build_params(self):
        """Creates the sliders of the shader's values."""
        self.sh_params_widgets = {}
        while self.sh_params.count():
            it = self.sh_params.takeAt(0)
            if it.widget():
                it.widget().deleteLater()
        choice = self.v("shader", str, "off")
        paths, cur = SHP.resolve(app_dir(), choice)
        plist = SHP.parameters(paths) if paths else []
        user = self._sh_user_params(choice)
        self.sh_reset_btn.setEnabled(bool(plist))
        if not plist:
            if choice != "off":
                self.sh_params.addWidget(wrap_label(tr("l.shnoparams"), "muted"), 0, 0, 1, 3)
            return
        r = 0
        self.sh_params_widgets = {}
        for name, label, dflt, lo, hi, step in plist:
            if hi <= lo:                                     # a heading ("=== GEOMETRY ===")
                h = QLabel(label.strip(" =-[]#"))
                h.setObjectName("muted")
                self.sh_params.addWidget(h, r, 0, 1, 3)
                r += 1
                continue
            val = float(user.get(name, cur.get(name, dflt)))
            n = max(1, int(round((hi - lo) / step))) if step > 0 else 100
            sl = QSlider(Qt.Horizontal)
            sl.setRange(0, n)
            sl.setValue(int(round((val - lo) / (hi - lo) * n)))
            vl = QLabel("%g" % val)
            vl.setMinimumWidth(48)
            lab = QLabel(label or name)
            lab.setToolTip(name)

            def moved(k, name=name, lo=lo, hi=hi, n=n, vl=vl):
                """Changes a value of the shader."""
                x = round(lo + (hi - lo) * k / n, 6)
                vl.setText("%g" % x)
                sp = self.s.setdefault("shader_params", {})
                sp.setdefault(self.v("shader", str, "off"), {})[name] = x
                self.sh_param_timer.start(700)
            sl.valueChanged.connect(moved)
            self.sh_params_widgets[name] = sl
            self.sh_params.addWidget(lab, r, 0)
            self.sh_params.addWidget(sl, r, 1)
            self.sh_params.addWidget(vl, r, 2)
            r += 1

    def _sh_reset(self):
        """Puts the shader's values back to their defaults."""
        sp = self.s.setdefault("shader_params", {})
        sp.pop(self.v("shader", str, "off"), None)
        self._sh_build_params()
        self._sh_preview_want(self._sh_eff(), big=True)

    def _sh_download(self, _checked=False, hari=False):
        """Downloads a shader pack."""
        self.sh_dl_btn.setEnabled(False)
        self.sh_hari_btn.setEnabled(False)
        self.sh_dl_bar.setVisible(True)
        self.sh_dl_bar.setRange(0, 0)

        def prog(done, total):
            """Shows the progress of the download."""
            mb = "%.1f MB" % (done / 1e6)
            self.later(self._sh_dl_progress, done, total, tr("s.shdl", mb if not total else "%d %%" % (done * 100 // total)))

        def work():
            """Worker thread: downloads the pack."""
            try:
                (SHP.download_hari if hari else SHP.download_pack)(app_dir(), prog)
                n = len(SHP.list_presets(app_dir()))
                self.later(self._sh_dl_done, tr("s.shok", n))
            except Exception as e:            # (network, disk, a bad zip: said on the card)
                self.later(self._sh_dl_done, tr("s.shfail", e))
        threading.Thread(target=work, daemon=True).start()

    def _sh_dl_progress(self, done, total, text):
        """Updates the download's bar."""
        if total:
            self.sh_dl_bar.setRange(0, 1000)
            self.sh_dl_bar.setValue(int(done * 1000 / total))
        self.sh_dl_lbl.setText(text)

    def _sh_dl_done(self, text):
        """Runs when the download ends."""
        self.sh_dl_btn.setEnabled(True)
        self.sh_hari_btn.setEnabled(True)
        self.sh_dl_bar.setVisible(False)
        self.sh_dl_lbl.setText(text)
        self._sh_sync()

    # previews: one still of the user's own game (made once, headless), then each pick through --shader-preview
    def _sh_source_args(self):
        return ["--data", data_dir()] if data_ready() else []

    def _sh_preview_want(self, choice, big):
        """Asks for the preview of a shader."""
        params = self._sh_user_params(choice) if big else {}
        key = SHP.preview_key(choice, params)
        out = os.path.join(SHP.previews_dir(app_dir()), key + ".png")
        if os.path.isfile(out):
            self._sh_show_preview(choice, big, out)
            return
        if big:
            self.sh_prev.setText(tr("l.shbusy"))
        self.sh_prev_jobs = [j for j in self.sh_prev_jobs if not (j[1] and big)]   # (only the latest big one)
        self.sh_prev_jobs.append((choice, big, params, out))
        self._sh_preview_next()

    def _sh_preview_next(self):
        """Makes the next preview of the queue."""
        if self.sh_prev_busy or not self.sh_prev_jobs:
            return
        exe = game_binary()
        src_args = self._sh_source_args()
        if not src_args or not exe or not os.path.isfile(exe):
            self.sh_prev.setText(tr("l.shnoprev"))
            self.sh_prev_jobs = []
            return
        choice, big, params, out = self.sh_prev_jobs.pop(0)
        self.sh_prev_busy = True
        pdir = SHP.previews_dir(app_dir())

        def work():
            """Worker thread: runs the port to draw the preview."""
            ok = False
            try:
                os.makedirs(pdir, exist_ok=True)
                src = SHP.source_frame_path(pdir)
                if not os.path.isfile(src):
                    subprocess.run(SHP.source_frame_cmd(exe, src_args, pdir), timeout=120, capture_output=True,
                                   creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
                if os.path.isfile(src):
                    preset, pargs = SHP.port_preset(app_dir(), choice, params) if choice != "off" else (None, [])
                    cmd = SHP.preview_cmd(exe, src_args, preset, pargs, src, out, size=SH_PREVIEW_SIZE)
                    r = subprocess.run(cmd, timeout=120, capture_output=True,
                                       creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
                    ok = r.returncode == 0 and os.path.isfile(out)
            except (OSError, subprocess.SubprocessError):
                ok = False
            self.later(self._sh_preview_done, choice, big, out if ok else None)
        threading.Thread(target=work, daemon=True).start()

    def _sh_preview_done(self, choice, big, out):
        """Runs when a preview is made."""
        self.sh_prev_busy = False
        if out:
            self._sh_show_preview(choice, big, out)
        elif big:
            self.sh_prev.setText(tr("l.shprevfail"))
        self._sh_preview_next()

    def _sh_show_preview(self, choice, big, path):
        """Shows a preview."""
        pm = QPixmap(path)
        if pm.isNull():
            return
        if not big:
            for tb in (self.sh_tiles.get(choice), self.sh_fav_tiles.get(choice)):
                if tb is not None:
                    tb.setIcon(QIcon(pm.copy(SH_TILE).scaled(SH_TILE.width() // 2, SH_TILE.height() // 2,
                                                             Qt.KeepAspectRatio, Qt.SmoothTransformation)))
        elif choice == self._sh_eff():
            self.sh_prev.setPixmap(pm.copy(SH_BIG))   # (1:1: the filter as it looks on a screen at 3x)

    def _build_controls(self, f):
        """Three cards: the button icons of the texts (--prompts, a combobox), the keyboard bindings (--keys, a table:
        click a key and press the new one) and the controller bindings (--pad-map: the PS1 pad photo with a leader line
        from each button to its controller button, and a table of comboboxes; clicking a button on the photo selects its
        row), with the DualShock switch and the vibration intensity."""
        # ---- button icons
        c = self.card(f, tr("c.icons"))
        c.addWidget(QLabel(tr("l.prompts")))
        cur = self.v("prompts_style", str, "auto")
        if cur not in [k for k, _ in PROMPT_STYLES]:
            self.s["prompts_style"] = "auto"            # the AYN Thor styles are Android only; an unknown value too
        self.prompt_cb = QComboBox()
        self.prompt_cb.addItems([tr(t) for _, t in PROMPT_STYLES])
        self.prompt_cb.setMinimumWidth(220)
        self.cust_btn = QPushButton(tr("b.custom"))
        self.cust_btn.clicked.connect(self.custom_buttons)
        self.prompt_cb.activated.connect(lambda i: (self.s.__setitem__("prompts_style", PROMPT_STYLES[i][0]), self._prompts_sync()))
        row, _ = hbox(self.prompt_cb, self.cust_btn, None)
        c.addWidget(row)
        self._prompts_sync()
        c.frame.setVisible(has("prompts"))      # PAL and USA (port2/shims/prompts.c)

        # ---- keyboard
        c = self.card(f, tr("c.keyboard"))
        c.addWidget(wrap_label(tr("kb.hint"), "muted"))
        keys = M.saved_keys(self.s.get("keys") if self.s.get("keys_on") else None)
        keys["start"] = M.DEFAULT_KEYS["start"]   # Start is always Enter on the keyboard (the user, 2026-12-13)
        self.key_vals, self.key_btns, self.key_names = {}, {}, {}
        self.key_capture = None
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(6)
        g.setColumnStretch(1, 1)
        g.setColumnStretch(4, 1)
        g.setColumnMinimumWidth(2, 24)
        for i, b in enumerate(M.BUTTONS):
            r, col = i % 7, (i // 7) * 3
            self.key_vals[b] = keys.get(b) or ""
            nm = QLabel(tr("btn." + b))
            kb = KeyButton(self, b)
            kb.setMinimumWidth(150)
            g.addWidget(nm, r, col)
            g.addWidget(kb, r, col + 1)
            self.key_btns[b], self.key_names[b] = kb, nm
            if b == "start":
                kb.setEnabled(False)
        c.addLayout(g)
        g = self._actions_grid(c)
        for i, b in enumerate(M.ACTIONS):
            self.key_vals[b] = keys.get(b) or ""
            nm = QLabel(tr("btn." + b))
            kb = KeyButton(self, b)
            kb.setMinimumWidth(150)
            g.addWidget(nm, i, 0)
            g.addWidget(kb, i, 1)
            self.key_btns[b], self.key_names[b] = kb, nm
        self.key_warn = wrap_label("", "warn")
        c.addWidget(self.key_warn)
        rb = QPushButton(tr("b.restore"))
        rb.clicked.connect(self._keys_restore)
        row, _ = hbox(None, rb)
        c.addWidget(row)
        self._keys_sync()

        # ---- controller
        c = self.card(f, tr("c.pad"))
        c.addWidget(wrap_label(tr("gp.hint"), "muted"))
        self.pad_capture = None              # the selected PS1 button (its row in the table below)
        self.pad_view = PadView(self)
        c.addWidget(self.pad_view)
        pm = saved_pad_map(self.s.get("pad_map"))
        labels = [self._src_label(k) for k, _, _ in PAD_SOURCES]
        self.pad_vals, self.pad_cbs, self.pad_names = {}, {}, {}
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(6)
        g.setColumnStretch(1, 1)
        g.setColumnStretch(4, 1)
        g.setColumnMinimumWidth(2, 24)
        for i, b in enumerate(M.BUTTONS + M.ACTIONS):
            if b == M.ACTIONS[0]:
                c.addLayout(g)
                g = self._actions_grid(c)
            r, col = (i % 7, (i // 7) * 3) if b in M.BUTTONS else (i - len(M.BUTTONS), 0)
            val = self.pad_vals[b] = pm.get(b, "")
            nm = QLabel(tr("btn." + b))
            cb = QComboBox()
            cb.addItems(labels if val in PAD_SRC_KEYS else labels + [val])     # a hand-written source stays choosable
            cb.setMaxVisibleItems(16)
            cb.activated.connect(lambda _i, b=b, cb=cb: self._padmap_chosen(b, cb))
            cb.installEventFilter(self)
            cb._pad_button = b
            g.addWidget(nm, r, col)
            g.addWidget(cb, r, col + 1)
            self.pad_cbs[b], self.pad_names[b] = cb, nm
        self.pad_warn = wrap_label("", "warn")
        c.addWidget(self.pad_warn)
        rb = QPushButton(tr("b.restore"))
        rb.clicked.connect(self._padmap_restore)
        row, _ = hbox(None, rb)
        c.addWidget(row)
        sep = QFrame()
        sep.setObjectName("sep")
        c.addWidget(sep)
        c.addWidget(self.check("dualshock", tr("l.dualshock"), False))
        # --rumble: vibration intensity (runtime/sdl.c), stored as the percent; shown as "Off" / "N %"
        rv = self.v("rumble", int, 100)
        rcb = QComboBox()
        rcb.addItems([tr("rumble.off") if n == 0 else "%d %%" % n for n in RUMBLE_STEPS])
        rcb.setCurrentIndex(RUMBLE_STEPS.index(rv) if rv in RUMBLE_STEPS else RUMBLE_STEPS.index(100))
        rcb.activated.connect(lambda i: self.s.__setitem__("rumble", RUMBLE_STEPS[i]))
        row, _ = hbox(QLabel(tr("l.rumble")), rcb, None)
        c.addWidget(row)
        self._padmap_sync()
        f.addStretch(1)

    def _actions_grid(self, c):
        """The port's actions under the PS1 buttons of a card (keyboard, controller): a title, a hint and a grid laid out
        as the buttons' first column."""
        c.addSpacing(6)
        t = QLabel(tr("act.title"))
        t.setObjectName("cellTitle")
        c.addWidget(t)
        c.addWidget(wrap_label(tr("act.hint"), "muted"))
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(6)
        g.setColumnStretch(1, 1)
        g.setColumnStretch(4, 1)
        g.setColumnMinimumWidth(2, 24)
        c.addLayout(g)
        return g

    def eventFilter(self, obj, e):
        """Escape stops the assignment of a key."""
        if e.type() == QEvent.KeyPress and e.key() == Qt.Key_Escape and getattr(obj, "_pad_button", None) \
                and getattr(self, "pad_listen", None):
            self._pad_listen_end()
            return True
        if e.type() == QEvent.FocusIn and getattr(obj, "_pad_button", None):
            if getattr(self, "pad_listen", None) not in (None, obj._pad_button):
                self._pad_listen_end()
            if self.pad_capture != obj._pad_button:
                self._pad_select(obj._pad_button, focus=False)
        return False

    def _prompts_sync(self):
        """Refreshes the button symbol options."""
        k = self.s.get("prompts_style")
        keys = [x for x, _ in PROMPT_STYLES]
        try:
            if k in keys:
                self.prompt_cb.setCurrentIndex(keys.index(k))
            self.cust_btn.setEnabled(k == "custom")
        except (RuntimeError, AttributeError):
            pass

    # ---- keyboard table
    def _key_text(self, b):
        k = self.key_vals[b].strip()
        if not k:
            return tr("pad.nokey")
        if b == "select" and k == M.DEFAULT_KEYS["select"]:
            return k + " / Right Shift"     # runtime/sdl.c keymap: the default select has a second key
        return k

    def _keys_sync(self):
        """Refreshes the keys' buttons and marks the repeated ones."""
        used = {}
        for b in M.BUTTONS + M.ACTIONS:
            k = self.key_vals[b].strip().lower()
            if k:
                used.setdefault(k, []).append(b)
            btn = self.key_btns[b]
            btn.setText(tr("pad.press") + "…" if self.key_capture == b else self._key_text(b))
            btn.setChecked(self.key_capture == b)
        clash = [bs for bs in used.values() if len(bs) > 1]
        for b in M.BUTTONS + M.ACTIONS:
            lb = self.key_names[b]
            lb.setObjectName("nameWarn" if any(b in bs for bs in clash) else "")
            lb.style().unpolish(lb)
            lb.style().polish(lb)
        self.key_warn.setText("\n".join(tr("kb.clash", self.key_vals[bs[0]].strip(), ", ".join(tr("btn." + x) for x in bs))
                                        for bs in clash))
        self.key_warn.setVisible(bool(clash))

    def _key_begin(self, b):
        """Waits for a key for a button."""
        if b == "start":
            return
        if self.key_capture and self.key_capture != b:
            self._key_end(self.key_capture)
        self.key_capture = b
        self.key_btns[b].setFocus()
        self._keys_sync()

    def _key_end(self, b):
        """Stops waiting for a key."""
        if self.key_capture == b:
            self.key_capture = None
            self._keys_sync()

    def _key_press(self, b, e):
        """Assigns the key that was pressed."""
        if e.key() == Qt.Key_Escape:
            self._key_end(b)
            return
        name = sdl_key_from_qt(e)
        if not name:
            return                           # a key --keys cannot name: keep waiting
        self.key_capture = None
        self.key_vals[b] = name
        self._keys_sync()

    def _keys_restore(self):
        """Puts the default keys back."""
        self.key_capture = None
        for b in self.key_vals:
            self.key_vals[b] = M.DEFAULT_KEYS[b]
        self._keys_sync()

    # ---- controller table
    @staticmethod
    def _src_label(k):
        return tr("src." + k) if k in PAD_SRC_KEYS else k

    def _padmap_chosen(self, b, cb):
        """Assigns the controller button chosen in the list."""
        self._pad_listen_end()
        lab = cb.currentText()
        self.pad_vals[b] = next((k for k in PAD_SRC_KEYS if lab == tr("src." + k)), lab)
        self._padmap_sync()

    def _padmap_sync(self):
        """Refreshes the controller's lists and marks the repeated buttons."""
        used = {}
        for b in M.BUTTONS + M.ACTIONS:
            k = self.pad_vals[b]
            cb = self.pad_cbs[b]
            i = cb.findText(self._src_label(k))
            if i < 0:
                cb.addItem(self._src_label(k))
                i = cb.count() - 1
            cb.setCurrentIndex(i)
            if k:
                used.setdefault(k, []).append(b)
        clash = [(k, bs) for k, bs in used.items() if len(bs) > 1]
        for b in M.BUTTONS + M.ACTIONS:
            lb = self.pad_names[b]
            lb.setObjectName("nameSel" if b == self.pad_capture else ("nameWarn" if any(b in bs for _, bs in clash) else ""))
            lb.style().unpolish(lb)
            lb.style().polish(lb)
        self.pad_warn.setText("\n".join(tr("gp.clash", self._src_label(k), ", ".join(tr("btn." + x) for x in bs)) for k, bs in clash))
        self.pad_warn.setVisible(bool(clash))
        self.pad_view.update()

    def _padmap_restore(self):
        """Puts the default controller buttons back."""
        self._pad_listen_end()
        for b in self.pad_vals:
            self.pad_vals[b] = PAD_DEFAULTS[b]
        self._padmap_sync()

    def _pad_select(self, b, focus=True):
        """Selects a button of the controller's drawing."""
        self.pad_capture = b
        if focus:
            self.pad_cbs[b].setFocus()
        self._padmap_sync()

    def _pad_listen_begin(self, b):
        """Wait for a controller button for PS1 button b (what is already held counts only once released)."""
        if not PAD_LISTEN.available():
            return
        self.pad_listen, self._pad_block = b, PAD_LISTEN.held()
        if not getattr(self, "_pad_timer", None):
            self._pad_timer = QTimer(self)
            self._pad_timer.timeout.connect(self._pad_listen_tick)
        self._pad_timer.start(16)
        self.pad_view.update()

    def _pad_listen_end(self):
        """Stops waiting for a controller button."""
        if getattr(self, "pad_listen", None):
            self.pad_listen = None
            self._pad_timer.stop()
            self.pad_view.update()
        PAD_LISTEN.close()

    def _pad_listen_tick(self):
        """Looks whether a controller button was pressed."""
        b = getattr(self, "pad_listen", None)
        try:
            if not b or not self.pad_view.isVisible():
                return self._pad_listen_end()
        except RuntimeError:                 # the page was rebuilt (language change)
            self.pad_listen = None
            PAD_LISTEN.close()
            return self._pad_timer.stop()
        held = PAD_LISTEN.held()
        if not self.isActiveWindow():        # the controller belongs to whichever window has the focus
            self._pad_block = held
            return
        self._pad_block &= held
        new = held - self._pad_block
        if not new:
            return
        order = {k: i for i, k in enumerate(PAD_SRC_KEYS)}
        self.pad_vals[b] = min(new, key=lambda k: order.get(k, 99))
        try:                                 # what the controller said, for a wrong binding report
            with open(os.path.join(app_dir(), "tombi-port.log"), "a", encoding="utf-8") as lf:
                lf.write("[launcher] controller: %s for %s (held: %s)\n" % (self.pad_vals[b], b, ", ".join(sorted(held))))
        except OSError:
            pass
        self._pad_listen_end()
        self._padmap_sync()

    def _pad_key_text(self, b):
        """Short name of the controller button assigned."""
        k = self.pad_vals[b]
        return PAD_SHORT.get(k, k) or tr("pad.nokey")

    def _build_mods(self, f):
        """Creates the extras' options."""
        self.wings_lbl = {}              # the lines under the fields of the other discs (wings_check)
        if has("patch"):
            c = self.card(f, tr("c.patch"))
            self._patch_widget(c)
            bp = bundled_patch()
            c.addWidget(wrap_label(tr("l.patchhelp", os.path.basename(bp) if bp else tr("l.patchnone")), "muted"))
        if self.experimental:
            c = self.card(f, tr("c.texpack"))                 # --texture-pack / --dump-textures (port2/shims/texpack.c)
            c.addWidget(wrap_label(tr("l.texpack"), "muted"))
            c.addWidget(self.browse_row("texpack", self.pick_texpack))
            self.dumpall_btn = QPushButton(tr("b.dumpall"))   # the full dump from the disc files (tools/dump_all_textures.py)
            self.dumpall_btn.clicked.connect(self.dump_all_textures)
            self.dumpall_bar = QProgressBar()
            self.dumpall_bar.setRange(0, 100)
            self.dumpall_bar.setTextVisible(False)
            self.dumpall_bar.setFixedWidth(200)
            self.dumpall_open = QPushButton(tr("b.openfolder"))
            self.dumpall_open.clicked.connect(self.open_texture_dump)
            self.dumpall_open.hide()
            row, _ = hbox(self.dumpall_btn, self.dumpall_bar, self.dumpall_open, None, spacing=10, margins=(0, 4, 0, 0))
            c.addWidget(row)
            self.dumpall_msg = wrap_label("", sel=True)
            self.dumpall_msg.hide()                           # shown with the first progress / result message
            c.addWidget(self.dumpall_msg)
            c.addWidget(wrap_label(tr("l.texpack.d"), "muted"))
            row.setVisible(has("texdump"))                    # (tools/dump_all_textures.py reads the PAL disc's layout)
        # the port's new look, one section of its own (the user, 2026-12-26): the title logo and Tombi! 2's 3D models
        logo = has("cut") or has("cutitems")
        c = self.card(f, tr("c.rewilded" if logo else "c.tomba3d"))
        if logo:                                              # --rewilded-logo (port2/runtime/rewilded.c): PAL and USA, off by default
            c.addWidget(self.check("rewilded_logo", tr("l.rewilded"), False))
            d = wrap_label(tr("l.rewilded.d"), "muted")
            d.setContentsMargins(HINT_INDENT, 0, 0, 0)
            c.addWidget(d)
        # one switch for all of Tombi! 2's models (the user, 2026-12-27): --tomba3d, --pigs3d and --birds3d; a trial, off by default
        self.models3d = self.check("models3d", tr("l.models3d"), False)   # (kept: wings_check turns it on)
        c.addWidget(self.models3d)
        d = wrap_label(tr("l.models3d.d"), "muted")
        d.setContentsMargins(HINT_INDENT, 0, 0, 0)
        c.addWidget(d)
        c.addSpacing(6)
        c.addWidget(wrap_label(tr("l.tomba3ddisc"), "muted"))
        c.addWidget(self.browse_row("tomba3d_disc", lambda: self.pick_wings("tomba3d_disc", "tomba2")))
        up = QPushButton(tr("b.models3d"))                    # the files again, for the models a new version brings
        up.clicked.connect(self.update_models)
        row, _ = hbox(up, None, spacing=10, margins=(0, 4, 0, 0))
        c.addWidget(row)
        self.edits["tomba3d_disc"].editingFinished.connect(lambda: self.wings_check("tomba3d_disc", "tomba2", extract=True))
        self.wings_lbl["tomba3d_disc"] = lb = wrap_label("", "muted")
        lb.setContentsMargins(HINT_INDENT, 0, 0, 0)
        c.addWidget(lb)
        self.wings_check("tomba3d_disc", "tomba2")
        c = self.card(f, tr("c.mods"))
        c.addWidget(wrap_label(tr("l.modshelp"), "muted"))
        c.addSpacing(4)
        if not has("pokes"):                                  # only port_mods.PORTABLE_MODS in this version
            c.addWidget(wrap_label(tr("l.nomods"), "muted"))
        fz = self.card(f, tr("c.fuzzymods"))                  # Fuzzyness's mods, in the USA game only
        fz.addWidget(wrap_label(tr("l.fuzzymods" if rando_usa() else "l.fuzzymods.usa"), "muted"))
        for mid, lk, dk, kind, _fn in M.MODS:
            if mid in ("keys_on", "skipintro", "hz60") or not (has("pokes") or mid in M.PORTABLE_MODS):
                continue      # on the Controls / Play pages
            if mid in M.USA_MODS and not rando_usa():
                continue
            box = QWidget()
            bl = QVBoxLayout(box)
            bl.setContentsMargins(0, 2, 0, 6)
            bl.setSpacing(4)
            chk = self.check(mid, tr(lk), False)
            row, rl = hbox(chk, spacing=12)
            bl.addWidget(row)
            if kind == "check+area":
                self.v("area", int, 0)
                self.v("section", int, 0)
                names = [M.area_label(a) for a, _ in M.ROOM_COUNTS]
                idx = [a for a, _ in M.ROOM_COUNTS]
                self.area_cb = QComboBox()
                self.area_cb.addItems(names)
                self.area_cb.setCurrentIndex(idx.index(self.s["area"]) if self.s["area"] in idx else 0)
                self.area_cb.view().setMinimumWidth(self.area_cb.minimumSizeHint().width())
                self.sec_cb = QComboBox()
                self.sec_cb.setMinimumWidth(70)
                g = QGridLayout()
                g.setContentsMargins(HINT_INDENT, 2, 0, 2)
                g.setHorizontalSpacing(10)
                g.setVerticalSpacing(6)
                g.addWidget(QLabel(tr("mod.area")), 0, 0)
                g.addWidget(self.area_cb, 0, 1)
                g.addWidget(QLabel(tr("mod.section")), 1, 0)
                g.addWidget(self.sec_cb, 1, 1, Qt.AlignLeft)
                g.setColumnStretch(2, 1)
                bl.addLayout(g)

                def fill_sections(_=None):
                    """Fills the list of sections of the chosen area."""
                    i = self.area_cb.currentIndex()
                    a = M.ROOM_COUNTS[i][0]
                    self.s["area"] = a
                    self.sec_nums = [k for k in range(M.ROOM_COUNTS[i][1]) if (a, k) not in M.DOOR_ROOMS]
                    self.sec_cb.clear()
                    self.sec_cb.addItems([str(k) for k in self.sec_nums])
                    sv = self.s.get("section")
                    self.sec_cb.setCurrentIndex(self.sec_nums.index(sv) if sv in self.sec_nums else 0)
                    self.s["section"] = self.sec_nums[self.sec_cb.currentIndex()]
                self.area_cb.activated.connect(fill_sections)
                self.sec_cb.activated.connect(lambda i: self.s.__setitem__("section", self.sec_nums[i]))
                fill_sections()
            elif kind.startswith("check+int:"):
                _, key, lo, hi, step = kind.split(":")
                val = self.v(key, int, int(lo))
                sp = QSpinBox()
                sp.setRange(int(lo), int(hi))
                sp.setSingleStep(int(step))
                sp.setValue(val if isinstance(val, int) else int(lo))
                sp.setMinimumWidth(120)
                sp.setFocusPolicy(Qt.StrongFocus)
                sp.valueChanged.connect(lambda n, key=key: self.s.__setitem__(key, n))
                rl.addWidget(sp)
            rl.addStretch(1)
            d = wrap_label(tr(dk), "muted")
            d.setContentsMargins(HINT_INDENT, 0, 0, 0)
            bl.addWidget(d)
            if kind == "check+area":                  # the rebuilt cut towns live on their own page now
                d = wrap_label(tr("cut.hint"), "muted")
                d.setContentsMargins(HINT_INDENT, 0, 0, 0)
                bl.addWidget(d)
            (fz if mid in M.USA_MODS else c).addWidget(box)
        f.addStretch(1)

    # ---- the Randomizer page: Solo Randomizer (seed generator: tools/tomba_rando.py, the game library's own fill in
    # Python) and Archipelago (the connection goes to the game in its environment: TOMBA_AP_*, never the command line)
    def _build_rando(self, f):
        import tomba_rando as TR
        self.TR = TR
        c = self.card(f, tr("rd.c.mode"))
        c.addWidget(wrap_label(tr("rd.mode.d"), "muted"))
        c.addWidget(self.segmented("rando_mode", str, "off", [(tr("rd.off"), "off"), (tr("rd.solo"), "solo"), (tr("rd.ap"), "ap")], min_w=130))
        if not rando_usa():
            c.addWidget(wrap_label(tr("rd.notusa"), "warn"))

        st = TR.read_settings(app_dir())
        c = self.card(f, tr("rd.c.solo"))
        c.addWidget(wrap_label(tr("rd.solo.d"), "muted"))
        self.rd_opts = []
        for bit, text in ((TR.OPEN_WORLD, "rd.o.open"), (TR.START_BARON, "rd.o.baron"), (TR.START_PARASOL, "rd.o.parasol")):
            cb = LL.SwitchRow(tr(text), art_dir(self.t), left=True)
            cb.setChecked(bool(st["options"] & bit))
            cb.toggled.connect(self.rando_opts_changed)
            c.addWidget(cb)
            self.rd_opts.append((bit, cb))
        self.rd_seed = QLineEdit(str(st["seed"]) if st["seed"] else "")
        self.rd_seed.setPlaceholderText(tr("rd.seedph"))
        self.rd_seed.setMaxLength(9)
        gen, rnd, clr, fold = (QPushButton(tr(k)) for k in ("rd.gen", "rd.rand", "rd.clear", "rd.folder"))
        gen.clicked.connect(lambda: self.rando_generate())
        rnd.clicked.connect(lambda: self.rando_generate(TR.random_seed()))
        clr.clicked.connect(self.rando_clear)
        fold.clicked.connect(self.rando_open_folder)
        row, rl = hbox(QLabel(tr("rd.seed")), self.rd_seed, gen, rnd, clr, fold)
        rl.setStretch(1, 1)
        c.addWidget(row)
        self.rd_state = wrap_label("", "muted")
        c.addWidget(self.rd_state)
        sc = self.card(f, tr("rd.c.spoiler"))
        mono = QFontDatabase.systemFont(QFontDatabase.FixedFont)
        self.rd_spoiler = QPlainTextEdit()
        self.rd_spoiler.setObjectName("code")
        self.rd_spoiler.setFont(mono)
        self.rd_spoiler.setReadOnly(True)
        self.rd_spoiler.setLineWrapMode(QPlainTextEdit.NoWrap)
        self.rd_spoiler.setMinimumHeight(QFontMetricsF(mono).lineSpacing() * 18 + 22)
        self.rd_spoiler.setVisible(False)          # hidden until "Show spoiler log" (no spoilers by accident)
        self.rd_spoiler_btn = QPushButton(tr("rd.sp.show"))
        self.rd_spoiler_btn.clicked.connect(self.rando_toggle_spoiler)
        self.rd_spoiler_open = QPushButton(tr("rd.sp.open"))
        self.rd_spoiler_open.clicked.connect(self.rando_open_spoiler)
        row, _ = hbox(self.rd_spoiler_btn, self.rd_spoiler_open, None)
        sc.addWidget(row)
        sc.addWidget(self.rd_spoiler)
        self.rd_spoiler_card = sc.frame
        self.rd_spoiler_path = ""
        self.rando_show(st)

        c = self.card(f, tr("rd.c.ap"))
        c.addWidget(wrap_label(tr("rd.ap.d"), "muted"))
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        for i, (key, text, default) in enumerate((("ap_server", "rd.server", "archipelago.gg:38281"), ("ap_slot", "rd.slot", ""))):
            e = QLineEdit(self.v(key, str, default))
            e.textChanged.connect(lambda t, key=key: self.setv(key, t.strip()))
            g.addWidget(QLabel(tr(text)), i, 0)
            g.addWidget(e, i, 1)
        if not hasattr(self, "ap_pw"):
            self.ap_pw = self.s.get("ap_password", "") if self.s.get("ap_pw_keep") else ""
        pw = QLineEdit(self.ap_pw)
        pw.setEchoMode(QLineEdit.Password)
        pw.textChanged.connect(self.rando_pw_changed)
        g.addWidget(QLabel(tr("rd.pw")), 2, 0)
        g.addWidget(pw, 2, 1)
        g.setColumnStretch(1, 1)
        c.addLayout(g)
        keep = self.check("ap_pw_keep", tr("rd.pwkeep"), False)
        keep.toggled.connect(lambda on: self.rando_pw_changed(self.ap_pw))
        c.addWidget(keep)
        c.addWidget(wrap_label(tr("rd.pwnote"), "muted"))

        c = self.card(f, tr("rd.c.tracker"))                  # --check-tracker (runtime/fuzzy_tracker.c)
        c.addWidget(wrap_label(tr("rd.tracker.d"), "muted"))
        on = self.check("tracker_on", tr("rd.t.on"), False)
        c.addWidget(on)
        sub = []
        for key, text, default in (("tracker_show", "rd.t.show", True), ("tracker_events", "rd.t.events", True),
                                   ("tracker_chests", "rd.t.chests", True), ("tracker_items", "rd.t.items", True),
                                   ("tracker_hidedone", "rd.t.hidedone", False), ("tracker_window", "rd.t.window", False)):
            cb = self.check(key, tr(text), default)
            cb.setContentsMargins(24, 0, 0, 0)
            c.addWidget(cb)
            sub.append(cb)
        size = QComboBox()
        for text, val in ((tr("rd.t.big"), 1), (tr("rd.t.medium"), 2), (tr("rd.t.small"), 3)):
            size.addItem(text, val)
        size.setCurrentIndex(max(0, size.findData(self.v("tracker_size", int, 2))))
        size.currentIndexChanged.connect(lambda i: self.setv("tracker_size", size.itemData(i)))
        row, _ = hbox(QLabel(tr("rd.t.size")), size, None)
        row.setContentsMargins(24, 0, 0, 0)
        c.addWidget(row)
        sub.append(row)
        def sync(_=False):
            """Enables the controls that depend on a switch."""
            for w in sub:
                w.setEnabled(on.isChecked())
        on.toggled.connect(sync)
        sync()
        c.addWidget(wrap_label(tr("rd.tracker.keys"), "muted"))

        c = self.card(f, tr("rd.c.credits"))
        for k in ("rd.cr.fuzzy", "rd.cr.t4g1", "rd.cr.ap"):
            c.addWidget(wrap_label(tr(k)))
        f.addStretch(1)

    def rando_options(self):
        """Options of the randomizer as a number."""
        return sum(bit for bit, cb in self.rd_opts if cb.isChecked())

    def rando_opts_changed(self, _=False):
        """Saves the randomizer's options."""
        st = self.TR.read_settings(app_dir())
        self.TR.write_settings(app_dir(), self.rando_options(), st["seed"], st["seed_options"])

    def rando_generate(self, seed=None):
        """Creates a seed."""
        TR = self.TR
        if seed is None:
            t = self.rd_seed.text().strip()
            if not t:
                seed = TR.random_seed()
            elif t.isdigit() and 1 <= int(t) <= 999999999:
                seed = int(t)
            else:
                self.rd_state.setText(tr("rd.bad"))
                return
        opts = self.rando_options()
        QApplication.setOverrideCursor(Qt.WaitCursor)
        try:
            sd = TR.generate(seed, opts)
            if sd:
                TR.write_spoiler(app_dir(), sd)
        finally:
            QApplication.restoreOverrideCursor()
        if not sd:
            self.rd_state.setText(tr("rd.fail", seed))
            return
        self.rd_seed.setText(str(seed))
        TR.write_settings(app_dir(), opts, seed, opts)
        self.rando_show(TR.read_settings(app_dir()))

    def rando_clear(self):
        """Stops using a seed."""
        self.rd_seed.setText("")
        self.TR.write_settings(app_dir(), self.rando_options(), 0, 0)
        self.rando_show(self.TR.read_settings(app_dir()))

    def rando_open_folder(self):
        """Opens the folder with the seeds."""
        p = os.path.join(app_dir(), self.TR.SPOILER_FOLDER)
        if not os.path.isdir(p):
            p = app_dir()
        if os.name == "nt":
            os.startfile(p)
        else:
            subprocess.Popen(["open" if sys.platform == "darwin" else "xdg-open", p])

    def rando_show(self, st):
        """Shows the seed in use."""
        TR = self.TR
        if st["seed"]:
            names = [tr(k).split(" (")[0] for bit, k in ((1, "rd.o.open"), (2, "rd.o.baron"), (4, "rd.o.parasol"))
                     if st["seed_options"] & bit]
            self.rd_state.setText(tr("rd.set", st["seed"], ", ".join(names) or tr("rd.noopts")))
        else:
            self.rd_state.setText(tr("rd.none"))
        text = ""
        path = TR.spoiler_path(app_dir(), st["seed"], st["seed_options"]) if st["seed"] else ""
        if path and os.path.isfile(path):
            try:
                text = open(path, encoding="utf-8").read()
            except OSError:
                pass
        self.rd_spoiler.setPlainText(text)
        self.rd_spoiler_path = path if text else ""
        self.rd_spoiler_card.setVisible(bool(text))
        if not text:
            self.rd_spoiler.setVisible(False)
            self.rd_spoiler_btn.setText(tr("rd.sp.show"))

    def rando_toggle_spoiler(self):
        """Shows or hides the spoiler."""
        show = not self.rd_spoiler.isVisible()
        self.rd_spoiler.setVisible(show)
        self.rd_spoiler_btn.setText(tr("rd.sp.hide" if show else "rd.sp.show"))

    def rando_open_spoiler(self):
        """Opens the spoiler file."""
        p = self.rd_spoiler_path
        if not p or not os.path.isfile(p):
            return
        if os.name == "nt":
            os.startfile(p)
        else:
            subprocess.Popen(["open" if sys.platform == "darwin" else "xdg-open", p])

    def rando_pw_changed(self, t):
        """Notes the server's password; saves it only when asked to."""
        self.ap_pw = t
        if self.s.get("ap_pw_keep"):
            self.s["ap_password"] = t
        else:
            self.s.pop("ap_password", None)

    def rando_env(self):
        """The game's environment: the Archipelago connection (the password never goes on the command line, which
        the log page shows) and the folder the randomizer keeps its files in (the game runs from the bundle)."""
        env = dict(os.environ)
        env["TOMBI_DATA_DIR"] = app_dir()
        for k in ("TOMBA_AP_SERVER", "TOMBA_AP_SLOT", "TOMBA_AP_PASSWORD"):
            env.pop(k, None)
        if self.s.get("rando_mode") == "ap":
            if self.s.get("ap_server"):
                env["TOMBA_AP_SERVER"] = self.s["ap_server"]
            if self.s.get("ap_slot"):
                env["TOMBA_AP_SLOT"] = self.s["ap_slot"]
            pw = getattr(self, "ap_pw", "") or (self.s.get("ap_password", "") if self.s.get("ap_pw_keep") else "")
            if pw:
                env["TOMBA_AP_PASSWORD"] = pw
        return env

    def _build_cut(self, f):
        """The "Cut content" page: the --cut-content switch, the wings glide and the rebuilt towns (one button each)."""
        c = self.card(f, tr("cut.c.text"))
        row, _ = hbox(wrap_label(tr("l.cutcontent")), self.info_button(tr("l.cutcontent"), tr("i.cutcontent")), spacing=4, stretch_last=False)
        c.addWidget(row)
        c.addWidget(wrap_label(tr("cut.text.d"), "muted"))
        c.addSpacing(4)
        on = set(cut_items(self.s))                               # one switch per item (--cut-content=LIST, port/fixes.txt)
        offered = cut_offered() or list(CUT_ITEMS)
        for k in CUT_ITEMS:
            self.s.setdefault("cut_i_" + k, k in on)
            if k in offered:
                c.addWidget(self.check("cut_i_" + k, tr("l.cut." + k), k in on))
        if not has("cut") and has("cutitems"):                # (the glide and the rebuilt towns read the PAL disc's files)
            f.addStretch(1)
            return
        c = self.card(f, tr("cut.c.wings"))                   # the lost Charity Wings glide (docs/CUT_CONTENT.md), its own switch
        c.addWidget(self.check("wings_on", tr("l.wingson"), False))
        d = wrap_label(tr("cut.wings.d"), "muted")
        d.setContentsMargins(HINT_INDENT, 0, 0, 0)
        c.addWidget(d)
        c.addSpacing(6)
        for key, disc, text in (("wings_glide", "jpdemo", "l.wingsglide"), ("wings_pre9", "pre9", "l.wingspre9")):
            c.addWidget(wrap_label(tr(text), "muted"))
            c.addWidget(self.browse_row(key, lambda key=key, disc=disc: self.pick_wings(key, disc)))   # --wings-glide / --wings-pre9 (port2/runtime/wings.c)
            self.edits[key].editingFinished.connect(lambda key=key, disc=disc: self.wings_check(key, disc, extract=True))
            lb = wrap_label("", "muted")
            lb.setContentsMargins(HINT_INDENT, 0, 0, 0)
            c.addWidget(lb)
            self.wings_lbl[key] = lb
            self.wings_check(key, disc)
        c = self.card(f, tr("cut.c.towns"))                  # docs/CIVILIZATION.md "Playable towns"
        d = wrap_label(tr("cut.towns.d"), "muted")
        row, rl = hbox(d, self.info_button(tr("cut.c.towns"), tr("cut.towns.i")), spacing=4)
        rl.setStretch(0, 1)
        rl.setAlignment(rl.itemAt(1).widget(), Qt.AlignTop)
        c.addWidget(row)
        g = QGridLayout()
        g.setContentsMargins(0, 6, 0, 6)
        g.setHorizontalSpacing(14)
        g.setVerticalSpacing(10)
        g.setColumnStretch(1, 1)
        for i, a in enumerate((11, 16, 17)):
            b = QPushButton(tr("cut.play%d" % a))
            b.setMinimumWidth(260)
            b.clicked.connect(lambda _=False, a=a: self.play_town(a))
            g.addWidget(b, i, 0)
            g.addWidget(wrap_label(tr("cut.d%d" % a)), i, 1)
        c.addLayout(g)
        for key in ("civ_route", "civ_collision"):
            lk_ = {"civ_route": "mod.civroute", "civ_collision": "mod.civcoll"}[key]
            row, _ = hbox(self.check(key, tr(lk_), False), self.info_button(tr(lk_), tr(lk_ + ".i")), None, spacing=4)
            c.addWidget(row)
        f.addStretch(1)

    def play_town(self, a):
        """A town button: --civ-town a (the maps and texts are generated the first time, then the game starts)."""
        self.civ_play = a
        self.play()

    def play_normal(self):
        """Starts the normal game."""
        self.civ_play = None
        self.play()

    def _build_log(self, f):
        """Creates the state and log."""
        c = self.card(f, tr("c.status"))
        self.log_status = wrap_label(self.status_msg, sel=True)
        c.addWidget(self.log_status)
        mono = QFontDatabase.systemFont(QFontDatabase.FixedFont)
        mono.setPointSizeF(max(8.5, self.font().pointSizeF() - 0.5))
        c = self.card(f, tr("c.cmd"))
        self.cmd_text = QPlainTextEdit()
        self.cmd_text.setObjectName("code")
        self.cmd_text.setFont(mono)
        self.cmd_text.setReadOnly(True)
        self.cmd_text.setFixedHeight(QFontMetricsF(mono).lineSpacing() * 3 + 22)
        c.addWidget(self.cmd_text)
        c = self.card(f, tr("c.log"))
        self.log_text = QPlainTextEdit()
        self.log_text.setObjectName("code")
        self.log_text.setFont(mono)
        self.log_text.setReadOnly(True)
        self.log_text.setLineWrapMode(QPlainTextEdit.NoWrap)
        self.log_text.setMinimumHeight(QFontMetricsF(mono).lineSpacing() * 10 + 22)
        c.addWidget(self.log_text, 1)
        c.frame.setSizePolicy(QSizePolicy.Preferred, QSizePolicy.Expanding)
        f.setStretchFactor(c.frame, 1)
        try:            # the previous run's log, if any
            self.show_log_tail(open(self.log_path, encoding="utf-8", errors="replace").read().splitlines())
        except OSError:
            pass

    # ---- actions
    def collect(self):
        if hasattr(self, "key_vals"):
            self.s["keys"] = {b: v.strip() for b, v in self.key_vals.items()}
            self.s["keys_on"] = self.s["keys"] != M.DEFAULT_KEYS     # --keys only when a key differs
        if hasattr(self, "pad_vals"):
            self.s["pad_map"] = dict(self.pad_vals)
        save_settings(self.s)

    def _open_file(self, title, filt):
        """Asks for a file."""
        p, _ = QFileDialog.getOpenFileName(self, title, "", filt)
        return p

    def _pick_dir(self):
        """Asks for a folder."""
        return QFileDialog.getExistingDirectory(self)

    def pick_disc(self):
        """(the single disc field of older launchers is the library's Add game... now)"""
        self.add_game()

    def pick_patch(self):
        """Asks for a text patch."""
        p = self._open_file(tr("c.patch"), "Text patch (*.tombipatch.json);;JSON (*.json);;All (*)")
        if p:
            self.s["patch"] = p
            self.s["patch_on"] = True
        self._sync_patch_choice()

    def disc_hash(self):
        """sha1 of the disc image (.bin / .iso; cached in the settings by path, size and date), None without one or for a .chd
        (hashing its whole track takes minutes: MAIN0.EXE of data/ is checked instead)."""
        image = bin_of_cue(self.s.get("disc") or "")
        if not image or not os.path.isfile(image) or X.chd.is_chd(image):
            return None
        st = os.stat(image)
        key = [os.path.abspath(image), st.st_size, int(st.st_mtime)]
        c = self.s.get("disc_sha1")
        if isinstance(c, list) and len(c) == 4 and c[:3] == key:
            return c[3]
        sha = DP.disc_sha1(image)
        self.s["disc_sha1"] = key + [sha]
        save_settings(self.s)
        return sha

    def sync_patch(self):
        """Puts data/ in the state the text patch settings ask for (applied / original). False when Play must not go on."""
        d, s = data_dir(), self.s
        st = DP.status(d)
        want = s.get("patch_on") and (s.get("patch") or "").strip()
        if want and self._patch_mode() == "translation" and not want.endswith(".json"):
            want = ""        # only the compiled translation.tpatch: data/ stays original and tombi2 applies it in memory
        if want and str(s.get("lang")) != "5" and self._patch_mode() == "bundled":
            want = ""        # the bundled translation is for the Spanish game only: other languages play the original data
        if test_lang(s) or rev0_selected():
            want = ""        # a testing language / PAL Rev 0: the original data, the text patch goes to tombi-pc (--text-patch)
        elif not want and set(cut_items(s)) & {"boatman", "letter", "board"} and str(s.get("lang") or 0) == "0":
            # --cut-content in English: the English text of the cut lines (data/ holds one patch at a time; with another
            # text patch chosen that one wins and the cut lines show the disc's filler)
            want = bundled_patch("en_cut_content.tombipatch.json") or ""
        try:
            if not want:
                if st:
                    n = DP.restore(d)
                    self.say(tr("s.patchoff", n), "info")
                return True
            p = want
            if not os.path.isfile(p):
                self.error(tr("s.patchmissing", p))
                return False
            gfx_missing = False      # missing (older launcher, or skipped then) or built by another gfx_es version: rebuild
            try:
                if json.load(open(p, encoding="utf-8")).get("portGfx"):
                    import gfx_es
                    gfx_missing = not gfx_es.is_current(os.path.join(d, DP.GFX_TBTX))
            except (OSError, ValueError, ImportError):
                pass
            if st and st.get("sha1") == DP.file_sha1(p) and X.manifest_sha1(d) and not gfx_missing:
                self.say(tr("s.patchon", st.get("title") or os.path.basename(p)), "ok")
                return True
            self.say(tr("s.patching", os.path.basename(p)), "busy")
            QApplication.processEvents()
            h = self.disc_hash()
            r = DP.apply(d, p, disc_hash=h, log=lambda m: self.say(m, "bad") if "skipped" in m else None)
            chk = tr("s.patchchk.disc") if h else tr("s.patchchk.main0")
            if r["moved"]:
                chk += "; " + tr("s.patchmoved", len(r["moved"]))
            self.say(tr("s.patchok", r["title"] or os.path.basename(p), len(r["files"]), chk), "ok")
            return True
        except (DP.PatchError, OSError, ValueError) as e:
            try:
                DP.restore(d)
            except OSError:
                pass
            self.say(tr("s.patchfail", e), "bad")
            self.error(tr("s.patchfail", e))
            return False


    def pick_wings(self, key, disc):
        """A demo disc image of the wings glide: the files WINGS_DISCS[disc] are pulled out of it into .wings/<disc>/
        (an archive is unpacked first, like the game's), after checking the disc's serial."""
        p = self._open_file(tr("l." + key.replace("_", "")), "Disc image (*.bin *.cue *.iso *.img *.chd *.car *.zip *.7z);;All (*)")
        if p:
            self.set_edit(key, p)
            self.wings_check(key, disc, extract=True)

    def update_models(self):
        """The button under the Tombi! 2 disc: its files once more from the image in the field, or pick it when it is not there."""
        if os.path.isfile((self.s.get("tomba3d_disc") or "").strip()):
            self.wings_check("tomba3d_disc", "tomba2", extract=True)
        else:
            self.pick_wings("tomba3d_disc", "tomba2")

    def wings_check(self, key, disc, extract=False):
        """The line under a wings field: extracted and ready, or why not; extract=True pulls the files out of the image
        in the field first (Browse..., or a path typed in)."""
        serial, names = WINGS_DISCS[disc]
        p = (self.s.get(key) or "").strip()
        lb = self.wings_lbl.get(key)
        ready = all(os.path.isfile(os.path.join(wings_dir(disc), *n.split("/"))) for n in names)
        msg, level = "", "muted"
        new = extract and disc == "tomba2" and not ready   # the player asks for files that were not there: the models go on
        if not ready and not extract and p and os.path.isfile(p):
            extract = True          # the image is still there but a file is missing (a newer build needs more): redo it
        if extract and p and os.path.isfile(p):
            self.say(tr("s.wingsbusy", os.path.basename(p)), "busy")
            self.app_events()
            try:
                try:
                    try:
                        image = self.disc_image(p)
                    except DA.ArchiveError as e:
                        if e.code != "files":
                            raise
                        image = None            # the archive holds the disc's loose files: take them as they are
                    if image:
                        got, missing = extract_disc_files(image, names, wings_dir(disc))
                    else:
                        got, missing = extract_archive_files(p, names, wings_dir(disc))
                finally:
                    self.drop_unpacked(p)
                if (serial and got != serial) or missing:
                    shutil.rmtree(wings_dir(disc), ignore_errors=True)
                    msg = tr("s.wingsbad", os.path.basename(p), serial or "Tombi! 2", got or "?", ", ".join(missing) or "-")
                    level = "bad"
                else:
                    ready = True
                    if disc == "tomba2":
                        self.s["tomba2_serial"] = got
                        if new:
                            self.models3d.setChecked(True)
            except DA.ArchiveError as e:
                self.archive_error(p, e)
                msg, level = self.status_msg, "bad"
            except (OSError, ValueError) as e:
                msg, level = tr("s.wingsfail", os.path.basename(p), e), "bad"
        if not msg:
            if ready and p:
                msg, level = tr("s.wingsok", os.path.basename(p), serial or self.s.get("tomba2_serial") or "Tombi! 2", len(names)), "ok"
            elif p and not os.path.isfile(p):
                msg, level = tr("s.wingsnofile", p), "bad"
            elif p:
                msg, level = tr("s.wingsnotyet"), "bad"
        if level != "muted":
            self.say(msg, level)
        if lb is not None:
            lb.setText(("✓ " if level == "ok" else "✗ " if level == "bad" else "") + msg)
            lb.setObjectName({"ok": "okText", "bad": "badText"}.get(level, "muted"))
            lb.style().unpolish(lb)
            lb.style().polish(lb)

    def texture_dump_dir(self):
        """Folder of the dumped textures."""
        return os.path.join(os.path.dirname(os.path.abspath(data_dir())), "texture_dump")

    def open_texture_dump(self):
        """Opens that folder."""
        p = self.texture_dump_dir()
        try:
            if os.name == "nt":
                os.startfile(p)
            else:
                subprocess.Popen(["open" if sys.platform == "darwin" else "xdg-open", p])
        except OSError:
            pass

    def dump_all_textures(self):
        """Every texture of the game read from the disc files in data/ (tools/dump_all_textures.py, no game run) into texture_dump/."""
        if not data_ready():
            self.error(tr("s.nodata"))
            return
        import dump_all_textures as DT
        out = self.texture_dump_dir()
        self.dumpall_btn.setEnabled(False)
        self.dumpall_open.hide()

        def msg(text):
            """Shows a line about the dump."""
            self.dumpall_msg.setText(text)
            self.dumpall_msg.show()

        def progress(i, n):
            """Shows the progress of the dump."""
            pct = i * 100 // max(1, n)
            self.later(lambda: (msg(tr("s.dumpall", pct)), self.dumpall_bar.setValue(pct)))

        def work():
            """Worker thread: dumps every texture."""
            try:
                total = DT.dump_static(out, data_dir(), log=lambda *a: None, progress=progress)
                self.later(lambda: (msg(tr("s.dumpallok", total, out)), self.dumpall_open.show()))
            except Exception as e:
                self.later(msg, tr("s.dumpallfail", e))
            self.later(self.dumpall_btn.setEnabled, True)
        threading.Thread(target=work, daemon=True).start()

    def pick_texpack(self):
        """Asks for the folder of a texture pack."""
        p = self._pick_dir()
        if p:
            self.set_edit("texpack", p)

    def pick_savedir(self):
        """Asks for the folder of the saves."""
        p = self._pick_dir()
        if p:
            self.set_edit("savedir", p)

    def remake_ach_scenes(self):
        """The achievements switched on (the user, 2026-12-18: off and on again makes the pictures again): the scene
        pictures (runtime/ach_scenes.c) deleted and made now by the port, headless, behind a wait notice."""
        cmd = self.command()
        if "--achievements" not in cmd:
            return
        d = os.path.join(os.path.dirname(self.card_file()), "ach_scenes")   # (the port's: next to the card)
        shutil.rmtree(d, ignore_errors=True)
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
        try:
            p = subprocess.Popen(cmd + ["--headless", "--ach-scenes-make"], cwd=app_dir(), env=env,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL,
                                 creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        except OSError:
            return                       # (the game makes them itself at its start, in the background)
        dlg = QProgressDialog(tr("l.achmake"), None, 0, 0, self)
        dlg.setWindowTitle(tr("l.achievements"))
        dlg.setWindowModality(Qt.WindowModal)
        dlg.setMinimumDuration(0)
        dlg.setMinimumWidth(360)
        dlg.setCancelButton(None)
        dlg.show()
        t = QTimer(dlg)

        def tick():
            """Closes the dialog when the program ends."""
            if p.poll() is not None:
                t.stop()
                dlg.close()
        t.timeout.connect(tick)
        t.start(200)

    def card_file(self):
        """the card the port uses (port2/shims/card.c: --save-dir, else next to the disc image / the data/ folder)"""
        self.collect()
        d = version_save_dir(self.s.get("savedir") or "") or (
            os.path.dirname(data_dir()) if data_ready()
            else os.path.dirname(bin_of_cue(self.s["disc"])) if self.s.get("disc") else app_dir())
        return os.path.join(d, "tombi_mc0.mcd")

    def _save_busy(self):
        """Warns when the game is running; the saves cannot be touched then."""
        if self.proc and self.proc.poll() is None:
            self.warning(tr("s.saverun"))
            return True
        return False

    def import_save(self):
        """Imports a save from a file."""
        import save_import as SI
        if self._save_busy():
            return
        p = self._open_file(tr("b.saveimp"), "PS1 saves (*.mcd *.mcr *.mc *.srm *.ddf *.ps *.bin *.gme *.vgs *.mem *.mcs *.ps1 *.mcb *.psv);;All (*)")
        if not p:
            return
        dest = self.card_file()
        if not self.ask(tr("s.saveask", dest)):
            return
        try:
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            try:
                lines, warn = SI.import_file(p, dest, es=i18n.current() == "es")
            except SI.Conflict as c:
                choice = self.ask_save_conflict(c)
                if choice is None:
                    return
                if choice == "slot":
                    lines, warn = SI.import_file(p, dest, new_slot=True, es=i18n.current() == "es")
                else:
                    lines, warn = SI.import_file(p, dest, overwrite=True, es=i18n.current() == "es")
        except (SI.ImportError_, OSError) as e:
            self.error(tr("s.saveerr", e))
            return
        (self.warning if warn else self.info)("\n".join(lines + warn))
        self.say(tr("s.saveimpok"), "ok")

    def ask_save_conflict(self, c):
        """the card already holds a save with that name: Replace (the card is copied into backup/ first) / Save to
        another slot of the card (only when it has room and a free slot number: c.new_slot, named in the question) /
        Cancel -> "replace", "slot" or None"""
        box = QMessageBox(self)
        box.setWindowTitle(tr("t.savedup"))
        box.setIcon(QMessageBox.Question)
        box.setText(c.question(i18n.current() == "es"))
        rep = box.addButton(tr("b.savereplace"), QMessageBox.AcceptRole)
        oth = box.addButton(tr("b.saveslot"), QMessageBox.ActionRole) if c.new_slot else None
        can = box.addButton(tr("b.savecancel"), QMessageBox.RejectRole)
        box.setDefaultButton(can)
        box.setEscapeButton(can)
        box.exec()
        b = box.clickedButton()
        return "replace" if b is rep else "slot" if oth is not None and b is oth else None

    def export_save(self):
        """Saves a copy of the memory card."""
        import save_import as SI
        if self._save_busy():
            return
        src = self.card_file()
        try:
            card = open(src, "rb").read() if os.path.exists(src) else bytes(SI.blank_card())
            saves = SI.list_saves(card)
            if saves and self.ask(tr("s.saveexpq")):
                blk = saves[0][0]
                if len(saves) > 1:
                    txt = "\n".join("%d: %s  %s" % s for s in saves)
                    blk, ok = QInputDialog.getInt(self, tr("title"), txt, blk, 1, 15)
                    if not ok:
                        return
                out, _ = QFileDialog.getSaveFileName(self, tr("b.saveexp"), "tombi.mcs", "MCS (*.mcs)")
                if out:
                    open(out, "wb").write(SI.export_save(card, blk))
            else:
                out, _ = QFileDialog.getSaveFileName(self, tr("b.saveexp"), "tombi.mcd", "Memory card (*.mcd *.mcr);;All (*)")
                if out:
                    SI.export_card(src, out)
            if out:
                self.say(tr("s.saveexpok", out), "ok")
        except (SI.ImportError_, OSError) as e:
            self.error(tr("s.saveerr", e))

    def editor_open(self):
        """Tells whether the save editor is open."""
        try:
            return self.editor is not None and self.editor.isVisible()
        except RuntimeError:            # the Qt object is gone
            self.editor = None
            return False

    def edit_save(self):
        """Edit save...: the save editor (tools/tombi_save_editor.py, docs/SAVE_EDITOR.md) in its own window of this
        process, on the port's card (card_file).  Not while the game runs (nor saves while it runs); saving overwrites
        the card and keeps a timestamped .bak next to it."""
        if self.editor_open():
            self.editor.raise_()
            self.editor.activateWindow()
            return
        if self._save_busy():
            return
        card = self.card_file()
        if not os.path.isfile(card):
            self.info(tr("s.editnocard", card))
            return
        try:
            import tombi_save_editor as SE
        except ImportError as e:        # running from source without QtSvg
            self.error(tr("s.editnoqt", e))
            return

        def guard():
            """Reason why the editor cannot save now, or None."""
            return tr("s.editrun") if self.proc and self.proc.poll() is None else None

        def closed():
            """Runs when the editor is closed."""
            self.editor = None
        try:
            # the active text patch: the editor shows its item names (Spanish improved translation: Mangual...)
            tp = (self.s.get("patch") or "") if self.s.get("patch_on") else ""
            self.editor = SE.host_in_qt(self, card, lang=i18n.current(), write_guard=guard, on_closed=closed,
                                        text_patch=tp)
        except Exception as e:
            self.editor = None
            self.error(tr("s.saveerr", e))

    def check_disc(self, wait=False):
        """The selected game's disc image: what it is (game_library.identify_image: SYSTEM.CNF boot file + sha1), then
        the one-time extraction into its data folder when that is not complete. A thread (wait=True: here, the tests)."""
        self.collect()
        e = self.cur_entry()
        picked = (e or {}).get("image") or self.s.get("disc") or ""
        image = bin_of_cue(picked)
        if not image or self.extracting:
            return
        archive = DA.is_archive(picked)
        if archive and GL.data_complete(data_dir()) and GL.data_complete(data_dir()) == (e or {}).get("sha1"):
            return                               # extracted already: the archive is not unpacked again
        self.say(tr("s.checking"), "busy")

        def work():
            """Worker thread: extracts the game."""
            img = image
            try:
                if archive:
                    img = self.disc_image(picked)
                info = GL.identify_image(img)
                if info["game_sha1"] == MAIN0_SHA1:     # tombi2 --disc (PAL Rev 1) checks MAIN0.EXE next to the launcher
                    extract_main0(img, os.path.join(app_dir(), "MAIN0.EXE"))
            except DA.ArchiveError as ex:
                self.drop_unpacked(picked)
                self.later(self.archive_error, picked, ex)
                return
            except (OSError, ValueError, struct.error) as ex:
                self.drop_unpacked(picked)
                self.later(self.say, str(ex), "bad")
                return
            self.later(self._checked, e, img, info, picked if archive else None)
        if wait:
            work()
            QApplication.processEvents()
        else:
            threading.Thread(target=work, daemon=True).start()

    def _checked(self, e, image, info, archive=None):
        """check_disc's answer, on the GUI thread: the message, the entry updated, the extraction started (archive: the
        .zip / .7z the image was unpacked from; that copy is deleted when the extraction ends or is not needed)."""
        sha, v = info["game_sha1"], info["version"]
        name = ("%s %s" % (info["serial"] or "?", info["name"])).strip()
        if sha == MAIN0_SHA1:
            msg, lvl = tr("s.ok", name), "ok"
        elif v and v["supported"]:
            msg, lvl = tr("s.ok2", name, info["boot"]), "ok"
        elif v:
            msg, lvl = tr("l.unsupported", name), "bad"
        else:
            msg, lvl = tr("s.notgame", os.path.basename(archive or image), info["serial"] or "?", info["name"] or tr("lib.unknown")), "bad"
        if e is not None and e in self.entries() and v:
            before = (e.get("serial"), e.get("sha1"), e.get("data"))
            self._identified(e, info)
            if (e.get("serial"), e.get("sha1"), e.get("data")) != before and e in self.entries():
                self.rebuild(check=False)
        self.say(msg, lvl)
        if not (v and v["supported"]) or self.extracting:
            if archive:
                self.drop_unpacked(archive)
            return
        ddir = data_dir()
        if GL.data_complete(ddir) == sha:
            if archive:
                self.drop_unpacked(archive)
            return
        # the one-time extraction into the data folder (again when it was made from another disc)
        self.extracting = True
        self._extracting(0)

        def work():
            """Worker thread: puts the original files back and applies the translation."""
            try:
                DP.restore(ddir)       # a text patch in an old data/: originals back before (re)extracting
            except OSError:
                pass
            last = [-1]

            def progress(done, total, path):
                """Shows the progress of the extraction."""
                pct = done * 100 // max(1, total)
                if pct != last[0]:
                    last[0] = pct
                    self.later(self.say, tr("s.extracting", ddir, pct, path), "busy")
                    self.later(self._extracting, pct)
            try:
                man = X.extract(image, ddir, progress)
                self.later(self.say, tr("s.dataok", ddir, len(man["files"])), "ok", tr("lib.ready"))
            except (OSError, ValueError, struct.error) as ex:
                self.later(self.say, tr("s.extractfail", ex), "bad")
            finally:
                if archive:
                    self.drop_unpacked(archive)
            self.later(self._extracting, None)
        threading.Thread(target=work, daemon=True).start()

    def _extracting(self, pct):
        """pct 0..100 while data/ is being extracted (Play disabled, bar and message shown); None when it ends (the
        cards are drawn again: the game is ready)."""
        self.ext_pct = pct
        try:
            if pct is None:
                self.extracting = False
                self.ext_box.hide()
                self.play_btn.setText(tr("b.play"))
                self.play_btn.setEnabled(True)
                msg, lvl, short = self.status_msg, self._level, getattr(self, "_short", None)
                self._art_tried.clear()
                self.rebuild(check=False)
                self.say(msg, lvl, short)
                return
            self.ext_box.show()
            self.play_btn.setEnabled(False)
            self.play_btn.setText(tr("b.extracting", pct))
            self.ext_bar.setValue(pct)
        except RuntimeError:
            pass

    def command(self):
        """Command line that starts the port."""
        self.collect()
        self.cmd_s = dict(self.s, civ_play=self.civ_play)     # civ_play: transient, never saved
        cmd, self.gfx_note = build_command(self.s, self.civ_play)
        return cmd

    def _show_cmd(self, cmd):
        """Shows the command line."""
        self.cmd_text.setPlainText(subprocess.list2cmdline(cmd))

    def play(self):
        """Starts the game."""
        if self.editor_open():          # the game would read (and write) the card the editor holds
            self.warning(tr("s.editopen"))
            self.editor.raise_()
            self.editor.activateWindow()
            return
        e = self.cur_entry()
        v = GL.version_of(current_sha1())
        if e is not None and e.get("sha1") and not (v and v["supported"]):
            self.error(tr("l.unsupported", self.game_name(e)))
            return
        if self.extracting:
            self.warning(tr("s.busyextract"))
            return
        self._pad_listen_end()          # Windows gives a DirectInput pad to one program at a time
        cmd = self.command()
        self._show_cmd(cmd)
        if not os.path.isfile(cmd[0]):
            self.error(tr("s.nobin", cmd[0]))
            return
        pal = current_sha1() == MAIN0_SHA1
        if cmd[1] == "--disc" and (not pal or not os.path.isfile(cmd[2]) or not os.path.isfile(os.path.join(app_dir(), "MAIN0.EXE"))
                                   or X.chd.is_chd(cmd[2])):     # tombi2 reads .bin/.iso only: a .chd always goes through data/
            # (the other versions always run from their data folder)
            if os.path.isfile(cmd[2]):
                self.check_disc()      # extracts data/ as well; Play again when it says the data is ready
            self.error(tr("s.nodata"))
            return
        if self.proc and self.proc.poll() is None:
            return
        if cmd[1] == "--data" and has("patch"):
            if not self.sync_patch():
                return
            cmd = self.command()     # sync_patch may just have (re)built the redraws: --patch-tex must see them
            self._show_cmd(cmd)
        elif self.s.get("patch_on") and has("patch"):
            self.say(tr("s.patchnodata"), "busy")
        if has("cut") and M.civ_wanted(self.cmd_s):
            if cmd[1] != "--data":
                self.error(tr("s.civnodata"))
                return
            if not civ_ready():
                self.generate_civ()       # Play goes on by itself once the towns are built
                return
        self.log_path = os.path.join(app_dir(), "tombi-port.log")
        log = open(self.log_path, "w", encoding="utf-8", errors="replace")
        log.write("[launcher] build %s\n" % BUILD_ID)
        log.write("[launcher] game: %s %s (%s)\n" % ((e or {}).get("serial") or "?", (v or {}).get("region", "PAL"), data_dir()))
        log.write("[launcher] graphics pack (--patch-tex): %s\n" % getattr(self, "gfx_note", "?"))
        log.write("[launcher] command: %s\n" % " ".join(cmd))      # the exe then prints its own id: [port2] build <sha> <date>
        log.flush()
        flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
        self.civ_play = None
        self.proc = subprocess.Popen(cmd, cwd=app_dir(), stdout=log, stderr=subprocess.STDOUT, creationflags=flags,
                                     env=self.rando_env())
        self.say(tr("s.running"), "ok")
        self.play_btn.setEnabled(False)
        self._starting(True)
        self.stop_btn.show()
        self.poll_timer.start(250)

    def poll(self):
        """Reads the port's log and notices when it ends."""
        if not self.proc:
            return
        try:
            lines = open(self.log_path, encoding="utf-8", errors="replace").read().splitlines()
            self.show_log_tail(lines)
            if self.starting and any(l.startswith("[port2] window ") for l in lines):
                self._starting(False)
        except OSError:
            pass
        rc = self.proc.poll()
        if rc is None:
            self.poll_timer.start(250 if self.starting else 1000)
            return
        self._starting(False)
        if getattr(self, "direct", False):    # --steam direct start: the launcher ends with the game
            self.proc = None
            self.collect()
            save_settings(self.s)
            QApplication.instance().quit()
            return
        self.say(tr("s.ended", rc, self.log_path), "info")
        try:                           # the game quit (its QUIT entry, or the window closed): this window comes back
            if self.isMinimized():
                self.showNormal()
            self.raise_()
            self.activateWindow()
        except Exception:
            pass
        self.play_btn.setEnabled(True)
        self.stop_btn.hide()
        self.proc = None

    def generate_civ(self):
        """First use of --civ-town / --civ-route: the maps and texts, built in a thread (about a minute), the output on
        the Log page; Play continues when they are ready."""
        self.play_btn.setEnabled(False)
        self.show_page("log")
        self.log_text.clear()
        self.say(tr("s.civgen", civ_dir()), "busy")

        def log(line):
            """Adds a line to the log."""
            self.later(self.log_text.appendPlainText, line)

        def done(err):
            """Runs when the village's files are made."""
            self.play_btn.setEnabled(True)
            if err:
                self.say(tr("s.civgenfail", err), "bad")
                return
            self.say(tr("s.civgenok", civ_dir()), "ok")
            self.play()

        def work():
            """Worker thread: makes the village's files."""
            err = None
            try:
                civ_generate(log)
            except BaseException as e:          # SystemExit from the scripts too
                import traceback
                for l in traceback.format_exc().splitlines():
                    log(l)
                err = str(e) or type(e).__name__
            self.later(done, err)
        threading.Thread(target=work, daemon=True).start()

    def _starting(self, on):
        """The "Starting the game..." notice in the bottom bar (an indeterminate bar) above the summary."""
        self.starting = on
        try:
            self.start_bar.setRange(0, 0 if on else 1)
            self.start_box.setVisible(on)
        except RuntimeError:
            pass

    def show_log_tail(self, lines):
        """The last 8 lines, preceded by the warning / FATAL / access-violation lines from earlier in the log (a
        missing disc, a bad layout) so a problem reported at startup stays visible under the final block."""
        tail = lines[-8:]
        warn = [l for l in lines[:-8] if "warning" in l or "FATAL" in l or "access violation" in l][:6]
        self.log_text.setPlainText("\n".join(warn + (["..."] if warn else []) + tail))

    def copy_log(self):
        """Whole log file to the clipboard (what to paste in a bug report)."""
        try:
            text = open(self.log_path, encoding="utf-8", errors="replace").read() if self.log_path else self.log_text.toPlainText()
        except OSError:
            text = self.log_text.toPlainText()
        QApplication.clipboard().setText(text)
        self.say(tr("s.copied", len(text.splitlines())), "info")

    def stop(self):
        """Stops the game."""
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()

    def closeEvent(self, e):
        """Closes the editor before the launcher."""
        if self.editor_open():
            self.editor.close()         # asks about unsaved edits; No keeps both windows open
            if self.editor_open():
                e.ignore()
                return
        self.collect()
        self.stop()
        e.accept()


def make_app(argv=None):
    """Creates the Qt application."""
    QApplication.setHighDpiScaleFactorRoundingPolicy(Qt.HighDpiScaleFactorRoundingPolicy.PassThrough)
    app = QApplication.instance() or QApplication(argv if argv is not None else sys.argv)
    app.setStyle(QStyleFactory.create("Fusion"))
    f = QFont(app.font())
    text = LL.load_fonts()["text"]
    if text:                        # Nunito (shipped); a script it lacks (Armenian) comes from the system's fonts
        f.setFamily(text)
    elif os.name == "nt":
        fams = set(QFontDatabase.families())
        for fam in ("Segoe UI Variable Text", "Segoe UI"):
            if fam in fams:
                f.setFamily(fam)
                break
    f.setPointSizeF(10)
    app.setFont(f)
    app.setApplicationName("Tombi! launcher")
    return app


def main():
    """Opens the launcher."""
    app = make_app()
    w = App()
    a = sys.argv[1:]
    direct = "--steam" in a and w.steam_direct_wanted()
    if not direct:
        w.show()
    adds = []
    for i, x in enumerate(a):     # --add-game IMAGE (repeatable), --steam-lang LANG; other arguments (Steam's) are ignored
        if x == "--add-game" and i + 1 < len(a):
            adds.append(a[i + 1])
        elif x == "--steam-lang" and i + 1 < len(a):
            w.steam_lang = a[i + 1]
    if adds or getattr(w, "steam_lang", None):
        w.queue_images(adds)
    if direct:
        w.after(0, w.steam_direct)
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
