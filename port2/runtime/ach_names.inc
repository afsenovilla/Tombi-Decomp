/* Limited Run's official names of the Steam achievements of Tomba! Special Edition (app 2851150), as its Steam
 * community page gives them on 2026-12-16 for English, French, German, Italian, Spanish and Portuguese (the languages
 * Steam has them in; the others are English there too).  Shown by the port's own pop-up where Steam is not (Android,
 * the plain PC port): runtime/achievements.c.  Four spelling slips of the page are fixed here (fr lambeaus, Danceur,
 * neufs; pt LÍngua).  The Spanish name of pig_real is the improved
 * translation's (the user, 2026-12-26; Steam says "Captura al Cerdiablo Real").  The last row of Steam's, "all", has no Steam achievement: it is the platinum trophy's name.
 * The rows after it are the port's own achievements, translated here (Spanish with the improved translation's place
 * names); proper names the user picked (Tomba Club, Tombi/Tomba Express, Ore! Speed!) stay as they are. */
/* the hero's name as the disc spells it (the user, 2026-12-17: "Tomba/i Express según el juego") */
#if PORT_VERSION_PAL
#define ACH_HERO_EXPRESS "Tombi Express"
#else
#define ACH_HERO_EXPRESS "Tomba Express"
#endif
static const char *const ACH_NAMES[][6] = {   /* en fr de it es pt */
    /* fog */ { "Blow Away The Thick Fog", "Souffle sur le brouillard \xC3\xA9pais", "Den dicken Nebel wegblasen", "Soffia via la spessa nebbia", "Despejar la Niebla", "Disperse o nevoeiro" },
    /* wise_man */ { "The 100 Year Old Wise Man", "Le vieil homme sage de 100 ans", "Der 100 Jahre alte Weise Mann", "L'anziano saggio centenario", "El Sabio Anciano Centenario", "O S\xC3\xA1" "bio Com 100 Anos" },
    /* dwarf_language */ { "Beginner's Dwarf Language", "Langue naine pour d\xC3\xA9" "butant", "Grundlage in Zwergisch", "Impara la lingua dei nani", "Lenguaje Enano para Principiantes", "L\xC3\xADngua dos An\xC3\xB5" "es para Iniciantes" },
    /* frog */ { "Frog Friend", "Grenouille amie", "Froschiger Freund", "Una rana per amica", "Esta Rana es mi Pana", "Sapo Amigo" },
    /* seven_dwarves */ { "Seven Missing Dwarfs", "Sept nains disparus", "Wo sind die Sieben Zwerge?", "Sette nani dispersi", "Siete Enanos Despistados", "7 An\xC3\xB5" "es Desaparecidos" },
    /* laugh */ { "LAUGH!", "RIS!", "ZUM LACHEN!", "RIDI!", "\xC2\xA1RISA!", "RIA-SE!" },
    /* pout */ { "POUT!", "BOUDE!", "ZUM SCHMOLLEN!", "PIANGI!", "\xC2\xA1LLANTO!", "BEICINHO!" },
    /* power */ { "Civilized World", "Monde civilis\xC3\xA9", "Zivilisation", "Mondo Civilizzato", "El Mundo Civilizado", "Mundo Civilizado" },
    /* race */ { "Ready, Set, Go!", "\xC3\x80 vos marques, pr\xC3\xAAts, partez!", "Auf die Pl\xC3\xA4tze, Fertig, Los!", "Pronti, partenza, via!", "Preparados... Listos... \xC2\xA1YA!", "Nos Seus Lugares, Preparar, Vai!" },
    /* phoenix */ { "Rise (and Shine) of the Phoenix", "Renaissance du ph\xC3\xA9nix", "Der Ph\xC3\xB6nix Erwacht", "Il Risorgere (e il Brillare) della Fenice", "El Resurgir del Ave F\xC3\xA9nix", "Toca (a acordar) da F\xC3\xA9nix" },
    /* animal_dash */ { "Animal Dash", "Filer comme un animal", "Tierischer Sprint", "Scatto animale", "R\xC3\xA1pido y Furroso", "Corrida de Animais" },
    /* swim */ { "Be Like Water, My Friend", "Sois comme l'eau, mon ami", "Sei wie das Wasser, mein Freund", "Sii come l'acqua, amico mio", "S\xC3\xA9 como el agua, amigo m\xC3\xADo", "Seja como a \xC3\xA1gua, meu amigo" },
    /* dive */ { "Deep Blue", "Bleu profond", "Tiefes Blau", "Profondo blu", "Bajo el Mar", "Azul Profundo" },
    /* gold_medal */ { "Gold Medal Champ", "Champion de m\xC3\xA9" "daille d'or", "Medaillentr\xC3\xA4ger", "Campione da medaglia d'oro", "Campe\xC3\xB3n de la Medalla de Oro", "Medalha Dourada, Campe\xC3\xA3o" },
    /* golden_items */ { "5 Golden Items", "5 items dor\xC3\xA9s", "F\xC3\xBCnf Goldene Gegenst\xC3\xA4nde", "I cinque oggetti dorati", "5 Objetos Dorados", "5 Itens Dourados" },
    /* pants */ { "Shred Threads", "Tissus en lambeaux", "Zerrissene Hosen", "Fili strappati", "Por la Raja de tu Falda", "Cal\xC3\xA7" "as Furadas" },
    /* math_beads */ { "Math Lessons", "Le\xC3\xA7on de maths", "Mathestunde", "Lezioni di matematica", "Clase de Matem\xC3\xA1ticas", "Li\xC3\xA7\xC3\xB5" "es de Matem\xC3\xA1tica" },
    /* pump_rocks */ { "Green Thumb", "Pouce vert", "Gr\xC3\xBCner Daumen", "Pollice verde", "Verde que te quiero verde", "Jeito Para as Plantas" },
    /* exp_red */ { "Fire Fighter", "Combattant du feu", "Feuriger K\xC3\xA4mpfer", "Mangiafuoco", "Dejen paso, que voy ardiendo", "Bombeiro" },
    /* exp_green */ { "Wind Walker", "Marcheur du vent", "Windl\xC3\xA4ufer", "Corri nel vento", "Volando voy, volando vengo", "Caminhante do Vento" },
    /* exp_blue */ { "Water Dancer", "Danseur de l'eau", "Wassert\xC3\xA4nzer", "Danza sull'acqua", "Un ba\xC3\xB1o al a\xC3\xB1o no hace da\xC3\xB1o", "Dan\xC3\xA7" "arino da \xC3\x81gua" },
    /* vitality */ { "Cat's Nine Lives", "Les neuf vies du chat", "Die Katze hat Neun Leben", "Le nove vite del gatto", "Nueve Vidas Felinas", "7 Vidas de Gato" },
    /* all_events */ { "Eventful Evening", "Soir\xC3\xA9" "e mouvement\xC3\xA9" "e", "Volles Abendprogramm", "Serata ricca di eventi", "Un Eventual Anochecer", "Noite Agitada" },
    /* pig_fire */ { "Capture The Fire Pig", "Capture le Fire Pig", "Feuerschwein Gefangen", "Cattura il Maiale di Fuoco", "Captura al Cerdiablo del Fuego", "Captura o Porco de Fogo" },
    /* pig_ghost */ { "Capture the Ghost Pig", "Capture le Ghost Pig", "Geisterschwein Gefangen", "Cattura il Maiale Fantasma", "Captura al Cerdiablo de la Maldici\xC3\xB3n", "Captura o Porco Fantasma" },
    /* pig_mouse */ { "Capture the Mouse Pig", "Capture le Mouse Pig", "M\xC3\xA4useschwein Gefangen", "Cattura il Maiale Topo", "Captura al Cerdiablo de la Tierra", "Captura o Porco Rato" },
    /* pig_storm */ { "Capture the Storm Pig", "Capture le Storm Pig", "Sturmschwein Gefangen", "Cattura il Maiale della Tempesta", "Captura al Cerdiablo de la Tormenta", "Captura o Porco das Tempestades" },
    /* pig_water */ { "Capture the Water Pig", "Capture le Water Pig", "Wasserschwein Gefangen", "Cattura il Maiale d'Acqua", "Captura al Cerdiablo del Agua", "Captura o Porco da \xC3\x81gua" },
    /* pig_forest */ { "Capture the Forest Pig", "Capture le Forest Pig", "Waldschwein Gefangen", "Cattura il Maiale della Foresta", "Captura al Cerdiablo del Bosque", "Captura o Porco da Floresta" },
    /* pig_jungle */ { "Capture the Jungle Pig", "Capture le Jungle Pig", "Dschungelschwein Gefangen", "Cattura il Maiale della Giungla", "Captura al Cerdiablo de la Jungla", "Captura o Porco da Selva" },
    /* pig_real */ { "Capture the Real Evil Pig", "Capture le Real Evil Pig", "Das richtig fiese Schwein Gefangen", "Cattura il Vero Maiale Cattivo", "Captura al verdadero Cerdiablo", "Captura o Verdadeiro Porco Malvado" },
    /* all */ { "Ore! Tomba!", "Ore! Tomba!", "Ore! Tomba!", "Ore! Tomba!", "Ore! Tomba!", "Ore! Tomba!" },
    /* tomba_club (the port's own) */ { "Tomba Club", "Tomba Club", "Tomba Club", "Tomba Club", "Tomba Club", "Tomba Club" },
    /* speed_3h */ { ACH_HERO_EXPRESS, ACH_HERO_EXPRESS, ACH_HERO_EXPRESS, ACH_HERO_EXPRESS, ACH_HERO_EXPRESS, ACH_HERO_EXPRESS },
    /* speed_2h */ { "Pink Blur", "\xC3\x89" "clair rose", "Rosa Blitz", "Lampo rosa", "Rayo rosa", "Rel\xC3\xA2mpago cor-de-rosa" },
    /* speed_1h15 */ { "Ore! Speed!", "Ore! Speed!", "Ore! Speed!", "Ore! Speed!", "Ore! Speed!", "Ore! Speed!" },
    /* fumes */ { "Running on Fumes", "Jusqu'\xC3\xA0 la derni\xC3\xA8re goutte", "Bis zum letzten Tropfen", "Fino all'ultima goccia", "Dep\xC3\xB3sito en reserva", "At\xC3\xA9 \xC3\xA0 \xC3\xBAltima gota" },
    /* bacon_fire */ { "Ten-Second Bacon: Lava Caves", "Bacon en 10 secondes : Fire Pig", "Zehn-Sekunden-Speck: Feuerschwein", "Pancetta in 10 secondi: Maiale di Fuoco", "Beicon vuelta y vuelta: Cuevas de lava", "Bacon em 10 segundos: Porco de Fogo" },
    /* bacon_ghost */ { "Ten-Second Bacon: Haunted Mansion", "Bacon en 10 secondes : Ghost Pig", "Zehn-Sekunden-Speck: Geisterschwein", "Pancetta in 10 secondi: Maiale Fantasma", "Beicon vuelta y vuelta: Mansi\xC3\xB3n encantada", "Bacon em 10 segundos: Porco Fantasma" },
    /* bacon_mouse */ { "Ten-Second Bacon: Baccus Village", "Bacon en 10 secondes : Mouse Pig", "Zehn-Sekunden-Speck: M\xC3\xA4useschwein", "Pancetta in 10 secondi: Maiale Topo", "Beicon vuelta y vuelta: Ciudad Baco", "Bacon em 10 segundos: Porco Rato" },
    /* bacon_storm */ { "Ten-Second Bacon: Phoenix Mountain", "Bacon en 10 secondes : Storm Pig", "Zehn-Sekunden-Speck: Sturmschwein", "Pancetta in 10 secondi: Maiale della Tempesta", "Beicon vuelta y vuelta: Monta\xC3\xB1" "a del F\xC3\xA9nix", "Bacon em 10 segundos: Porco das Tempestades" },
    /* bacon_water */ { "Ten-Second Bacon: Trick Village", "Bacon en 10 secondes : Water Pig", "Zehn-Sekunden-Speck: Wasserschwein", "Pancetta in 10 secondi: Maiale d'Acqua", "Beicon vuelta y vuelta: Ciudad de los trucos", "Bacon em 10 segundos: Porco da \xC3\x81gua" },
    /* bacon_forest */ { "Ten-Second Bacon: 100 Flower Forest", "Bacon en 10 secondes : Forest Pig", "Zehn-Sekunden-Speck: Waldschwein", "Pancetta in 10 secondi: Maiale della Foresta", "Beicon vuelta y vuelta: Bosque de las 100 flores", "Bacon em 10 segundos: Porco da Floresta" },
    /* bacon_jungle */ { "Ten-Second Bacon: Deep Jungle", "Bacon en 10 secondes : Jungle Pig", "Zehn-Sekunden-Speck: Dschungelschwein", "Pancetta in 10 secondi: Maiale della Giungla", "Beicon vuelta y vuelta: Jungla profunda", "Bacon em 10 segundos: Porco da Selva" },
    /* bacon_real */ { "Ten-Second Bacon: Real Evil Pig", "Bacon en 10 secondes : Real Evil Pig", "Zehn-Sekunden-Speck: Richtig fieses Schwein", "Pancetta in 10 secondi: Vero Maiale Cattivo", "Beicon vuelta y vuelta: El verdadero Cerdiablo", "Bacon em 10 segundos: Verdadeiro Porco Malvado" },
    /* cant_touch */ { "Can't Touch This", "Intouchable", "Unantastbar", "Intoccabile", "Intocable", "Intoc\xC3\xA1vel" },
    /* pigs_fly */ { "When Pigs Fly", "Quand les cochons voleront", "Wenn Schweine fliegen", "Quando i maiali volano", "Cuando los cerdos vuelen", "Quando os porcos voarem" },
    /* by_numbers */ { "By the Numbers", "Compter jusqu'\xC3\xA0 dix", "Bis zehn z\xC3\xA4hlen", "Conta fino a dieci", "Cuenta hasta diez", "Conta at\xC3\xA9 dez" },
    /* overflowing */ { "Overflowing", "\xC3\x80 ras bord", "Randvoll", "Pieno fino all'orlo", "A rebosar", "A transbordar" },
    /* leftovers (secret) */ { "Leftovers", "Les restes", "\xC3\x9C" "berbleibsel", "Avanzi", "Vestigios", "Restos" },
    /* bells */ { "For Whom the Bell Tolls", "Pour qui sonne le glas", "Wem die Stunde schl\xC3\xA4gt", "Per chi suona la campana", "Por qui\xC3\xA9n doblan las campanas", "Por quem os sinos dobram" },
    /* no_save */ { "Signs? What Signs?", "Des panneaux ? Quels panneaux ?", "Schilder? Welche Schilder?", "Cartelli? Quali cartelli?", "\xC2\xBF" "Carteles? \xC2\xBFQu\xC3\xA9 carteles?", "Placas? Quais placas?" },
    /* as_started */ { "Just As I Started", "Comme au d\xC3\xA9" "but", "Wie am Anfang", "Come all'inizio", "Como empec\xC3\xA9", "Tal como comecei" },
    /* get_a_life */ { "Get a Life", "Trouve-toi une vie", "Hol dir ein Leben", "Fatti una vita", "B\xC3\xBAscate una vida", "Arranja uma vida" },
    /* friends */ { "Proof of Friendship", "Preuve d'amiti\xC3\xA9", "Freundschaftsbeweis", "Prova d'amicizia", "Prueba de amistad", "Prova de amizade" },
};
