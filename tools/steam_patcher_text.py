# -*- coding: utf-8 -*-
"""The Steam patcher's texts in the other languages (tools/steam_patcher.py has the English ones, TEXT).

The patcher shows the language Windows is in (the user, 2026-12-13): steam_patcher.ui_language() picks one of these
by the user's interface language; a key missing here falls back to English.  Keys and {0} / {1} placeholders as in
TEXT.  Names of Limited Run's things (its menu, its emulator, its HD movies), "Steam", "Steam Cloud" and folder names
stay as they are.
"""

import shader_presets

TEXTS = {
    "es": {
        "intro": "El botón Jugar de Steam sigue abriendo el menú de Limited Run. Al empezar la partida desde él, "
                 "en lugar del emulador de Limited Run se abre el port nativo de Tombi, a pantalla completa, con "
                 "las opciones de abajo, y sus logros llegan a Steam. El menú de idiomas de Limited Run muestra "
                 "además el inglés, el neerlandés, el sueco y el danés del disco europeo, y el ruso (traducción "
                 "de fans). No se cambia ningún archivo del juego. Mantén pulsado Mayús al empezar la partida "
                 "para jugar en el emulador de Limited Run; el juego japonés también se juega en él.",
        "intro.short": "El botón Jugar de Steam sigue abriendo el menú de Limited Run; la partida que empiezas desde él se juega en el port nativo de Tombi. No se cambia ningún archivo del juego.",
        "tab.game": "Juego", "tab.videos": "Vídeos", "tab.picture": "Imagen",
        "folder": "Carpeta del juego", "change": "Cambiar…", "patch": "Parchear", "repatch": "Volver a parchear",
        "restore": "Restaurar el original",
        "none": "No se ha encontrado Tomba! Special Edition en las bibliotecas de Steam. Elige su carpeta con "
                "\"Cambiar…\".",
        "notgame": "Esta carpeta no es la de Tomba! Special Edition (no tiene gamedef.xml ni Tomba.exe).",
        "st.original": "Sin parchear: el juego se juega en el emulador de Limited Run.",
        "st.patched": "Parcheado: las partidas que empiezas desde el menú de Limited Run se juegan en el port "
                      "(versión del hook {0}).",
        "st.legacy": "Una versión anterior de este parcheador sustituyó Tomba.exe. Vuelve a parchear o restaura el "
                     "original para recuperarlo.",
        "st.broken": "Parcheado, pero falta {0}. Vuelve a parchear.",
        "st.foreign": "Hay un version.dll en la carpeta del juego que no es de este parcheador (¿otro mod?). "
                      "Quítalo primero.",
        "ok.patch": "Listo. Abre Tomba! desde Steam y elige el idioma en el menú de Limited Run como siempre.",
        "ok.restore": "Restaurado: el juego vuelve a jugarse en el emulador de Limited Run.",
        "err.busy": "No se puede escribir {0}: cierra el juego y vuelve a intentarlo.",
        "err.perm": "No hay permiso para escribir en la carpeta del juego. Abre el parcheador como administrador.",
        "err.payload": "Faltan archivos del parcheador ({0}). Vuelve a descargarlo.",
        "err.other": "Error: {0}",
        "pick": "Elige la carpeta de Tomba! (steamapps/common/Tomba!)",
        "options": "Opciones",
        "o.wide": "Panorámico (la forma de tu pantalla)",
        "o.wide.tip": "La imagen ocupa la forma de tu pantalla (16:9, 16:10, ultrapanorámica…) en lugar del 4:3 de "
                      "PlayStation con franjas negras a los lados: las salas se ven más anchas. Los trozos que faltan "
                      "de las salas se sacan de tu copia del juego al parchear (la barra de progreso), así que no se "
                      "descarga nada del juego.\nDesactivado: la imagen 4:3 original.",
        "o.es": "Traducción al español mejorada",
        "o.es.tip": "Se usa cuando eliges español en el menú de Limited Run: una traducción revisada de los textos "
                    "del juego (tildes y eñes, nombres coherentes, diálogos corregidos).\nDesactivada: el texto en "
                    "español original del juego.",
        "o.gfx": "Gráficos redibujados",
        "o.gfx.tip": "Los gráficos del propio juego que llevan palabras (NOW LOADING, LOAD / SAVE, TRY AGAIN…) "
                     "redibujados en francés, alemán, italiano, neerlandés, español, portugués, sueco y danés; en "
                     "inglés ya están.",
        "o.videos": "Vídeos:",
        "v.hd": "Vídeos HD de Limited Run",
        "o.fixvid": "Corregir la errata inglesa del vídeo",
        "o.fixvid.tip": "El vídeo HD en inglés del anciano de 100 años dice \"Kuma Pigs\" (en el juego son \"Koma "
                        "Pigs\"). Al parchear se hace una copia corregida en TombiPort\\videos y se reproduce esa; el "
                        "archivo de Limited Run no se toca.",
        "v.subs": "Vídeos originales con subtítulos",
        "v.disc": "Vídeos originales",
        "o.videos.tip": "HD: los vídeos remasterizados de Limited Run, con sus subtítulos incrustados. Los que no "
                        "remasterizaron se reproducen del disco con los subtítulos del port.\nOriginales con "
                        "subtítulos: los vídeos del disco, el del anciano de 100 años con subtítulos en el idioma del "
                        "juego y en la letra de Limited Run.\nOriginales: los vídeos del disco tal cual.",
        "o.sqpix": "Píxeles cuadrados en panorámico",
        "o.sqpix.tip": "Apagado, la imagen tiene la forma de una tele antigua, como en la PlayStation. Encendido, cada píxel del juego es cuadrado.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Espera a la pantalla antes de mostrar cada imagen, así no se ve partida. Desactivado responde algo antes, pero la imagen puede cortarse al moverse.",
        "o.fastload": "Carga rápida",
        "o.fastload.tip": "El port lee los archivos del juego al instante, pero el juego sigue dando un paso por fotograma para cargar cada archivo, así que una sala tardaba dos o tres segundos tras la pantalla NOW LOADING. Con esto activado los archivos se cargan en uno o dos fotogramas y la sala siguiente aparece enseguida. Desactivado: la carga del original, con su pantalla NOW LOADING.",
        "o.ach": "Mostrar los logros al desbloquearlos",
        "o.ach.tip": "Steam solo dibuja su aviso de logro en la ventana de Limited Run, que está oculta mientras "
                     "juegas en el port, así que no lo verías. Con esto activado, el port muestra uno propio: el "
                     "nombre y el icono del logro que da Steam, en el idioma de Steam, con el sonido de Steam.\nLos "
                     "logros se desbloquean en Steam igualmente; desactívalo si prefieres jugar sin avisos.",
        "o.res": "Resolución interna:",
        "o.res.tip": "La nitidez con que se dibuja el 3D. 1x es la resolución de la propia PlayStation; cada paso más "
                     "lo dibuja más nítido y pide más a la tarjeta gráfica. 4x va bien con una pantalla 1080p; 8x, "
                     "con una 4K.",
        "o.crt": "Filtro CRT:",
        "c.off": "No",
        "c.scanlines": "Líneas de barrido",
        "c.aperture": "Rejilla de apertura",
        "c.tv": "TV (curva)",
        "o.aa": "Antialiasing:",
        "o.tf": "Filtrado de texturas:",
        "t.off": "Original (nítido)",
        "t.bilinear": "Suavizado",
        "t.3d": "Suavizado, solo 3D",
        "o.fx.tip": "El aspecto de la imagen. Filtro CRT: las líneas de barrido de un monitor; la rejilla de apertura añade las franjas de color de un Trinitron; TV es un televisor doméstico, con máscara de ranuras y pantalla curva. El antialiasing suaviza los bordes del 3D: FXAA es ligero (necesita resolución interna de 2x o más); SSAA dibuja al doble de la resolución interna y la promedia (más pesado). El filtrado suaviza las texturas; solo 3D deja nítidos los sprites 2D.",
        "o.fps": "Imágenes por segundo:",
        "f.auto": "Auto (las de la pantalla)",
        "f.off": "Igual que el juego",
        "o.fps.tip": "Cuántas imágenes por segundo muestra el port. Auto se ajusta a tu pantalla: las versiones europeas van a 50 pasos por segundo (la velocidad de la consola PAL) y, en una pantalla de 60 Hz o más, las imágenes intermedias se interpolan, así que el movimiento es fluido en vez de dar un tirón cada pocos fotogramas. El juego mantiene su velocidad. Igual que el juego muestra una imagen por paso (la del original, que da tirones en pantallas de 60 Hz en las versiones europeas).",
        "o.prompts": "Iconos de botones en los textos:",
        "o.prompts.tip": "Los botones que muestran los textos y tutoriales del juego (\"pulsa ✕\"…). Automático los "
                         "cambia al mando o al teclado que hayas usado por última vez.",
        "p.auto": "Automático (el último que hayas usado)", "p.keyboard": "Teclado (las teclas configuradas)",
        "pregen": "Preparando archivos a partir del juego (el vídeo corregido, las imágenes panorámicas de las "
                  "salas, las imágenes de los logros)…",
        "pregen.n": "Preparando archivos a partir del juego: el vídeo corregido, las imágenes panorámicas de las "
                    "salas, las imágenes de los logros ({0} de {1})…",
        "pregen.fail": "{0} de {1} archivos no se han podido preparar ahora. Vuelve a parchear para intentarlo otra "
                       "vez (las imágenes de las salas también se hacen la primera vez que entras en ellas).",
        "o.note": "Tus partidas y estados guardados de Limited Run siguen siendo de Limited Run; el port guarda su "
                  "propia tarjeta de memoria junto a ellos (Saved Games\\Limited Run Games\\Tomba\\TombiPort), así "
                  "que Steam Cloud también la guarda.",
        "lang.fr": "Francés", "lang.de": "Alemán", "lang.it": "Italiano", "lang.nl": "Neerlandés",
        "lang.es": "Español", "lang.pt": "Portugués", "lang.se": "Sueco", "lang.dk": "Danés",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "Los mismos filtros que RetroArch: el pack GLSL oficial de libretro, que se descarga aparte (unos 27 MB). El shader elegido sustituye al filtro CRT y al FXAA de la pestaña Imagen. Pulsa «{0}» para usarlo.",
        "sh.dl": "Descargar shaders",
        "sh.redl": "Volver a descargar",
        "sh.dling": "Descargando los shaders… {0}",
        "sh.ok": "{0} shaders listos.",
        "sh.fail": "No se han podido descargar: {0}",
        "sh.needpatch": "Parchea primero el juego: los shaders se guardan en su carpeta TombiPort.",
        "sh.on": "Usar un shader",
        "sh.cur": "Selección recomendada",
        "sh.fav": "Favoritos",
        "sh.all": "Todos los shaders",
        "sh.favnone": "Aún no tienes favoritos: elige un shader y pulsa «☆ Añadir a favoritos».",
        "sh.addfav": "☆ Añadir a favoritos",
        "sh.unfav": "★ Quitar de favoritos",
        "sh.allpick": "Otro de los {0} shaders…",
        "sh.prev": "Vista previa con tu juego",
        "sh.params": "Ajustes del shader",
        "sh.reset": "Valores por defecto",
        "sh.noparams": "Este shader no tiene ajustes.",
        "sh.busy": "Generando la vista previa…",
        "sh.noprev": "Sin vista previa: parchea primero el juego.",
        "sh.prevfail": "No se ha podido generar la vista previa.",
        "sh.off": "Ninguno",
        "shd.off": "La imagen sin shader.",
        "shd.pixel_aa": "Píxeles nítidos sin dientes de sierra. La elección de Retro Game Corps para PlayStation.",
        "shd.bandlimit": "Píxeles suavizados, sin parpadeo al moverse.",
        "shd.crt_1tap": "CRT ligero: líneas de barrido simples.",
        "shd.zfast": "CRT ligero con pantalla curva y convergencia (S-Video).",
        "shd.royale_pal": "crt-royale con la señal de un televisor PAL (r57shell): colores y sangrado de color del vídeo compuesto PAL. Muy pesado.",
        "shd.blurpi": "CRT suave, pensado para equipos modestos.",
        "shd.consumer": "Televisor doméstico, con máscara y curvatura. Pesado.",
        "shd.royale": "El CRT más completo. Muy pesado: solo para tarjetas gráficas potentes.",
        "heavy.1": "Ligero",
        "heavy.2": "Medio",
        "heavy.3": "Pesado",
    },
    "fr": {
        "intro": "Le bouton Jouer de Steam ouvre toujours le menu de Limited Run. Quand vous y lancez une partie, "
                 "c'est le portage natif de Tombi qui démarre à la place de l'émulateur de Limited Run, en plein "
                 "écran, avec les options ci-dessous, et ses succès arrivent dans Steam. Le menu des langues de "
                 "Limited Run propose aussi l'anglais, le néerlandais, le suédois et le danois du disque "
                 "européen, et le russe (traduction de fans). Aucun fichier du jeu n'est modifié. Maintenez Maj "
                 "au lancement de la partie pour jouer dans l'émulateur de Limited Run ; le jeu japonais s'y joue "
                 "aussi.",
        "intro.short": "Le bouton Jouer de Steam ouvre toujours le menu de Limited Run ; la partie lancée depuis ce menu tourne dans le portage natif de Tombi. Aucun fichier du jeu n'est modifié.",
        "tab.game": "Jeu", "tab.videos": "Vidéos", "tab.picture": "Image",
        "folder": "Dossier du jeu", "change": "Changer…", "patch": "Patcher", "repatch": "Patcher à nouveau",
        "restore": "Rétablir l'original",
        "none": "Tomba! Special Edition est introuvable dans les bibliothèques Steam. Choisissez son dossier avec "
                "« Changer… ».",
        "notgame": "Ce dossier n'est pas celui de Tomba! Special Edition (pas de gamedef.xml ni de Tomba.exe).",
        "st.original": "Non patché : le jeu tourne dans l'émulateur de Limited Run.",
        "st.patched": "Patché : les parties lancées depuis le menu de Limited Run tournent dans le portage (version "
                      "du hook {0}).",
        "st.legacy": "Une version précédente de ce patcheur avait remplacé Tomba.exe. Patchez à nouveau ou rétablissez "
                     "l'original pour le remettre.",
        "st.broken": "Patché, mais {0} est absent. Patchez à nouveau.",
        "st.foreign": "Le dossier du jeu contient un version.dll qui n'est pas celui de ce patcheur (un autre mod ?). "
                      "Retirez-le d'abord.",
        "ok.patch": "Terminé. Lancez Tomba! depuis Steam et choisissez la langue dans le menu de Limited Run comme "
                    "d'habitude.",
        "ok.restore": "Rétabli : le jeu tourne de nouveau dans l'émulateur de Limited Run.",
        "err.busy": "Impossible d'écrire {0} : fermez le jeu et réessayez.",
        "err.perm": "Pas d'autorisation d'écrire dans le dossier du jeu. Lancez le patcheur en tant "
                    "qu'administrateur.",
        "err.payload": "Des fichiers du patcheur manquent ({0}). Téléchargez-le à nouveau.",
        "err.other": "Erreur : {0}",
        "pick": "Choisissez le dossier de Tomba! (steamapps/common/Tomba!)",
        "options": "Options",
        "o.wide": "Écran large (la forme de votre écran)",
        "o.wide.tip": "L'image prend la forme de votre écran (16:9, 16:10, ultra-large…) au lieu du 4:3 de la "
                      "PlayStation avec des bandes noires sur les côtés : les salles sont montrées plus larges. Les "
                      "morceaux de salles en plus sont fabriqués à partir de votre copie du jeu pendant le patch (la "
                      "barre de progression) : rien du jeu n'est téléchargé.\nDésactivé : l'image 4:3 d'origine.",
        "o.es": "Traduction espagnole améliorée",
        "o.es.tip": "Utilisée quand l'espagnol est choisi dans le menu de Limited Run : une traduction revue des "
                    "textes du jeu (accents et ñ, noms cohérents, dialogues corrigés).\nDésactivée : le texte espagnol "
                    "d'origine du jeu.",
        "o.gfx": "Graphismes redessinés",
        "o.gfx.tip": "Les graphismes du jeu qui contiennent des mots (NOW LOADING, LOAD / SAVE, TRY AGAIN…) redessinés "
                     "en français, allemand, italien, néerlandais, espagnol, portugais, suédois et danois ; l'anglais "
                     "les a déjà.",
        "o.videos": "Vidéos :",
        "v.hd": "Vidéos HD de Limited Run",
        "o.fixvid": "Corriger la coquille anglaise de la cinématique",
        "o.fixvid.tip": "La vidéo HD anglaise du vieil homme de 100 ans dit « Kuma Pigs » (« Koma Pigs » dans le jeu). "
                        "Une copie corrigée est faite dans TombiPort\\videos pendant le patch et lue à sa place ; le "
                        "fichier de Limited Run n'est pas modifié.",
        "v.subs": "Vidéos d'origine sous-titrées",
        "v.disc": "Vidéos d'origine",
        "o.videos.tip": "HD : les vidéos remastérisées de Limited Run, sous-titres incrustés. Celles qu'ils n'ont pas "
                        "remastérisées sont lues depuis le disque avec les sous-titres du portage.\nOrigine "
                        "sous-titrées : les vidéos du disque, celle du vieil homme de 100 ans sous-titrée dans la "
                        "langue du jeu avec la police de Limited Run.\nOrigine : les vidéos du disque telles quelles.",
        "o.sqpix": "Pixels carrés en écran large",
        "o.sqpix.tip": "Désactivé, l'image a la forme qu'elle avait sur un vieux téléviseur, comme sur la PlayStation. Activé, chaque pixel du jeu est carré.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Attend l'écran avant d'afficher chaque image, qui n'est donc jamais coupée. Désactivée, la réponse est un peu plus rapide, mais l'image peut se déchirer en mouvement.",
        "o.fastload": "Chargement rapide",
        "o.fastload.tip": "Le port lit les fichiers du jeu instantanément, mais le jeu prend encore une étape par image pour charger chaque fichier : une salle prenait deux à trois secondes derrière l'écran NOW LOADING. Activé, les fichiers se chargent en une ou deux images et la salle suivante apparaît aussitôt. Désactivé : le chargement de l'original, écran NOW LOADING compris.",
        "o.ach": "Afficher les succès quand vous les débloquez",
        "o.ach.tip": "Steam n'affiche sa notification de succès que dans la fenêtre de Limited Run, cachée pendant "
                     "que le portage tourne : vous ne la verriez pas. Avec cette option, le portage affiche la sienne : "
                     "le nom et l'icône du succès donnés par Steam, dans la langue de Steam, avec le son de Steam.\n"
                     "Les succès se débloquent dans Steam dans tous les cas ; désactivez-la si vous préférez jouer "
                     "sans notifications.",
        "o.res": "Résolution interne :",
        "o.res.tip": "La netteté avec laquelle la 3D est dessinée. 1x est la résolution de la PlayStation ; chaque "
                     "cran au-dessus la rend plus nette et demande plus à la carte graphique. 4x convient à un écran "
                     "1080p, 8x à un écran 4K.",
        "o.crt": "Filtre CRT :",
        "c.off": "Non",
        "c.scanlines": "Lignes de balayage",
        "c.aperture": "Grille d'ouverture",
        "c.tv": "TV (incurvée)",
        "o.aa": "Anticrénelage :",
        "o.tf": "Filtrage des textures :",
        "t.off": "Original (net)",
        "t.bilinear": "Lissé",
        "t.3d": "Lissé, 3D seulement",
        "o.fx.tip": "L'aspect de l'image. Filtre CRT : les lignes de balayage d'un moniteur ; la grille d'ouverture ajoute les bandes de couleur d'un Trinitron ; TV est un téléviseur de salon, avec masque à fentes et écran incurvé. L'anticrénelage lisse les bords de la 3D : FXAA est léger (il faut une résolution interne de 2x ou plus), SSAA dessine au double de la résolution interne puis la réduit (plus lourd). Le filtrage lisse les textures ; 3D seulement garde les sprites 2D nets.",
        "o.fps": "Images par seconde :",
        "f.auto": "Auto (celles de l'écran)",
        "f.off": "Comme le jeu",
        "o.fps.tip": "Combien d'images par seconde le port affiche. Auto suit votre écran : les versions européennes tournent à 50 pas par seconde (la vitesse de la console PAL) et, sur un écran de 60 Hz ou plus, les images intermédiaires sont interpolées : le mouvement est fluide au lieu de saccader toutes les quelques images. Le jeu garde sa vitesse. Comme le jeu affiche une image par pas (celle de l'original, qui saccade sur un écran 60 Hz dans les versions européennes).",
        "o.prompts": "Icônes des boutons dans les textes :",
        "o.prompts.tip": "Les boutons montrés par les textes et tutoriels du jeu (« appuyez sur ✕ »…). Auto suit la "
                         "manette ou le clavier utilisé en dernier.",
        "p.auto": "Auto (le dernier utilisé)", "p.keyboard": "Clavier (les touches configurées)",
        "pregen": "Préparation de fichiers à partir du jeu (la vidéo corrigée, les images écran large des salles, les images des succès)…",
        "pregen.n": "Préparation de fichiers à partir du jeu : la vidéo corrigée, les images écran large des salles, "
                    "les images des succès ({0} sur {1})…",
        "pregen.fail": "{0} fichiers sur {1} n'ont pas pu être préparés. Patchez à nouveau pour réessayer (les images "
                       "des salles sont aussi faites à la première visite).",
        "o.note": "Vos sauvegardes et états sauvegardés de Limited Run restent ceux de Limited Run ; le portage garde "
                  "sa propre carte mémoire à côté (Saved Games\\Limited Run Games\\Tomba\\TombiPort), donc Steam "
                  "Cloud la conserve aussi.",
        "lang.fr": "Français", "lang.de": "Allemand", "lang.it": "Italien", "lang.nl": "Néerlandais",
        "lang.es": "Espagnol", "lang.pt": "Portugais", "lang.se": "Suédois", "lang.dk": "Danois",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "Les mêmes filtres que RetroArch : le pack GLSL officiel de libretro, téléchargé à part (environ 27 Mo). Le shader choisi remplace le filtre CRT et le FXAA de l'onglet Image. Cliquez sur « {0} » pour l'utiliser.",
        "sh.dl": "Télécharger les shaders",
        "sh.redl": "Télécharger à nouveau",
        "sh.dling": "Téléchargement des shaders… {0}",
        "sh.ok": "{0} shaders prêts.",
        "sh.fail": "Téléchargement impossible : {0}",
        "sh.needpatch": "Patchez d'abord le jeu : les shaders vont dans son dossier TombiPort.",
        "sh.on": "Utiliser un shader",
        "sh.cur": "Sélection recommandée",
        "sh.fav": "Favoris",
        "sh.all": "Tous les shaders",
        "sh.favnone": "Pas encore de favoris : choisissez un shader et cliquez sur « ☆ Ajouter aux favoris ».",
        "sh.addfav": "☆ Ajouter aux favoris",
        "sh.unfav": "★ Retirer des favoris",
        "sh.allpick": "Un autre des {0} shaders…",
        "sh.prev": "Aperçu avec votre jeu",
        "sh.params": "Réglages du shader",
        "sh.reset": "Valeurs par défaut",
        "sh.noparams": "Ce shader n'a pas de réglages.",
        "sh.busy": "Création de l'aperçu…",
        "sh.noprev": "Pas d'aperçu : patchez d'abord le jeu.",
        "sh.prevfail": "Impossible de créer l'aperçu.",
        "sh.off": "Aucun",
        "shd.off": "L'image sans shader.",
        "shd.pixel_aa": "Pixels nets sans crénelage. Le choix de Retro Game Corps pour la PlayStation.",
        "shd.bandlimit": "Pixels adoucis qui ne scintillent pas en mouvement.",
        "shd.crt_1tap": "CRT léger : de simples lignes de balayage.",
        "shd.zfast": "CRT léger avec écran incurvé et convergence (S-Vidéo).",
        "shd.royale_pal": "crt-royale alimenté par un signal de téléviseur PAL (r57shell) : les couleurs et le bavement du composite PAL. Très lourd.",
        "shd.blurpi": "CRT doux, conçu pour les machines modestes.",
        "shd.consumer": "Téléviseur grand public, avec masque et courbure. Lourd.",
        "shd.royale": "Le CRT le plus complet. Très lourd : cartes graphiques puissantes uniquement.",
        "heavy.1": "Léger",
        "heavy.2": "Moyen",
        "heavy.3": "Lourd",
    },
    "de": {
        "intro": "Steams Spielen-Knopf öffnet weiterhin das Menü von Limited Run. Startest du dort ein Spiel, "
                 "läuft statt des Emulators von Limited Run der native Tombi-Port, im Vollbild, mit den Optionen "
                 "unten, und seine Errungenschaften landen in Steam. Das Sprachmenü von Limited Run bietet "
                 "außerdem Englisch, Niederländisch, Schwedisch und Dänisch der europäischen Disc und Russisch "
                 "(Fan-Übersetzung) an. Keine Spieldatei wird verändert. Halte beim Spielstart Umschalt gedrückt, "
                 "um im Emulator von Limited Run zu spielen; das japanische Spiel läuft ebenfalls dort.",
        "intro.short": "Steams Spielen-Knopf öffnet weiterhin das Menü von Limited Run; das Spiel, das du dort startest, läuft in der nativen Tombi-Portierung. Keine Spieldatei wird verändert.",
        "tab.game": "Spiel", "tab.videos": "Videos", "tab.picture": "Bild",
        "folder": "Spielordner", "change": "Ändern…", "patch": "Patchen", "repatch": "Erneut patchen",
        "restore": "Original wiederherstellen",
        "none": "Tomba! Special Edition wurde in den Steam-Bibliotheken nicht gefunden. Wähle den Ordner mit "
                "„Ändern…“.",
        "notgame": "Dieser Ordner ist nicht der von Tomba! Special Edition (kein gamedef.xml oder Tomba.exe).",
        "st.original": "Nicht gepatcht: Das Spiel läuft im Emulator von Limited Run.",
        "st.patched": "Gepatcht: Im Menü von Limited Run gestartete Spiele laufen im Port (Hook-Version {0}).",
        "st.legacy": "Eine frühere Version dieses Patchers hat Tomba.exe ersetzt. Patche erneut oder stelle das "
                     "Original wieder her.",
        "st.broken": "Gepatcht, aber {0} fehlt. Patche erneut.",
        "st.foreign": "Im Spielordner liegt eine version.dll, die nicht von diesem Patcher stammt (ein anderer Mod?). "
                      "Entferne sie zuerst.",
        "ok.patch": "Fertig. Starte Tomba! über Steam und wähle die Sprache wie gewohnt im Menü von Limited Run.",
        "ok.restore": "Wiederhergestellt: Das Spiel läuft wieder im Emulator von Limited Run.",
        "err.busy": "{0} kann nicht geschrieben werden: Schließe das Spiel und versuche es erneut.",
        "err.perm": "Keine Schreibrechte im Spielordner. Starte den Patcher als Administrator.",
        "err.payload": "Dateien des Patchers fehlen ({0}). Lade ihn erneut herunter.",
        "err.other": "Fehler: {0}",
        "pick": "Wähle den Ordner von Tomba! (steamapps/common/Tomba!)",
        "options": "Optionen",
        "o.wide": "Breitbild (die Form deines Bildschirms)",
        "o.wide.tip": "Das Bild füllt die Form deines Bildschirms (16:9, 16:10, Ultrawide…) statt des 4:3 der "
                      "PlayStation mit schwarzen Balken an den Seiten: Die Räume werden breiter gezeigt. Die "
                      "zusätzlichen Raumteile werden beim Patchen aus deiner Kopie des Spiels erzeugt (der "
                      "Fortschrittsbalken), es wird nichts vom Spiel heruntergeladen.\nAus: das originale 4:3-Bild.",
        "o.es": "Verbesserte spanische Übersetzung",
        "o.es.tip": "Wird genutzt, wenn im Menü von Limited Run Spanisch gewählt ist: eine überarbeitete Übersetzung "
                    "der Spieltexte (Akzente und ñ, einheitliche Namen, korrigierte Dialoge).\nAus: der originale "
                    "spanische Text des Spiels.",
        "o.gfx": "Neu gezeichnete Grafiken",
        "o.gfx.tip": "Die Grafiken des Spiels mit Wörtern (NOW LOADING, LOAD / SAVE, TRY AGAIN…) neu gezeichnet auf "
                     "Französisch, Deutsch, Italienisch, Niederländisch, Spanisch, Portugiesisch, Schwedisch und "
                     "Dänisch; Englisch hat sie bereits.",
        "o.videos": "Filme:",
        "v.hd": "HD-Filme von Limited Run",
        "o.fixvid": "Englischen Tippfehler in der Zwischensequenz korrigieren",
        "o.fixvid.tip": "Der englische HD-Film des 100 Jahre alten Mannes sagt „Kuma Pigs“ (im Spiel „Koma Pigs“). "
                        "Beim Patchen wird in TombiPort\\videos eine korrigierte Kopie erstellt und stattdessen "
                        "abgespielt; die Datei von Limited Run bleibt unverändert.",
        "v.subs": "Originalfilme mit Untertiteln",
        "v.disc": "Originalfilme",
        "o.videos.tip": "HD: die remasterten Filme von Limited Run, Untertitel eingebrannt. Die nicht remasterten "
                        "laufen von der Disc mit den Untertiteln des Ports.\nOriginal mit Untertiteln: die Filme der "
                        "Disc, der des 100 Jahre alten Mannes mit Untertiteln in der Spielsprache in der Schrift von "
                        "Limited Run.\nOriginal: die Filme der Disc, wie sie sind.",
        "o.sqpix": "Quadratische Pixel im Breitbild",
        "o.sqpix.tip": "Aus: Das Bild hat die Form wie auf einem alten Fernseher, wie auf der PlayStation. An: Jeder Pixel des Spiels ist quadratisch.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Wartet auf den Bildschirm, bevor ein Bild gezeigt wird, damit es nie zerreißt. Ausgeschaltet reagiert das Spiel etwas schneller, aber bewegte Bilder können zerreißen.",
        "o.fastload": "Schnelles Laden",
        "o.fastload.tip": "Der Port liest die Spieldateien sofort, aber das Spiel braucht pro Datei immer noch einen Schritt pro Bild, so dass ein Raum zwei bis drei Sekunden hinter dem NOW-LOADING-Bildschirm brauchte. Damit laden die Dateien in ein bis zwei Bildern und der nächste Raum erscheint sofort. Aus: das Laden des Originals, mit dem NOW-LOADING-Bildschirm.",
        "o.ach": "Errungenschaften beim Freischalten anzeigen",
        "o.ach.tip": "Steam zeigt seine Errungenschafts-Meldung nur im Fenster von Limited Run, das versteckt ist, "
                     "während der Port läuft: Du würdest sie nicht sehen. Mit dieser Option zeigt der Port eine "
                     "eigene: Name und Symbol der Errungenschaft von Steam, in Steams Sprache, mit Steams Ton.\n"
                     "Freigeschaltet werden sie in Steam so oder so; schalte das aus, wenn du lieber ohne Meldungen "
                     "spielst.",
        "o.res": "Interne Auflösung:",
        "o.res.tip": "Wie scharf das 3D gezeichnet wird. 1x ist die Auflösung der PlayStation; jede Stufe höher "
                     "zeichnet schärfer und fordert die Grafikkarte mehr. 4x passt zu einem 1080p-Bildschirm, 8x zu "
                     "einem 4K-Bildschirm.",
        "o.crt": "CRT-Filter:",
        "c.off": "Aus",
        "c.scanlines": "Scanlines",
        "c.aperture": "Streifenmaske",
        "c.tv": "TV (gewölbt)",
        "o.aa": "Kantenglättung:",
        "o.tf": "Texturfilterung:",
        "t.off": "Original (scharf)",
        "t.bilinear": "Weich",
        "t.3d": "Weich, nur 3D",
        "o.fx.tip": "Wie das Bild aussieht. CRT-Filter: die Zeilen eines Monitors; die Streifenmaske fügt die Farbstreifen eines Trinitron hinzu; TV ist ein Fernseher mit Schlitzmaske und gewölbtem Bildschirm. Die Kantenglättung glättet die Kanten des 3D: FXAA ist leicht (braucht eine interne Auflösung ab 2x), SSAA zeichnet mit doppelter interner Auflösung und rechnet herunter (aufwendiger). Die Texturfilterung glättet die Texturen; nur 3D lässt die 2D-Sprites scharf.",
        "o.fps": "Bilder pro Sekunde:",
        "f.auto": "Auto (die des Bildschirms)",
        "f.off": "Wie das Spiel",
        "o.fps.tip": "Wie viele Bilder pro Sekunde der Port zeigt. Auto passt sich deinem Bildschirm an: die europäischen Versionen laufen mit 50 Schritten pro Sekunde (die Geschwindigkeit der PAL-Konsole), und auf einem Bildschirm mit 60 Hz oder mehr werden die Zwischenbilder interpoliert, so dass die Bewegung flüssig ist, statt alle paar Bilder zu ruckeln. Das Spiel behält seine Geschwindigkeit. Wie das Spiel zeigt ein Bild pro Schritt (wie das Original, das in den europäischen Versionen auf 60-Hz-Bildschirmen ruckelt).",
        "o.prompts": "Tastensymbole in den Texten:",
        "o.prompts.tip": "Die Tasten, die die Texte und Tutorials des Spiels zeigen („drücke ✕“…). Auto folgt dem "
                         "Controller oder der Tastatur, die du zuletzt benutzt hast.",
        "p.auto": "Auto (zuletzt benutzt)", "p.keyboard": "Tastatur (die belegten Tasten)",
        "pregen": "Dateien aus dem Spiel werden vorbereitet (der korrigierte Film, die Breitbildbilder der Räume, die Bilder der Erfolge)…",
        "pregen.n": "Dateien aus dem Spiel werden vorbereitet: der korrigierte Film, die Breitbildbilder der Räume, "
                    "die Bilder der Erfolge ({0} von {1})…",
        "pregen.fail": "{0} von {1} Dateien konnten jetzt nicht vorbereitet werden. Patche erneut, um es noch einmal "
                       "zu versuchen (die Raumbilder entstehen auch beim ersten Betreten).",
        "o.note": "Deine Spielstände und Savestates von Limited Run bleiben die von Limited Run; der Port hat seine "
                  "eigene Memory Card daneben (Saved Games\\Limited Run Games\\Tomba\\TombiPort), also sichert Steam "
                  "Cloud sie auch.",
        "lang.fr": "Französisch", "lang.de": "Deutsch", "lang.it": "Italienisch", "lang.nl": "Niederländisch",
        "lang.es": "Spanisch", "lang.pt": "Portugiesisch", "lang.se": "Schwedisch", "lang.dk": "Dänisch",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shader",
        "sh.hint": "Dieselben Filter wie in RetroArch: das offizielle GLSL-Paket von libretro, separat heruntergeladen (etwa 27 MB). Der gewählte Shader ersetzt den CRT-Filter und das FXAA des Reiters Bild. Klicke auf „{0}“, um ihn zu verwenden.",
        "sh.dl": "Shader herunterladen",
        "sh.redl": "Erneut herunterladen",
        "sh.dling": "Shader werden heruntergeladen… {0}",
        "sh.ok": "{0} Shader bereit.",
        "sh.fail": "Herunterladen fehlgeschlagen: {0}",
        "sh.needpatch": "Patche zuerst das Spiel: Die Shader kommen in seinen Ordner TombiPort.",
        "sh.on": "Shader verwenden",
        "sh.cur": "Empfohlen",
        "sh.fav": "Favoriten",
        "sh.all": "Alle Shader",
        "sh.favnone": "Noch keine Favoriten: Wähle einen Shader und klicke auf „☆ Zu Favoriten“.",
        "sh.addfav": "☆ Zu Favoriten",
        "sh.unfav": "★ Aus Favoriten entfernen",
        "sh.allpick": "Ein anderer der {0} Shader…",
        "sh.prev": "Vorschau mit deinem Spiel",
        "sh.params": "Shader-Einstellungen",
        "sh.reset": "Standardwerte",
        "sh.noparams": "Dieser Shader hat keine Einstellungen.",
        "sh.busy": "Vorschau wird erstellt…",
        "sh.noprev": "Keine Vorschau: Patche zuerst das Spiel.",
        "sh.prevfail": "Die Vorschau konnte nicht erstellt werden.",
        "sh.off": "Keiner",
        "shd.off": "Das Bild ohne Shader.",
        "shd.pixel_aa": "Scharfe Pixel ohne Treppenstufen. Die Wahl von Retro Game Corps für die PlayStation.",
        "shd.bandlimit": "Geglättete Pixel, die in Bewegung nicht flimmern.",
        "shd.crt_1tap": "Leichter CRT: einfache Scanlines.",
        "shd.zfast": "Leichter CRT mit gewölbtem Bildschirm und Konvergenz (S-Video).",
        "shd.royale_pal": "crt-royale mit dem Signal eines PAL-Fernsehers (r57shell): die Farben und das Farbbluten von PAL-Composite. Sehr anspruchsvoll.",
        "shd.blurpi": "Weicher CRT, für schwächere Hardware gemacht.",
        "shd.consumer": "Heimfernseher mit Maske und Wölbung. Anspruchsvoll.",
        "shd.royale": "Der vollständigste CRT. Sehr anspruchsvoll: nur für starke Grafikkarten.",
        "heavy.1": "Leicht",
        "heavy.2": "Mittel",
        "heavy.3": "Schwer",
    },
    "it": {
        "intro": "Il pulsante Gioca di Steam apre sempre il menu di Limited Run. Quando avvii la partita da lì, "
                 "al posto dell'emulatore di Limited Run parte il port nativo di Tombi, a schermo intero, con le "
                 "opzioni qui sotto, e i suoi obiettivi arrivano su Steam. Il menu delle lingue di Limited Run "
                 "propone anche l'inglese, l'olandese, lo svedese e il danese del disco europeo, e il russo "
                 "(traduzione dei fan). Nessun file del gioco viene modificato. Tieni premuto Maiusc all'avvio "
                 "della partita per giocare nell'emulatore di Limited Run; anche il gioco giapponese si gioca lì.",
        "intro.short": "Il pulsante Gioca di Steam apre sempre il menu di Limited Run; la partita avviata da lì gira nel port nativo di Tombi. Nessun file del gioco viene modificato.",
        "tab.game": "Gioco", "tab.videos": "Filmati", "tab.picture": "Immagine",
        "folder": "Cartella del gioco", "change": "Cambia…", "patch": "Applica la patch",
        "repatch": "Applica di nuovo", "restore": "Ripristina l'originale",
        "none": "Tomba! Special Edition non è stato trovato nelle librerie di Steam. Scegli la sua cartella con "
                "\"Cambia…\".",
        "notgame": "Questa cartella non è quella di Tomba! Special Edition (manca gamedef.xml o Tomba.exe).",
        "st.original": "Senza patch: il gioco gira nell'emulatore di Limited Run.",
        "st.patched": "Patch applicata: le partite avviate dal menu di Limited Run girano nel port (versione dell'hook "
                      "{0}).",
        "st.legacy": "Una versione precedente di questo patcher ha sostituito Tomba.exe. Applica di nuovo la patch o "
                     "ripristina l'originale.",
        "st.broken": "Patch applicata, ma manca {0}. Applica di nuovo.",
        "st.foreign": "Nella cartella del gioco c'è un version.dll che non è di questo patcher (un'altra mod?). "
                      "Rimuovilo prima.",
        "ok.patch": "Fatto. Avvia Tomba! da Steam e scegli la lingua nel menu di Limited Run come al solito.",
        "ok.restore": "Ripristinato: il gioco torna a girare nell'emulatore di Limited Run.",
        "err.busy": "Impossibile scrivere {0}: chiudi il gioco e riprova.",
        "err.perm": "Nessun permesso di scrittura nella cartella del gioco. Avvia il patcher come amministratore.",
        "err.payload": "Mancano file del patcher ({0}). Scaricalo di nuovo.",
        "err.other": "Errore: {0}",
        "pick": "Scegli la cartella di Tomba! (steamapps/common/Tomba!)",
        "options": "Opzioni",
        "o.wide": "Panoramico (la forma del tuo schermo)",
        "o.wide.tip": "L'immagine riempie la forma del tuo schermo (16:9, 16:10, ultrawide…) invece del 4:3 della "
                      "PlayStation con bande nere ai lati: le stanze si vedono più larghe. I pezzi in più delle "
                      "stanze vengono creati dalla tua copia del gioco durante la patch (la barra di avanzamento), "
                      "quindi non si scarica nulla del gioco.\nDisattivato: l'immagine 4:3 originale.",
        "o.es": "Traduzione spagnola migliorata",
        "o.es.tip": "Usata quando scegli lo spagnolo nel menu di Limited Run: una traduzione rivista dei testi del "
                    "gioco (accenti e ñ, nomi coerenti, dialoghi corretti).\nDisattivata: il testo spagnolo "
                    "originale del gioco.",
        "o.gfx": "Grafica ridisegnata",
        "o.gfx.tip": "La grafica del gioco che contiene parole (NOW LOADING, LOAD / SAVE, TRY AGAIN…) ridisegnata in "
                     "francese, tedesco, italiano, olandese, spagnolo, portoghese, svedese e danese; l'inglese la ha "
                     "già.",
        "o.videos": "Filmati:",
        "v.hd": "Filmati HD di Limited Run",
        "o.fixvid": "Correggi il refuso inglese del filmato",
        "o.fixvid.tip": "Il filmato HD inglese del vecchio di 100 anni dice \"Kuma Pigs\" (\"Koma Pigs\" nel gioco). "
                        "Durante la patch si crea una copia corretta in TombiPort\\videos, riprodotta al suo posto; il "
                        "file di Limited Run non viene modificato.",
        "v.subs": "Filmati originali con sottotitoli",
        "v.disc": "Filmati originali",
        "o.videos.tip": "HD: i filmati rimasterizzati di Limited Run, con i sottotitoli impressi. Quelli non "
                        "rimasterizzati partono dal disco con i sottotitoli del port.\nOriginali con sottotitoli: i "
                        "filmati del disco, quello del vecchio di 100 anni sottotitolato nella lingua del gioco con il "
                        "carattere di Limited Run.\nOriginali: i filmati del disco così come sono.",
        "o.sqpix": "Pixel quadrati in widescreen",
        "o.sqpix.tip": "Disattivato, l'immagine ha la forma che aveva su un vecchio televisore, come sulla PlayStation. Attivato, ogni pixel del gioco è quadrato.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Aspetta lo schermo prima di mostrare ogni immagine, che così non appare mai spezzata. Disattivato risponde un po' prima, ma l'immagine può spezzarsi in movimento.",
        "o.fastload": "Caricamento rapido",
        "o.fastload.tip": "Il port legge subito i file del gioco, ma il gioco impiega ancora un passo per fotogramma per caricare ogni file, così una stanza richiedeva due o tre secondi dietro la schermata NOW LOADING. Attivo: i file si caricano in uno o due fotogrammi e la stanza successiva appare subito. Disattivo: il caricamento dell'originale, schermata NOW LOADING compresa.",
        "o.ach": "Mostra gli obiettivi quando li sblocchi",
        "o.ach.tip": "Steam mostra la notifica degli obiettivi solo nella finestra di Limited Run, nascosta mentre "
                     "gira il port: non la vedresti. Con questa opzione il port ne mostra una sua: nome e icona "
                     "dell'obiettivo forniti da Steam, nella lingua di Steam, con il suono di Steam.\nGli obiettivi "
                     "si sbloccano su Steam in ogni caso; disattivala se preferisci giocare senza notifiche.",
        "o.res": "Risoluzione interna:",
        "o.res.tip": "Quanto è nitido il 3D. 1x è la risoluzione della PlayStation; ogni passo in più lo rende più "
                     "nitido e chiede di più alla scheda video. 4x va bene per uno schermo 1080p, 8x per uno 4K.",
        "o.crt": "Filtro CRT:",
        "c.off": "No",
        "c.scanlines": "Linee di scansione",
        "c.aperture": "Griglia di apertura",
        "c.tv": "TV (curva)",
        "o.aa": "Anti-aliasing:",
        "o.tf": "Filtro delle texture:",
        "t.off": "Originale (nitido)",
        "t.bilinear": "Morbido",
        "t.3d": "Morbido, solo 3D",
        "o.fx.tip": "L'aspetto dell'immagine. Filtro CRT: le linee di scansione di un monitor; la griglia di apertura aggiunge le strisce di colore di un Trinitron; TV è un televisore di casa, con maschera a fessure e schermo curvo. L'anti-aliasing ammorbidisce i bordi del 3D: FXAA è leggero (serve una risoluzione interna di 2x o più), SSAA disegna al doppio della risoluzione interna e la riduce (più pesante). Il filtro ammorbidisce le texture; solo 3D lascia nitidi gli sprite 2D.",
        "o.fps": "Fotogrammi al secondo:",
        "f.auto": "Auto (quelli dello schermo)",
        "f.off": "Come il gioco",
        "o.fps.tip": "Quante immagini al secondo mostra il port. Auto segue il tuo schermo: le versioni europee girano a 50 passi al secondo (la velocità della console PAL) e, su uno schermo da 60 Hz o più, le immagini intermedie vengono interpolate, così il movimento è fluido invece di scattare ogni pochi fotogrammi. Il gioco mantiene la sua velocità. Come il gioco mostra un'immagine per passo (quella dell'originale, che scatta sugli schermi a 60 Hz nelle versioni europee).",
        "o.prompts": "Icone dei pulsanti nei testi:",
        "o.prompts.tip": "I pulsanti mostrati dai testi e dai tutorial del gioco (\"premi ✕\"…). Auto segue il "
                         "controller o la tastiera usati per ultimi.",
        "p.auto": "Auto (l'ultimo usato)", "p.keyboard": "Tastiera (i tasti assegnati)",
        "pregen": "Preparazione dei file dal gioco (il filmato corretto, le immagini panoramiche delle stanze, le immagini degli obiettivi)…",
        "pregen.n": "Preparazione dei file dal gioco: il filmato corretto, le immagini panoramiche delle stanze, le "
                    "immagini degli obiettivi ({0} di {1})…",
        "pregen.fail": "{0} file su {1} non sono stati preparati. Applica di nuovo la patch per riprovare (le immagini "
                       "delle stanze si creano anche la prima volta che ci entri).",
        "o.note": "I tuoi salvataggi e stati salvati di Limited Run restano di Limited Run; il port tiene la sua "
                  "memory card accanto a loro (Saved Games\\Limited Run Games\\Tomba\\TombiPort), così anche Steam "
                  "Cloud la conserva.",
        "lang.fr": "Francese", "lang.de": "Tedesco", "lang.it": "Italiano", "lang.nl": "Olandese",
        "lang.es": "Spagnolo", "lang.pt": "Portoghese", "lang.se": "Svedese", "lang.dk": "Danese",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shader",
        "sh.hint": "Gli stessi filtri di RetroArch: il pacchetto GLSL ufficiale di libretro, scaricato a parte (circa 27 MB). Lo shader scelto sostituisce il filtro CRT e l'FXAA della scheda Immagine. Premi «{0}» per usarlo.",
        "sh.dl": "Scarica gli shader",
        "sh.redl": "Scarica di nuovo",
        "sh.dling": "Download degli shader… {0}",
        "sh.ok": "{0} shader pronti.",
        "sh.fail": "Impossibile scaricarli: {0}",
        "sh.needpatch": "Applica prima la patch al gioco: gli shader vanno nella sua cartella TombiPort.",
        "sh.on": "Usa uno shader",
        "sh.cur": "Consigliati",
        "sh.fav": "Preferiti",
        "sh.all": "Tutti gli shader",
        "sh.favnone": "Ancora nessun preferito: scegli uno shader e premi «☆ Aggiungi ai preferiti».",
        "sh.addfav": "☆ Aggiungi ai preferiti",
        "sh.unfav": "★ Togli dai preferiti",
        "sh.allpick": "Un altro dei {0} shader…",
        "sh.prev": "Anteprima con il tuo gioco",
        "sh.params": "Impostazioni dello shader",
        "sh.reset": "Valori predefiniti",
        "sh.noparams": "Questo shader non ha impostazioni.",
        "sh.busy": "Creazione dell'anteprima…",
        "sh.noprev": "Nessuna anteprima: applica prima la patch al gioco.",
        "sh.prevfail": "Impossibile creare l'anteprima.",
        "sh.off": "Nessuno",
        "shd.off": "L'immagine senza shader.",
        "shd.pixel_aa": "Pixel nitidi senza scalettature. La scelta di Retro Game Corps per PlayStation.",
        "shd.bandlimit": "Pixel ammorbiditi che non sfarfallano in movimento.",
        "shd.crt_1tap": "CRT leggero: semplici linee di scansione.",
        "shd.zfast": "CRT leggero con schermo curvo e convergenza (S-Video).",
        "shd.royale_pal": "crt-royale con il segnale di un televisore PAL (r57shell): i colori e le sbavature del composito PAL. Molto pesante.",
        "shd.blurpi": "CRT morbido, pensato per hardware modesto.",
        "shd.consumer": "Televisore domestico, con maschera e curvatura. Pesante.",
        "shd.royale": "Il CRT più completo. Molto pesante: solo schede grafiche potenti.",
        "heavy.1": "Leggero",
        "heavy.2": "Medio",
        "heavy.3": "Pesante",
    },
    "pt": {
        "intro": "O botão Jogar do Steam continua a abrir o menu da Limited Run. Quando começas o jogo a partir "
                 "dele, em vez do emulador da Limited Run arranca o port nativo de Tombi, em ecrã inteiro, com as "
                 "opções abaixo, e as suas conquistas chegam ao Steam. O menu de idiomas da Limited Run mostra "
                 "também o inglês, o neerlandês, o sueco e o dinamarquês do disco europeu, e o russo (tradução de "
                 "fãs). Nenhum ficheiro do jogo é alterado. Mantém Shift premido ao começar o jogo para jogar no "
                 "emulador da Limited Run; o jogo japonês também corre nele.",
        "intro.short": "O botão Jogar do Steam continua a abrir o menu da Limited Run; o jogo que começas a partir dele corre no port nativo de Tombi. Nenhum ficheiro do jogo é alterado.",
        "tab.game": "Jogo", "tab.videos": "Vídeos", "tab.picture": "Imagem",
        "folder": "Pasta do jogo", "change": "Alterar…", "patch": "Aplicar patch", "repatch": "Aplicar de novo",
        "restore": "Repor o original",
        "none": "O Tomba! Special Edition não foi encontrado nas bibliotecas do Steam. Escolhe a pasta com "
                "\"Alterar…\".",
        "notgame": "Esta pasta não é a do Tomba! Special Edition (não tem gamedef.xml nem Tomba.exe).",
        "st.original": "Sem patch: o jogo corre no emulador da Limited Run.",
        "st.patched": "Com patch: os jogos começados no menu da Limited Run correm no port (versão do hook {0}).",
        "st.legacy": "Uma versão anterior deste patcher substituiu o Tomba.exe. Aplica de novo ou repõe o original.",
        "st.broken": "Com patch, mas falta {0}. Aplica de novo.",
        "st.foreign": "Há um version.dll na pasta do jogo que não é deste patcher (outro mod?). Remove-o primeiro.",
        "ok.patch": "Concluído. Abre o Tomba! no Steam e escolhe o idioma no menu da Limited Run como sempre.",
        "ok.restore": "Reposto: o jogo volta a correr no emulador da Limited Run.",
        "err.busy": "Não é possível escrever {0}: fecha o jogo e tenta de novo.",
        "err.perm": "Sem permissão para escrever na pasta do jogo. Abre o patcher como administrador.",
        "err.payload": "Faltam ficheiros do patcher ({0}). Transfere-o de novo.",
        "err.other": "Erro: {0}",
        "pick": "Escolhe a pasta do Tomba! (steamapps/common/Tomba!)",
        "options": "Opções",
        "o.wide": "Panorâmico (o formato do teu ecrã)",
        "o.wide.tip": "A imagem ocupa o formato do teu ecrã (16:9, 16:10, ultrapanorâmico…) em vez do 4:3 da "
                      "PlayStation com barras pretas nos lados: as salas aparecem mais largas. As partes extra das "
                      "salas são feitas a partir da tua cópia do jogo ao aplicar o patch (a barra de progresso), por "
                      "isso nada do jogo é transferido.\nDesligado: a imagem 4:3 original.",
        "o.es": "Tradução espanhola melhorada",
        "o.es.tip": "Usada quando escolhes espanhol no menu da Limited Run: uma tradução revista dos textos do jogo "
                    "(acentos e ñ, nomes coerentes, diálogos corrigidos).\nDesligada: o texto espanhol original do "
                    "jogo.",
        "o.gfx": "Gráficos redesenhados",
        "o.gfx.tip": "Os gráficos do jogo com palavras (NOW LOADING, LOAD / SAVE, TRY AGAIN…) redesenhados em "
                     "francês, alemão, italiano, neerlandês, espanhol, português, sueco e dinamarquês; o inglês já os "
                     "tem.",
        "o.videos": "Vídeos:",
        "v.hd": "Vídeos HD da Limited Run",
        "o.fixvid": "Corrigir a gralha inglesa da cena",
        "o.fixvid.tip": "O vídeo HD inglês do velho de 100 anos diz \"Kuma Pigs\" (\"Koma Pigs\" no jogo). Ao aplicar "
                        "o patch é feita uma cópia corrigida em TombiPort\\videos, reproduzida em vez dele; o ficheiro "
                        "da Limited Run não é alterado.",
        "v.subs": "Vídeos originais com legendas",
        "v.disc": "Vídeos originais",
        "o.videos.tip": "HD: os vídeos remasterizados da Limited Run, com as legendas gravadas. Os que não "
                        "remasterizaram passam do disco com as legendas do port.\nOriginais com legendas: os vídeos do "
                        "disco, o do velho de 100 anos legendado no idioma do jogo na letra da Limited Run.\n"
                        "Originais: os vídeos do disco tal como são.",
        "o.sqpix": "Píxeis quadrados em ecrã largo",
        "o.sqpix.tip": "Desligado, a imagem tem a forma que tinha numa televisão antiga, como na PlayStation. Ligado, cada píxel do jogo é quadrado.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Espera pelo ecrã antes de mostrar cada imagem, por isso ela nunca aparece cortada. Desligado responde um pouco mais cedo, mas a imagem pode cortar-se em movimento.",
        "o.fastload": "Carregamento rápido",
        "o.fastload.tip": "O port lê os ficheiros do jogo de imediato, mas o jogo ainda dá um passo por imagem para carregar cada ficheiro, por isso uma sala demorava dois a três segundos atrás do ecrã NOW LOADING. Ligado: os ficheiros carregam em uma ou duas imagens e a sala seguinte aparece logo. Desligado: o carregamento do original, com o ecrã NOW LOADING.",
        "o.ach": "Mostrar as conquistas ao desbloqueá-las",
        "o.ach.tip": "O Steam só mostra o aviso de conquista na janela da Limited Run, que fica escondida enquanto o "
                     "port corre: não o verias. Com esta opção, o port mostra o seu: nome e ícone da conquista dados "
                     "pelo Steam, no idioma do Steam, com o som do Steam.\nAs conquistas desbloqueiam-se no Steam na "
                     "mesma; desliga isto se preferires jogar sem avisos.",
        "o.res": "Resolução interna:",
        "o.res.tip": "A nitidez com que o 3D é desenhado. 1x é a resolução da própria PlayStation; cada passo acima "
                     "desenha-o mais nítido e pede mais à placa gráfica. 4x serve um ecrã 1080p, 8x um 4K.",
        "o.crt": "Filtro CRT:",
        "c.off": "Não",
        "c.scanlines": "Linhas de varrimento",
        "c.aperture": "Grelha de abertura",
        "c.tv": "TV (curva)",
        "o.aa": "Antisserrilhado:",
        "o.tf": "Filtragem de texturas:",
        "t.off": "Original (nítido)",
        "t.bilinear": "Suavizado",
        "t.3d": "Suavizado, só 3D",
        "o.fx.tip": "O aspeto da imagem. Filtro CRT: as linhas de varrimento de um monitor; a grelha de abertura acrescenta as riscas de cor de um Trinitron; TV é um televisor doméstico, com máscara de fendas e ecrã curvo. O antisserrilhado suaviza as arestas do 3D: FXAA é leve (precisa de resolução interna de 2x ou mais), SSAA desenha ao dobro da resolução interna e reduz (mais pesado). A filtragem suaviza as texturas; só 3D mantém nítidos os sprites 2D.",
        "o.fps": "Imagens por segundo:",
        "f.auto": "Auto (as do ecrã)",
        "f.off": "Igual ao jogo",
        "o.fps.tip": "Quantas imagens por segundo o port mostra. Auto acompanha o teu ecrã: as versões europeias correm a 50 passos por segundo (a velocidade da consola PAL) e, num ecrã de 60 Hz ou mais, as imagens intermédias são interpoladas, por isso o movimento é fluido em vez de dar um solavanco a cada poucas imagens. O jogo mantém a sua velocidade. Igual ao jogo mostra uma imagem por passo (a do original, que dá solavancos em ecrãs de 60 Hz nas versões europeias).",
        "o.prompts": "Ícones de botões nos textos:",
        "o.prompts.tip": "Os botões que os textos e tutoriais do jogo mostram (\"carrega em ✕\"…). Auto segue o "
                         "comando ou o teclado que usaste por último.",
        "p.auto": "Auto (o último que usaste)", "p.keyboard": "Teclado (as teclas configuradas)",
        "pregen": "A preparar ficheiros a partir do jogo (o vídeo corrigido, as imagens panorâmicas das salas, as imagens das conquistas)…",
        "pregen.n": "A preparar ficheiros a partir do jogo: o vídeo corrigido, as imagens panorâmicas das salas, as "
                    "imagens das conquistas ({0} de {1})…",
        "pregen.fail": "{0} de {1} ficheiros não puderam ser preparados agora. Aplica o patch de novo para tentar outra "
                       "vez (as imagens das salas também são feitas na primeira vez que lá entras).",
        "o.note": "Os teus jogos guardados e estados guardados da Limited Run continuam a ser da Limited Run; o port "
                  "guarda o seu próprio cartão de memória ao lado (Saved Games\\Limited Run Games\\Tomba\\TombiPort), "
                  "por isso o Steam Cloud também o guarda.",
        "lang.fr": "Francês", "lang.de": "Alemão", "lang.it": "Italiano", "lang.nl": "Neerlandês",
        "lang.es": "Espanhol", "lang.pt": "Português", "lang.se": "Sueco", "lang.dk": "Dinamarquês",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "Os mesmos filtros do RetroArch: o pacote GLSL oficial da libretro, transferido à parte (cerca de 27 MB). O shader escolhido substitui o filtro CRT e o FXAA do separador Imagem. Carregue em «{0}» para o usar.",
        "sh.dl": "Transferir shaders",
        "sh.redl": "Transferir de novo",
        "sh.dling": "A transferir os shaders… {0}",
        "sh.ok": "{0} shaders prontos.",
        "sh.fail": "Não foi possível transferi-los: {0}",
        "sh.needpatch": "Aplique primeiro o patch ao jogo: os shaders ficam na pasta TombiPort dele.",
        "sh.on": "Usar um shader",
        "sh.cur": "Recomendados",
        "sh.fav": "Favoritos",
        "sh.all": "Todos os shaders",
        "sh.favnone": "Ainda não tem favoritos: escolha um shader e carregue em «☆ Adicionar aos favoritos».",
        "sh.addfav": "☆ Adicionar aos favoritos",
        "sh.unfav": "★ Retirar dos favoritos",
        "sh.allpick": "Outro dos {0} shaders…",
        "sh.prev": "Pré-visualização com o seu jogo",
        "sh.params": "Definições do shader",
        "sh.reset": "Valores predefinidos",
        "sh.noparams": "Este shader não tem definições.",
        "sh.busy": "A criar a pré-visualização…",
        "sh.noprev": "Sem pré-visualização: aplique primeiro o patch ao jogo.",
        "sh.prevfail": "Não foi possível criar a pré-visualização.",
        "sh.off": "Nenhum",
        "shd.off": "A imagem sem shader.",
        "shd.pixel_aa": "Píxeis nítidos sem serrilhado. A escolha da Retro Game Corps para a PlayStation.",
        "shd.bandlimit": "Píxeis suavizados que não cintilam em movimento.",
        "shd.crt_1tap": "CRT leve: linhas de varrimento simples.",
        "shd.zfast": "CRT leve com ecrã curvo e convergência (S-Video).",
        "shd.royale_pal": "crt-royale com o sinal de um televisor PAL (r57shell): as cores e o sangramento de cor do vídeo composto PAL. Muito pesado.",
        "shd.blurpi": "CRT suave, feito para equipamentos modestos.",
        "shd.consumer": "Televisor doméstico, com máscara e curvatura. Pesado.",
        "shd.royale": "O CRT mais completo. Muito pesado: só placas gráficas potentes.",
        "heavy.1": "Leve",
        "heavy.2": "Médio",
        "heavy.3": "Pesado",
    },
    "nl": {
        "intro": "De Spelen-knop van Steam opent nog steeds het menu van Limited Run. Start je daar een spel, dan "
                 "draait in plaats van de emulator van Limited Run de native Tombi-port, schermvullend, met de "
                 "opties hieronder, en de prestaties komen in Steam terecht. Het talenmenu van Limited Run toont "
                 "ook het Engels, Nederlands, Zweeds en Deens van de Europese disc, en het Russisch "
                 "(fanvertaling). Er wordt geen spelbestand gewijzigd. Houd Shift ingedrukt bij het starten om in "
                 "de emulator van Limited Run te spelen; het Japanse spel draait daar ook.",
        "intro.short": "De Spelen-knop van Steam opent nog steeds het menu van Limited Run; het spel dat je daar start, draait in de native Tombi-port. Er wordt geen spelbestand gewijzigd.",
        "tab.game": "Spel", "tab.videos": "Video's", "tab.picture": "Beeld",
        "folder": "Spelmap", "change": "Wijzigen…", "patch": "Patchen", "repatch": "Opnieuw patchen",
        "restore": "Origineel terugzetten",
        "none": "Tomba! Special Edition is niet gevonden in de Steam-bibliotheken. Kies de map met \"Wijzigen…\".",
        "notgame": "Deze map is niet die van Tomba! Special Edition (geen gamedef.xml of Tomba.exe).",
        "st.original": "Niet gepatcht: het spel draait in de emulator van Limited Run.",
        "st.patched": "Gepatcht: spellen gestart vanuit het menu van Limited Run draaien in de port (hook-versie {0}).",
        "st.legacy": "Een eerdere versie van deze patcher heeft Tomba.exe vervangen. Patch opnieuw of zet het "
                     "origineel terug.",
        "st.broken": "Gepatcht, maar {0} ontbreekt. Patch opnieuw.",
        "st.foreign": "Er staat een version.dll in de spelmap die niet van deze patcher is (een andere mod?). Verwijder "
                      "die eerst.",
        "ok.patch": "Klaar. Start Tomba! via Steam en kies zoals altijd de taal in het menu van Limited Run.",
        "ok.restore": "Teruggezet: het spel draait weer in de emulator van Limited Run.",
        "err.busy": "Kan {0} niet schrijven: sluit het spel en probeer het opnieuw.",
        "err.perm": "Geen toestemming om in de spelmap te schrijven. Start de patcher als administrator.",
        "err.payload": "Er ontbreken bestanden van de patcher ({0}). Download hem opnieuw.",
        "err.other": "Fout: {0}",
        "pick": "Kies de map van Tomba! (steamapps/common/Tomba!)",
        "options": "Opties",
        "o.wide": "Breedbeeld (de vorm van je scherm)",
        "o.wide.tip": "Het beeld vult de vorm van je scherm (16:9, 16:10, ultrawide…) in plaats van de 4:3 van de "
                      "PlayStation met zwarte balken aan de zijkant: de kamers worden breder getoond. De extra stukken "
                      "van de kamers worden bij het patchen gemaakt uit jouw kopie van het spel (de voortgangsbalk), "
                      "er wordt niets van het spel gedownload.\nUit: het originele 4:3-beeld.",
        "o.es": "Verbeterde Spaanse vertaling",
        "o.es.tip": "Gebruikt als in het menu van Limited Run Spaans gekozen is: een herziene vertaling van de "
                    "spelteksten (accenten en ñ, consequente namen, verbeterde dialogen).\nUit: de originele Spaanse "
                    "tekst van het spel.",
        "o.gfx": "Opnieuw getekende graphics",
        "o.gfx.tip": "De graphics van het spel met woorden (NOW LOADING, LOAD / SAVE, TRY AGAIN…) opnieuw getekend in "
                     "het Frans, Duits, Italiaans, Nederlands, Spaans, Portugees, Zweeds en Deens; het Engels heeft ze "
                     "al.",
        "o.videos": "Filmpjes:",
        "v.hd": "HD-filmpjes van Limited Run",
        "o.fixvid": "De Engelse typefout in het filmpje verbeteren",
        "o.fixvid.tip": "Het Engelse HD-filmpje van de 100 jaar oude man zegt \"Kuma Pigs\" (\"Koma Pigs\" in het "
                        "spel). Bij het patchen wordt een verbeterde kopie gemaakt in TombiPort\\videos en die wordt "
                        "afgespeeld; het bestand van Limited Run blijft ongewijzigd.",
        "v.subs": "Originele filmpjes met ondertitels",
        "v.disc": "Originele filmpjes",
        "o.videos.tip": "HD: de geremasterde filmpjes van Limited Run, met ingebrande ondertitels. Die ze niet "
                        "remasterden spelen van de disc met de ondertitels van de port.\nOrigineel met ondertitels: de "
                        "filmpjes van de disc, dat van de 100 jaar oude man ondertiteld in de taal van het spel in het "
                        "lettertype van Limited Run.\nOrigineel: de filmpjes van de disc zoals ze zijn.",
        "o.sqpix": "Vierkante pixels in breedbeeld",
        "o.sqpix.tip": "Uit: het beeld heeft de vorm van een oude tv, zoals op de PlayStation. Aan: elke pixel van het spel is vierkant.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Wacht op het scherm voordat elk beeld wordt getoond, zodat het nooit scheurt. Uit reageert iets sneller, maar bewegend beeld kan scheuren.",
        "o.fastload": "Snel laden",
        "o.fastload.tip": "De port leest de bestanden van het spel meteen, maar het spel neemt nog steeds één stap per beeld om elk bestand te laden, dus een kamer duurde twee à drie seconden achter het NOW LOADING-scherm. Aan: de bestanden laden in één of twee beelden en de volgende kamer verschijnt meteen. Uit: het laden van het origineel, met het NOW LOADING-scherm.",
        "o.ach": "Prestaties tonen als je ze vrijspeelt",
        "o.ach.tip": "Steam toont zijn melding alleen in het venster van Limited Run, dat verborgen is terwijl de port "
                     "draait: je zou hem niet zien. Met deze optie toont de port een eigen melding: naam en pictogram "
                     "van de prestatie uit Steam, in de taal van Steam, met het geluid van Steam.\nDe prestaties "
                     "worden hoe dan ook vrijgespeeld in Steam; zet dit uit als je liever zonder meldingen speelt.",
        "o.res": "Interne resolutie:",
        "o.res.tip": "Hoe scherp de 3D getekend wordt. 1x is de resolutie van de PlayStation zelf; elke stap hoger "
                     "tekent scherper en vraagt meer van de videokaart. 4x past bij een 1080p-scherm, 8x bij een "
                     "4K-scherm.",
        "o.crt": "CRT-filter:",
        "c.off": "Uit",
        "c.scanlines": "Scanlijnen",
        "c.aperture": "Apertuurrooster",
        "c.tv": "Tv (bol)",
        "o.aa": "Anti-aliasing:",
        "o.tf": "Textuurfiltering:",
        "t.off": "Origineel (scherp)",
        "t.bilinear": "Zacht",
        "t.3d": "Zacht, alleen 3D",
        "o.fx.tip": "Hoe het beeld eruitziet. CRT-filter: de scanlijnen van een monitor; het apertuurrooster voegt de kleurstrepen van een Trinitron toe; tv is een gewone televisie met spleetmasker en bol scherm. Anti-aliasing maakt de randen van de 3D gladder: FXAA is licht (vraagt een interne resolutie van 2x of meer), SSAA tekent op de dubbele interne resolutie en rekent die terug (zwaarder). Textuurfiltering maakt de texturen zachter; alleen 3D houdt de 2D-sprites scherp.",
        "o.fps": "Beelden per seconde:",
        "f.auto": "Auto (die van het scherm)",
        "f.off": "Zoals het spel",
        "o.fps.tip": "Hoeveel beelden per seconde de port toont. Auto volgt je scherm: de Europese versies lopen met 50 stappen per seconde (de snelheid van de PAL-console) en op een scherm van 60 Hz of meer worden de tussenbeelden geïnterpoleerd, zodat de beweging vloeiend is in plaats van om de paar beelden te haperen. Het spel houdt zijn snelheid. Zoals het spel toont één beeld per stap (zoals het origineel, dat in de Europese versies hapert op 60 Hz-schermen).",
        "o.prompts": "Knoppictogrammen in de teksten:",
        "o.prompts.tip": "De knoppen die de teksten en tutorials van het spel tonen (\"druk op ✕\"…). Auto volgt de "
                         "controller of het toetsenbord dat je het laatst gebruikte.",
        "p.auto": "Auto (laatst gebruikt)", "p.keyboard": "Toetsenbord (de ingestelde toetsen)",
        "pregen": "Bestanden uit het spel voorbereiden (het verbeterde filmpje, de breedbeeldplaatjes van de kamers, de plaatjes van de prestaties)…",
        "pregen.n": "Bestanden uit het spel voorbereiden: het verbeterde filmpje, de breedbeeldplaatjes van de kamers, "
                    "de plaatjes van de prestaties ({0} van {1})…",
        "pregen.fail": "{0} van {1} bestanden konden nu niet worden voorbereid. Patch opnieuw om het nog eens te "
                       "proberen (de plaatjes van de kamers worden ook gemaakt als je ze voor het eerst betreedt).",
        "o.note": "Je opgeslagen spellen en savestates van Limited Run blijven van Limited Run; de port bewaart een "
                  "eigen geheugenkaart ernaast (Saved Games\\Limited Run Games\\Tomba\\TombiPort), dus Steam Cloud "
                  "bewaart die ook.",
        "lang.fr": "Frans", "lang.de": "Duits", "lang.it": "Italiaans", "lang.nl": "Nederlands",
        "lang.es": "Spaans", "lang.pt": "Portugees", "lang.se": "Zweeds", "lang.dk": "Deens",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "Dezelfde filters als RetroArch: het officiële GLSL-pakket van libretro, apart gedownload (ongeveer 27 MB). De gekozen shader vervangt het CRT-filter en de FXAA van het tabblad Beeld. Klik op ‘{0}’ om hem te gebruiken.",
        "sh.dl": "Shaders downloaden",
        "sh.redl": "Opnieuw downloaden",
        "sh.dling": "Shaders downloaden… {0}",
        "sh.ok": "{0} shaders klaar.",
        "sh.fail": "Downloaden mislukt: {0}",
        "sh.needpatch": "Patch eerst het spel: de shaders komen in de map TombiPort ervan.",
        "sh.on": "Shader gebruiken",
        "sh.cur": "Aanbevolen",
        "sh.fav": "Favorieten",
        "sh.all": "Alle shaders",
        "sh.favnone": "Nog geen favorieten: kies een shader en klik op ‘☆ Aan favorieten toevoegen’.",
        "sh.addfav": "☆ Aan favorieten toevoegen",
        "sh.unfav": "★ Uit favorieten verwijderen",
        "sh.allpick": "Een andere van de {0} shaders…",
        "sh.prev": "Voorbeeld met je spel",
        "sh.params": "Shaderinstellingen",
        "sh.reset": "Standaardwaarden",
        "sh.noparams": "Deze shader heeft geen instellingen.",
        "sh.busy": "Voorbeeld maken…",
        "sh.noprev": "Geen voorbeeld: patch eerst het spel.",
        "sh.prevfail": "Het voorbeeld kon niet worden gemaakt.",
        "sh.off": "Geen",
        "shd.off": "Het beeld zonder shader.",
        "shd.pixel_aa": "Scherpe pixels zonder kartelranden. De keuze van Retro Game Corps voor de PlayStation.",
        "shd.bandlimit": "Verzachte pixels die niet flikkeren in beweging.",
        "shd.crt_1tap": "Lichte CRT: eenvoudige scanlines.",
        "shd.zfast": "Lichte CRT met gebogen scherm en convergentie (S-Video).",
        "shd.royale_pal": "crt-royale met het signaal van een PAL-tv (r57shell): de kleuren en het kleurverloop van PAL-composiet. Erg zwaar.",
        "shd.blurpi": "Zachte CRT, gemaakt voor bescheiden hardware.",
        "shd.consumer": "Huiskamer-tv, met masker en kromming. Zwaar.",
        "shd.royale": "De meest complete CRT. Erg zwaar: alleen voor krachtige videokaarten.",
        "heavy.1": "Licht",
        "heavy.2": "Gemiddeld",
        "heavy.3": "Zwaar",
    },
    "sv": {
        "intro": "Steams Spela-knapp öppnar fortfarande Limited Runs meny. När du startar spelet därifrån körs "
                 "den inbyggda Tombi-porten i stället för Limited Runs emulator, i helskärm, med inställningarna "
                 "nedan, och dess prestationer når Steam. Limited Runs språkmeny visar också den europeiska "
                 "skivans engelska, nederländska, svenska och danska, och ryska (fanöversättning). Ingen spelfil "
                 "ändras. Håll ned Skift när spelet startar för att spela i Limited Runs emulator; det japanska "
                 "spelet körs också där.",
        "intro.short": "Steams Spela-knapp öppnar fortfarande Limited Runs meny; spelet du startar därifrån körs i den native Tombi-porten. Inga spelfiler ändras.",
        "tab.game": "Spel", "tab.videos": "Filmer", "tab.picture": "Bild",
        "folder": "Spelmapp", "change": "Ändra…", "patch": "Patcha", "repatch": "Patcha igen",
        "restore": "Återställ originalet",
        "none": "Tomba! Special Edition hittades inte i Steam-biblioteken. Välj mappen med \"Ändra…\".",
        "notgame": "Den här mappen är inte Tomba! Special Editions (ingen gamedef.xml eller Tomba.exe).",
        "st.original": "Inte patchat: spelet körs i Limited Runs emulator.",
        "st.patched": "Patchat: spel som startas från Limited Runs meny körs i porten (hook-version {0}).",
        "st.legacy": "En tidigare version av den här patchern ersatte Tomba.exe. Patcha igen eller återställ "
                     "originalet.",
        "st.broken": "Patchat, men {0} saknas. Patcha igen.",
        "st.foreign": "Det finns en version.dll i spelmappen som inte kommer från den här patchern (en annan mod?). "
                      "Ta bort den först.",
        "ok.patch": "Klart. Starta Tomba! från Steam och välj språk i Limited Runs meny som vanligt.",
        "ok.restore": "Återställt: spelet körs i Limited Runs emulator igen.",
        "err.busy": "Kan inte skriva {0}: stäng spelet och försök igen.",
        "err.perm": "Ingen behörighet att skriva i spelmappen. Kör patchern som administratör.",
        "err.payload": "Filer från patchern saknas ({0}). Ladda ned den igen.",
        "err.other": "Fel: {0}",
        "pick": "Välj Tomba!-mappen (steamapps/common/Tomba!)",
        "options": "Inställningar",
        "o.wide": "Bredbild (din skärms form)",
        "o.wide.tip": "Bilden fyller din skärms form (16:9, 16:10, ultrawide…) i stället för PlayStationens 4:3 med "
                      "svarta kanter på sidorna: rummen visas bredare. Rummens extra delar skapas från din kopia av "
                      "spelet när du patchar (förloppsindikatorn), så inget av spelet laddas ned.\nAv: den "
                      "ursprungliga 4:3-bilden.",
        "o.es": "Förbättrad spansk översättning",
        "o.es.tip": "Används när spanska väljs i Limited Runs meny: en reviderad översättning av spelets texter "
                    "(accenter och ñ, enhetliga namn, rättade dialoger).\nAv: spelets ursprungliga spanska text.",
        "o.gfx": "Omritad grafik",
        "o.gfx.tip": "Spelets egen grafik med ord (NOW LOADING, LOAD / SAVE, TRY AGAIN…) omritad på franska, tyska, "
                     "italienska, nederländska, spanska, portugisiska, svenska och danska; engelskan har den redan.",
        "o.videos": "Filmer:",
        "v.hd": "Limited Runs HD-filmer",
        "o.fixvid": "Rätta det engelska stavfelet i filmen",
        "o.fixvid.tip": "Den 100-årige mannens engelska HD-film säger \"Kuma Pigs\" (\"Koma Pigs\" i spelet). En "
                        "rättad kopia görs i TombiPort\\videos när du patchar och spelas i stället; Limited Runs fil "
                        "ändras inte.",
        "v.subs": "Originalfilmer med undertexter",
        "v.disc": "Originalfilmer",
        "o.videos.tip": "HD: Limited Runs remastrade filmer, med inbrända undertexter. De som inte remastrades spelas "
                        "från skivan med portens undertexter.\nOriginal med undertexter: skivans filmer, den 100-årige "
                        "mannens med undertexter på spelets språk i Limited Runs typsnitt.\nOriginal: skivans filmer "
                        "som de är.",
        "o.sqpix": "Kvadratiska pixlar i bredbild",
        "o.sqpix.tip": "Av: bilden har samma form som på en gammal tv, som på PlayStation. På: varje pixel i spelet är kvadratisk.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Väntar på skärmen innan varje bild visas, så att den aldrig delas. Av svarar lite snabbare, men bilden kan delas i rörelse.",
        "o.fastload": "Snabb laddning",
        "o.fastload.tip": "Porten läser spelets filer direkt, men spelet tar fortfarande ett steg per bild för att ladda varje fil, så ett rum tog två till tre sekunder bakom NOW LOADING-skärmen. På: filerna laddas på en eller två bilder och nästa rum syns genast. Av: originalets laddning, med NOW LOADING-skärmen.",
        "o.ach": "Visa prestationer när du låser upp dem",
        "o.ach.tip": "Steam visar sin prestationsavisering bara i Limited Runs fönster, som är dolt medan porten kör: "
                     "du skulle inte se den. Med det här på visar porten en egen: prestationens namn och ikon från "
                     "Steam, på Steams språk, med Steams ljud.\nPrestationerna låses upp i Steam ändå; stäng av det "
                     "om du hellre spelar utan aviseringar.",
        "o.res": "Intern upplösning:",
        "o.res.tip": "Hur skarpt 3D:n ritas. 1x är PlayStationens egen upplösning; varje steg upp ritar skarpare och "
                     "kräver mer av grafikkortet. 4x passar en 1080p-skärm, 8x en 4K-skärm.",
        "o.crt": "CRT-filter:",
        "c.off": "Av",
        "c.scanlines": "Avsökningslinjer",
        "c.aperture": "Bländargaller",
        "c.tv": "TV (buktig)",
        "o.aa": "Kantutjämning:",
        "o.tf": "Texturfiltrering:",
        "t.off": "Original (skarp)",
        "t.bilinear": "Mjuk",
        "t.3d": "Mjuk, bara 3D",
        "o.fx.tip": "Hur bilden ser ut. CRT-filter: en bildskärms avsökningslinjer; bländargallret lägger till en Trinitrons färgränder; TV är en vanlig tv med slitsmask och buktig skärm. Kantutjämning jämnar ut 3D:ns kanter: FXAA är lätt (kräver intern upplösning 2x eller mer), SSAA ritar med dubbla interna upplösningen och skalar ner (tyngre). Texturfiltrering gör texturerna mjukare; bara 3D håller 2D-spritesen skarpa.",
        "o.fps": "Bilder per sekund:",
        "f.auto": "Auto (skärmens)",
        "f.off": "Som spelet",
        "o.fps.tip": "Hur många bilder per sekund porten visar. Auto följer din skärm: de europeiska versionerna går i 50 steg per sekund (PAL-konsolens hastighet), och på en skärm med 60 Hz eller mer interpoleras bilderna emellan, så rörelsen blir mjuk i stället för att hacka med några bilders mellanrum. Spelet behåller sin hastighet. Som spelet visar en bild per steg (originalets, som hackar på 60 Hz-skärmar i de europeiska versionerna).",
        "o.prompts": "Knappikoner i texterna:",
        "o.prompts.tip": "Knapparna som spelets texter och guider visar (\"tryck på ✕\"…). Auto följer den handkontroll "
                         "eller det tangentbord du använde senast.",
        "p.auto": "Auto (senast använd)", "p.keyboard": "Tangentbord (tangenterna som används)",
        "pregen": "Förbereder filer från spelet (den rättade filmen, rummens bredbildsbilder, prestationernas bilder)…",
        "pregen.n": "Förbereder filer från spelet: den rättade filmen, rummens bredbildsbilder, prestationernas bilder ({0} av {1})…",
        "pregen.fail": "{0} av {1} filer kunde inte förberedas nu. Patcha igen för att försöka på nytt (rummens bilder "
                       "skapas också första gången du går in i dem).",
        "o.note": "Dina sparfiler och sparlägen från Limited Run förblir Limited Runs; porten har ett eget minneskort "
                  "bredvid dem (Saved Games\\Limited Run Games\\Tomba\\TombiPort), så Steam Cloud sparar det också.",
        "lang.fr": "Franska", "lang.de": "Tyska", "lang.it": "Italienska", "lang.nl": "Nederländska",
        "lang.es": "Spanska", "lang.pt": "Portugisiska", "lang.se": "Svenska", "lang.dk": "Danska",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "Samma filter som i RetroArch: libretros officiella GLSL-paket, som laddas ner separat (cirka 27 MB). Den valda shadern ersätter CRT-filtret och FXAA på fliken Bild. Klicka på ”{0}” för att använda den.",
        "sh.dl": "Ladda ner shaders",
        "sh.redl": "Ladda ner igen",
        "sh.dling": "Laddar ner shaders… {0}",
        "sh.ok": "{0} shaders klara.",
        "sh.fail": "Kunde inte ladda ner dem: {0}",
        "sh.needpatch": "Patcha spelet först: shaders hamnar i dess mapp TombiPort.",
        "sh.on": "Använd en shader",
        "sh.cur": "Rekommenderade",
        "sh.fav": "Favoriter",
        "sh.all": "Alla shaders",
        "sh.favnone": "Inga favoriter än: välj en shader och klicka på ”☆ Lägg till i favoriter”.",
        "sh.addfav": "☆ Lägg till i favoriter",
        "sh.unfav": "★ Ta bort från favoriter",
        "sh.allpick": "En annan av de {0} shaders…",
        "sh.prev": "Förhandsvisning med ditt spel",
        "sh.params": "Shaderinställningar",
        "sh.reset": "Standardvärden",
        "sh.noparams": "Den här shadern har inga inställningar.",
        "sh.busy": "Skapar förhandsvisningen…",
        "sh.noprev": "Ingen förhandsvisning: patcha spelet först.",
        "sh.prevfail": "Kunde inte skapa förhandsvisningen.",
        "sh.off": "Ingen",
        "shd.off": "Bilden utan shader.",
        "shd.pixel_aa": "Skarpa pixlar utan taggiga kanter. Retro Game Corps val för PlayStation.",
        "shd.bandlimit": "Mjukade pixlar som inte flimrar i rörelse.",
        "shd.crt_1tap": "Lätt CRT: enkla scanlines.",
        "shd.zfast": "Lätt CRT med böjd skärm och konvergens (S-Video).",
        "shd.royale_pal": "crt-royale med signalen från en PAL-tv (r57shell): färgerna och färgutfallet i PAL-komposit. Mycket tung.",
        "shd.blurpi": "Mjuk CRT, gjord för enklare hårdvara.",
        "shd.consumer": "Hemma-tv, med mask och krökning. Tung.",
        "shd.royale": "Den mest kompletta CRT:n. Mycket tung: bara kraftfulla grafikkort.",
        "heavy.1": "Lätt",
        "heavy.2": "Medel",
        "heavy.3": "Tung",
    },
    "da": {
        "intro": "Steams Spil-knap åbner stadig Limited Runs menu. Når du starter spillet derfra, kører den "
                 "native Tombi-port i stedet for Limited Runs emulator, i fuld skærm, med indstillingerne "
                 "nedenfor, og dens præstationer når Steam. Limited Runs sprogmenu viser også den europæiske "
                 "disks engelsk, hollandsk, svensk og dansk, og russisk (fanoversættelse). Ingen spilfil ændres. "
                 "Hold Shift nede, når spillet starter, for at spille i Limited Runs emulator; det japanske spil "
                 "kører også der.",
        "intro.short": "Steams Spil-knap åbner stadig Limited Runs menu; spillet, du starter derfra, kører i den native Tombi-port. Ingen spilfiler ændres.",
        "tab.game": "Spil", "tab.videos": "Film", "tab.picture": "Billede",
        "folder": "Spilmappe", "change": "Skift…", "patch": "Patch", "repatch": "Patch igen",
        "restore": "Gendan originalen",
        "none": "Tomba! Special Edition blev ikke fundet i Steam-bibliotekerne. Vælg mappen med \"Skift…\".",
        "notgame": "Denne mappe er ikke Tomba! Special Editions (ingen gamedef.xml eller Tomba.exe).",
        "st.original": "Ikke patchet: spillet kører i Limited Runs emulator.",
        "st.patched": "Patchet: spil startet fra Limited Runs menu kører i porten (hook-version {0}).",
        "st.legacy": "En tidligere version af denne patcher erstattede Tomba.exe. Patch igen eller gendan originalen.",
        "st.broken": "Patchet, men {0} mangler. Patch igen.",
        "st.foreign": "Der ligger en version.dll i spilmappen, som ikke er fra denne patcher (et andet mod?). Fjern den "
                      "først.",
        "ok.patch": "Færdig. Start Tomba! fra Steam, og vælg sproget i Limited Runs menu som sædvanligt.",
        "ok.restore": "Gendannet: spillet kører i Limited Runs emulator igen.",
        "err.busy": "Kan ikke skrive {0}: luk spillet, og prøv igen.",
        "err.perm": "Ingen tilladelse til at skrive i spilmappen. Kør patcheren som administrator.",
        "err.payload": "Der mangler filer fra patcheren ({0}). Hent den igen.",
        "err.other": "Fejl: {0}",
        "pick": "Vælg Tomba!-mappen (steamapps/common/Tomba!)",
        "options": "Indstillinger",
        "o.wide": "Widescreen (din skærms form)",
        "o.wide.tip": "Billedet fylder din skærms form (16:9, 16:10, ultrawide…) i stedet for PlayStationens 4:3 med "
                      "sorte bjælker i siderne: rummene vises bredere. Rummenes ekstra stykker laves ud fra din kopi "
                      "af spillet, når du patcher (statuslinjen), så intet af spillet hentes.\nFra: det oprindelige "
                      "4:3-billede.",
        "o.es": "Forbedret spansk oversættelse",
        "o.es.tip": "Bruges, når spansk er valgt i Limited Runs menu: en revideret oversættelse af spillets tekster "
                    "(accenter og ñ, ensartede navne, rettede dialoger).\nFra: spillets oprindelige spanske tekst.",
        "o.gfx": "Gentegnet grafik",
        "o.gfx.tip": "Spillets egen grafik med ord (NOW LOADING, LOAD / SAVE, TRY AGAIN…) gentegnet på fransk, tysk, "
                     "italiensk, hollandsk, spansk, portugisisk, svensk og dansk; engelsk har den allerede.",
        "o.videos": "Film:",
        "v.hd": "Limited Runs HD-film",
        "o.fixvid": "Ret den engelske stavefejl i filmen",
        "o.fixvid.tip": "Den 100 år gamle mands engelske HD-film siger \"Kuma Pigs\" (\"Koma Pigs\" i spillet). En "
                        "rettet kopi laves i TombiPort\\videos, når du patcher, og afspilles i stedet; Limited Runs "
                        "fil ændres ikke.",
        "v.subs": "Originale film med undertekster",
        "v.disc": "Originale film",
        "o.videos.tip": "HD: Limited Runs remastrede film, med indbrændte undertekster. Dem, de ikke remastrede, "
                        "afspilles fra disken med portens undertekster.\nOriginale med undertekster: diskens film, den "
                        "100 år gamle mands med undertekster på spillets sprog i Limited Runs skrifttype.\nOriginale: "
                        "diskens film, som de er.",
        "o.sqpix": "Kvadratiske pixels i bredformat",
        "o.sqpix.tip": "Fra: billedet har samme form som på et gammelt tv, som på PlayStation. Til: hver pixel i spillet er kvadratisk.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Venter på skærmen, før hvert billede vises, så det aldrig deles. Fra reagerer lidt hurtigere, men billedet kan deles i bevægelse.",
        "o.fastload": "Hurtig indlæsning",
        "o.fastload.tip": "Porten læser spillets filer med det samme, men spillet tager stadig ét trin pr. billede for at indlæse hver fil, så et rum tog to til tre sekunder bag NOW LOADING-skærmen. Til: filerne indlæses på et eller to billeder, og næste rum vises med det samme. Fra: originalens indlæsning, med NOW LOADING-skærmen.",
        "o.ach": "Vis præstationer, når du låser dem op",
        "o.ach.tip": "Steam viser kun sin præstationsmeddelelse i Limited Runs vindue, som er skjult, mens porten "
                     "kører: du ville ikke se den. Med dette slået til viser porten sin egen: præstationens navn og "
                     "ikon fra Steam, på Steams sprog, med Steams lyd.\nPræstationerne låses op i Steam under alle "
                     "omstændigheder; slå det fra, hvis du hellere vil spille uden meddelelser.",
        "o.res": "Intern opløsning:",
        "o.res.tip": "Hvor skarpt 3D'en tegnes. 1x er PlayStationens egen opløsning; hvert trin op tegner skarpere og "
                     "kræver mere af grafikkortet. 4x passer til en 1080p-skærm, 8x til en 4K-skærm.",
        "o.crt": "CRT-filter:",
        "c.off": "Fra",
        "c.scanlines": "Skanlinjer",
        "c.aperture": "Blændegitter",
        "c.tv": "TV (buet)",
        "o.aa": "Kantudjævning:",
        "o.tf": "Teksturfiltrering:",
        "t.off": "Original (skarp)",
        "t.bilinear": "Blød",
        "t.3d": "Blød, kun 3D",
        "o.fx.tip": "Hvordan billedet ser ud. CRT-filter: en skærms skanlinjer; blændegitteret tilføjer en Trinitrons farvestriber; TV er et almindeligt fjernsyn med slidsmaske og buet skærm. Kantudjævning glatter 3D'ens kanter: FXAA er let (kræver intern opløsning på 2x eller mere), SSAA tegner med dobbelt intern opløsning og skalerer ned (tungere). Teksturfiltrering gør teksturerne blødere; kun 3D holder 2D-sprites skarpe.",
        "o.fps": "Billeder pr. sekund:",
        "f.auto": "Auto (skærmens)",
        "f.off": "Som spillet",
        "o.fps.tip": "Hvor mange billeder pr. sekund porten viser. Auto følger din skærm: de europæiske versioner kører med 50 trin pr. sekund (PAL-konsollens hastighed), og på en skærm med 60 Hz eller mere interpoleres billederne imellem, så bevægelsen er glidende i stedet for at hakke med få billeders mellemrum. Spillet beholder sin hastighed. Som spillet viser ét billede pr. trin (originalens, som hakker på 60 Hz-skærme i de europæiske versioner).",
        "o.prompts": "Knapikoner i teksterne:",
        "o.prompts.tip": "Knapperne, som spillets tekster og vejledninger viser (\"tryk på ✕\"…). Auto følger den "
                         "controller eller det tastatur, du brugte sidst.",
        "p.auto": "Auto (senest brugt)", "p.keyboard": "Tastatur (de tildelte taster)",
        "pregen": "Forbereder filer fra spillet (den rettede film, rummenes widescreen-billeder, bedrifternes billeder)…",
        "pregen.n": "Forbereder filer fra spillet: den rettede film, rummenes widescreen-billeder, bedrifternes billeder ({0} af {1})…",
        "pregen.fail": "{0} af {1} filer kunne ikke forberedes nu. Patch igen for at prøve en gang til (rummenes "
                       "billeder laves også, første gang du går ind i dem).",
        "o.note": "Dine gemte spil og gemte tilstande fra Limited Run forbliver Limited Runs; porten har sit eget "
                  "hukommelseskort ved siden af (Saved Games\\Limited Run Games\\Tomba\\TombiPort), så Steam Cloud "
                  "gemmer det også.",
        "lang.fr": "Fransk", "lang.de": "Tysk", "lang.it": "Italiensk", "lang.nl": "Hollandsk",
        "lang.es": "Spansk", "lang.pt": "Portugisisk", "lang.se": "Svensk", "lang.dk": "Dansk",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "Shaders",
        "sh.hint": "De samme filtre som i RetroArch: libretros officielle GLSL-pakke, hentet separat (cirka 27 MB). Den valgte shader erstatter CRT-filteret og FXAA på fanen Billede. Klik på “{0}” for at bruge den.",
        "sh.dl": "Hent shaders",
        "sh.redl": "Hent igen",
        "sh.dling": "Henter shaders… {0}",
        "sh.ok": "{0} shaders klar.",
        "sh.fail": "De kunne ikke hentes: {0}",
        "sh.needpatch": "Patch spillet først: shaders lægges i dets mappe TombiPort.",
        "sh.on": "Brug en shader",
        "sh.cur": "Anbefalede",
        "sh.fav": "Favoritter",
        "sh.all": "Alle shaders",
        "sh.favnone": "Ingen favoritter endnu: vælg en shader, og klik på “☆ Føj til favoritter”.",
        "sh.addfav": "☆ Føj til favoritter",
        "sh.unfav": "★ Fjern fra favoritter",
        "sh.allpick": "En anden af de {0} shaders…",
        "sh.prev": "Eksempel med dit spil",
        "sh.params": "Shaderindstillinger",
        "sh.reset": "Standardværdier",
        "sh.noparams": "Denne shader har ingen indstillinger.",
        "sh.busy": "Laver eksemplet…",
        "sh.noprev": "Intet eksempel: patch spillet først.",
        "sh.prevfail": "Eksemplet kunne ikke laves.",
        "sh.off": "Ingen",
        "shd.off": "Billedet uden shader.",
        "shd.pixel_aa": "Skarpe pixels uden takkede kanter. Retro Game Corps' valg til PlayStation.",
        "shd.bandlimit": "Udglattede pixels, der ikke flimrer i bevægelse.",
        "shd.crt_1tap": "Let CRT: enkle scanlines.",
        "shd.zfast": "Let CRT med buet skærm og konvergens (S-Video).",
        "shd.royale_pal": "crt-royale med signalet fra et PAL-tv (r57shell): farverne og farveudløbet i PAL-komposit. Meget tung.",
        "shd.blurpi": "Blød CRT, lavet til beskeden hardware.",
        "shd.consumer": "Hjemme-tv med maske og krumning. Tung.",
        "shd.royale": "Den mest komplette CRT. Meget tung: kun kraftige grafikkort.",
        "heavy.1": "Let",
        "heavy.2": "Middel",
        "heavy.3": "Tung",
    },
    "ja": {
        "intro": "Steam の「プレイ」ボタンでは今まで通り Limited Run のメニューが開きます。そこ"
                 "からゲームを始めると、Limited Run のエミュレーターの代わりにトンバのネイティブ移植版"
                 "が、下の設定でフルスクリーンで起動し、実績も Steam に届きます。Limited Run の"
                 "言語メニューには、ヨーロッパ版ディスクの英語・オランダ語・スウェーデン語・デンマーク語と、ロシア"
                 "語（ファン翻訳）も並びます。ゲームのファイルは一切変更しません。ゲーム開始時に Shift を押"
                 "し続けると Limited Run のエミュレーターで遊べます。日本語版のゲームもそちらで動きま"
                 "す。",
        "intro.short": "Steam の「プレイ」ボタンでは今まで通り Limited Run のメニューが開き、そこから始めたゲームはネイティブの Tombi 移植版で動きます。ゲームのファイルは一切変更しません。",
        "tab.game": "ゲーム", "tab.videos": "ムービー", "tab.picture": "画面",
        "folder": "ゲームフォルダー", "change": "変更…", "patch": "パッチを当てる", "repatch": "パッチを当て直す",
        "restore": "元に戻す",
        "none": "Steam ライブラリに Tomba! Special Edition が見つかりませんでした。「変更…」でフォルダーを選んでください。",
        "notgame": "このフォルダーは Tomba! Special Edition のものではありません（gamedef.xml または Tomba.exe がありません）。",
        "st.original": "未適用：ゲームは Limited Run のエミュレーターで動きます。",
        "st.patched": "適用済み：Limited Run のメニューから始めたゲームは移植版で動きます（フックのバージョン {0}）。",
        "st.legacy": "このパッチャーの以前のバージョンが Tomba.exe を置き換えています。パッチを当て直すか、元に戻してください。",
        "st.broken": "適用済みですが {0} がありません。パッチを当て直してください。",
        "st.foreign": "ゲームフォルダーに、このパッチャーのものではない version.dll があります（別の MOD？）。先に取り除いてください。",
        "ok.patch": "完了しました。Steam から Tomba! を起動し、いつも通り Limited Run のメニューで言語を選んでください。",
        "ok.restore": "元に戻しました。ゲームは再び Limited Run のエミュレーターで動きます。",
        "err.busy": "{0} に書き込めません。ゲームを閉じてもう一度お試しください。",
        "err.perm": "ゲームフォルダーへの書き込み権限がありません。パッチャーを管理者として実行してください。",
        "err.payload": "パッチャーのファイルが不足しています（{0}）。もう一度ダウンロードしてください。",
        "err.other": "エラー：{0}",
        "pick": "Tomba! のフォルダーを選んでください（steamapps/common/Tomba!）",
        "options": "設定",
        "o.wide": "ワイド画面（お使いの画面の形）",
        "o.wide.tip": "PlayStation の 4:3 と左右の黒帯の代わりに、画面の形（16:9、16:10、ウルトラワイド…）いっぱいに"
                      "表示し、部屋を横に広く見せます。部屋の追加部分はパッチ適用時にお手持ちのゲームから作られます"
                      "（進行状況バー）。ゲームのデータは何もダウンロードしません。\nオフ：元の 4:3 の画面。",
        "o.es": "改良版スペイン語翻訳",
        "o.es.tip": "Limited Run のメニューでスペイン語を選んだときに使われる、ゲームのテキストの改訂翻訳です"
                    "（アクセントと ñ、統一された名前、修正された会話）。\nオフ：ゲーム本来のスペイン語テキスト。",
        "o.gfx": "描き直したグラフィック",
        "o.gfx.tip": "文字が入ったゲーム内のグラフィック（NOW LOADING、LOAD / SAVE、TRY AGAIN…）をフランス語・ドイツ語・"
                     "イタリア語・オランダ語・スペイン語・ポルトガル語・スウェーデン語・デンマーク語で描き直したもの"
                     "です。英語にはもともとあります。",
        "o.videos": "ムービー：",
        "v.hd": "Limited Run の HD ムービー",
        "o.fixvid": "英語ムービーの誤字を直す",
        "o.fixvid.tip": "100 歳の老人の英語 HD ムービーでは「Kuma Pigs」になっています（ゲーム内では「Koma Pigs」）。"
                        "パッチ適用時に TombiPort\\videos に修正版のコピーを作り、そちらを再生します。Limited Run の"
                        "ファイルは変更しません。",
        "v.subs": "オリジナルのムービー（字幕付き）",
        "v.disc": "オリジナルのムービー",
        "o.videos.tip": "HD：Limited Run がリマスターしたムービー（字幕は映像に焼き込み）。リマスターされていないものは"
                        "ディスクから移植版の字幕付きで再生します。\nオリジナル（字幕付き）：ディスクのムービー。100 歳の"
                        "老人のムービーにはゲームの言語の字幕が Limited Run のフォントで付きます。\nオリジナル："
                        "ディスクのムービーそのまま。",
        "o.sqpix": "ワイド画面で正方形ピクセル",
        "o.sqpix.tip": "オフ：PlayStation と同じ、昔のテレビで見たときの形になります。オン：ゲームの各ピクセルが正方形になります。",
        "o.vsync": "VSync (垂直同期)",
        "o.vsync.tip": "画面の更新を待ってから各フレームを表示するため、映像がずれて切れることはありません。オフにすると反応が少し速くなりますが、動きの中で映像が切れて見えることがあります。",
        "o.fastload": "高速ロード",
        "o.fastload.tip": "移植版はゲームのファイルを即座に読み込みますが、ゲームは各ファイルの読み込みに 1 フレーム 1 ステップずつ進むため、部屋の移動に NOW LOADING 画面の裏で 2〜3 秒かかっていました。オンにするとファイルは 1〜2 フレームで読み込まれ、次の部屋がすぐに現れます。オフ：オリジナルどおりの読み込み（NOW LOADING 画面あり）。",
        "o.ach": "実績を解除したときに表示する",
        "o.ach.tip": "Steam は実績の通知を Limited Run のウィンドウにしか表示しませんが、そのウィンドウは移植版の"
                     "プレイ中は隠れているため見えません。オンにすると、移植版が独自の通知を表示します。実績の名前と"
                     "アイコンは Steam から、Steam の言語で、Steam の効果音付きで表示されます。\n実績はどちらでも"
                     " Steam で解除されます。通知なしで遊びたい場合はオフにしてください。",
        "o.res": "内部解像度：",
        "o.res.tip": "3D をどれだけ鮮明に描くか。1x は PlayStation 本来の解像度で、上げるほど鮮明になり、グラフィック"
                     "ボードへの負荷が増えます。1080p の画面なら 4x、4K なら 8x が目安です。",
        "o.crt": "CRT フィルター：",
        "c.off": "オフ",
        "c.scanlines": "走査線",
        "c.aperture": "アパーチャーグリル",
        "c.tv": "テレビ（曲面）",
        "o.aa": "アンチエイリアス：",
        "o.tf": "テクスチャフィルター：",
        "t.off": "オリジナル（シャープ）",
        "t.bilinear": "なめらか",
        "t.3d": "なめらか（3D のみ）",
        "o.fx.tip": "画面の見た目。CRT フィルター：モニターの走査線。アパーチャーグリルはトリニトロンの色の縞を加え、テレビはスロットマスクと曲面の家庭用テレビです。アンチエイリアスは 3D の輪郭をなめらかにします。FXAA は軽く（内部解像度 2x 以上が必要）、SSAA は内部解像度の 2 倍で描いて縮小します（重め）。テクスチャフィルターはテクスチャをなめらかにし、3D のみでは 2D スプライトをシャープなままにします。",
        "o.fps": "フレームレート：",
        "f.auto": "自動（画面のリフレッシュレート）",
        "f.off": "ゲームと同じ",
        "o.fps.tip": "移植版が 1 秒に表示する画像の数。自動は画面に合わせます。ヨーロッパ版は 1 秒 50 ステップ（PAL 本体の速度）で動き、60 Hz 以上の画面では間の画像を補間するので、数フレームごとにカクつかず動きがなめらかになります。ゲームの速度は変わりません。ゲームと同じは 1 ステップに 1 枚（オリジナルどおり。ヨーロッパ版は 60 Hz の画面でカクつきます）。",
        "o.prompts": "テキスト内のボタンアイコン：",
        "o.prompts.tip": "ゲームのテキストやチュートリアルに表示されるボタン（「✕を押す」など）。自動にすると、最後に"
                         "使ったコントローラーかキーボードに合わせて切り替わります。",
        "p.auto": "自動（最後に使ったもの）", "p.keyboard": "キーボード（割り当て中のキー）",
        "pregen": "ゲームからファイルを準備しています（修正版ムービー、部屋のワイド画像、実績の画像）…",
        "pregen.n": "ゲームからファイルを準備しています：修正版ムービー、部屋のワイド画像、実績の画像（{1} 件中 {0} 件）…",
        "pregen.fail": "{1} 件中 {0} 件のファイルを今は準備できませんでした。もう一度パッチを当てると再試行します"
                       "（部屋の画像は初めてその部屋に入ったときにも作られます）。",
        "o.note": "Limited Run のセーブデータとステートセーブはそのまま Limited Run のものです。移植版は独自のメモリー"
                  "カードをその隣（Saved Games\\Limited Run Games\\Tomba\\TombiPort）に保存するため、Steam Cloud にも"
                  "保存されます。",
        "lang.fr": "フランス語", "lang.de": "ドイツ語", "lang.it": "イタリア語", "lang.nl": "オランダ語",
        "lang.es": "スペイン語", "lang.pt": "ポルトガル語", "lang.se": "スウェーデン語", "lang.dk": "デンマーク語",
        # RetroArch shaders (the Shaders tab)
        "tab.shaders": "シェーダー",
        "sh.hint": "RetroArch と同じフィルター：libretro 公式の GLSL パック（約 27 MB、別途ダウンロード）。選んだシェーダーは「画面」タブの CRT フィルターと FXAA の代わりに使われます。使うには「{0}」を押してください。",
        "sh.dl": "シェーダーをダウンロード",
        "sh.redl": "もう一度ダウンロード",
        "sh.dling": "シェーダーをダウンロード中… {0}",
        "sh.ok": "{0} 個のシェーダーを準備しました。",
        "sh.fail": "ダウンロードできませんでした：{0}",
        "sh.needpatch": "先にゲームにパッチを当ててください。シェーダーはその TombiPort フォルダーに入ります。",
        "sh.on": "シェーダーを使う",
        "sh.cur": "おすすめ",
        "sh.fav": "お気に入り",
        "sh.all": "すべてのシェーダー",
        "sh.favnone": "お気に入りはまだありません。シェーダーを選んで「☆ お気に入りに追加」を押してください。",
        "sh.addfav": "☆ お気に入りに追加",
        "sh.unfav": "★ お気に入りから外す",
        "sh.allpick": "ほかの {0} 個のシェーダー…",
        "sh.prev": "あなたのゲームでのプレビュー",
        "sh.params": "シェーダーの設定",
        "sh.reset": "初期値に戻す",
        "sh.noparams": "このシェーダーには設定がありません。",
        "sh.busy": "プレビューを作成中…",
        "sh.noprev": "プレビューなし：先にゲームにパッチを当ててください。",
        "sh.prevfail": "プレビューを作成できませんでした。",
        "sh.off": "なし",
        "shd.off": "シェーダーなしの画面。",
        "shd.pixel_aa": "ギザギザのないくっきりしたドット。Retro Game Corps の PlayStation 向けおすすめ。",
        "shd.bandlimit": "動いてもちらつかない、なめらかなドット。",
        "shd.crt_1tap": "軽い CRT：シンプルな走査線。",
        "shd.zfast": "曲面画面とコンバージェンス付きの軽い CRT（S 端子）。",
        "shd.royale_pal": "PAL テレビの信号を通した crt-royale（r57shell）：PAL コンポジット映像の色と色にじみ。とても重い。",
        "shd.blurpi": "控えめなハードウェア向けの柔らかい CRT。",
        "shd.consumer": "マスクと曲面のある家庭用テレビ。重い。",
        "shd.royale": "もっとも完全な CRT。とても重い：高性能なグラフィックカード専用。",
        "heavy.1": "軽い",
        "heavy.2": "普通",
        "heavy.3": "重い",
    },
    "ru": {
        "intro": "Кнопка «Играть» в Steam по-прежнему открывает меню Limited Run. Когда вы начинаете игру из него, вместо эмулятора Limited Run запускается нативный порт Tombi: на весь экран, с настройками ниже, а его достижения попадают в Steam. В меню языков Limited Run появляются также русский (фанатский перевод) и языки европейского диска: английский, нидерландский, шведский и датский. Файлы игры не меняются. Удерживайте Shift при запуске игры, чтобы играть в эмуляторе Limited Run; японская игра тоже идёт в нём.",
        "intro.short": "Кнопка «Играть» в Steam по-прежнему открывает меню Limited Run; игра, которую вы начинаете из него, идёт в нативном порте Tombi. Файлы игры не меняются.",
        "tab.game": "Игра",
        "tab.videos": "Ролики",
        "tab.picture": "Изображение",
        "tab.shaders": "Шейдеры",
        "folder": "Папка игры",
        "change": "Изменить…",
        "patch": "Установить патч",
        "repatch": "Установить заново",
        "restore": "Вернуть оригинал",
        "none": "Tomba! Special Edition не найдена в библиотеках Steam. Укажите её папку кнопкой «Изменить…».",
        "notgame": "Это не папка Tomba! Special Edition (нет gamedef.xml или Tomba.exe).",
        "st.original": "Патч не установлен: игра идёт в эмуляторе Limited Run.",
        "st.patched": "Патч установлен: игры, начатые из меню Limited Run, идут в порте (версия модуля {0}).",
        "st.legacy": "Прежняя версия этого патчера заменила Tomba.exe. Установите патч заново или верните оригинал, чтобы восстановить файл.",
        "st.broken": "Патч установлен, но не хватает файла {0}. Установите заново.",
        "st.foreign": "В папке игры есть version.dll не от этого патчера (другой мод?). Сначала удалите его.",
        "ok.patch": "Готово. Запустите Tomba! из Steam и выберите язык в меню Limited Run, как обычно.",
        "ok.restore": "Оригинал возвращён: игра снова идёт в эмуляторе Limited Run.",
        "err.busy": "Не удалось записать {0}: закройте игру и попробуйте снова.",
        "err.perm": "Нет прав на запись в папку игры. Запустите патчер от имени администратора.",
        "err.payload": "Не хватает файлов патчера ({0}). Скачайте его заново.",
        "err.other": "Ошибка: {0}",
        "pick": "Укажите папку Tomba! (steamapps/common/Tomba!)",
        "options": "Настройки",
        "o.wide": "Широкий экран (по форме вашего экрана)",
        "o.wide.tip": "Изображение занимает весь экран (16:9, 16:10, сверхширокий…) вместо 4:3 как на PlayStation с чёрными полосами по бокам: видна более широкая часть локаций. Недостающие части локаций создаются из вашей копии игры при установке патча (полоса выполнения), так что ничего из игры не скачивается.\nВыключено: исходное изображение 4:3.",
        "o.es": "Улучшенный испанский перевод",
        "o.es.tip": "Используется, когда в меню Limited Run выбран испанский: исправленный перевод текстов игры (диакритика и ñ, единые названия, исправленные диалоги).\nВыключено: исходный испанский текст игры.",
        "o.gfx": "Перерисованная графика",
        "o.gfx.tip": "Картинки игры с надписями (NOW LOADING, LOAD / SAVE, TRY AGAIN…), перерисованные на французском, немецком, итальянском, нидерландском, испанском, португальском, шведском и датском; в английском они и так есть, а русский перевод приносит свои.",
        "o.videos": "Ролики:",
        "v.hd": "HD-ролики Limited Run",
        "o.fixvid": "Исправить опечатку в английском ролике",
        "o.fixvid.tip": "В английском HD-ролике со столетним стариком написано «Kuma Pigs» (в игре «Koma Pigs»). При установке патча в TombiPort\\videos создаётся исправленная копия, она и показывается; файл Limited Run не меняется.",
        "v.subs": "Оригинальные ролики с субтитрами",
        "v.disc": "Оригинальные ролики",
        "o.videos.tip": "HD: обновлённые ролики Limited Run, субтитры встроены в картинку. Ролики, которые они не обновили, идут с диска с субтитрами порта.\nОригинальные с субтитрами: ролики с диска, рассказ столетнего старика с субтитрами на языке игры шрифтом Limited Run.\nОригинальные: ролики с диска без изменений.",
        "o.sqpix": "Квадратные пиксели в широком формате",
        "o.sqpix.tip": "Выключено: форма картинки как на старом телевизоре, как на PlayStation. Включено: каждый пиксель игры квадратный.",
        "o.vsync": "VSync",
        "o.vsync.tip": "Ждёт экран перед показом каждого кадра, поэтому картинка никогда не рвётся. Без неё игра отвечает чуть быстрее, но в движении картинка может рваться.",
        "o.fastload": "Быстрая загрузка",
        "o.fastload.tip": "Порт читает файлы игры сразу, но сама игра тратит по шагу на кадр на каждый файл, поэтому локация загружалась две-три секунды за экраном NOW LOADING. С этой настройкой файлы загружаются за кадр-другой и следующая локация появляется сразу. Выключено: загрузка как в оригинале, вместе с экраном NOW LOADING.",
        "o.ach": "Показывать полученные достижения",
        "o.ach.tip": "Steam рисует уведомление о достижении только в окне Limited Run, а оно скрыто, пока идёт порт, поэтому вы бы его не увидели. С этой настройкой порт показывает своё уведомление: название и значок достижения из Steam, на языке Steam и со звуком Steam.\nДостижения открываются в Steam в любом случае; выключите, если хотите играть без уведомлений.",
        "o.res": "Внутреннее разрешение:",
        "o.res.tip": "Насколько чётко рисуется 3D. 1x — разрешение самой PlayStation; каждый следующий шаг чётче и сильнее нагружает видеокарту. 4x подходит для экрана 1080p, 8x — для 4K.",
        "o.crt": "Фильтр ЭЛТ:",
        "c.off": "Выключен",
        "c.scanlines": "Строки развёртки",
        "c.aperture": "Апертурная решётка",
        "c.tv": "Телевизор (выпуклый)",
        "o.aa": "Сглаживание:",
        "o.tf": "Фильтрация текстур:",
        "t.off": "Как в оригинале (чётко)",
        "t.bilinear": "Сглаженная",
        "t.3d": "Сглаженная, только 3D",
        "o.fx.tip": "Как выглядит изображение. Фильтр ЭЛТ: строки развёртки монитора; апертурная решётка добавляет цветные полосы Trinitron; телевизор — домашний, со щелевой маской и выпуклым экраном. Сглаживание убирает лесенки на краях 3D: FXAA лёгкое (нужно внутреннее разрешение не ниже 2x), SSAA рисует в удвоенном внутреннем разрешении и усредняет (тяжелее). Фильтрация сглаживает текстуры; «только 3D» оставляет 2D-спрайты чёткими.",
        "o.fps": "Частота кадров:",
        "f.auto": "Авто (частота экрана)",
        "f.off": "Как в игре",
        "o.fps.tip": "Сколько кадров в секунду показывает порт. «Авто» подстраивается под ваш экран: европейские версии делают 50 шагов в секунду (скорость консоли PAL), и на экране 60 Гц и выше промежуточные кадры достраиваются, так что движение плавное, без рывка каждые несколько кадров. Скорость игры не меняется. «Как в игре» показывает один кадр на шаг (как в оригинале; в европейских версиях это даёт рывки на экранах 60 Гц).",
        "o.prompts": "Значки кнопок в текстах:",
        "o.prompts.tip": "Кнопки, которые показывают тексты и подсказки игры («нажми ✕»…). «Авто» меняет их на геймпад или клавиатуру, которыми вы пользовались последними.",
        "p.auto": "Авто (последнее устройство)",
        "p.keyboard": "Клавиатура (назначенные клавиши)",
        "pregen": "Подготовка файлов из игры (исправленный ролик, широкие картинки локаций, картинки достижений)…",
        "pregen.n": "Подготовка файлов из игры: исправленный ролик, широкие картинки локаций, картинки достижений ({0} из {1})…",
        "pregen.fail": "Не удалось подготовить файлов: {0} из {1}. Установите патч заново, чтобы повторить (картинки локаций создаются и при первом входе в них).",
        "o.note": "Ваши сохранения Limited Run остаются у Limited Run; порт хранит собственную карту памяти рядом с ними (Saved Games\\Limited Run Games\\Tomba\\TombiPort), поэтому Steam Cloud сохраняет и её.",
        "lang.fr": "Французский",
        "lang.de": "Немецкий",
        "lang.it": "Итальянский",
        "lang.nl": "Нидерландский",
        "lang.es": "Испанский",
        "lang.pt": "Португальский",
        "lang.se": "Шведский",
        "lang.dk": "Датский",
        "sh.hint": "Те же фильтры, что в RetroArch: официальный набор GLSL от libretro, скачивается отдельно (около 27 МБ). Выбранный шейдер заменяет фильтр ЭЛТ и FXAA с вкладки «Изображение». Чтобы он заработал, нажмите «{0}».",
        "sh.dl": "Скачать шейдеры",
        "sh.redl": "Скачать заново",
        "sh.dling": "Скачивание шейдеров… {0}",
        "sh.ok": "Готово шейдеров: {0}.",
        "sh.fail": "Не удалось скачать: {0}",
        "sh.needpatch": "Сначала установите патч: шейдеры помещаются в его папку TombiPort.",
        "sh.on": "Использовать шейдер",
        "sh.cur": "Рекомендуемые",
        "sh.fav": "Избранные",
        "sh.all": "Все шейдеры",
        "sh.favnone": "Избранных пока нет: выберите шейдер и нажмите «☆ В избранное».",
        "sh.addfav": "☆ В избранное",
        "sh.unfav": "★ Убрать из избранного",
        "sh.allpick": "Другой шейдер (всего {0})…",
        "sh.prev": "Просмотр на вашей игре",
        "sh.params": "Параметры шейдера",
        "sh.reset": "По умолчанию",
        "sh.noparams": "У этого шейдера нет параметров.",
        "sh.busy": "Создаётся изображение для просмотра…",
        "sh.noprev": "Просмотра нет: сначала установите патч.",
        "sh.prevfail": "Не удалось создать изображение для просмотра.",
        "sh.off": "Нет",
        "shd.off": "Изображение без шейдера.",
        "shd.pixel_aa": "Чёткие пиксели без лесенок. Выбор Retro Game Corps для PlayStation.",
        "shd.bandlimit": "Сглаженные пиксели, которые не мерцают в движении.",
        "shd.crt_1tap": "Лёгкий ЭЛТ: простые строки развёртки.",
        "shd.zfast": "Лёгкий ЭЛТ с выпуклым экраном и сведением лучей (S-Video).",
        "shd.royale_pal": "crt-royale с телевизионным сигналом PAL (r57shell): цвета и растекание цвета композитного видео PAL. Очень тяжёлый.",
        "shd.blurpi": "Мягкий ЭЛТ для скромных компьютеров.",
        "shd.consumer": "Домашний телевизор с маской и выпуклым экраном. Тяжёлый.",
        "shd.royale": "Самый полный ЭЛТ. Очень тяжёлый: только для мощных видеокарт.",
        "heavy.1": "Лёгкий",
        "heavy.2": "Средний",
        "heavy.3": "Тяжёлый",
    },
}

# Windows' primary language ids (LANGID & 0x3FF) -> the texts above
for _l, _d in TEXTS.items():       # Hari's shaders: the texts are the launchers'
    _d.update(shader_presets.HARI_TEXTS.get(_l, {}))

WIN_PRIMARY = {0x0A: "es", 0x0C: "fr", 0x07: "de", 0x10: "it", 0x16: "pt", 0x13: "nl", 0x1D: "sv", 0x06: "da",
               0x11: "ja", 0x19: "ru"}
