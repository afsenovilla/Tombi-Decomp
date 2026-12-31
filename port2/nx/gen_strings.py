#!/usr/bin/env python3
"""gen_strings.py RES_DIR OUT.h: the Switch menu's texts (port2/nx/menu.c) from the Android launcher's strings.xml files
(the same options with the same names in every language), plus the few that only this menu has (OWN below)."""
import re, sys, os, html
LANGS = ["en", "es", "fr", "de", "it", "nl", "pt", "sv", "da", "pl"]
KEYS = """play on off opt_lang lang_testing opt_textpatch opt_aspect aspect_auto opt_skipintro opt_subtitles opt_achievements
cat_image opt_ires ires_orig opt_crt fx_off crt_scanlines crt_aperture crt_tv opt_aa opt_tf tf_bilinear tf_3d opt_hz60
opt_zoom opt_showfps cat_pad opt_dualshock opt_rumble rumble_off opt_prompts page_extras opt_cut opt_fastload opt_debug
opt_showcoll opt_inflives opt_infhealth opt_nosaveheal opt_uilang uilang_auto rail_play rail_image rail_pad rail_extras
rail_disc disc_missing disc_pick quit ach_scenes_make""".split()
OWN = {
    "hint": dict(en="D-pad: move · A: choose · Left / Right: change · B: back · L / R: page · +: play",
                 es="Cruceta: mover · A: elegir · Izq. / Der.: cambiar · B: volver · L / R: página · +: jugar",
                 fr="Croix : bouger · A : choisir · Gauche / Droite : changer · B : retour · L / R : page · + : jouer",
                 de="Steuerkreuz: bewegen · A: wählen · Links / Rechts: ändern · B: zurück · L / R: Seite · +: spielen",
                 it="Croce: sposta · A: scegli · Sin. / Des.: cambia · B: indietro · L / R: pagina · +: gioca",
                 nl="D-pad: bewegen · A: kiezen · Links / Rechts: wijzigen · B: terug · L / R: pagina · +: spelen",
                 pt="Direcional: mover · A: escolher · Esq. / Dir.: mudar · B: voltar · L / R: página · +: jogar",
                 sv="Styrkors: flytta · A: välj · Vänster / Höger: ändra · B: tillbaka · L / R: sida · +: spela",
                 da="D-pad: flyt · A: vælg · Venstre / Højre: skift · B: tilbage · L / R: side · +: spil",
                 pl="Krzyżak: ruch · A: wybierz · Lewo / Prawo: zmień · B: wróć · L / R: strona · +: graj"),
    "hint_files": dict(en="A: open / choose · B: up one folder · L / R: page",
                       es="A: abrir / elegir · B: subir una carpeta · L / R: página",
                       fr="A : ouvrir / choisir · B : dossier parent · L / R : page",
                       de="A: öffnen / wählen · B: Ordner nach oben · L / R: Seite",
                       it="A: apri / scegli · B: cartella superiore · L / R: pagina",
                       nl="A: openen / kiezen · B: map omhoog · L / R: pagina",
                       pt="A: abrir / escolher · B: pasta acima · L / R: página",
                       sv="A: öppna / välj · B: en mapp upp · L / R: sida",
                       da="A: åbn / vælg · B: en mappe op · L / R: side",
                       pl="A: otwórz / wybierz · B: folder wyżej · L / R: strona"),
    "copy_here": dict(en="Copy the image of your own disc (.bin, .iso or .chd) to /switch/tombi/ on the SD card, or choose it here:",
                      es="Copia la imagen de tu propio disco (.bin, .iso o .chd) a /switch/tombi/ en la tarjeta SD, o elígela aquí:",
                      fr="Copiez l'image de votre propre disque (.bin, .iso ou .chd) dans /switch/tombi/ sur la carte SD, ou choisissez-la ici :",
                      de="Kopiere das Image deiner eigenen Disc (.bin, .iso oder .chd) nach /switch/tombi/ auf der SD-Karte oder wähle es hier:",
                      it="Copia l'immagine del tuo disco (.bin, .iso o .chd) in /switch/tombi/ sulla scheda SD, oppure sceglila qui:",
                      nl="Kopieer de image van je eigen schijf (.bin, .iso of .chd) naar /switch/tombi/ op de SD-kaart, of kies hem hier:",
                      pt="Copie a imagem do seu próprio disco (.bin, .iso ou .chd) para /switch/tombi/ no cartão SD, ou escolha-a aqui:",
                      sv="Kopiera avbilden av din egen skiva (.bin, .iso eller .chd) till /switch/tombi/ på SD-kortet, eller välj den här:",
                      da="Kopiér billedet af din egen disk (.bin, .iso eller .chd) til /switch/tombi/ på SD-kortet, eller vælg det her:",
                      pl="Skopiuj obraz własnej płyty (.bin, .iso lub .chd) do /switch/tombi/ na karcie SD albo wybierz go tutaj:"),
    "not_game": dict(en="Not a disc the port can play (%s)", es="No es un disco que el port pueda ejecutar (%s)",
                     fr="Ce n'est pas un disque que le port peut lancer (%s)", de="Keine Disc, die der Port starten kann (%s)",
                     it="Non è un disco che il port può avviare (%s)", nl="Geen schijf die de port kan starten (%s)",
                     pt="Não é um disco que o port possa executar (%s)", sv="Inte en skiva som porten kan köra (%s)",
                     da="Ikke en disk, som porten kan køre (%s)", pl="To nie jest płyta, którą port może uruchomić (%s)"),
    "open_nro": dict(en="To play this disc, open %s (an emulator does not start it from here)",
                     es="Para jugar con este disco, abre %s (un emulador no lo inicia desde aquí)",
                     fr="Pour jouer avec ce disque, ouvrez %s (un émulateur ne le lance pas d'ici)",
                     de="Öffne %s, um diese Disc zu spielen (ein Emulator startet es nicht von hier)",
                     it="Per giocare con questo disco, apri %s (un emulatore non lo avvia da qui)",
                     nl="Open %s om deze schijf te spelen (een emulator start het niet vanaf hier)",
                     pt="Para jogar com este disco, abra %s (um emulador não o inicia daqui)",
                     sv="Öppna %s för att spela skivan (en emulator startar den inte härifrån)",
                     da="Åbn %s for at spille disken (en emulator starter den ikke herfra)",
                     pl="Aby zagrać z tej płyty, otwórz %s (emulator nie uruchomi go stąd)"),
    "missing_nro": dict(en="This disc needs %s from the zip, next to tombi.nro", es="Este disco necesita %s del zip, junto a tombi.nro",
                        fr="Ce disque a besoin de %s (dans le zip), à côté de tombi.nro", de="Diese Disc braucht %s aus dem Zip neben tombi.nro",
                        it="Questo disco richiede %s dallo zip, accanto a tombi.nro", nl="Deze schijf heeft %s uit de zip nodig, naast tombi.nro",
                        pt="Este disco precisa de %s do zip, ao lado de tombi.nro", sv="Skivan behöver %s från zip-filen, bredvid tombi.nro",
                        da="Disken kræver %s fra zip-filen ved siden af tombi.nro", pl="Ta płyta wymaga %s z pliku zip, obok tombi.nro"),
    "empty": dict(en="No folders or disc images here", es="Aquí no hay carpetas ni imágenes de disco",
                  fr="Aucun dossier ni image de disque ici", de="Hier sind keine Ordner oder Disc-Images",
                  it="Qui non ci sono cartelle né immagini disco", nl="Hier zijn geen mappen of schijf-images",
                  pt="Não há pastas nem imagens de disco aqui", sv="Inga mappar eller skivavbilder här",
                  da="Ingen mapper eller diskbilleder her", pl="Brak folderów i obrazów płyt"),
    "applet": dict(en="Little memory: start the homebrew menu from a game (hold R while it opens) for the full version.",
                   es="Poca memoria: abre el menú homebrew desde un juego (manteniendo R al abrirlo) para la versión completa.",
                   fr="Peu de mémoire : ouvrez le menu homebrew depuis un jeu (en maintenant R) pour la version complète.",
                   de="Wenig Speicher: Starte das Homebrew-Menü über ein Spiel (R gedrückt halten) für die volle Version.",
                   it="Poca memoria: apri il menu homebrew da un gioco (tenendo premuto R) per la versione completa.",
                   nl="Weinig geheugen: open het homebrewmenu via een spel (houd R ingedrukt) voor de volledige versie.",
                   pt="Pouca memória: abra o menu homebrew a partir de um jogo (segurando R) para a versão completa.",
                   sv="Lite minne: starta homebrewmenyn från ett spel (håll R) för den fullständiga versionen.",
                   da="Lidt hukommelse: start homebrewmenuen fra et spil (hold R) for den fulde version.",
                   pl="Mało pamięci: uruchom menu homebrew z gry (przytrzymując R), aby mieć pełną wersję."),
}
res, out = sys.argv[1], sys.argv[2]
tab = {}
for l in LANGS:
    s = open(os.path.join(res, "values" if l == "en" else "values-" + l, "strings.xml"), encoding="utf-8").read()
    for k, v in re.findall(r'<string name="(\w+)"[^>]*>(.*?)</string>', s, re.S):
        v = html.unescape(v.strip().strip('"')).replace("\\'", "'").replace('\\"', '"').replace("\\n", " ")
        tab[(k, l)] = re.sub(r"%(\d)\$", "%", v)
for k, d in OWN.items():
    for l in LANGS: tab[(k, l)] = d[l]
keys = KEYS + list(OWN)
for k in keys:
    if (k, "en") not in tab: sys.exit("gen_strings: no string " + k)
# Writes a text as a C string.
def c(s): return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
with open(out, "w", encoding="utf-8") as f:
    f.write("/* generated by port2/nx/gen_strings.py: do not edit */\nenum {\n")
    for k in keys: f.write("    S_%s,\n" % k)
    f.write("    S_COUNT\n};\n#define NX_UILANGS %d\nstatic const char *const nx_uilang[NX_UILANGS] = {%s};\n" %
            (len(LANGS), ", ".join(c(l) for l in LANGS)))
    f.write("static const char *const nx_str[NX_UILANGS][S_COUNT] = {\n")
    for l in LANGS:
        f.write("    {\n")
        for k in keys: f.write("        %s,\n" % c(tab.get((k, l), tab[(k, "en")])))
        f.write("    },\n")
    f.write("};\n")
