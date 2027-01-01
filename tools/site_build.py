#!/usr/bin/env python3
"""Builds the players' website (English + Spanish) into build/site/.

  python3 tools/site_shots.py          # the pictures, from your own disc (build/site/media/, never in master)
  python3 tools/site_build.py          # the pages (site/site.css + site/site.js + the text below)
  python3 tools/site_build.py --check  # also checks every local link and picture of the built pages

The result is a static site: English at the root, Spanish under es/. It is published on the gh-pages branch
(docs/AGENT_GUIDE.md "Website"). The download buttons point at the latest release's page; site.js gives them the
latest release's own files when the page is opened. Texts: `T(english, spanish)`; every option names the launcher's own
labels (tools/port_launcher.py, the Android app's strings.xml): keep them in step.
"""
import argparse, html, os, re, shutil, sys

import site_models

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = "https://github.com/afsenovilla/Tombi-Decomp"
LANG = "en"


def T(en, es):
    """Text in the language of the page."""
    return es if LANG == "es" else en


def shot(name, caption, both=False, cls=""):
    """A picture of build/site/media; both=True: it has a Spanish version (NAME-es.webp)."""
    f = name + ("-es" if both and LANG == "es" else "") + ".webp"
    return (f'<figure class="shot {cls}"><img src="{PRE}media/{f}" alt="{html.escape(caption)}" loading="lazy">'
            f'<figcaption>{caption}</figcaption></figure>')


def patcher_tabs():
    """The Steam patcher's picture with its tabs as buttons (site.js swaps the picture; without it, the Game tab)."""
    sfx = "-es" if LANG == "es" else ""
    tabs = [("", T("Game", "Juego")), ("-videos", T("Movies", "Vídeos")), ("-picture", T("Picture", "Imagen")), ("-shaders", "Shaders")]
    cap = T("The patcher (in your Windows language)", "El parcheador (en el idioma de tu Windows)")
    btn = "".join(f'<button type="button" data-src="{PRE}media/steam-patcher{k}{sfx}.webp"{" class=on" if not k else ""}>{n}</button>'
                  for k, n in tabs)
    return (f'<figure class="shot shottabs"><div class="achtabs" style="justify-content:center;margin-top:0">{btn}</div>'
            f'<img src="{PRE}media/steam-patcher{sfx}.webp" alt="{html.escape(cap)}" loading="lazy"><figcaption>{cap}</figcaption></figure>')


def models3d():
    """The 3D models that turn under the finger (site.js, .m3d), from the sheets of tools/site_models.py"""
    colours = [("green", "#36961c", T("Green trousers", "Pantalón verde")), ("purple", "#b39ae8", T("Purple trousers", "Pantalón morado")),
               ("grey", "#a9a9ad", T("Grey trousers", "Pantalón gris")), ("red", "#d9390f", T("Red trousers", "Pantalón rojo"))]
    who = [("tomba", "-run", T("Tomba", "Tombi"), ' data-pants="1" data-fps="24"'), ("pig", "-walk", T("Pig", "Cerdo"), ' data-fps="16"'),
           ("wings", "-fly", T("Flying pig", "Cerdo volador"),
            f' data-fps="32" data-still-fps="9" data-still-swing="1" data-still-turns="{site_models.HOVER["turns"]}" data-still-steps="{site_models.HOVER["steps"]}" data-still-files="{site_models.HOVER["files"]}"'), ("kokka", "-fly", "Kokka", ' data-fps="20"')]
    on = lambda first: ' class="on" aria-pressed="true"' if first else ' aria-pressed="false"'
    first = lambda name: next(s[5] for n, s in site_models.SHEETS.items() if n in (name, name + "-green"))      # degrees the first picture is turned
    return (f'<div class="m3d" data-base="{PRE}media/m3d/" data-cols="{site_models.COLS}" data-still-turns="{site_models.STILL["turns"]}" '
            f'data-move-turns="{site_models.MOVE["turns"]}" data-move-steps="{site_models.MOVE["steps"]}" data-move-files="{site_models.MOVE["files"]}" '
            f'data-cell="{site_models.CELL}" data-pivot-x="{site_models.PIVOT[0]}" data-pivot-y="{site_models.PIVOT[1]}" data-turn="{len(site_models.TURN)}">'
            '<div class="m3d-row">' + "".join(f'<button type="button" data-model="{m}" data-move="{mv}" data-first="{first(m)}" data-first-move="{first(m + mv)}"{p}{on(m == "tomba")}>{n}</button>' for m, mv, n, p in who) + '</div>'
            f'<div class="m3d-stage"><figure class="m3d-old"><canvas width="400" height="400"></canvas><figcaption>{T("Original drawing", "Dibujo original")}</figcaption></figure>'
            f'<figure class="m3d-new"><canvas width="400" height="400" tabindex="0" role="slider" aria-valuemin="0" aria-valuemax="360" aria-valuenow="0" aria-label="{T("3D model: turn it with the arrow keys", "Modelo 3D: gíralo con las flechas")}"></canvas><figcaption>{T("3D model", "Modelo 3D")}</figcaption></figure></div>'
            f'<p class="m3d-hint">{T("Drag to turn it", "Arrastra para girarlo")}</p>'
            f'<div class="m3d-row"><button type="button" data-moves="0"{on(True)}>{T("Still", "Quieto")}</button><button type="button" data-moves="1"{on(False)}>{T("Moving", "En movimiento")}</button>'
            f'<button type="button" class="m3d-beside on" aria-pressed="true">{T("Beside the original", "Junto al original")}</button></div>'
            f'<div class="m3d-row m3d-pants">{T("Trousers", "Pantalón")}' + "".join(f'<button type="button" data-colour="{c}" style="--c:{h}" title="{n}" aria-label="{n}"{on(c == "green")}></button>' for c, h, n in colours) + '</div></div>')


def cards(items, cls=""):
    """List of features."""
    out = [f'<ul class="cards {cls}">']
    for name, text, where in items:
        out.append(f"<li><b>{name}</b><span>{text}</span>" + (f"<i>{where}</i>" if where else "") + "</li>")
    return "".join(out) + "</ul>"


def steps(items, cls=""):
    """Numbered list."""
    return f'<ol class="steps {cls}">' + "".join(f"<li><b>{a}</b>{b}</li>" for a, b in items) + "</ol>"


def faq(items):
    """List of questions and answers."""
    return '<div class="faq">' + "".join(f'<details><summary>{q}</summary><div class="a">{a}</div></details>'
                                         for q, a in items) + "</div>"


def dl(asset):
    # without JavaScript (or when the GitHub API refuses) the button opens the latest release's page; site.js puts
    # the exact file of the latest release there, so a new release needs no rebuild of the site
    return f"{REPO}/releases/latest"


def buttons():
    """Download buttons."""
    b = [("-windows-x64.exe", "Windows", T(".exe · 64-bit", ".exe · 64 bits")),
         ("-linux-x64.tar.gz", "Linux", ".tar.gz · x64"),
         ("-android.apk", "Android", T(".apk · Android 6.0 or newer", ".apk · Android 6.0 o posterior")),
         ("-3ds.zip", "Nintendo 3DS", T(".zip · the .cia and the .3dsx", ".zip · el .cia y el .3dsx")),
         ("-switch-experimental.zip", "Nintendo Switch", T(".zip · experimental", ".zip · experimental"))]
    return '<div class="btns">' + "".join(
        f'<a class="btn" data-asset="{a}" href="{dl(a)}">{n}<small>{s}</small></a>' for a, n, s in b) + "</div>"


# ------------------------------------------------------------------------------------------------------- pages
def page_home():
    feats = [
        (T("Steam's Tomba! Special Edition", "El Tomba! Special Edition de Steam"),
         T("Own it on Steam? A patcher makes it play in the port, started from Steam, with the Steam achievements.",
           "¿Lo tienes en Steam? Un parcheador hace que se juegue en el port, arrancando desde Steam y con sus logros."),
         T("<a href='steam.html'>How it works</a>", "<a href='steam.html'>Cómo funciona</a>")),
        (T("Widescreen", "Panorámico"),
         T("16:9, 21:9 and 32:9: the rooms were widened and checked one by one, with more scenery at the sides. <a href='improvements.html#zoomout'>Zoom out</a> shows even more (L2 in the game).",
           "16:9, 21:9 y 32:9: las salas se han ensanchado y revisado una a una, con más escenario a los lados. <a href='improvements.html#zoomout'>Alejar cámara</a> enseña aún más (L2 en la partida)."),
         T("Graphics & performance → Picture", "Gráficos y rendimiento → Imagen")),
        (T("Smooth and sharp", "Fluido y nítido"),
         T("Up to 144 frames per second and 8x internal resolution with OpenGL, at the 50 Hz PAL or the 60 Hz speed.",
           "Hasta 144 imágenes por segundo y resolución interna 8x con OpenGL, a la velocidad PAL de 50 Hz o a 60 Hz."),
         T("Graphics & performance → Speed and frame rate", "Gráficos y rendimiento → Velocidad e imágenes por segundo")),
        (T("Nine languages", "Nueve idiomas"),
         T("English, French, German, Italian, Dutch, Spanish, Portuguese, Swedish and Danish, from either PAL disc. Polish, Armenian and Russian in testing.",
           "Inglés, francés, alemán, italiano, neerlandés, español, portugués, sueco y danés, desde cualquiera de los dos discos PAL. Polaco, armenio y ruso, en pruebas."),
         T("Play → Game language", "Jugar → Idioma del juego")),
        (T("Improved Spanish", "Español mejorado"),
         T("A revised Spanish translation, checked against the Japanese script, with accents and ñ.",
           "Una traducción al español revisada, contrastada con el guion japonés, con tildes y ñ."),
         T("Play → Text patch → Improved translation",
           "Jugar → Parche de texto → Traducción mejorada · <a href='translation.html'>antes y después</a>")),
        (T("Second screen", "Segunda pantalla"),
         T("On dual-screen Android handhelds and the Nintendo 3DS: a touch panel with status, events and items.",
           "En consolas Android de dos pantallas y en Nintendo 3DS: un panel táctil con estado, eventos y objetos."),
         T("Android: Picture → Second screen", "Android: Imagen → Segunda pantalla")),
        (T("Your saves", "Tus partidas"),
         T("Import memory cards from emulators; one save file moves between PC, Android and 3DS.",
           "Importa tarjetas de memoria de emuladores; un mismo archivo de partida pasa entre PC, Android y 3DS."),
         T("Play → Saves → Import save…", "Jugar → Partidas → Importar partida…")),
        (T("Cut content", "Contenido recortado"),
         T("Optional: lines, signs, event titles and three towns that the finished game left out.",
           "Opcional: frases, carteles, títulos de eventos y tres pueblos que el juego final dejó fuera."),
         T("Cut content", "Contenido recortado")),
        (T("Your own buttons", "Tus propios botones"),
         T("The game's button prompts as PlayStation, Xbox or Nintendo icons, or in colours you choose.",
           "Los iconos de botones del juego como PlayStation, Xbox o Nintendo, o con los colores que tú elijas."),
         T("Controls → Button icons · <a href='controls.html#buttons'>see them</a>", "Controles → Iconos de botones · <a href='controls.html#buttons'>míralos</a>")),
        (T("Achievements", "Logros"),
         T("Steam's 31, also without Steam (PC and Android), eleven against the clock and thirteen new ones to discover, with a trophy case in the Select menu.",
           "Los 31 de Steam, también sin Steam (PC y Android), once contra el reloj y trece nuevos por descubrir, con una vitrina en el menú de Select."),
         T("Play → Achievements · <a href='achievements.html'>see them all</a>", "Jugar → Logros · <a href='achievements.html'>míralos todos</a>")),
        (T("CRT looks and shaders", "Aspecto CRT y shaders"),
         T("Scanlines, aperture grille or a curved TV, anti-aliasing, texture smoothing, and any RetroArch shader with its settings.",
           "Líneas de barrido, rejilla de apertura o una tele curva, suavizado de bordes, texturas suavizadas y cualquier shader de RetroArch con sus ajustes."),
         T("Filters (OpenGL)", "Filtros (OpenGL)")),
        (T("Randomizer", "Randomizer"),
         T("Solo seeds or online multiworlds with Archipelago, and a check tracker, by Fuzzyness. PC, with the American disc.",
           "Semillas en solitario o partidas en línea con Archipelago, y un rastreador de objetivos, de Fuzzyness. En PC, con el disco americano."),
         T("Randomizer · <a href='features.html#randomizer'>what it does</a>", "Randomizer · <a href='features.html#randomizer'>qué hace</a>")),
    ]
    return f"""
<div class="hero"><div><h1><img class="logo" src="{PRE}{T("logo_us.png", "logo.png")}" width="{T(512, 600)}" height="{T(199, 244)}" alt="{T("Tomba!", "Tombi!")}"></h1>
<p class="tag">{T("Tomba! rebuilt as a real program for Windows, Linux, Android and Nintendo 3DS.",
                  "Tombi! reconstruido como un programa de verdad para Windows, Linux, Android y Nintendo 3DS.")}</p>
<p class="sub">{T("Widescreen, high frame rates, nine languages, achievements, CRT filters, a second-screen panel and your own saves. Free; you bring your own disc.",
                  "Panorámico, más imágenes por segundo, nueve idiomas, logros, filtros CRT, panel de segunda pantalla y tus propias partidas. Gratis; el disco lo pones tú.")}</p>
{buttons()}
<p class="rel">{T("Release", "Versión")} <span data-version>{VERSION}</span> · <a href="{REPO}">GitHub</a> ·
<a href="{REPO}/releases">{T("All releases", "Todas las versiones")}</a> ·
<a href="{PRE}{T('', 'es/')}getting-started.html">{T("How to install", "Cómo instalarlo")}</a></p></div>
{shot("hero", T("The Village of All Beginnings at 16:9", "La Ciudad de todo principio a 16:9"))}</div>

<section><h2>{T("What you get", "Qué incluye")}</h2>
<p class="lead">{T("Every option says where to find it in the launcher.", "Cada opción indica dónde está en el launcher.")}
<a href="features.html">{T("All the features", "Todas las funciones")}</a></p>{cards(feats)}</section>

<section><h2>{T("Same room, wider view", "La misma sala, más ancha")}</h2>
<p class="lead">{T("The original 4:3 picture and the port at 16:9, on the same frame.",
                   "La imagen original 4:3 y el port a 16:9, en el mismo instante.")}</p>
<div class="cmp">{shot("wide-43", T("Original 4:3", "Original 4:3"))}{shot("wide-169", T("Widescreen 16:9", "Panorámico 16:9"))}</div>
<p><a href="improvements.html">{T("More before-and-after comparisons", "Más comparativas de antes y después")}</a></p></section>

<section><h2>{T("Tomba in 3D", "Tombi en 3D")}</h2>
<p class="lead">{T("Tomba, the pigs and the Kokka birds can be drawn with Tomba! 2's 3D models, read from your own disc of the second game. An option on trial, off by default.",
                   "Tombi, los cerdos y los pájaros Kokka se pueden ver con los modelos 3D de Tombi! 2, leídos de tu propio disco del segundo juego. Una opción en pruebas, desactivada por defecto.")}</p>
<div class="cmp even">{shot("m3d-off", T("The original sprites", "Los sprites originales"))}{shot("m3d-on", T("The same moment in 3D", "El mismo instante en 3D"))}</div>
<p><a href="features.html#models3d">{T("Turn the models around with your finger", "Gira los modelos con el dedo")}</a></p></section>

<section><h2>{T("Up and running in four steps", "Listo en cuatro pasos")}</h2>
<p class="lead">{T("You need your own Tomba! disc image.", "Necesitas tu propia imagen de disco de Tombi!")}
<a href="getting-started.html">{T("The full guide", "La guía completa")}</a></p>
{steps([(T("Download", "Descarga"), T("Pick the file for your system above.", "Elige arriba el archivo de tu sistema.")),
        (T("Open the launcher", "Abre el launcher"), T("One file, no installer.", "Un solo archivo, sin instalador.")),
        (T("Add your disc", "Añade tu disco"), T("It is recognised and extracted once.", "Se reconoce y se extrae una sola vez.")),
        (T("Play", "Juega"), T("Choose language and picture, press Play.", "Elige idioma e imagen y pulsa Jugar."))])}</section>

<section><div class="two"><div><h2>{T("Two screens", "Dos pantallas")}</h2>
<p class="lead">{T("On dual-screen Android handhelds and on the Nintendo 3DS the second screen is a touch panel drawn with the game's own graphics: vitality, the event list with where each one is, and your items. The game's own HUD can move down there too, leaving the top screen with nothing over it.",
                   "En las consolas Android de dos pantallas y en Nintendo 3DS la segunda pantalla es un panel táctil dibujado con los gráficos del propio juego: vitalidad, la lista de eventos con el lugar de cada uno y tus objetos. El HUD del juego también puede bajar ahí, y la pantalla superior se queda sin nada encima.")}</p>
<p><a href="second-screen.html">{T("More about the second screen", "Más sobre la segunda pantalla")}</a></p></div>
{shot("panel-status", T("The panel's status tab", "La pestaña de estado del panel"), both=True)}</div></section>

<section><h2>{T("Around the world of Tomba!", "Por el mundo de Tombi!")}</h2>
<p class="lead">{T("Straight from the port at 16:9.", "Directamente del port a 16:9.")}</p>
<div class="gallery">
{shot("room-blossom", T("Dwarf Village in blossom", "Aldea de los Enanos en flor"))}
{shot("room-baccus", T("Baccus Village", "Ciudad Baco"))}
{shot("room-pier", T("Baccus Pier", "Embarcadero Baco"))}
{shot("room-mansion", T("Haunted Mansion, south side", "Mansión encantada, lado sur"), both=True)}
{shot("room-mushroom", T("Mushroom Forest", "Bosque de Setas"))}
{shot("room-castle", T("Iron Castle", "Castillo de Hierro"))}
</div></section>

<section><h2>{T("Built on a full decompilation", "Sobre una decompilación completa")}</h2>
<p class="lead">{T("The port is not an emulator: it is the game's own code, rewritten as C. Every function of the three retail releases compiles back to exactly the bytes of the disc.",
                   "El port no es un emulador: es el código del propio juego, reescrito en C. Cada función de las tres versiones comerciales vuelve a compilar exactamente a los bytes del disco.")}
<a href="decomp.html">{T("About the decompilation", "Sobre la decompilación")}</a></p>
<div class="stat"><div><b>100 %</b><span>{T("Europe", "Europa")} · SCES-01331</span></div><div><b>100 %</b><span>USA · SCUS-94236</span></div>
<div><b>100 %</b><span>{T("Japan", "Japón")} · SLPS-01144</span></div></div></section>"""


def page_start():
    """Page "Getting started"."""
    return f"""
<h1 class="title">{T("Getting started", "Instalación")}</h1>
<p class="subtitle">{T("Set up the port on Windows, Linux, Android or Nintendo 3DS.", "Instala el port en Windows, Linux, Android o Nintendo 3DS.")}</p>
<section class="first"><div class="box"><p><b>{T("Before you start", "Antes de empezar")}</b></p>
<p>{T("No game data is included. You need an image of your own Tomba! disc: the American release (<code>SCUS-94236</code>), the European one, called Tombi! (<code>SCES-01331</code> or <code>SCES-01330</code>, Rev 1; both hold all nine languages), or the Japanese Ore! Tomba (<code>SLPS-01144</code>).",
      "No se incluye ningún dato del juego. Necesitas una imagen de tu propio disco de Tombi!: la versión europea (<code>SCES-01331</code> o <code>SCES-01330</code>, Rev 1; las dos traen los nueve idiomas), el Tomba! americano (<code>SCUS-94236</code>) o el Ore! Tomba japonés (<code>SLPS-01144</code>).")}</p>
<p>{T("Accepted files: <code>.bin</code> + <code>.cue</code>, <code>.iso</code>, <code>.img</code>, <code>.chd</code>, or a <code>.zip</code> / <code>.7z</code> holding one of them.",
      "Archivos admitidos: <code>.bin</code> + <code>.cue</code>, <code>.iso</code>, <code>.img</code>, <code>.chd</code>, o un <code>.zip</code> / <code>.7z</code> que contenga uno de ellos.")}</p></div>
<h2>Windows {T("and", "y")} Linux</h2>
<div class="two top"><div>{steps([
 (T("Download the file for your system", "Descarga el archivo de tu sistema"),
  T(f'<a data-asset="-windows-x64.exe" href="{dl("-windows-x64.exe")}">Windows (.exe)</a> or <a data-asset="-linux-x64.tar.gz" href="{dl("-linux-x64.tar.gz")}">Linux (.tar.gz)</a>. On Linux, extract the archive first.',
    f'<a data-asset="-windows-x64.exe" href="{dl("-windows-x64.exe")}">Windows (.exe)</a> o <a data-asset="-linux-x64.tar.gz" href="{dl("-linux-x64.tar.gz")}">Linux (.tar.gz)</a>. En Linux, extrae antes el archivo.')),
 (T("Open the launcher", "Abre el launcher"),
  T("Run <code>tombi-port</code>. There is no installer; keep it in a folder of its own, because it stores its settings and the game data next to itself.",
    "Ejecuta <code>tombi-port</code>. No hay instalador; déjalo en una carpeta propia, porque guarda sus ajustes y los datos del juego junto a él.")),
 (T("Add your game", "Añade tu juego"),
  T("On the <b>Play</b> page press <b>Add game…</b> and pick your disc image. It is recognised by its boot program and extracted once; after that the image is no longer needed.",
    "En la página <b>Jugar</b> pulsa <b>Añadir juego…</b> y elige tu imagen de disco. Se reconoce por su programa de arranque y se extrae una sola vez; después la imagen ya no hace falta.")),
 (T("Choose language and picture", "Elige idioma e imagen"),
  T("<b>Game language</b> is on the Play page; widescreen, renderer and frame rate are under <b>Graphics & performance</b>.",
    "<b>Idioma del juego</b> está en la página Jugar; el panorámico, el dibujado y las imágenes por segundo, en <b>Gráficos y rendimiento</b>.")),
 (T("Press Play", "Pulsa Jugar"),
  T("A controller works as soon as it is plugged in; the keyboard keys are on the <a href='controls.html'>Controls</a> page.",
    "Un mando funciona en cuanto lo conectas; las teclas están en la página <a href='controls.html'>Controles</a>."))], "col")}</div>
{shot("launcher-play", T("The launcher with a game added", "El launcher con un juego añadido"), both=True)}</div>
<h3>{T("Linux: 32-bit libraries", "Linux: bibliotecas de 32 bits")}</h3>
<p>{T("The game itself is a 32-bit program, so a 64-bit system needs the 32-bit runtime.", "El juego en sí es un programa de 32 bits, así que un sistema de 64 bits necesita las bibliotecas de 32 bits.")}</p>
<ul class="plain"><li>Debian / Ubuntu: <code>sudo dpkg --add-architecture i386 &amp;&amp; sudo apt install libc6:i386 libsdl2-2.0-0:i386 libxcb-cursor0</code></li>
<li>Fedora: <code>sudo dnf install glibc.i686 SDL2.i686 xcb-util-cursor</code></li></ul>
<p>{T("The OpenGL renderer needs OpenGL 2.1; without it the port falls back to the software renderer.",
      "El dibujado OpenGL necesita OpenGL 2.1; si no lo hay, el port pasa al dibujado por software.")}</p></section>

<section><h2>Android</h2>
<p class="lead">{T("Android 6.0 or newer; one APK for 64-bit and 32-bit ARM devices.", "Android 6.0 o posterior; un solo APK para dispositivos ARM de 64 y 32 bits.")}</p>
{steps([
 (T("Install the APK", "Instala el APK"),
  T(f'Download <a data-asset="-android.apk" href="{dl("-android.apk")}">the .apk</a> and open it; Android asks you to allow installing from that app.',
    f'Descarga <a data-asset="-android.apk" href="{dl("-android.apk")}">el .apk</a> y ábrelo; Android te pedirá permiso para instalar desde esa aplicación.')),
 (T("Add your game", "Añade tu juego"),
  T("Press <b>Add game</b> and pick the disc image with the system's file picker. It is copied into the app (about 500 MB).",
    "Pulsa <b>Añadir juego</b> y elige la imagen de disco con el selector de archivos del sistema. Se copia dentro de la aplicación (unos 500 MB).")),
 (T("Set it up", "Ajústalo"),
  T("Language, the improved Spanish translation and the aspect are on the Play page; renderer and frame rate under <b>Picture</b>.",
    "Idioma, traducción mejorada y aspecto están en la página Jugar; renderizador y fotogramas por segundo, en <b>Imagen</b>.")),
 (T("Let's play!", "¡A jugar!"),
  T("On a dual-screen handheld turn on <b>Picture → Second screen: map and status</b>.",
    "En una consola de dos pantallas activa <b>Imagen → Segunda pantalla: mapa y estado</b>."))])}</section>

<section><h2>Nintendo 3DS</h2><p>{T("The 3DS has a page of its own:", "La 3DS tiene su propia página:")}
<a href="3ds.html">{T("install with FBI or the Homebrew Launcher", "instalación con FBI o con el Homebrew Launcher")}</a>.</p></section>

<section id="switch"><h2>Nintendo Switch ({T("experimental", "experimental")})</h2>
<p class="lead">{T("Homebrew, for consoles that run Atmosphere. It has only been run in an emulator so far, not on a real console, so expect problems.",
                   "Homebrew, para consolas con Atmosphere. De momento solo ha funcionado en un emulador, no en una consola real, así que puede dar problemas.")}</p>
{steps([
 (T("Copy the port", "Copia el port"),
  T(f'Extract <a data-asset="-switch-experimental.zip" href="{dl("-switch-experimental.zip")}">the .zip</a> and copy its <code>switch</code> folder to the root of the SD card.',
    f'Extrae <a data-asset="-switch-experimental.zip" href="{dl("-switch-experimental.zip")}">el .zip</a> y copia su carpeta <code>switch</code> a la raíz de la tarjeta SD.')),
 (T("Copy your disc image", "Copia tu imagen de disco"),
  T("Put your own disc image (.chd, .bin or .iso; European, American or Japanese) in <code>/switch/tombi/</code> on the SD card.",
    "Pon tu propia imagen de disco (.chd, .bin o .iso; europea, americana o japonesa) en <code>/switch/tombi/</code> de la tarjeta SD.")),
 (T("Open the homebrew menu over a game", "Abre el menú homebrew sobre un juego"),
  T("Hold R while you start any installed game. From the Album the port has much less memory.",
    "Mantén R mientras arrancas cualquier juego instalado. Desde el Álbum el port tiene mucha menos memoria.")),
 (T("Choose Tombi! port, then Play", "Elige Tombi! port y pulsa Jugar"),
  T("If something fails, the log is <code>/switch/tombi/log.txt</code>.",
    "Si algo falla, el registro está en <code>/switch/tombi/log.txt</code>."))])}</section>

<section><h2>{T("Your saves", "Tus partidas")}</h2>
<p>{T("The game saves to a memory card file, <code>tombi_mc0.mcd</code>, the same on every platform. Keep a copy of it before you change anything; the launcher also keeps the last five as backups.",
      "El juego guarda en un archivo de tarjeta de memoria, <code>tombi_mc0.mcd</code>, el mismo en todas las plataformas. Haz una copia antes de cambiar nada; el launcher también conserva las cinco últimas como copia de seguridad.")}</p>
<p>{T("To bring a save from an emulator: <b>Play → Saves → Import save…</b> (Android: <b>Disc → Import save</b>).",
      "Para traer una partida de un emulador: <b>Jugar → Partidas → Importar partida…</b> (Android: <b>Disco → Importar partida</b>).")}</p></section>"""


def page_features():
    """Page "Features"."""
    secs = [
        ("picture", T("Picture", "Imagen"), [
            (T("Widescreen", "Panorámico"),
             T("16:9, 21:9, 32:9 or Auto (fills your display). The title screen's landscape and the pre-rendered rooms get new side strips, 3D rooms get more scenery, and room exits move to the new edge where it makes sense.",
               "16:9, 21:9, 32:9 o Auto (llena tu pantalla). El paisaje del título y las salas prerrenderizadas reciben franjas laterales nuevas, las salas 3D más escenario, y las salidas se mueven al nuevo borde donde tiene sentido."),
             T("PC: Graphics & performance → Picture · Android: Picture → Aspect", "PC: Gráficos y rendimiento → Imagen · Android: Imagen → Aspecto")),
            (T("Internal resolution", "Resolución interna"),
             T("Draw the 3D scene at 2x, 3x, 4x, 6x or 8x the original resolution (OpenGL renderer; 6x suits 1440p, 8x 4K).",
               "Dibuja la escena 3D a 2x, 3x, 4x, 6x u 8x la resolución original (dibujado OpenGL; 6x para 1440p, 8x para 4K)."),
             T("PC: Graphics & performance → Internal resolution", "PC: Gráficos y rendimiento → Resolución interna")),
            (T("OpenGL or software", "OpenGL o software"),
             T("A renderer for your graphics card and one that needs nothing but the CPU.",
               "Un dibujado para tu tarjeta gráfica y otro que solo necesita la CPU."),
             T("PC: Graphics & performance → Renderer · Android: Picture → Renderer", "PC: Gráficos y rendimiento → Dibujado · Android: Imagen → Renderizador")),
            (T("4:3 or square pixels", "4:3 o píxeles cuadrados"),
             T("The picture as on a TV, or with square pixels; widescreen has the same choice, and the TV's shape is the default.",
               "La imagen como en la tele, o con píxeles cuadrados; el panorámico tiene la misma opción, y de fábrica lleva la forma de la tele."),
             T("PC: Graphics & performance → Picture, Square pixels in widescreen · Android: Picture → Square pixels in widescreen",
               "PC: Gráficos y rendimiento → Imagen, Píxeles cuadrados en panorámico · Android: Imagen → Píxeles cuadrados en panorámico")),
            (T("Zoom out", "Alejar cámara"),
             T("Levels 1 to 4 show more of the world above and at the sides, as if the camera were further away; menus and movies keep their size. The pre-rendered rooms and the top-down maps have the extra picture drawn for it. In the game, L2 turns it on and off.",
               "Los niveles 1 a 4 enseñan más mundo por arriba y por los lados, como si la cámara estuviera más lejos; menús y vídeos mantienen su tamaño. Las salas prerrenderizadas y los mapas vistos desde arriba tienen dibujada la imagen que falta. En la partida, L2 lo activa y lo quita."),
             T("PC: Graphics & performance → Picture → Zoom out · Android: Picture → Zoom out", "PC: Gráficos y rendimiento → Imagen → Alejar cámara · Android: Imagen → Alejar cámara")),
        ]),
        ("filters", T("Filters and shaders", "Filtros y shaders"), [
            (T("CRT filter", "Filtro CRT"),
             T("The scanlines of a monitor, a Trinitron's aperture grille, or a home TV with a slot mask and a curved screen.",
               "Las líneas de barrido de un monitor, la rejilla de apertura de un Trinitron, o una tele de casa con su máscara y la pantalla curva."),
             T("PC and Android: Filters → CRT filter", "PC y Android: Filtros → Filtro CRT")),
            (T("Anti-aliasing and texture filtering", "Suavizado de bordes y de texturas"),
             T("FXAA or supersampling smooth the edges of the 3D; textures can be smoothed too, or only those of the 3D so that the sprites stay sharp.",
               "FXAA o supermuestreo suavizan los bordes del 3D; las texturas también se pueden suavizar, o solo las del 3D para que los sprites sigan nítidos."),
             T("PC and Android: Filters → Anti-aliasing, Texture filtering", "PC y Android: Filtros → Antialiasing, Filtrado de texturas")),
            (T("RetroArch shaders", "Shaders de RetroArch"),
             T("The launchers download RetroArch's shader pack and run any of its presets with their settings: a curated list (crt-royale PAL among them), your favourites, and previews made from your own game. Hari's 1080p shaders have a download button of their own.",
               "Los launchers descargan el paquete de shaders de RetroArch y usan cualquiera de sus presets con sus ajustes: una lista escogida (con crt-royale PAL), tus favoritos y vistas previas hechas con tu propio juego. Los shaders 1080p de Hari tienen su propio botón de descarga."),
             T("PC and Android: Filters → RetroArch shaders", "PC y Android: Filtros → Shaders de RetroArch")),
            (T("They need OpenGL", "Necesitan OpenGL"),
             T("Filters and shaders work with the OpenGL renderer (OpenGL ES on Android); with the software renderer they do nothing, and the Filters page says so.",
               "Los filtros y shaders funcionan con el dibujado OpenGL (OpenGL ES en Android); con el dibujado por software no hacen nada, y la página Filtros lo avisa."),
             T("PC: Graphics & performance → Renderer · Android: Picture → Renderer", "PC: Gráficos y rendimiento → Dibujado · Android: Imagen → Renderizador")),
        ]),
        ("speed", T("Speed and frame rate", "Velocidad e imágenes por segundo"), [
            (T("50 Hz or 60 Hz", "50 Hz o 60 Hz"),
             T("The original PAL speed, or 60 Hz, which plays like the American and Japanese versions.",
               "La velocidad PAL original, o 60 Hz, que se juega como las versiones americana y japonesa."),
             T("PC: Graphics & performance → Speed · Android: Picture → 60 Hz (NTSC speed)", "PC: Gráficos y rendimiento → Velocidad · Android: Imagen → 60 Hz (velocidad NTSC)")),
            (T("High frame rates", "Más imágenes por segundo"),
             T("Same as the game, Auto, 60, 90, 120, 144 or unlimited: in-between frames are drawn while the game logic keeps its own pace.",
               "Igual que el juego, Auto, 60, 90, 120, 144 o sin límite: se dibujan imágenes intermedias mientras la lógica del juego mantiene su ritmo."),
             T("PC: Graphics & performance → Frame rate · Android: Picture → Frame rate", "PC: Gráficos y rendimiento → Imágenes por segundo · Android: Imagen → Fotogramas por segundo")),
            (T("VSync", "VSync"),
             T("On by default: the picture never tears. Off answers a little sooner, but it may tear in motion.",
               "Activado de fábrica: la imagen nunca se ve partida. Desactivado responde algo antes, pero puede cortarse al moverse."),
             T("PC: Graphics & performance → VSync", "PC: Gráficos y rendimiento → VSync")),
            (T("Skip the intro", "Saltar la intro"),
             T("Straight to the title screen.", "Directo a la pantalla de título."),
             T("Play → Quick options → Skip logos and intro", "Jugar → Opciones rápidas → Saltar logos e intro")),
            (T("Fast loading", "Carga rápida"),
             T("Rooms load sooner: the game's load steps no longer wait a frame each. Off unless you tick it.",
               "Las salas cargan antes: los pasos de carga del juego ya no esperan un fotograma cada uno. Desactivada salvo que la marques."),
             T("PC: Graphics & performance → Speed and frame rate · Android: Picture → Fast loading", "PC: Gráficos y rendimiento → Velocidad e imágenes por segundo · Android: Imagen → Carga rápida")),
        ]),
        ("language", T("Languages and text", "Idiomas y textos"), [
            (T("Nine languages from one disc", "Nueve idiomas con un solo disco"),
             T("Either European disc gives English, French, German, Italian, Dutch, Spanish, Portuguese, Swedish and Danish.",
               "Cualquiera de los dos discos europeos da inglés, francés, alemán, italiano, neerlandés, español, portugués, sueco y danés."),
             T("Play → Game language", "Jugar → Idioma del juego")),
            (T("Polish, Armenian and Russian (in testing)", "Polaco, armenio y ruso (en pruebas)"),
             T("Three languages no disc has, as text patches over the English game, on the European and American discs. The Russian is the 2011 fan translation by ExclusivE, with its own letters and logo.",
               "Tres idiomas que ningún disco trae, como parches de texto sobre el juego en inglés, en los discos europeo y americano. El ruso es la traducción de fans de 2011 de ExclusivE, con sus propias letras y su logotipo."),
             T("Play → Game language", "Jugar → Idioma del juego")),
            (T("Improved Spanish translation", "Traducción mejorada al español"),
             T("Dialogue, item and event names revised against the Japanese original, with proper accents and ñ. Bundled with the port.",
               "Diálogos y nombres de objetos y eventos revisados con el original japonés, con sus tildes y su ñ. Viene incluida en el port."),
             T("PC: Play → Text patch · Android: Play → Improved Spanish translation", "PC: Jugar → Parche de texto · Android: Jugar → Traducción mejorada")),
            (T("Your own translation", "Tu propia traducción"),
             T("Load a translation file made with the project's translation editor, without touching the disc.",
               "Carga un archivo de traducción hecho con el editor de traducciones del proyecto, sin tocar el disco."),
             T("PC: Play → Import translation… · Android: Extras → Import translation…", "PC: Jugar → Importar traducción… · Android: Extras → Importar traducción…")),
        ]),
        ("screens", T("Second screen", "Segunda pantalla"), [
            (T("Touch panel", "Panel táctil"),
             T("Status, events (in progress, completed, pending) with the place of each one, and items to look at, use and equip, drawn with the game's graphics. Lists scroll with your finger.",
               "Estado, eventos (en curso, completados, pendientes) con el lugar de cada uno, y los objetos para mirar, usar y equipar, dibujado con los gráficos del juego. Las listas se desplazan con el dedo."),
             T("Android: Picture → Second screen: map and status · 3DS: always on", "Android: Imagen → Segunda pantalla: mapa y estado · 3DS: siempre activo")),
            (T("HUD on the bottom screen", "HUD en la pantalla inferior"),
             T("Move vitality, AP and lives off the game picture.", "Saca vitalidad, AP y vidas de la imagen del juego."),
             T("Android: Picture → HUD on the bottom screen", "Android: Imagen → HUD en la pantalla inferior")),
        ]),
        ("saves", T("Saves", "Partidas"), [
            (T("Import from emulators", "Importar de emuladores"),
             T("Whole memory cards (.mcd, .mcr, .srm, .gme, .vgs…) and single saves (.mcs, .psv…).",
               "Tarjetas de memoria completas (.mcd, .mcr, .srm, .gme, .vgs…) y partidas sueltas (.mcs, .psv…)."),
             T("PC: Play → Saves → Import save… · Android: Disc → Import save", "PC: Jugar → Partidas → Importar partida… · Android: Disco → Importar partida")),
            (T("One file everywhere", "Un archivo para todo"),
             T("<code>tombi_mc0.mcd</code> is the same on PC, Android and 3DS, and DuckStation and ePSXe read it too.",
               "<code>tombi_mc0.mcd</code> es el mismo en PC, Android y 3DS, y DuckStation y ePSXe también lo leen."),
             T("PC: Play → Saves → Export save…", "PC: Jugar → Partidas → Exportar partida…")),
            (T("Save editor", "Editor de partidas"),
             T("Change AP, vitality, items and events of a save.", "Cambia AP, vitalidad, objetos y eventos de una partida."),
             T("PC: Play → Saves → Edit save…", "PC: Jugar → Partidas → Editar partida…")),
        ]),
        ("controls", T("Controls", "Controles"), [
            (T("Any controller", "Cualquier mando"),
             T("Remap every button, turn on the analog DualShock mode and set the vibration from off to 200 %.",
               "Reasigna cada botón, activa el modo analógico DualShock y ajusta la vibración de apagada a 200 %."),
             T("Controls → Controller", "Controles → Mando")),
            (T("Bind by pressing (PC)", "Asignar pulsando (PC)"),
             T("Click a button in the launcher and press the one you want on your controller.",
               "Haz clic en un botón en el launcher y pulsa en tu mando el que quieras."),
             T("PC: Controls → Controller", "PC: Controles → Mando")),
            (T("Button icons to match", "Iconos de botones a juego"),
             T("The game's button prompts as PlayStation, Xbox, Nintendo or your own; playing with the keyboard, the keys you press.",
               "Los iconos de botones del juego como PlayStation, Xbox, Nintendo o los tuyos; jugando con teclado, las teclas que pulsas."),
             T("Controls → Button icons", "Controles → Iconos de botones")),
            (T("Port actions on L2 / R2", "Acciones del port en L2 / R2"),
             T("The game does not use L2 and R2, so they do the port's own things: zoom out on / off and fast forward (hold). Rewind (hold to go back in time) has no button until you give it one.",
               "El juego no usa L2 ni R2, así que hacen cosas propias del port: alejar cámara (activar / quitar) y avance rápido (mantener). Rebobinar (mantener para volver atrás en el tiempo) no tiene botón hasta que se lo asignas."),
             T("Controls → Keyboard / Controller → Port actions", "Controles → Teclado / Mando → Acciones del port")),
            (T("Touch controls (Android)", "Controles táctiles (Android)"),
             T("On-screen buttons you can move and resize. Off until you choose them; Auto shows them only while no controller is connected.",
               "Botones en pantalla que puedes mover y cambiar de tamaño. Apagados hasta que los eliges; Auto solo los muestra mientras no hay mando conectado."),
             T("Android: Controls → Touch controls", "Android: Mando → Controles táctiles")),
        ]),
        ("achievements", T("Achievements", "Logros"), [
            (T("55 achievements", "55 logros"),
             T("Steam's 31, eleven against the clock and thirteen new ones of the port's own, some of them secret. Each pops up over the game when you earn it.",
               "Los 31 de Steam, once contra el reloj y trece nuevos propios del port, algunos secretos. Cada uno sale en un aviso sobre el juego al conseguirlo."),
             T("PC: Play → Quick options → Achievements · Android: Play → Achievements · <a href='achievements.html'>the list</a>",
               "PC: Jugar → Opciones rápidas → Logros · Android: Jugar → Logros · <a href='achievements.html'>la lista</a>")),
            (T("A trophy case in the game", "Una vitrina en el juego"),
             T("The Select menu gets an Achievements screen in the game's own look, with each one's picture, description and progress, in every language.",
               "El menú de Select gana una pantalla de Logros con el aspecto del propio juego, con la imagen, la descripción y el progreso de cada uno, en todos los idiomas."),
             T("In the game: Select → Achievements", "En la partida: Select → Logros")),
        ]),
        ("randomizer", T("Randomizer", "Randomizer"), [
            (T("Solo Randomizer", "Randomizer en solitario"),
             T("Every item and reward is shuffled, and a seed can always be finished. Open world, starting with Baron and starting with the Funky Parasol are options, and there is a spoiler log. No server needed.",
               "Todos los objetos y recompensas se barajan, y una semilla siempre se puede terminar. Hay opciones de mundo abierto, empezar con Barón y empezar con la Sombrilla Funky, y un registro de spoilers. Sin servidor."),
             T("PC: Randomizer (Tomba! USA)", "PC: Randomizer (Tomba! USA)")),
            (T("Archipelago", "Archipelago"),
             T("Joins an online multiworld from the game itself: your items may be in someone else's game, and theirs in yours.",
               "Entra en un multimundo en línea desde el propio juego: tus objetos pueden estar en la partida de otra persona, y los suyos en la tuya."),
             T("PC: Randomizer (Tomba! USA)", "PC: Randomizer (Tomba! USA)")),
            (T("Check Tracker", "Rastreador de objetivos"),
             T("Every event, chest and item by area, coloured by progress, over the game or in its own window. With or without the Randomizer.",
               "Todos los eventos, cofres y objetos por zonas, con un color según el progreso, encima del juego o en su propia ventana. Con o sin Randomizer."),
             T("PC: Randomizer (Tomba! USA) · F2 in the game", "PC: Randomizer (Tomba! USA) · F2 en la partida")),
        ]),
        ("models3d", T("Tomba! 2's 3D models", "Modelos 3D de Tombi! 2"), [
            (T("Tomba, pigs and Kokka birds in 3D (trial)", "Tombi, cerdos y pájaros Kokka en 3D (prueba)"),
             T("Tomba (on the motocross bike too), the ordinary pigs, the Kokka birds and the jungle's parrot drawn with the second game's 3D models, in the first game's colours; Tomba wears the trousers you put on. One switch turns them all on.",
               "Tombi (también en la moto), los cerdos normales, los pájaros Kokka y el loro de la jungla, dibujados con los modelos 3D del segundo juego y los colores del primero; Tombi lleva puesto el pantalón que elijas. Un solo interruptor los activa todos."),
             T("PC: Patches and mods → New logo and 3D models · Android: Extras → New logo and 3D models", "PC: Parches y mods → Logo nuevo y modelos 3D · Android: Extras → Logo nuevo y modelos 3D")),
            (T("Update 3D models", "Actualizar modelos 3D"),
             T("The models are read from your own Tomba! 2 / Tombi! 2 disc. When a new version of the port brings more of them, this button reads the disc again and adds the missing ones.",
               "Los modelos se leen de tu propio disco de Tombi! 2. Cuando una versión nueva del port trae más, este botón vuelve a leer el disco y añade los que falten."),
             T("Same place, under the Tomba! 2 disc", "En el mismo sitio, debajo del disco de Tombi! 2")),
        ]),
        ("extras", T("Mods and cut content", "Mods y contenido recortado"), [
            (T("Cheats and helpers", "Trucos y ayudas"),
             T("Infinite lives, infinite vitality, start with AP or lives, unlock all 130 events, area select.",
               "Vidas infinitas, vitalidad infinita, empezar con AP o vidas, desbloquear los 130 eventos, selección de área."),
             T("PC: Patches and mods → Mods · Android: Extras", "PC: Parches y mods → Mods · Android: Extras")),
            (T("Four mods by Fuzzyness (PC)", "Cuatro mods de Fuzzyness (PC)"),
             T("Hold X to skip text, Instant text, Warp anywhere (Charity Wings and Baron inside buildings too) and Fast Tomba (a shorter story). For the American disc.",
               "Mantener X para pasar los textos, Texto instantáneo, Viajar desde cualquier sitio (las Alas de Caridad y Barón, también dentro de los edificios) y Tomba rápido (una historia más corta). Para el disco americano."),
             T("PC: Patches and mods, with Tomba! (USA) picked on the Play page", "PC: Parches y mods, con Tomba! (USA) elegido en la página Jugar")),
            (T("New title logo (experimental)", "Logo nuevo en el título (experimental)"),
             T("“Tomba! Rewilded”, or “Tombi! Rewilded” with the European disc, in place of the original logo on the Press Start screen.",
               "«Tombi! Rewilded», o «Tomba! Rewilded» con el disco americano, en lugar del logo original en la pantalla de Press Start."),
             T("PC: Patches and mods → New logo and 3D models · Android: Extras → New logo and 3D models", "PC: Parches y mods → Logo nuevo y modelos 3D · Android: Extras → Logo nuevo y modelos 3D")),
            (T("Cut text and extras", "Textos y extras recortados"),
             T("The boatman's lines, the Baccus Village letter, a notice board and an extra save point, silver and golden berries, event titles the European version left empty.",
               "Las frases del barquero, la carta de Ciudad Baco, un tablón de anuncios y un punto de guardado extra, bayas de plata y oro, títulos de eventos que la versión europea dejó vacíos."),
             T("PC: Cut content · Android: Extras", "PC: Contenido recortado · Android: Extras")),
            (T("Cut towns, rebuilt", "Pueblos recortados, reconstruidos"),
             T("Lumberjack Town, Stonetown and Iron Town, three places the finished game never shows.",
               "El pueblo de Leñadores, la Ciudad de Piedra y la Ciudad de hierro, tres lugares que el juego final nunca muestra."),
             T("PC: Cut content → Cut towns (rebuilt)", "PC: Contenido recortado → Pueblos recortados (reconstruidos)")),
        ]),
    ]
    jump = '<ul class="jump">' + "".join(f'<li><a href="#{i}">{t}</a></li>' for i, t, _ in secs) + "</ul>"
    body = ""
    for i, t, items in secs:
        extra = ""
        if i == "picture":
            extra = (f'<div class="cmp" style="margin-top:14px">{shot("wide-43", "4:3")}{shot("wide-169", "16:9")}</div>'
                     f'<div style="max-width:640px;margin:14px auto 0">'
                     f'{shot("launcher-gfx", T("Graphics & performance in the PC launcher", "Gráficos y rendimiento en el launcher de PC"), both=True)}</div>'
                     f'<div class="pair" style="max-width:none">{shot("zoom-off", T("Iron Castle entrance at 16:9", "Entrada del Castillo de Hierro a 16:9"))}'
                     f'{shot("zoom-on", T("The same moment with zoom out at level 4", "El mismo instante con Alejar cámara al nivel 4"))}</div>'
                     f'<p><a href="improvements.html#zoomout">{T("Move the camera yourself, room by room", "Mueve tú la cámara, sala por sala")}</a></p>')
        if i == "filters":
            extra = f'<div style="max-width:640px;margin:14px auto 0">{shot("launcher-fx", T("The Filters page of the PC launcher", "La página Filtros del launcher de PC"), both=True)}</div>'
        if i == "randomizer":
            extra = (f'<p style="margin-top:14px">{T("Made by Fuzzyness, with a heavily modified version of the original Archipelago world of the Tomba! Randomizer by T4g1. The full credits are on the launcher page.", "Creado por Fuzzyness, con una versión muy modificada del mundo de Archipelago original del Tomba! Randomizer, de T4g1. Los créditos completos están en la página del launcher.")}</p>'
                     f'<div style="max-width:640px;margin:14px auto 0">{shot("launcher-rando", T("The Randomizer page of the PC launcher", "La página Randomizer del launcher de PC"), both=True)}</div>')
        if i == "models3d":
            extra = (f'<div class="m3d-two">{models3d()}<div>{shot("m3d-off", T("The original sprites", "Los sprites originales"))}'
                     f'{shot("m3d-on", T("The same moment with the 3D models", "El mismo instante con los modelos 3D"))}</div></div>')
        if i == "achievements":
            extra = f'<div style="max-width:640px;margin-top:14px">{shot("ach-screen", T("The achievements screen", "La pantalla de logros"), both=True)}</div>'
        if i == "screens":
            extra = f'<div style="max-width:520px;margin-top:14px">{shot("panel", T("The event list", "La lista de eventos"), both=True)}</div>'
        body += f'<section id="{i}"><h2>{t}</h2>{cards(items, "three" if len(items) == 3 else "two")}{extra}</section>'
    return f"""<h1 class="title">{T("Features", "Funciones")}</h1>
<p class="subtitle">{T("What the port adds to the game, and where each option is.", "Lo que el port añade al juego y dónde está cada opción.")}</p>{jump}{body}"""


def ach_list():
    """The achievements as the port has them: names (runtime/ach_names.inc) and descriptions (runtime/ach_desc.inc),
    English and Spanish, in the list's order (the icon of entry i is media/ach/NN.webp, NN = i + 1)."""
    def cstr(tok):
        """Text of a C string."""
        out = b""
        for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', tok):
            out += m.group(1).encode("latin1").decode("unicode_escape").encode("latin1")
        return out.decode("utf-8")

    def rows(name, hero):
        """Texts of a C table."""
        s = open(os.path.join(ROOT, "port2", "runtime", name), encoding="utf-8").read().replace("ACH_HERO_EXPRESS", '"%s"' % hero)
        s = s[s.index("[6] = {"):]
        return [(m.group(1), [cstr(p) for p in re.findall(r'((?:"(?:[^"\\]|\\.)*"\s*)+)', m.group(2))])
                for m in re.finditer(r'/\* (\w+)[^*]*\*/ \{(.*?)\},?\n', s)]
    desc = dict(rows("ach_desc.inc", ""))
    return [(i, k, v[0], v[4], desc[k][0], desc[k][4]) for i, (k, v) in enumerate(rows("ach_names.inc", T("Tomba Express", "Tombi Express")))]


# The three groups of the achievements page (the user, 2026-12-18): Steam's own, the timed ones, and the port's new
# ones, which stay hidden until the visitor chooses to see them.  SECRET: hidden in the speedrun group too (the game
# shows them in black until they are earned: runtime/achievements.c port_ach_secret).
ACH_SPEED = ["speed_3h", "speed_2h", "speed_1h15"] + ["bacon_" + p for p in ("fire", "ghost", "mouse", "storm", "water", "forest", "jungle", "real")]
ACH_SECRET = {"tomba_club", "speed_1h15", "leftovers"}


def page_achievements():
    """Page "Achievements"."""
    items = ach_list()
    steam = [a for a in items[:31]]
    speed = [a for a in items if a[1] in ACH_SPEED]
    new = [a for a in items[31:] if a[1] not in ACH_SPEED]
    e = lambda s: html.escape(s, quote=True)

    def card(a, hidden):
        """Card of an achievement."""
        i, k, n_en, n_es, d_en, d_es = a
        n, d = T(n_en, n_es), T(d_en, d_es)
        if k.startswith("speed_3h"):
            d += T(" (Tombi Express on the European disc.)", " (Tomba Express en el disco americano.)")
        img = f'<img src="{PRE}media/ach/{i + 1:02d}.webp" alt="" width="64" height="64" loading="lazy">'
        if not hidden:
            return f'<li class="ach">{img}<div><b>{e(n)}</b><span>{e(d)}</span></div></li>'
        return (f'<li class="ach hid" tabindex="0" role="button" data-n="{e(n)}" data-d="{e(d)}" '
                f'aria-label="{T("Hidden achievement: reveal it", "Logro oculto: desvélalo")}">{img}<div><b>???</b>'
                f'<span>{T("Hidden. Click to reveal it.", "Oculto. Pulsa para desvelarlo.")}</span></div></li>')

    def grid(lst, all_hidden=False):
        # the platinum ("all") is never hidden: the user, 2026-12-18
        return '<ul class="achs">' + "".join(card(a, (all_hidden or a[1] in ACH_SECRET) and a[1] != "all") for a in lst) + "</ul>"

    warn = T("These are surprises: knowing them before you find them could spoil the fun. Reveal them only if you want to.",
             "Son sorpresas: conocerlos antes de encontrarlos podría arruinarte la diversión. Desvélalos solo si quieres.")
    tabs = [("steam", "Steam", len(steam), T("The 31 achievements of Limited Run Games' Tomba! Special Edition on Steam, with their official names and pictures recreated from the game. The names are Steam's, in your language.",
                                            "Los 31 logros de Tomba! Special Edition de Limited Run Games en Steam, con sus nombres oficiales y las imágenes recreadas con el propio juego. Los nombres son los de Steam, en tu idioma."), grid(steam)),
            ("speed", "Speedrun", len(speed), T("Against the clock: finish the game fast (the save's play time counts) or beat each Evil Pig within ten seconds without a scratch. Rewinding closes them for that game.",
                                                "Contra el reloj: termina el juego deprisa (cuenta el tiempo de juego de la partida) o vence a cada Cerdiablo en diez segundos sin un rasguño. Rebobinar los cierra en esa partida."), grid(speed)),
            ("new", T("New (secret)", "Nuevos (secretos)"), len(new), T("The port's own achievements, made for it and not on Steam, and the last one: get every other to earn Ore! Tomba!",
                                                                         "Los logros propios del port, hechos para él y que no están en Steam, y el último: consigue todos los demás para ganar Ore! Tomba!"), grid(new, True))]
    btn = "".join(f'<button type="button" role="tab" data-tab="{k}"{" class=on aria-selected=true" if k == "steam" else ""}>{n} <small>{c}</small></button>' for k, n, c, _, _ in tabs)
    panes = "".join(
        f'<div class="achpane" data-pane="{k}"{"" if k == "steam" else " hidden"}><p class="lead">{lead}</p>'
        + (f'<div class="spoil"><p><b>{T("Spoilers", "Spoilers")}</b> {warn}</p>'
           f'<button type="button" class="btn alt" data-reveal>{T("Reveal them all", "Desvelarlos todos")}</button>'
           f'<button type="button" class="btn alt" data-hide hidden>{T("Hide them again", "Ocultarlos otra vez")}</button></div>'
           if "ach hid" in g else "") + g + "</div>"
        for k, n, c, lead, g in tabs)
    dlg = (f'<dialog class="spoildlg"><p><b data-one>{T("Reveal it?", "¿Desvelarlo?")}</b><b data-all hidden>{T("Reveal them all?", "¿Desvelarlos todos?")}</b></p><p>{warn}</p>'
           f'<div><button type="button" class="btn" data-yes>{T("Reveal", "Desvelar")}</button>'
           f'<button type="button" class="btn alt" data-no>{T("Keep it hidden", "Mejor no")}</button></div></dialog>')
    where = cards([
        (T("Turn them on", "Actívalos"),
         T("On by default. On Steam they are Steam's own: the patcher hands them to Steam as you play in the port.",
           "Activados de serie. En Steam son los de Steam: el parcheador se los pasa a Steam mientras juegas en el port."),
         T("PC: Play → Quick options → Achievements · Android: Play → Achievements",
           "PC: Jugar → Opciones rápidas → Logros · Android: Jugar → Logros")),
        (T("See how you are doing", "Mira cómo vas"),
         T("The Select menu gets an Achievements screen: a trophy case in the game's own look, with each one's picture, description and progress.",
           "El menú de Select gana una pantalla de Logros: una vitrina con el aspecto del propio juego, con la imagen, la descripción y el progreso de cada uno."),
         T("In the game: Select → Achievements", "En la partida: Select → Logros")),
        (T("They belong to your save", "Son de tu partida"),
         T("Each unlock pops up over the game with its name and description. Outside Steam they belong to the save you play: a new game earns them again.",
           "Cada logro que desbloqueas sale en un aviso sobre el juego, con su nombre y su descripción. Fuera de Steam son de la partida que juegas: una partida nueva los vuelve a ganar."),
         "")], "three")
    total = len(items)
    return f"""<h1 class="title">{T("Achievements", "Logros")}</h1>
<p class="subtitle">{T(f"{total} achievements: Steam's 31, eleven against the clock and thirteen new ones of the port's own.",
                       f"{total} logros: los 31 de Steam, once contra el reloj y trece nuevos, propios del port.")}</p>
<section class="first">{where}
<div class="pair" style="max-width:none">{shot("ach-screen", T("The achievements screen (Select menu)", "La pantalla de logros (menú de Select)"), both=True)}{shot("ach-popup", T("An unlock", "Un logro desbloqueado"), both=True)}</div></section>
<section id="list"><h2>{T("All the achievements", "Todos los logros")}</h2>
<div class="achtabs" role="tablist">{btn}</div>{panes}
<p class="where">{T("The pictures are made by the port from your own disc, like Steam's icons.",
                   "Las imágenes las hace el port a partir de tu propio disco, como los iconos de Steam.")}</p>
{dlg}</section>"""


def page_screens():
    """Page "Two screens"."""
    return f"""<h1 class="title">{T("Two screens", "Dos pantallas")}</h1>
<p class="subtitle">{T("On dual-screen handhelds the game fills the top screen and the bottom one becomes a live touch panel.",
                       "En las consolas de dos pantallas el juego ocupa la de arriba y la de abajo se convierte en un panel táctil en vivo.")}</p>
<section class="first"><div class="two top"><div>
<p>{T("The original game hides its event list and its items behind the Select menu, which stops the action. With a second screen they are always in view: the panel reads the game as it runs and never pauses it.",
      "El juego original esconde la lista de eventos y los objetos tras el menú de Select, que detiene la acción. Con una segunda pantalla están siempre a la vista: el panel lee el juego mientras funciona y nunca lo pausa.")}</p>
<p>{T("It is drawn in the look of the game's own menus, with the game's graphics and fonts read from your disc, in any of the nine languages.",
      "Está dibujado con el aspecto de los menús del propio juego, con sus gráficos y sus fuentes leídos de tu disco, en cualquiera de los nueve idiomas.")}</p>
<h3>{T("Turn it on", "Para activarlo")}</h3>
<ul class="plain"><li>{T("<b>Android</b> (dual-screen handhelds such as the AYN Thor): <b>Picture → Second screen: map and status</b>. <b>HUD on the bottom screen</b> also moves vitality, AP and lives off the game picture.",
  "<b>Android</b> (consolas de dos pantallas como la AYN Thor): <b>Imagen → Segunda pantalla: mapa y estado</b>. <b>HUD en la pantalla inferior</b> saca además vitalidad, AP y vidas de la imagen del juego.")}</li>
<li>{T("<b>Nintendo 3DS</b>: the bottom screen is always the panel. <a href='3ds.html'>The 3DS version</a>", "<b>Nintendo 3DS</b>: la pantalla inferior es siempre el panel. <a href='3ds.html'>La versión de 3DS</a>")}</li>
<li>{T("<b>PC</b>: the command-line switch <code>--second-screen</code> opens the panel in a window of its own.", "<b>PC</b>: la opción de línea de comandos <code>--second-screen</code> abre el panel en una ventana propia.")}</li></ul></div>
<div class="device">{shot("screens-top", T("Top screen: the game, with the HUD moved down", "Pantalla superior: el juego, con el HUD abajo"), both=True)}
{shot("screens-bottom", T("Bottom screen: the panel", "Pantalla inferior: el panel"), both=True, cls="bottom")}</div></div></section>
<section id="hud"><h2>{T("A clean game picture", "La imagen del juego, limpia")}</h2>
<p>{T("With <b>HUD on the bottom screen</b> the vitality meter, the AP counter and the lives leave the game picture and live on the panel instead: nothing is drawn over the scenery, and you still see them at a glance below. On Android it is an option of its own (<b>Picture → HUD on the bottom screen</b>); on the Nintendo 3DS it is always like this.",
      "Con <b>HUD en la pantalla inferior</b> el medidor de vitalidad, el contador de AP y las vidas salen de la imagen del juego y pasan al panel: no se dibuja nada encima del escenario, y los sigues viendo de un vistazo abajo. En Android es una opción aparte (<b>Imagen → HUD en la pantalla inferior</b>); en Nintendo 3DS siempre es así.")}</p>
<div class="pair" style="max-width:none">{shot("hero", T("The game's HUD over the picture", "El HUD del juego sobre la imagen"))}
{shot("screens-top", T("HUD on the bottom screen", "HUD en la pantalla inferior"), both=True)}</div></section>
<section><h2>{T("What the panel does", "Qué hace el panel")}</h2>
{cards([
 (T("Every event at a glance", "Todos los eventos de un vistazo"),
  T("In progress, completed and not started, each with its icon, its title and the place it belongs to.",
    "En curso, completados y pendientes, cada uno con su icono, su título y el lugar al que pertenece."), ""),
 (T("Where to go next", "Adónde ir ahora"),
  T("Open an event to see where it happens (here, in this area or in another one) and who gives it.",
    "Abre un evento para ver dónde ocurre (aquí, en esta zona o en otra) y quién lo da."), ""),
 (T("Track and hide", "Seguir y ocultar"),
  T("Track the events you are working on; hide the ones you do not want in the lists.",
    "Sigue los eventos en los que estás; oculta los que no quieras ver en las listas."), ""),
 (T("Items without pausing", "Objetos sin pausar"),
  T("Look at your items, sort them, and use or equip one with a tap while the game goes on.",
    "Mira tus objetos, ordénalos, y usa o equipa uno con un toque mientras el juego sigue."), ""),
 (T("Status", "Estado"),
  T("Vitality, AP, lives, what Tomba has equipped, events completed, play time and your next goal.",
    "Vitalidad, AP, vidas, lo que Tombi lleva equipado, eventos completados, tiempo de juego y tu próximo objetivo."), ""),
 (T("Made for fingers", "Hecho para el dedo"),
  T("Lists scroll under your finger and glide when you let go; buttons work too.",
    "Las listas se desplazan bajo el dedo y siguen deslizándose al soltar; los botones también funcionan."), "")], "three")}
<h3 style="margin-top:26px">{T("Its tabs", "Sus pestañas")}</h3>
<div class="pair" style="max-width:none">{shot("panel-status", T("Status: vitality, lives, AP, what you wear, progress and your next goal", "Estado: vitalidad, vidas, AP, lo que llevas puesto, progreso y tu próximo objetivo"), both=True)}
{shot("panel", T("Events: the list, here the completed ones", "Eventos: la lista, aquí los completados"), both=True)}
{shot("panel-detail", T("An event's page: where and who (the line of keys only shows on PC)", "La página de un evento: dónde y quién (la línea de teclas solo sale en PC)"), both=True)}
{shot("panel-items", T("Items: look, sort, use and equip", "Objetos: mirar, ordenar, usar y equipar"), both=True)}</div></section>"""


def page_launchers():
    """Page about the launchers."""
    return f"""<h1 class="title">{T("A launcher for each system", "Un launcher para cada sistema")}</h1>
<p class="subtitle">{T("The same options everywhere, in the form that suits each device.", "Las mismas opciones en todas partes, con la forma que le va a cada dispositivo.")}</p>
<ul class="jump"><li><a href="#pc">Windows / Linux</a></li><li><a href="#android">Android</a></li><li><a href="#n3ds">Nintendo 3DS</a></li></ul>
<section id="pc"><h2>Windows {T("and", "y")} Linux</h2>
<p>{T("A desktop window with a page for each thing: <b>Play</b> (your games, language, text patch, saves), <b>Graphics &amp; performance</b>, <b>Filters</b>, <b>Controls</b>, <b>Patches and mods</b>, <b>Randomizer</b>, <b>Cut content</b> and <b>Log</b>, in the look of the game's own Select menu, with its pictures cut from your disc. It keeps a library of the discs you add, each extracted once, imports and exports saves, opens the save editor and checks for new releases (at start, every hour while it is open, or now with <b>Check for updates now</b>). The launcher itself speaks twelve languages.",
      "Una ventana de escritorio con una página para cada cosa: <b>Jugar</b> (tus juegos, idioma, parche de texto, partidas), <b>Gráficos y rendimiento</b>, <b>Filtros</b>, <b>Controles</b>, <b>Parches y mods</b>, <b>Randomizer</b>, <b>Contenido recortado</b> y <b>Registro</b>, con el aspecto del menú Select del propio juego y sus dibujos recortados de tu disco. Guarda una biblioteca con los discos que añades, cada uno extraído una sola vez, importa y exporta partidas, abre el editor de partidas y busca versiones nuevas (al abrirse, cada hora mientras está abierto o en el momento con <b>Buscar actualizaciones ahora</b>). El propio launcher habla doce idiomas.")}</p>
<div class="pair" style="max-width:none">{shot("launcher-play", T("Play", "Jugar"), both=True)}{shot("launcher-gfx", T("Graphics & performance", "Gráficos y rendimiento"), both=True)}
{shot("launcher-fx", T("Filters", "Filtros"), both=True)}{shot("launcher-controls", T("Controls", "Controles"), both=True)}</div></section>
<section id="android"><h2>Android</h2>
<p>{T("The same Select menu look, made for a handheld: big targets for the finger, and every option reachable with the controller alone (D-pad to move, A to open, L1 / R1 to change page). Pages: <b>Play</b>, <b>Picture</b>, <b>Filters</b>, <b>Controls</b>, <b>Extras</b> (cut content and cheats), <b>Disc</b> (saves and data) and <b>App</b>. You add your disc with the system's file picker, and each game gets its card with the logo cut from your own disc. A new release shows up under Play and installs from there; <b>App → Check for updates now</b> looks for one at any moment.",
      "El mismo aspecto del menú Select, hecho para una consola portátil: zonas grandes para el dedo, y todas las opciones al alcance solo con el mando (cruceta para moverse, A para abrir, L1 / R1 para cambiar de página). Páginas: <b>Jugar</b>, <b>Imagen</b>, <b>Filtros</b>, <b>Mando</b>, <b>Extras</b> (contenido recortado y trucos), <b>Disco</b> (partidas y datos) y <b>App</b>. El disco se añade con el selector de archivos del sistema, y cada juego tiene su tarjeta con el logotipo recortado de tu propio disco. Una versión nueva aparece en Jugar y se instala desde ahí; <b>App → Buscar actualizaciones ahora</b> la busca en cualquier momento.")}</p>
<div class="pair" style="max-width:none">{shot("android-play", T("Play: your games", "Jugar: tus juegos"), both=True)}{shot("android-picture", T("Picture and screen", "Imagen y pantalla"), both=True)}
{shot("android-controls", T("Controls", "Controles"), both=True)}{shot("android-extras", T("Extras", "Extras"), both=True)}</div></section>
<section id="n3ds"><h2>Nintendo 3DS</h2>
<div class="two top"><div><p>{T("On the 3DS the launcher is a start screen drawn like the game's own OPTIONS screen, with its graphics, its music and its cursor sound, all read from your disc. It asks for language, movies, speed and picture; the bottom screen explains the selected option and starts the game with a touch. It shows the first time, or when you hold L while the game starts.",
      "En la 3DS el launcher es una pantalla de inicio dibujada como la pantalla OPTIONS del propio juego, con sus gráficos, su música y su sonido de cursor, todo leído de tu disco. Pregunta idioma, vídeos, velocidad e imagen; la pantalla inferior explica la opción elegida y arranca el juego con un toque. Aparece la primera vez, o al mantener L mientras arranca el juego.")}</p>
<p><a href="3ds.html">{T("More about the 3DS version", "Más sobre la versión de 3DS")}</a></p></div>
<div class="device">{shot("launcher-3ds-top", T("Top screen", "Pantalla superior"))}{shot("launcher-3ds-bottom", T("Bottom screen", "Pantalla inferior"), cls="bottom3ds")}</div></div></section>"""


def page_controls():
    """Page "Controls"."""
    keys = [(T("D-pad", "Cruceta"), "↑ ↓ ← →"), ("✕", "X"), ("○", "D"), ("□", "Z"), ("△", "S"), ("L1", "Q"), ("R1", "W"),
            ("Start", "Enter"), ("Select", T("Backspace / Right Shift", "Retroceso / Mayús derecha"))]
    pad = [("✕", "A"), ("○", "B"), ("□", "X"), ("△", "Y"), ("L1 / R1", T("Shoulder buttons", "Botones superiores")),
           ("Start", "Start"), ("Select", "Back")]
    rows = "".join(f"<tr><td>{a}</td><td>{' '.join('<kbd>%s</kbd>' % k for k in b.split(' ')) if i == 0 else '<kbd>%s</kbd>' % b}</td></tr>"
                   for i, (a, b) in enumerate(keys))
    prow = "".join(f"<tr><td>{a}</td><td>{b}</td></tr>" for a, b in pad)
    return f"""<h1 class="title">{T("Controls", "Controles")}</h1>
<p class="subtitle">{T("Default keys and buttons on PC. Everything can be changed on the launcher's Controls page.",
                       "Teclas y botones por defecto en PC. Todo se puede cambiar en la página Controles del launcher.")}</p>
<section class="first"><div class="two top"><div><h2>{T("Keyboard", "Teclado")}</h2>
<div class="scroll"><table><tr><th>PlayStation</th><th>{T("Key", "Tecla")}</th></tr>{rows}</table></div></div>
<div><h2>{T("Controller", "Mando")}</h2>
<div class="scroll"><table><tr><th>PlayStation</th><th>{T("Xbox-style controller", "Mando tipo Xbox")}</th></tr>{prow}</table></div>
<h3>{T("Port actions", "Acciones del port")}</h3>
<div class="scroll"><table><tr><th>{T("Action", "Acción")}</th><th>{T("Key", "Tecla")}</th><th>{T("Controller", "Mando")}</th></tr>
<tr><td>{T("Zoom out on / off", "Alejar cámara (activar / quitar)")}</td><td><kbd>A</kbd></td><td>L2 · {T("left trigger", "gatillo izquierdo")}</td></tr>
<tr><td>{T("Fast forward (hold)", "Avance rápido (mantener)")}</td><td><kbd>E</kbd></td><td>R2 · {T("right trigger", "gatillo derecho")}</td></tr>
<tr><td>{T("Rewind (hold)", "Rebobinar (mantener)")}</td><td colspan="2">{T("none until you bind one", "ninguno hasta que le asignes uno")}</td></tr></table></div>
<p class="where">{T("The game itself never uses L2 or R2, so the port puts its own functions there. Rewinding closes the speedrun, no-hit and similar achievements for that game.",
                   "El juego nunca usa L2 ni R2, así que el port pone ahí sus propias funciones. Rebobinar cierra en esa partida los logros de speedrun, sin daño y similares.")}</p>
<h3>{T("In the game window", "En la ventana del juego")}</h3>
<div class="scroll"><table><tr><td>{T("Fullscreen", "Pantalla completa")}</td><td><kbd>F11</kbd></td></tr>
<tr><td>{T("Quit the game", "Salir del juego")}</td><td><kbd>Esc</kbd></td></tr>
<tr><td>{T("Debug menu (when its mod is on)", "Menú de depuración (con su mod activado)")}</td><td><kbd>F1</kbd> / Select + L1 + R1</td></tr></table></div></div></div></section>
<section id="buttons"><h2>{T("Button icons that match your controller", "Iconos de botones a juego con tu mando")}</h2>
<p>{T("The game shows PlayStation buttons in its menus and tutorials. The port can draw them in the style of the controller you hold, so the screen says the button you actually press: <b>Auto</b> picks it from the connected controller, or choose PlayStation, Xbox, Nintendo, the AYN Thor's styles or a neutral one.",
      "El juego muestra botones de PlayStation en sus menús y tutoriales. El port puede dibujarlos con el estilo del mando que tienes en las manos, para que la pantalla diga el botón que pulsas de verdad: <b>Auto</b> lo elige según el mando conectado, o puedes escoger PlayStation, Xbox, Nintendo, los estilos de la AYN Thor o uno neutro.")}</p>
<p>{T("<b>Custom</b> goes further: <b>Customise buttons…</b> lets you set the colour of each button and of its symbol and which symbols to use (shapes, A B X Y or B A Y X), starting from presets such as Xbox, GameCube, SNES, Famicom or the three Thor styles.",
      "<b>Personalizado</b> va más allá: <b>Personalizar botones…</b> te deja elegir el color de cada botón y de su símbolo y qué símbolos usar (formas, A B X Y o B A Y X), partiendo de modelos como Xbox, GameCube, SNES, Famicom o los tres estilos de la Thor.")}</p>
<p class="where">{T("PC: Controls → Button icons · Android: Controls → Button icons", "PC: Controles → Iconos de botones · Android: Mando → Iconos de botones")}</p>
<div class="gallery" style="margin-top:14px">{shot("prompt-playstation", T("PlayStation", "PlayStation"), both=True)}{shot("prompt-xbox", T("Xbox", "Xbox"), both=True)}{shot("prompt-nintendo", T("Nintendo", "Nintendo"), both=True)}{shot("prompt-thor", T("Thor (rainbow)", "Thor (arcoíris)"), both=True)}{shot("prompt-thor-black", T("Thor (black)", "Thor (negro)"), both=True)}{shot("prompt-generic", T("Generic", "Genérico"), both=True)}</div>
<p class="where">{T("The same two lines of the load screen in six styles.", "Las mismas dos líneas de la pantalla de carga en seis estilos.")}</p></section>
<section><div class="two top"><div><h2>{T("Make it yours", "A tu gusto")}</h2><ul class="plain">
<li>{T("<b>Controls → Keyboard</b> and <b>Controls → Controller</b>: click a button, then press the new key or controller button (Esc cancels).",
       "<b>Controles → Teclado</b> y <b>Controles → Mando</b>: haz clic en un botón y luego pulsa la tecla o el botón del mando nuevo (Esc cancela).")}</li>
<li>{T("<b>DualShock controller (analog)…</b>: the analog controller mode and its sticks.", "<b>Mando DualShock (analógico)…</b>: el modo de mando analógico y sus sticks.")}</li>
<li>{T("<b>Vibration intensity</b>: off, or 25 % to 200 %.", "<b>Intensidad de vibración</b>: apagada, o del 25 % al 200 %.")}</li>
<li>{T("<b>Button icons</b>: Auto, PlayStation, Xbox, Nintendo, Generic or Custom.", "<b>Iconos de botones</b>: Auto, PlayStation, Xbox, Nintendo, Genérico o Personalizado.")}</li>
<li>{T("<b>Restore defaults</b> brings back the table above.", "<b>Restaurar predeterminados</b> devuelve la tabla de arriba.")}</li></ul></div>
{shot("launcher-controls", T("The Controls page of the PC launcher", "La página Controles del launcher de PC"), both=True)}</div></section>"""


def page_3ds():
    """Page about the Nintendo 3DS version."""
    return f"""<h1 class="title">Nintendo 3DS</h1>
<p class="subtitle">{T("The port runs natively on the 3DS family as homebrew.", "El port funciona de forma nativa en la familia 3DS como homebrew.")}</p>
<section class="first"><h2>{T("Install", "Instalación")}</h2>
{steps([
 (T("With FBI", "Con FBI"),
  T(f'Copy the .cia of <a data-asset="-3ds.zip" href="{dl("-3ds.zip")}">the .zip</a> to the SD card and install it with FBI. The title then sits on the HOME Menu.',
    f'Copia el .cia de <a data-asset="-3ds.zip" href="{dl("-3ds.zip")}">el .zip</a> a la tarjeta SD e instálalo con FBI. El título queda en el menú HOME.')),
 (T("Or with the Homebrew Launcher", "O con el Homebrew Launcher"),
  T(f'Copy the .3dsx of <a data-asset="-3ds.zip" href="{dl("-3ds.zip")}">the .zip</a> to <code>sdmc:/3ds/</code>.',
    f'Copia el .3dsx de <a data-asset="-3ds.zip" href="{dl("-3ds.zip")}">el .zip</a> a <code>sdmc:/3ds/</code>.')),
 (T("Copy your disc image", "Copia tu imagen de disco"),
  T("Put the image of your own European disc, Tombi! (<code>SCES-01331</code> / <code>SCES-01330</code>; .bin + .cue, .iso or .chd) in <code>sdmc:/3ds/tombi/</code>. Hold SELECT at boot to pick another one.",
    "Pon tu propia imagen de disco de Tombi! (versión europea, <code>SCES-01331</code> / <code>SCES-01330</code>; .bin + .cue, .iso o .chd) en <code>sdmc:/3ds/tombi/</code>. Mantén SELECT al arrancar para elegir otra.")),
 (T("Start", "Arranca"),
  T("The first time (or with L held at boot) the start screen asks for language, movies, speed and picture.",
    "La primera vez (o con L pulsado al arrancar) la pantalla de inicio pregunta idioma, vídeos, velocidad e imagen."))], "col")}</section>
<section><h2>{T("What is special on the 3DS", "Lo especial de la 3DS")}</h2>
{cards([
 (T("Stereoscopic 3D", "3D estereoscópico"),
  T("Experimental. Each polygon is drawn at its real depth for the second eye, so the world goes into the screen; the 3D slider sets the depth. Menus and maps stay flat.",
    "Experimental. Cada polígono se dibuja a su profundidad real para el segundo ojo, así que el mundo entra en la pantalla; el regulador 3D ajusta la profundidad. Menús y mapas se quedan planos."), ""),
 (T("Two screens", "Dos pantallas"),
  T("The top screen is the game with nothing over it; the bottom one is the touch panel: vitality, AP and lives, events, items.",
    "La pantalla superior es el juego sin nada encima; la inferior es el panel táctil: vitalidad, AP y vidas, eventos, objetos."), ""),
 (T("Widescreen 5:3", "Panorámico 5:3"),
  T("The whole 400-pixel top screen, with the same widescreen work as on PC.", "Toda la pantalla superior de 400 píxeles, con el mismo trabajo panorámico que en PC."), ""),
 (T("A start screen like the game's", "Una pantalla de inicio como la del juego"),
  T("Drawn like the game's OPTIONS screen, with its graphics, music and cursor sound, all read from your disc.",
    "Dibujada como la pantalla OPTIONS del juego, con sus gráficos, su música y su sonido de cursor, todo leído de tu disco."), ""),
 (T("Saves you can carry", "Partidas que te llevas"),
  T("<code>sdmc:/3ds/tombi/tombi_mc0.mcd</code>, the same file as on PC and Android. It stays on the SD card if you uninstall the title.",
    "<code>sdmc:/3ds/tombi/tombi_mc0.mcd</code>, el mismo archivo que en PC y Android. Se queda en la SD si desinstalas el título."), ""),
 (T("Improved Spanish built in", "Español mejorado incluido"),
  T("Prepared on the SD card the first time.", "Se prepara en la tarjeta SD la primera vez."), "")], "three")}</section>
<section><h2>New 3DS {T("and", "y")} Old 3DS</h2>
<p>{T("A New 3DS or New 2DS XL is recommended: everything is on there, with 44.1 kHz sound and reverb.",
      "Se recomienda una New 3DS o New 2DS XL: ahí está todo activado, con sonido a 44,1 kHz y reverberación.")}</p>
<p>{T("An Old 3DS or 2DS runs it too, with a few things turned down: sound at 22 kHz without reverb, and fewer frames drawn when it falls behind so that the game keeps its speed.",
      "Una Old 3DS o 2DS también lo ejecuta, con algunas cosas rebajadas: sonido a 22 kHz sin reverberación, y menos imágenes dibujadas cuando va justa para que el juego mantenga su velocidad.")}</p></section>"""


def page_steam():
    """Page about the Steam edition."""
    a = "-steam-patcher.zip"
    return f"""<h1 class="title">Tomba! Special Edition (Steam)</h1>
<p class="subtitle">{T("If you own Limited Run Games' Tomba! Special Edition on Steam, the patcher makes it play in the native port: started from Steam as usual, with Limited Run's menu and the Steam achievements.",
"Si tienes Tomba! Special Edition de Limited Run Games en Steam, el parcheador hace que se juegue en el port nativo: se arranca desde Steam como siempre, con el menú de Limited Run y los logros de Steam.")}</p>
<div class="btns"><a class="btn" data-asset="{a}" href="{dl(a)}">Tomba! Special Edition Patcher<small>{T(".zip · Windows", ".zip · Windows")}</small></a></div>
<section class="first"><h2>{T("Install", "Instalación")}</h2>
{steps([
 (T("Open the patcher", "Abre el parcheador"),
  T("Extract the .zip and open <code>Tomba! Special Edition Patcher.exe</code>. Windows may warn that the program is not signed: <i>More info</i> → <i>Run anyway</i>.",
    "Extrae el .zip y abre <code>Tomba! Special Edition Patcher.exe</code>. Windows puede avisar de que el programa no está firmado: <i>Más información</i> → <i>Ejecutar de todas formas</i>.")),
 (T("Pick the options and patch", "Elige las opciones y parchea"),
  T("It finds the game's Steam folder by itself (<i>Change…</i> to pick another). Choose the options and press <i>Patch</i>; if the folder needs it, Windows asks for administrator rights.",
    "Encuentra solo la carpeta del juego en Steam (<i>Cambiar…</i> para elegir otra). Elige las opciones y pulsa <i>Parchear</i>; si la carpeta lo necesita, Windows pide permisos de administrador.")),
 (T("Wait for the widescreen pictures", "Espera a las imágenes panorámicas"),
  T("Right after patching, a progress bar prepares the widescreen pictures of the rooms from the game, once.",
    "Justo después de parchear, una barra de progreso prepara una vez las imágenes panorámicas de las salas a partir del juego.")),
 (T("Play from Steam", "Juega desde Steam"),
  T("Press Play in Steam: Limited Run's menu opens as always, and the game you start from it runs in the port, full screen.",
    "Pulsa Jugar en Steam: se abre el menú de Limited Run como siempre, y la partida que empiezas desde él se juega en el port, a pantalla completa."))], "col")}
</section>
<section><h2>{T("What you get", "Qué consigues")}</h2>
{cards([
 (T("The port's picture", "La imagen del port"),
  T("Widescreen in your screen's shape and up to 8x internal resolution (4x suits 1080p, 8x 4K).", "Panorámico con la forma de tu pantalla y hasta 8x de resolución interna (4x para 1080p, 8x para 4K)."),
  T("Patcher: Game → Widescreen · Picture → Internal resolution", "Parcheador: Juego → Panorámico · Imagen → Resolución interna")),
 (T("Smooth and quick", "Fluido y rápido"),
  T("The European game runs at 50 steps a second; on a 60 Hz or faster screen the port draws the pictures in between, so it moves smoothly. Fast loading (off unless you tick it) makes rooms load sooner.",
    "El juego europeo va a 50 pasos por segundo; en una pantalla de 60 Hz o más el port dibuja las imágenes intermedias, así que se mueve con fluidez. La carga rápida (desactivada salvo que la marques) hace que las salas carguen antes."),
  T("Patcher: Picture → Frame rate (Auto) · Game → Fast loading", "Parcheador: Imagen → Imágenes por segundo (Auto) · Juego → Carga rápida")),
 (T("CRT filter and smoothing", "Filtro CRT y suavizado"),
  T("Scanlines, aperture grille or a curved TV, anti-aliasing and texture filtering, as in the launchers.",
    "Líneas de barrido, rejilla de apertura o tele curva, suavizado de bordes y filtrado de texturas, como en los launchers."),
  T("Patcher: Picture → CRT filter, Anti-aliasing, Texture filtering", "Parcheador: Imagen → Filtro CRT, Antialiasing, Filtrado de texturas")),
 (T("RetroArch shaders", "Shaders de RetroArch"),
  T("The patcher downloads RetroArch's shader pack: recommended picks, your favourites, previews made from your own game and every setting. Hari's 1080p shaders have a button of their own.",
    "El parcheador descarga el paquete de shaders de RetroArch: recomendados, tus favoritos, vistas previas hechas con tu propio juego y todos los ajustes. Los shaders 1080p de Hari tienen su propio botón."),
  T("Patcher: Shaders", "Parcheador: Shaders")),
 (T("HD movies and remastered music", "Vídeos HD y música remasterizada"),
  T("Limited Run's HD movies (with the English typo of the 100 Year Old Man's movie fixed) or the original ones with subtitles. The remastered music is switched in Limited Run's own menu, as always.",
    "Los vídeos HD de Limited Run (con la errata del vídeo inglés del anciano de 100 años corregida) o los originales con subtítulos. La música remasterizada se elige en el propio menú de Limited Run, como siempre."),
  T("Patcher: Movies", "Parcheador: Vídeos")),
 (T("Nine languages, and Russian", "Nueve idiomas y ruso"),
  T("Limited Run's language menu gains English (Europe), Dutch, Swedish and Danish, the European disc's languages its menu left out, and the Russian fan translation. They show in blue, with arrows when the list scrolls.",
    "El menú de idiomas de Limited Run gana inglés (Europa), neerlandés, sueco y danés, los idiomas del disco europeo que su menú dejaba fuera, y la traducción rusa hecha por fans. Salen en azul, con flechas cuando la lista se desplaza."), T("Limited Run's menu: Languages", "Menú de Limited Run: Idiomas")),
 (T("Improved Spanish", "Español mejorado"),
  T("The improved Spanish translation, and the game's graphics with words redrawn in each European language.",
    "La traducción mejorada al español, y los gráficos del juego con palabras redibujados en cada idioma europeo."), T("Patcher: Game → Improved Spanish translation, Redrawn graphics", "Parcheador: Juego → Traducción al español mejorada, Gráficos redibujados")),
 (T("Steam achievements, with their pop-up", "Logros de Steam, con su aviso"),
  T("They unlock in Steam as you play in the port. Steam cannot draw its pop-up over the port, so the port shows its own, with Steam's name, icon and sound.",
    "Se desbloquean en Steam mientras juegas en el port. Steam no puede dibujar su aviso sobre el port, así que el port muestra el suyo, con el nombre, el icono y el sonido de Steam."),
  T("Patcher: Game → Show achievements when you unlock them · <a href='achievements.html'>the list</a>", "Parcheador: Juego → Mostrar los logros al desbloquearlos · <a href='achievements.html'>la lista</a>")),
 (T("Nothing of the game changed", "No se cambia nada del juego"),
  T("The patcher only adds <code>version.dll</code> and a <code>TombiPort</code> folder next to Tomba.exe. “Restore the original” takes them away.",
    "El parcheador solo añade <code>version.dll</code> y una carpeta <code>TombiPort</code> junto a Tomba.exe. «Restaurar el original» los quita."), ""),
 (T("Limited Run's emulator when you want it", "El emulador de Limited Run cuando quieras"),
  T("Hold Shift while the game starts. The Japanese game always plays there.", "Mantén Shift mientras arranca la partida. El juego japonés siempre se juega ahí."), "")], "three")}
<div class="cmp even bottom" style="margin-top:32px">{patcher_tabs()}{shot("steam-menu", T("Limited Run's language menu with the added languages", "El menú de idiomas de Limited Run con los idiomas añadidos"), both=True)}</div>
<p style="margin-top:24px">{T("Limited Run's saves and save states stay Limited Run's; the port keeps its own memory card next to them, in <code>Saved Games\\Limited Run Games\\Tomba\\TombiPort</code>, so Steam Cloud keeps it too.",
      "Las partidas y estados guardados de Limited Run siguen siendo de Limited Run; el port guarda su propia tarjeta de memoria junto a ellas, en <code>Saved Games\\Limited Run Games\\Tomba\\TombiPort</code>, así que Steam Cloud también la guarda.")}</p></section>
<section><h2>{T("Questions and bugs", "Dudas y fallos")}</h2>
<p>{T('Ask and report bugs in the <a href="https://steamcommunity.com/sharedfiles/filedetails/?id=3853886523">Steam guide</a>. After a problem, before playing again, copy the text of <code>tombi-port.log</code> and <code>steam_hook.log</code> from the <code>TombiPort</code> folder inside the game folder (they are rewritten at every start) and paste it with what happened and where.',
      'Pregunta y avisa de fallos en la <a href="https://steamcommunity.com/sharedfiles/filedetails/?id=3853896811">guía de Steam</a>. Tras un fallo, antes de volver a jugar, copia el texto de <code>tombi-port.log</code> y <code>steam_hook.log</code> de la carpeta <code>TombiPort</code> dentro de la carpeta del juego (se reescriben en cada arranque) y pégalo contando qué pasó y dónde.')}</p></section>"""


def patch_names():
    """The name tables of the improved translation: {disc text: new text} for items, events and places."""
    import json
    j = json.load(open(os.path.join(ROOT, "patches", "es_mejorada.tombipatch.json"), encoding="utf-8"))
    sub = j["menus"]["SYSTEM/D5SPSUB.BIN"]
    names = {}
    for k in ("itemNames", "eventNames", "placeNames"):
        names.update(sub[k])
    edits = sum(len(v) for v in j["edits"].values())
    return names, len(sub["itemNames"]), len(sub["eventNames"]), edits


def page_translation():
    """Page about the Spanish translation."""
    names, n_items, n_events, n_edits = patch_names()
    rows = [   # disc text (a key of the patch: the build fails if it is no longer there), what was wrong
        ("Daseo la medalla bronce", T("A typo in the disc's text.", "Una errata del texto del disco.")),
        ("Bolsa Cerbiablo marino", T("A typo (the enemies are Cerdiablos) and the wrong gender.", "Una errata (los enemigos son Cerdiablos) y el género equivocado.")),
        ("Hierb. curativ. p/Barón", T("Abbreviations spelled out.", "Abreviaturas escritas enteras.")),
        ("Idioma Enano Princip.", T("A cut word spelled out.", "Una palabra cortada, escrita entera.")),
        ("Comida x carburante", T("Checked against the Japanese title, which asks what \"feed fuel\" is.", "Contrastado con el título japonés, que pregunta qué es el «pienso-combustible».")),
        ("Coge dos de estos", T("A literal \"take two of these\"; the Japanese hint quotes a cold-medicine advert.", "Un «take two of these» literal; la pista japonesa cita un anuncio de antigripal.")),
        ("Gas flor melocotón", T("The Japanese title is about the shrunken pig, not about a gas.", "El título japonés habla del cerdito encogido, no de un gas.")),
        ("Medicina fría", T("\"Cold medicine\" translated word for word.", "«Cold medicine» traducido palabra por palabra.")),
        ("Letra", T("\"Letter\" as in mail, not as in alphabet.", "«Letter» de correo, no de abecedario.")),
        ("Bola", T("The weapon is a flail.", "El arma es un mangual.")),
        ("Bumerang madera", T("Spanish spelling and the missing \"de\".", "Grafía española y el «de» que faltaba.")),
        ("La caja PA", T("The game's points are AP everywhere else.", "Los puntos del juego son AP en todo lo demás.")),
        ("Gran panel de llave 1", T("It is a piece of a giant key.", "Es un trozo de una llave gigante.")),
        ("Presto, listo, ya", T("The usual Spanish phrase.", "La frase habitual en español.")),
        ("Tengo mucha hambre", T("More natural.", "Más natural.")),
    ]
    clean = lambda s: html.escape(" ".join(s.replace("\n", " ").split()))
    tr = "".join(f"<tr><td>{clean(a)}</td><td><b>{clean(names[a])}</b></td><td>{why}</td></tr>" for a, why in rows)
    pair = lambda a, b, cap: (f'<div class="pair">{shot(a, "Disco")}{shot(b, "Port, traducción mejorada")}</div>'
                              f'<p class="where">{cap}</p>')
    return f"""<h1 class="title">{T("The improved Spanish translation", "La traducción mejorada al español")}</h1>
<p class="subtitle">{T("What it changes, before and after.", "Qué cambia, antes y después.")}</p>
<section class="first"><p>{T("The Spanish text of the European disc has missing accents, shortened and abbreviated names, typos, and lines that drifted from the original. The improved translation fixes them, checking the doubtful ones against the Japanese script. It ships with the port as a patch applied when the game starts: your disc is never changed.",
      "El texto en español del disco europeo tiene tildes que faltan, nombres acortados y abreviados, erratas y frases que se alejaron del original. La traducción mejorada los corrige, contrastando los dudosos con el guion japonés. Viene con el port como un parche que se aplica al arrancar el juego: tu disco no se modifica nunca.")}</p>
<div class="stat"><div><b>{n_events}</b><span>{T("event names revised", "nombres de eventos revisados")}</span></div>
<div><b>{n_items}</b><span>{T("item and place names revised", "nombres de objetos y lugares revisados")}</span></div>
<div><b>{n_edits}</b><span>{T("dialogue and title entries in the patch", "entradas de diálogos y títulos en el parche")}</span></div></div>
<p style="margin-top:14px">{T("Turn it on: choose <b>Español</b> as the game language, then <b>Play → Text patch → Improved translation (bundled)</b> on PC or <b>Improved Spanish translation</b> on Android. On the 3DS it is built in.",
      "Para activarla: elige <b>Español</b> como idioma del juego y luego <b>Jugar → Parche de texto → Traducción mejorada (incluida)</b> en PC o <b>Traducción mejorada</b> en Android. En la 3DS viene integrada.")}</p></section>
<section><h2>{T("Side by side", "Lado a lado")}</h2>
<p class="lead">{T("The same moments of the game in Spanish: as the disc has them, and in the port with the improved translation.",
                   "Los mismos momentos del juego en español: tal como vienen en el disco, y en el port con la traducción mejorada.")}</p>
{pair("tr-talk-disc", "tr-talk-new", "La primera frase del juego: signos de apertura y comas en su sitio.")}
{pair("tr-load-disc", "tr-load-new", "La pantalla de carga: «No hay Tombi guardados» pasa a «No hay partidas guardadas», y los botones se explican en español.")}
{pair("tr-menu-disc", "tr-menu-new", "El menú de Select: «Elmto» y «Evento» pasan a «Objetos» y «Eventos».")}
{pair("tr-events-disc", "tr-events-new", "La lista de eventos del juego: cambian cinco de estos siete títulos.")}
<p>Los rótulos dibujados (CARGANDO, CARGAR, las pestañas del menú) tienen su propia página: <a href="improvements.html#graphics">gráficos en español</a>.</p></section>
<section><h2>{T("Before and after", "Antes y después")}</h2>
<p class="lead">{T("A few of the changes, with the reason for each (the names are in Spanish, as in the game).", "Algunos de los cambios, con el motivo de cada uno.")}</p>
<div class="scroll"><table class="wide"><tr><th>{T("Disc", "Disco")}</th><th>{T("Improved", "Mejorada")}</th><th>{T("Why", "Por qué")}</th></tr>{tr}</table></div></section>"""


# The zoom out slider: (picture, letterboxed without the zoom?, name, line under it).  One picture per room, the port at
# level 4: the nearer levels are its own lower middle part, pixel for pixel (compared, 2026-12-27), so site.js only
# scales it.  The pre-rendered rooms lose their two black bars as soon as the zoom is on.  The Village first, the pre-rendered rooms last (the user).
ZOOM = [
    ("zo-village", 0, ("Village", "Aldea"),
     ("The first hills of the game, with more scenery loaded on every side.", "Las primeras colinas del juego, con más escenario cargado por todos los lados.")),
    ("zo-phoenix", 0, ("Phoenix Mountain", "Montaña del Fénix"),
     ("Half way up: the rock overhead, with its hollows, shows up to its top step.", "A media subida: la roca de encima, con sus huecos, se ve hasta su escalón más alto.")),
    ("zo-flowers", 0, ("Forest of 100 Flowers", "Bosque de las 100 flores"),
     ("The balloon trees go on well above the edge of the screen.", "Los árboles de globos siguen bastante por encima del borde de la pantalla.")),
    ("zo-charity", 0, ("Charity Square", "Plaza de la caridad"),
     ("More of the treetops, another dwarf on the left and the stone wall on the right.", "Más copas de los árboles, otro enano a la izquierda y el muro de piedra a la derecha.")),
    ("zo-mushroom", 0, ("Mushroom Forest", "Bosque de las setas"),
     ("The chest on top of the big mushroom, cut off by the edge at the game's own distance.", "El cofre de lo alto de la seta grande, que a la distancia normal queda cortado por el borde.")),
    ("zo-jungle", 0, ("Masakari Jungle", "Jungla Masakari"),
     ("The palm trees whole, and one more warrior waiting on the right.", "Las palmeras enteras y otro guerrero que espera a la derecha.")),
    ("zo-mansion", 0, ("Haunted Mansion", "Mansión encantada"),
     ("The west side: the upper walkway and the grass roofs, before climbing.", "El lado oeste: la pasarela de arriba y los tejados de hierba, antes de subir.")),
    ("zo-crossing", 0, ("Y Crossing", "Cruce en Y"),
     ("The walls down to their edges and the sky above them.", "Los muros hasta el borde y el cielo por encima.")),
    ("zo-castle", 1, ("Iron Castle entrance", "Entrada del Castillo de Hierro"),
     ("The top of the castle, the flags and the start of the chains: the original picture ends below them, and the port draws the rest.",
      "Lo alto del castillo, las banderas y el arranque de las cadenas: la imagen original acaba más abajo, y el resto lo dibuja el port.")),
    ("zo-tower", 1, ("Clock Tower entrance", "Entrada de la Torre del Reloj"),
     ("The top of the tower and the treetops come into view.", "Asoman lo alto de la torre y las copas de los árboles.")),
]


def zoom_view():
    """View that compares the camera's distances."""
    tabs = "".join(f'<button type="button"{" class=\"on\"" if i == 0 else ""} data-bars="{bars}" data-img="{PRE}media/{n}.webp" data-where="{T(*where)}">{T(*name)}</button>'
                   for i, (n, bars, name, where) in enumerate(ZOOM))
    snaps = "".join(f'<button type="button" data-r="{16 * k}">{k or T("Off", "No")}</button>' for k in range(5))
    return f"""<section id="zoomout"><h2>{T("Zoom out: move the camera away", "Alejar cámara: échala hacia atrás")}</h2>
<p>{T("The same moment at 16:9, from the game's own distance to level 4. Drag the handle: the yellow frame is what you would see without the zoom. In the game, L2 turns it on and off.",
      "El mismo momento a 16:9, desde la distancia normal del juego hasta el nivel 4. Arrastra el control: el marco amarillo es lo que verías sin alejar la cámara. En la partida, L2 lo activa y lo quita.")}</p>
<div class="uw zo">
<div class="uw-tabs">{tabs}</div>
<div class="uw-stage"><img src="{PRE}media/{ZOOM[0][0]}.webp" width="1600" height="900" loading="lazy" alt="{T("The game with the camera further away", "El juego con la cámara más lejos")}" class="uw-img"><div class="zo-bar t"></div><div class="zo-bar b"></div><div class="uw-frame"></div><span class="uw-label"></span></div>
<input class="uw-range" type="range" min="0" max="64" value="0" step="1" aria-label="{T("Camera distance", "Distancia de la cámara")}">
<div class="uw-snaps">{snaps}</div>
<p class="where uw-where">{T(*ZOOM[0][3])}</p>
</div>
<p>{T("A few pre-rendered rooms keep their size, with black bars around: there is nothing drawn for them yet.",
      "Algunas salas prerrenderizadas mantienen su tamaño, con barras negras alrededor: todavía no tienen nada dibujado.")}</p>
<p>{T("Turn it on:", "Para activarlo:")} <b>{T("Graphics & performance → Picture → Zoom out", "Gráficos y rendimiento → Imagen → Alejar cámara")}</b>.</p></section>"""


def page_graphics():
    """Page "Graphics"."""
    pair = lambda a, b, cap: (f'<div class="pair">{shot(a, T("The disc's graphic", "Gráfico del disco"))}'
                              f'{shot(b, T("Redrawn by the port", "Redibujado por el port"))}</div><p class="where">{cap}</p>')
    def asset(n, old, new, cap):
        """Pair of pictures: original and redrawn."""
        img = lambda v, alt: f'<div><img src="{PRE}media/asset-{n}-{v}.webp" alt="{alt}" loading="lazy"></div>'
        return (f'<div class="assets">{img("disc", old)}<span aria-hidden="true">→</span>{img("new", new)}</div>'
                f'<p class="where">{cap}</p>')
    keys = lambda n, cap: (f'<div class="pair">{shot("keys-%s-disc" % n, T("The disc", "El disco"), both=True)}'
                           f'{shot("keys-%s-new" % n, T("Port, keyboard keys", "Port, teclas del teclado"), both=True)}</div>'
                           f'<p class="where">{cap}</p>')
    ws = lambda n, cap: (f'<div class="pair">{shot("ws-%s-off" % n, T("16:9 with the disc\'s picture alone", "16:9 solo con la imagen del disco"))}'
                         f'{shot("ws-%s-on" % n, T("16:9 with the generated sides", "16:9 con los lados generados"))}</div><p class="where">{cap}</p>')
    return f"""<h1 class="title">{T("Before and after", "Antes y después")}</h1>
<p class="subtitle">{T("Things the port improves over the original game, each with its comparison.", "Cosas que el port mejora respecto al juego original, cada una con su comparativa.")}</p>
<ul class="jump"><li><a href="#backdrops">{T("Wider pre-rendered rooms", "Salas prerrenderizadas más anchas")}</a></li>
<li><a href="#ultrawide">{T("Ultrawide (work in progress)", "Ultrapanorámico (en desarrollo)")}</a></li>
<li><a href="#zoomout">{T("Zoom out", "Alejar cámara")}</a></li>
<li><a href="#order">{T("Word order", "Orden de las palabras")}</a></li>
<li><a href="#graphics">{T("Spanish graphics", "Gráficos en español")}</a></li>
<li><a href="#keys">{T("Keyboard keys on screen", "Teclas del teclado en pantalla")}</a></li></ul>
<section id="backdrops"><h2>{T("Pre-rendered rooms, widened pixel by pixel", "Salas prerrenderizadas, ensanchadas píxel a píxel")}</h2>
<p>{T("Many rooms of the game are not 3D: their background is one fixed picture made for a 4:3 TV. On a wide screen there is simply nothing past its edges. For each of these rooms the port draws the missing sides itself, at run time, from the picture's own pixels: textures are rebuilt from the picture's texels, walls and floors go on along their perspective, and the light is matched row by row to the edge. Nothing is mirrored or stretched, and each room was reviewed by hand before it was turned on.",
      "Muchas salas del juego no son 3D: su fondo es una imagen fija hecha para una tele 4:3. En una pantalla ancha, sencillamente no hay nada más allá de sus bordes. Para cada una de esas salas el port dibuja él mismo los lados que faltan, al vuelo, a partir de los píxeles de la propia imagen: las texturas se reconstruyen con los téxeles del fondo, paredes y suelos continúan siguiendo su perspectiva, y la luz se iguala fila a fila con la del borde. No se refleja ni se estira nada, y cada sala se revisó a mano antes de activarla.")}</p>
<p class="lead">{T("As with the Spanish graphics, the new sides are not in the download: they are computed from your own disc the first time you enter a room and then kept in a cache.",
                   "Igual que los gráficos en español, los lados nuevos no van en la descarga: se calculan a partir de tu propio disco la primera vez que entras en una sala y luego se guardan en una caché.")}</p>
{ws("blossom", T("Dwarf Village in blossom", "Aldea de los Enanos en flor"))}
{ws("pier", T("Baccus Pier: trunks, leaves and light rays go on to both sides.", "Embarcadero Baco: troncos, hojas y rayos de luz continúan a ambos lados."))}
{ws("hall", T("The treasure hall: the side walls continue along the room's perspective.", "La sala del tesoro: las paredes laterales continúan siguiendo la perspectiva de la sala."))}
{ws("strange", T("Small Strange Room: brick walls and ivy drawn from the picture's colours.", "Cuarto extraño: muros de ladrillo y hiedra dibujados con los colores de la imagen."))}
<p>{T("Turn it on:", "Para activarlo:")} <b>{T("Graphics & performance → Picture → 16:9, 21:9, 32:9 or Auto", "Gráficos y rendimiento → Imagen → 16:9, 21:9, 32:9 o Auto")}</b>.</p></section>
<section id="ultrawide"><h2>{T("Ultrawide: drag the screen wider", "Ultrapanorámico: estira la pantalla")} <span class="wip">{T("work in progress", "en desarrollo")}</span></h2>
<p>{T("The same moment of the game, from the original 4:3 picture to a 32:9 monitor. Drag the handle (or pick a shape) and see how much more of the room the port shows. Everything outside the 4:3 frame is drawn by the port from your own disc.",
      "El mismo momento del juego, desde la imagen 4:3 original hasta un monitor 32:9. Arrastra el control (o elige un formato) y mira cuánto más de la sala enseña el port. Todo lo que queda fuera del marco 4:3 lo dibuja el port a partir de tu propio disco.")}</p>
<div class="uw">
<div class="uw-tabs"><button type="button" class="on" data-cx="0.5" data-img="{PRE}media/uw-pier.webp" data-where="{T("Baccus Pier: the flooded forest fills the whole screen.", "Embarcadero Baco: el bosque inundado llena toda la pantalla.")}">{T("Baccus Pier", "Embarcadero Baco")}</button><button type="button" data-cx="0.268" data-img="{PRE}media/uw-village.webp" data-where="{T("The Village, at the very start of the game. The camera stops on the left where the drawn village ends.", "La Aldea, al principio del juego. La cámara se para a la izquierda donde acaba el dibujo de la aldea.")}">{T("Village", "Aldea")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-lake.webp" data-where="{T("Baccus Lake, seen from above: the water, the trees and their reflections go on past the map's edges.", "Lago Baco, visto desde arriba: el agua, los árboles y sus reflejos siguen más allá de los bordes del mapa.")}">{T("Baccus Lake", "Lago Baco")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-hidden.webp" data-where="{T("Hidden Village: the mountain's slopes and the sky continue on both sides.", "Aldea Oculta: las laderas de la montaña y el cielo continúan por los dos lados.")}">{T("Hidden Village", "Aldea Oculta")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-dwarf-pure.webp" data-where="{T("The purified Dwarf Village, seen from above: grass and blossom trees go on past the map's edges.", "La Aldea de los Enanos purificada, vista desde arriba: la hierba y los árboles en flor siguen más allá de los bordes del mapa.")}">{T("Dwarf Village, purified", "Aldea de los Enanos purificada")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-clock-entrance.webp" data-where="{T("Clock Tower entrance: more trees of different shapes and heights on both sides.", "Entrada de la Torre del Reloj: más árboles de distintas formas y alturas a los dos lados.")}">{T("Clock Tower entrance", "Entrada de la Torre del Reloj")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-clock-bell.webp" data-where="{T("The Clock Tower's bell room: the landscape behind the columns carries on to both sides.", "La sala de la campana de la Torre del Reloj: el paisaje de detrás de las columnas continúa por los dos lados.")}">{T("Clock Tower bell room", "Sala de la campana")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-clock-gears.webp" data-where="{T("The Clock Tower's gears: the big wheels are completed past the picture's edges.", "Los engranajes de la Torre del Reloj: las grandes ruedas se completan más allá de los bordes de la imagen.")}">{T("Clock Tower gears", "Engranajes de la Torre del Reloj")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-castle-entrance.webp" data-where="{T("Iron Castle entrance: sky, grass and the castle's chains on both sides.", "Entrada del Castillo de Hierro: cielo, hierba y las cadenas del castillo a los dos lados.")}">{T("Iron Castle entrance", "Entrada del Castillo de Hierro")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-castle-main.webp" data-where="{T("The Iron Castle's main room: the end walls come towards you with their windows and railings.", "La sala principal del Castillo de Hierro: las paredes de los extremos avanzan hacia ti con sus ventanas y barandillas.")}">{T("Iron Castle main room", "Sala principal del Castillo")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-castle-right.webp" data-where="{T("The Iron Castle's rooms, with their walls continued.", "Las salas del Castillo de Hierro, con sus paredes continuadas.")}">{T("Iron Castle rooms", "Salas del Castillo")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-castle-engine.webp" data-where="{T("The Iron Castle's engine room: the pipes turn and rise, and the iron walls go on to both sides.", "La sala de máquinas del Castillo de Hierro: las tuberías giran y suben, y las paredes de hierro siguen por los dos lados.")}">{T("Iron Castle engine room", "Sala de máquinas del Castillo")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-crossing.webp" data-where="{T("The Y Crossing: each wall turns and runs on along the path with its own bricks.", "El Cruce en Y: cada muro gira y sigue junto al camino con sus propios ladrillos.")}">{T("Y Crossing", "Cruce en Y")}</button><button type="button" data-cx="0.5" data-img="{PRE}media/uw-hut.webp" data-where="{T("The Witch's Hut: behind the rafters the hut goes on, with shelves, books, jars and a clay chimney.", "La Cabaña de la Bruja: detrás de las vigas la cabaña continúa, con estanterías, libros, tarros y una chimenea de barro.")}">{T("Witch's Hut", "Cabaña de la Bruja")}</button></div>
<div class="uw-stage"><img src="{PRE}media/uw-pier.webp" alt="{T("The game at 32:9", "El juego a 32:9")}" class="uw-img"><div class="uw-mask l"></div><div class="uw-mask r"></div><div class="uw-frame"><span class="uw-label">4:3</span></div></div>
<input class="uw-range" type="range" min="1333" max="3556" value="1333" step="1" aria-label="{T("Screen shape", "Formato de pantalla")}">
<div class="uw-snaps"><button type="button" data-r="1333">4:3</button><button type="button" data-r="1778">16:9</button><button type="button" data-r="2333">21:9</button><button type="button" data-r="3556">32:9</button></div>
<p class="where uw-where">{T("Baccus Pier: the flooded forest fills the whole screen.", "Embarcadero Baco: el bosque inundado llena toda la pantalla.")}</p>
</div>
<p>{T("Not every room reaches 32:9 yet: in some, the sides still show black or flat colour, and those are being drawn and checked one by one.",
      "Todavía no todas las salas llegan a 32:9: en algunas los lados siguen saliendo negros o de un color plano, y se están dibujando y revisando una a una.")}</p>
<p>{T("Turn it on:", "Para activarlo:")} <b>{T("Graphics & performance → Picture → 21:9, 32:9 or Auto", "Gráficos y rendimiento → Imagen → 21:9, 32:9 o Auto")}</b>.</p></section>
{zoom_view()}
<section id="order"><h2>{T("Word order that fits the language", "Un orden de palabras que encaja con el idioma")}</h2>
<p>{T("When Tomba gets an item, the game builds the message from two pieces in the English order: the item's name, then the verb. In Spanish that gives \"Campana centenaria Ganada\". The port lets a translation put the verb first, so the improved Spanish translation says \"Obtienes Campana centenaria\". Spanish is the first language to use it; the others will follow.",
      "Cuando Tombi consigue un objeto, el juego monta el mensaje con dos piezas en el orden del inglés: el nombre del objeto y luego el verbo. En español eso da «Campana centenaria Ganada». El port permite que una traducción ponga el verbo delante, así que la traducción mejorada dice «Obtienes Campana centenaria». El español es el primer idioma que lo usa; los demás llegarán.")}</p>
<div class="pair">{shot("order-disc", T("Disc (Spanish)", "Disco (español)"))}{shot("order-new", T("Port, improved translation", "Port, traducción mejorada"))}</div></section>
<section id="graphics"><h2>{T("Spanish graphics, drawn by code", "Gráficos en español, dibujados por código")}</h2>
<p class="lead">{T("Signs the Spanish version left in English, redrawn in Spanish without shipping a single pixel.",
                   "Rótulos que la versión española dejó en inglés, redibujados en español sin distribuir ni un píxel.")}</p>
<p>{T("Some of the game's texts are not text but pictures: the loading sign, the LOAD / SAVE badges of the memory card screens, the tabs and buttons of the Select menu. The Spanish version of the disc kept several of them in English or cut them short. The port draws them again in Spanish.",
  "Algunos textos del juego no son texto sino dibujos: el rótulo de carga, las placas LOAD / SAVE de las pantallas de la tarjeta de memoria, las pestañas y botones del menú de Select. La versión española del disco dejó varios en inglés o los recortó. El port los vuelve a dibujar en español.")}</p>
<div class="box"><p><b>{T("Scripts, not pixels", "Código, no píxeles")}</b></p>
<p>{T("None of these pictures is in the download. When the game starts in Spanish, the port builds them with code from the graphics of your own disc: it samples the colours and the style of the signs that are already there and draws the new words to match. That is why they look like the original ones, and why the project never has to distribute the game's art.",
      "Ninguno de estos dibujos está en la descarga. Cuando el juego arranca en español, el port los construye por código a partir de los gráficos de tu propio disco: toma los colores y el estilo de los rótulos que ya están ahí y dibuja las palabras nuevas a juego. Por eso se parecen a los originales, y por eso el proyecto nunca tiene que distribuir el arte del juego.")}</p></div>
<p>{T("They are on whenever the game language is Spanish; nothing to turn on.", "Están activos siempre que el idioma del juego es el español; no hay nada que activar.")}</p>
<p class="lead">{T("The sprites themselves, as the game holds them in video memory: the disc's on the left, the port's on the right, with the same palette.",
                   "Los sprites tal cual, como el juego los tiene en memoria de vídeo: a la izquierda el del disco, a la derecha el del port, con la misma paleta.")}</p>
{asset("loading", "NOW LOADING", "CARGANDO", T("The loading sign. A, G, N, D and O are cut from the disc's own letters; C and R are drawn in the same style.", "El rótulo de carga. A, G, N, D y O salen de las letras del propio disco; C y R se dibujan con el mismo estilo."))}
{asset("load", "LOAD", "CARGAR", T("The title of the memory card screen when loading.", "El título de la pantalla de la tarjeta de memoria al cargar."))}
{asset("save", "SAVE", "GUARDAR", T("The same title when saving.", "El mismo título al guardar."))}
{asset("tryagain", "TRY AGAIN", "VUELVE A INTENTARLO", T("The game over prompt: the disc's letters reused and recoloured, the missing ones painted to match.", "El aviso de fin de partida: letras del disco reutilizadas y recoloreadas, y las que faltan pintadas a juego."))}
<p class="lead" style="margin-top:22px">{T("And in the game: the Select menu, with the same text on both sides.", "Y dentro del juego: el menú de Select, con el mismo texto en los dos lados.")}</p>
{pair("gfx-sub-disc", "gfx-sub-new", T("The Select menu: the tab \"Elmto.\" becomes \"Objetos\" and the button \"Usar elmto\" becomes \"Usar objeto\".", "El menú de Select: la pestaña «Elmto.» pasa a «Objetos» y el botón «Usar elmto» a «Usar objeto»."))}

<h3 style="margin-top:28px">{T("A whole font from nine languages", "Una fuente completa a partir de nueve idiomas")}</h3>
<p>{T("Those words are not typed with a font: the disc only holds the finished labels, one set per language. To write \"Objetos\" the port collects the letters the original artist drew across the labels of all nine languages (the \"O b j e\" come from the Swedish \"Objekt\"), and the letters no language uses were drawn by hand in the same style. The result is a complete alphabet in the two letterings of the menu, the wooden planks and the leaves, with accents, digits and punctuation: 130 characters each.",
      "Esas palabras no están escritas con una fuente: el disco solo trae los rótulos ya hechos, un juego por idioma. Para escribir «Objetos» el port reúne las letras que dibujó el artista original en los rótulos de los nueve idiomas (la «O b j e» sale del «Objekt» sueco), y las letras que ningún idioma usa se han dibujado a mano con el mismo estilo. El resultado es un alfabeto completo en las dos rotulaciones del menú, la de los tablones y la de las hojas, con tildes, cifras y puntuación: 130 caracteres en cada una.")}</p>
<p>{T("Try it here: type anything and see it in both letterings.", "Pruébala aquí: escribe lo que quieras y míralo en las dos rotulaciones.")}</p>
<div class="fontbox"><label for="fonttry">{T("Your text", "Tu texto")}</label>
<input id="fonttry" type="text" maxlength="40" value="{T("Tomba! 100 % matched", "¡Tombi! Ñu y pingüino")}" autocomplete="off" spellcheck="false">
<div class="fontout"><figure><div class="plank" data-font-out></div><figcaption>{T("Plank lettering (the tabs)", "Rotulación de los tablones (las pestañas)")}</figcaption></figure>
<figure><div class="leaf" data-font-out></div><figcaption>{T("Leaf lettering (the buttons)", "Rotulación de las hojas (los botones)")}</figcaption></figure></div></div>
<p class="where">{T("In the game: PC launcher, Play → Quick options → Select menu labels (game in Spanish) rewrites the five tabs and the three buttons with your own words.",
                   "En el juego: launcher de PC, Jugar → Opciones rápidas → Rótulos del menú Select (juego en español) reescribe las cinco pestañas y los tres botones con tus propias palabras.")}</p>
</section>
<section id="keys"><h2>{T("The keys you press, on screen", "Las teclas que pulsas, en pantalla")}</h2>
<p>{T("Playing with the keyboard, the original game still shows PlayStation buttons: a sign that says \"the □ button\" does not tell you which key that is. The port draws the key itself, in the style of the game's own buttons, with the key you have assigned: letters as your keyboard layout prints them, arrows as arrow keys, and named keys such as Enter, Ctrl or Space written out in full. The texts change with them: \"button\" becomes \"key\", and the hints that explained the PlayStation's controls point at the keys.",
      "Jugando con teclado, el juego original sigue mostrando botones de PlayStation: un cartel que dice «el botón □» no te dice qué tecla es. El port dibuja la propia tecla, con el estilo de los botones del juego y la tecla que tengas asignada: las letras como las imprime tu distribución de teclado, las flechas como teclas de flecha, y las teclas con nombre como Intro, Ctrl o Espacio escritas enteras. Los textos cambian con ellas: «botón» pasa a «tecla», y las pistas que explicaban los controles de la PlayStation señalan las teclas.")}</p>
<p class="lead">{T("The American disc, Tomba!, as it shows these screens and with the keyboard keys.",
                   "El disco europeo, Tombi!, con la traducción mejorada, tal como muestra estas pantallas y con las teclas del teclado.")}</p>
{keys("title", T("The title screen: Start is always the Enter key.", "La pantalla de título: Start es siempre la tecla Intro."))}
{keys("sign", T("The first sign of the village.", "El primer cartel de la aldea."))}
{keys("save", T("Saving at a save point.", "Al guardar en un punto de guardado."))}
{keys("config", T("Options → Config menu.", "Opciones → Ver y ajustar controles."))}
{keys("card", T("The memory card screen.", "La pantalla de la tarjeta de memoria."))}
<p>{T("Turn it on:", "Para activarlo:")} <b>{T("Controls → Button icons → Keyboard (the keys in use)", "Controles → Iconos de botones → Teclado (las teclas asignadas)")}</b>. {T("With <b>Auto</b> the port switches to the keys whenever the keyboard is the last thing you used.", "Con <b>Auto</b> el port cambia a las teclas en cuanto el teclado es lo último que has usado.")}</p>
</section>"""


def page_faq():
    """Page "Questions"."""
    q = [
        (T("Which discs work?", "¿Qué discos sirven?"),
         T("<p>The American Tomba! (<code>SCUS-94236</code>), the European Tombi! (<code>SCES-01331</code> or <code>SCES-01330</code>, Rev 1 and Rev 0) and the Japanese Ore! Tomba (<code>SLPS-01144</code>) on PC, Android and the experimental Switch version; the 3DS takes the European Rev 1 disc. Tomba! 2 is another game.</p>",
           "<p>El Tombi! europeo (<code>SCES-01331</code> o <code>SCES-01330</code>, Rev 1 y Rev 0), el Tomba! americano (<code>SCUS-94236</code>) y el Ore! Tomba japonés (<code>SLPS-01144</code>) en PC, Android y la versión experimental de Switch; la 3DS usa el disco europeo Rev 1. Tombi! 2 es otro juego.</p>")),
        (T("Do you provide the game?", "¿Dais el juego?"),
         T("<p>No. Nothing of the game is in the downloads or in the repository: the port reads everything from the image of your own disc.</p>",
           "<p>No. No hay nada del juego en las descargas ni en el repositorio: el port lo lee todo de la imagen de tu propio disco.</p>")),
        (T("Is this an emulator?", "¿Es un emulador?"),
         T("<p>No. It is the game's own code, decompiled to C and built as a program for each system, with the PlayStation's graphics, sound and disc functions written anew. That is why it can go widescreen or draw more frames than the console did.</p>",
           "<p>No. Es el código del propio juego, decompilado a C y compilado como programa para cada sistema, con las funciones de gráficos, sonido y disco de la PlayStation escritas de nuevo. Por eso puede ir en panorámico o dibujar más imágenes que la consola.</p>")),
        (T("Which file formats can I add?", "¿Qué formatos de archivo puedo añadir?"),
         T("<p><code>.bin</code> + <code>.cue</code>, <code>.iso</code>, <code>.img</code>, <code>.chd</code>, and <code>.zip</code> or <code>.7z</code> archives. A <code>.rar</code> has to be extracted first.</p>",
           "<p><code>.bin</code> + <code>.cue</code>, <code>.iso</code>, <code>.img</code>, <code>.chd</code>, y archivos <code>.zip</code> o <code>.7z</code>. Un <code>.rar</code> hay que extraerlo antes.</p>")),
        (T("Can I use my emulator save?", "¿Puedo usar mi partida del emulador?"),
         T("<p>Yes: <b>Play → Saves → Import save…</b> on PC, <b>Disc → Import save</b> on Android. It reads memory cards (.mcd, .mcr, .mc, .srm, .gme, .vgs…) and single saves (.mcs, .ps1, .mcb, .psv).</p>",
           "<p>Sí: <b>Jugar → Partidas → Importar partida…</b> en PC, <b>Disco → Importar partida</b> en Android. Lee tarjetas de memoria (.mcd, .mcr, .mc, .srm, .gme, .vgs…) y partidas sueltas (.mcs, .ps1, .mcb, .psv).</p>")),
        (T("Can I move my save between PC, Android and 3DS?", "¿Puedo pasar mi partida entre PC, Android y 3DS?"),
         T("<p>Yes. It is one file, <code>tombi_mc0.mcd</code>, the same everywhere: export it on one device and import it on the other (on the 3DS it is <code>sdmc:/3ds/tombi/tombi_mc0.mcd</code>).</p>",
           "<p>Sí. Es un solo archivo, <code>tombi_mc0.mcd</code>, igual en todas partes: expórtalo en un dispositivo e impórtalo en el otro (en la 3DS es <code>sdmc:/3ds/tombi/tombi_mc0.mcd</code>).</p>")),
        (T("How do I play in Spanish with the improved translation?", "¿Cómo juego en español con la traducción mejorada?"),
         T("<p>Choose <b>Español</b> as the game language; on PC pick <b>Text patch → Improved translation (bundled)</b>, on Android turn on <b>Improved Spanish translation</b>. On the 3DS it is built in.</p>",
           "<p>Elige <b>Español</b> como idioma del juego; en PC selecciona <b>Parche de texto → Traducción mejorada (incluida)</b>, en Android activa <b>Traducción mejorada</b>. En la 3DS viene integrada.</p>")),
        (T("50 Hz or 60 Hz?", "¿50 Hz o 60 Hz?"),
         T("<p>50 Hz is the speed of the European game. 60 Hz plays like the American and Japanese versions: the same game logic, 60 times a second. The frame rate option is separate: it only makes the picture smoother.</p>",
           "<p>50 Hz es la velocidad del juego europeo. 60 Hz se juega como las versiones americana y japonesa: la misma lógica, 60 veces por segundo. La opción de imágenes por segundo es aparte: solo hace la imagen más fluida.</p>")),
        (T("Does it work on an Old 3DS?", "¿Funciona en una Old 3DS?"),
         T("<p>Yes, with a few things turned down (22 kHz sound, frames skipped when it falls behind). A New 3DS is recommended. See the <a href='3ds.html'>3DS page</a>.</p>",
           "<p>Sí, con algunas cosas rebajadas (sonido a 22 kHz, se saltan imágenes cuando va justa). Se recomienda una New 3DS. Mira la <a href='3ds.html'>página de 3DS</a>.</p>")),
        (T("The game does not start on Linux", "El juego no arranca en Linux"),
         T("<p>The game is a 32-bit program: install the 32-bit libraries listed in <a href='getting-started.html'>Getting started</a>.</p>",
           "<p>El juego es un programa de 32 bits: instala las bibliotecas de 32 bits que aparecen en <a href='getting-started.html'>Instalación</a>.</p>")),
        (T("How do I report a problem?", "¿Cómo aviso de un problema?"),
         T(f"<p>Open an <a href='{REPO}/issues'>issue on GitHub</a> and attach the log: <b>Copy log</b> at the bottom of the PC launcher, or <b>App → View last log</b> on Android. Say which room you were in and what you did.</p>",
           f"<p>Abre una <a href='{REPO}/issues'>incidencia en GitHub</a> y adjunta el registro: <b>Copiar el registro</b> en la parte inferior del launcher de PC, o <b>App → Ver último registro</b> en Android. Di en qué sala estabas y qué hiciste.</p>")),
        (T("Does it cost anything?", "¿Cuesta algo?"),
         T("<p>No. It is a free project and its source code is open under the MIT licence. Tomba! belongs to its owners; you need your own copy of the game.</p>",
           "<p>No. Es un proyecto gratuito y su código fuente es abierto, con licencia MIT. Tombi! pertenece a sus dueños; necesitas tu propia copia del juego.</p>")),
    ]
    return f"""<h1 class="title">FAQ</h1>
<p class="subtitle">{T("Answers about discs, saves, languages and problems.", "Respuestas sobre discos, partidas, idiomas y problemas.")}</p>
<section class="first">{faq(q)}</section>"""


def page_decomp():
    """Page about the decompilation."""
    rows = [("Tombi! · " + T("Europe", "Europa"), "SCES-01331 / SCES-01330", "100 %"), ("Tomba! · USA", "SCUS-94236", "100 %"),
            ("Ore! Tomba · " + T("Japan", "Japón"), "SLPS-01144", "100 %")]
    tr = "".join(f"<tr><td>{a}</td><td><code>{b}</code></td><td><b>{c}</b></td></tr>" for a, b, c in rows)
    return f"""<h1 class="title">{T("The decompilation", "La decompilación")}</h1>
<p class="subtitle">{T("Where the port comes from.", "De dónde sale el port.")}</p>
<section class="first"><p>{T("A matching decompilation rewrites a game's machine code as C that, built with the compiler the developers used in 1997, gives back exactly the same bytes as the disc. It is the proof that the C does what the game does.",
  "Una decompilación exacta reescribe el código máquina de un juego en C que, compilado con el compilador que usaron sus desarrolladores en 1997, devuelve exactamente los mismos bytes que el disco. Es la prueba de que el C hace lo mismo que el juego.")}</p>
<div class="scroll"><table><tr><th>{T("Release", "Versión")}</th><th>{T("Serial", "Código")}</th><th>{T("Code matched", "Código exacto")}</th></tr>{tr}</table></div>
<p>{T("The three retail releases are complete since November 2026: the engine, the 20 area programs, the menus and Sony's library code. One source tree builds them all. Demos and prototypes are in progress:",
      "Las tres versiones comerciales están completas desde noviembre de 2026: el motor, los 20 programas de área, los menús y el código de biblioteca de Sony. Un solo árbol de código las compila todas. Las demos y prototipos siguen en curso:")}
<a href="https://decomp.dev/afsenovilla/Tombi-Decomp">decomp.dev</a>.</p></section>
<section><h2>{T("What it made possible", "Lo que ha hecho posible")}</h2>
{cards([
 (T("The native port", "El port nativo"), T("The same C, built for Windows, Linux, Android and Nintendo 3DS.", "El mismo C, compilado para Windows, Linux, Android y Nintendo 3DS."), ""),
 (T("Cut content", "Contenido recortado"), T("Unused rooms, lines and events found in the code and the data, documented and partly restored.", "Salas, frases y eventos sin usar encontrados en el código y los datos, documentados y en parte restaurados."), ""),
 (T("Prototypes compared", "Prototipos comparados"), T("Demo discs and a 1998 beta studied function by function.", "Discos de demostración y una beta de 1998 estudiados función a función."), "")], "three")}
<p style="margin-top:16px">{T("Source code, documentation and how to contribute:", "Código fuente, documentación y cómo colaborar:")} <a href="{REPO}">GitHub</a> ·
<a href="{REPO}/blob/master/docs/CUT_CONTENT.md">{T("cut content", "contenido recortado")}</a> ·
<a href="{REPO}/blob/master/docs/wiki/Builds.md">{T("list of builds", "lista de versiones")}</a></p></section>"""


PAGES = [("index", ("Home", "Inicio"), page_home), ("getting-started", ("Getting started", "Instalación"), page_start),
         ("features", ("Features", "Funciones"), page_features),
         ("achievements", ("Achievements", "Logros"), page_achievements), ("second-screen", ("Two screens", "Dos pantallas"), page_screens),
         ("launchers", ("Launchers", "Launchers"), page_launchers),
         ("controls", ("Controls", "Controles"), page_controls),
         ("3ds", ("3DS", "3DS"), page_3ds), ("steam", ("Steam", "Steam"), page_steam), ("translation", ("", "Traducción"), page_translation),
         ("improvements", ("Before & after", "Mejoras"), page_graphics),      # Spanish only: no English page
         ("faq", ("FAQ", "FAQ"), page_faq),
         ("decomp", ("Decompilation", "Decompilación"), page_decomp)]


def render(slug, title, body):
    """Whole page with its menu."""
    nav = "".join(f'<a href="{s}.html"{" class=on aria-current=page" if s == slug else ""}>{T(*t)}</a>'
                  for s, t, _ in PAGES if T(*t))
    twin = slug if all(all(t) for s, t, _ in PAGES if s == slug) else "index"      # a page of one language: the other's home
    other = f'{PRE}{T("es/", "")}{twin}.html'
    name = T("Tomba! port", "Tombi! port")
    full = name if slug == "index" else f"{title} | {name}"
    desc = T("Tomba! (Tombi! in Europe) as a native program for Windows, Linux, Android and Nintendo 3DS: widescreen, high frame rates, nine languages. Free; bring your own disc.",
             "Tombi! (Tomba!) como programa nativo para Windows, Linux, Android y Nintendo 3DS: panorámico, más imágenes por segundo, nueve idiomas. Gratis; el disco lo pones tú.")
    return f"""<!doctype html>
<html lang="{LANG}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{full}</title><meta name="description" content="{desc}">
<meta property="og:title" content="{full}"><meta property="og:description" content="{desc}">
<meta property="og:image" content="https://afsenovilla.github.io/Tombi-Decomp/media/hero.webp"><meta name="theme-color" content="#0c1c13">
<link rel="alternate" hreflang="{T('es', 'en')}" href="{other}"><link rel="icon" type="image/png" href="{PRE}favicon.png?v={STAMP}"><link rel="apple-touch-icon" href="{PRE}favicon.png?v={STAMP}">
<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Baloo+2:wght@600;800&family=Nunito:ital,wght@0,400;0,700;1,400&display=swap" rel="stylesheet">
<link rel="stylesheet" href="{PRE}site.css?v={STAMP}"></head><body>
<a class="skip" href="#main">{T("Skip to the content", "Saltar al contenido")}</a>
<header><div class="wrap"><nav aria-label="{T('Pages', 'Páginas')}">{nav}</nav>
<a class="lang" href="{other}" lang="{T('es', 'en')}">{T("Español", "English")}</a></div></header>
<main id="main" class="wrap">{body}</main>
<footer><div class="wrap"><p>{T("A free, non-commercial project. Tomba! / Tombi! is © Whoopee Camp / Sony Computer Entertainment. No game data is distributed here: you need your own copy of the game.",
"Un proyecto gratuito y sin ánimo de lucro. Tombi! / Tomba! es © Whoopee Camp / Sony Computer Entertainment. Aquí no se distribuye ningún dato del juego: necesitas tu propia copia.")}</p>
<p>{T("AI tools helped build parts of this project.", "Partes de este proyecto se han hecho con ayuda de herramientas de IA.")} · <a href="{REPO}">GitHub</a> ·
{T("Source code under the MIT licence", "Código fuente con licencia MIT")}</p></div></footer>
<script src="{PRE}site.js?v={STAMP}" defer></script></body></html>
"""


def check(out):
    """Checks the pages' links."""
    bad = 0
    for d, _, files in os.walk(out):
        for f in files:
            if not f.endswith(".html"):
                continue
            t = open(os.path.join(d, f), encoding="utf-8").read()
            for ref in re.findall(r'(?:href|src)="([^"#]+)(?:#[^"]*)?"', t) + re.findall(r"href='([^'#]+)'", t):
                if re.match(r"https?:", ref):
                    continue
                if not os.path.exists(os.path.normpath(os.path.join(d, ref.split("?")[0]))):
                    print(f"BROKEN {os.path.relpath(os.path.join(d, f), out)}: {ref}")
                    bad += 1
    for n in list(site_models.SHEETS) + ["tomba-2d-" + c for c in site_models.PANTS]:       # (named only in site.js)
        for f in site_models.files(n):
            if not os.path.exists(os.path.join(out, "media", "m3d", f)):
                print(f"MISSING media/m3d/{f}: tools/site_models.py")
                bad += 1
    print("links and pictures: OK" if not bad else f"{bad} broken")
    return bad


def main():
    """Writes the website."""
    global LANG, PRE, VERSION, STAMP
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "site"))
    ap.add_argument("--version", default=open(os.path.join(ROOT, "VERSION")).read().strip())
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    VERSION = a.version
    # the stylesheet's and the script's address changes with their content: a browser never pairs a new page with
    # the old files it has cached
    import hashlib
    STAMP = hashlib.sha1(b"".join(open(os.path.join(ROOT, "site", f), "rb").read() for f in ("site.css", "site.js"))).hexdigest()[:8]
    os.makedirs(os.path.join(a.out, "es"), exist_ok=True)
    for f in ("site.css", "site.js"):
        shutil.copy(os.path.join(ROOT, "site", f), a.out)
    for f in ("logo.png", "logo_us.png"):         # Tomba! on the English pages, Tombi! on the Spanish ones (the user, 2026-12-27)
        shutil.copy(os.path.join(ROOT, "docs", f), a.out)
    # the port's own icon (the pig nose on blue: tools/icons/port.png, the PC exe's), also as /favicon.ico
    shutil.copy(os.path.join(ROOT, "tools", "icons", "port.png"), os.path.join(a.out, "favicon.png"))
    shutil.copy(os.path.join(ROOT, "tools", "icons", "port.ico"), os.path.join(a.out, "favicon.ico"))
    open(os.path.join(a.out, ".nojekyll"), "w").close()
    for LANG, PRE, sub in (("en", "", ""), ("es", "../", "es")):
        for slug, title, fn in PAGES:
            if not T(*title):
                stale = os.path.join(a.out, sub, slug + ".html")
                if os.path.exists(stale):
                    os.remove(stale)
                continue
            with open(os.path.join(a.out, sub, slug + ".html"), "w", encoding="utf-8") as f:
                f.write(render(slug, T(*title), fn()))
    print(f"{sum(bool(x) for _, t, _ in PAGES for x in t)} pages in {os.path.relpath(a.out, ROOT)}")
    if a.check:
        sys.exit(1 if check(a.out) else 0)


if __name__ == "__main__":
    main()
