/* The subtitles of the 100 year old man's movie (port2/runtime/movie_subs.c), one list per voice of the disc's
 * MOVIE/100_<letter>.STR (PAL: B English, F French, G German, I Italian, H Dutch, S Spanish, P Portuguese, W Swedish,
 * D Danish) and MOVIE/100US.STR (USA, the English voice).  Written for the port from what each voice says (the audio
 * of the disc's movie, transcribed and checked line by line), with the names of the game's own text in that language
 * (the Koma Pigs: "Cerdos Koma", "cochons Koma", "Koma-Schweine"...; the voices say "Komabuta", the Japanese name;
 * Tomba! Special Edition's own subtitles say "Kuma Pigs" in English).  Times in seconds from the movie's first frame
 * (15 frames per second); a line break is '\n'.  UTF-8. */

static const SubCue SUBS_B[] = {
    {0.00, 3.60, "This was once a beautiful,\npeaceful land..."},
    {4.10, 6.30, "until seven Evil Pigs came."},
    {6.65, 9.50, "They suddenly appeared\nand used their powers"},
    {9.50, 12.85, "to change this land\ninto an ugly world."},
    {13.15, 16.30, "For some reason, the Evil Pigs\nseemed to be collecting gold."},
    {16.45, 19.58, "I bet your Grandpa's bracelet\nthat was stolen by the Koma Pigs"},
    {19.58, 21.30, "was made out of gold too."},
    {21.45, 24.25, "The seven Evil Pigs are hiding\nsomewhere in this world."},
    {24.25, 28.15, "If you find them, I'm sure you'll be able\nto find your bracelet as well."},
    {28.15, 30.60, "Just remember to be very careful."},
};

static const SubCue SUBS_F[] = {
    {0.00, 3.40, "Il faisait bon vivre\ndans ce pays autrefois,"},
    {3.40, 6.20, "avant l'arrivée\ndes sept vilains cochons."},
    {6.40, 9.30, "Ils arrivèrent sans crier gare,\nse servant de leur pouvoir"},
    {9.30, 12.40, "pour transformer ce pays\nen un univers terrifiant."},
    {13.05, 16.20, "Pour une raison inconnue, ces\nvilains cochons recherchent de l'or."},
    {16.40, 19.80, "Je parie que le bracelet de grand-père\nqui a été volé par les cochons Koma"},
    {19.80, 21.50, "était lui aussi en or."},
    {21.70, 24.05, "Les sept vilains cochons\nse cachent dans cet univers."},
    {24.05, 27.60, "Si tu les retrouves, je suis sûr\nque tu retrouveras aussi ton bracelet."},
    {27.75, 30.30, "Mais surtout, sois prudent..."},
};

static const SubCue SUBS_G[] = {
    {0.00, 3.95, "Dies war einst ein\nwunderschönes, friedliches Land."},
    {4.20, 7.10, "Bis sieben Böse Schweine kamen."},
    {7.25, 12.10, "Sie tauchten plötzlich auf und verwandelten\ndieses Land in eine hässliche Welt."},
    {12.35, 15.95, "Aus irgendeinem Grund sammeln\ndie Bösen Schweine Gold."},
    {16.20, 21.15, "Das Armband deines Opas, das die Koma-Schweine\ngestohlen haben, war sicher auch aus Gold."},
    {21.55, 25.35, "Die sieben Bösen Schweine verstecken\nsich irgendwo in dieser Welt."},
    {25.45, 28.55, "Wenn du sie findest, findest\ndu bestimmt auch dein Armband."},
    {28.55, 30.80, "Aber sei sehr vorsichtig!"},
};

static const SubCue SUBS_I[] = {
    {0.00, 3.45, "Questa era una terra pacifica,\ndi grande bellezza,"},
    {3.65, 7.10, "ma un giorno arrivarono\nsette maiali malvagi."},
    {7.20, 9.75, "Giunsero all'improvviso\ne usarono i loro poteri"},
    {9.75, 11.95, "per distruggere questo mondo."},
    {12.20, 15.90, "Per qualche ragione, quei malvagi\nmaiali collezionano oro."},
    {16.20, 19.30, "Scommetto che il bracciale di tuo nonno\nrubato dai maiali Koma"},
    {19.30, 20.90, "è un bracciale d'oro!"},
    {21.15, 25.50, "I sette maiali malvagi si nascondono\nin qualche angolo di questa terra."},
    {25.50, 28.50, "Se li trovi, ritroverai\nanche il bracciale..."},
    {28.50, 30.70, "Ma ricorda di stare attento!"},
};

static const SubCue SUBS_H[] = {
    {0.00, 3.00, "Eens was dit een\nprachtig, vredig land,"},
    {3.05, 5.80, "totdat de zeven\nSlechte Varkens kwamen."},
    {5.85, 8.55, "Ze verschenen uit het niets en\ngebruikten hun krachten"},
    {8.55, 11.95, "om dit land te veranderen\nin een lelijke wereld."},
    {12.05, 15.85, "Om de een of andere reden verzamelen\nde Slechte Varkens goud."},
    {16.05, 20.10, "Ik durf te wedden dat jouw opa's armband,\ndie gestolen werd door de Koma Varkens,"},
    {20.10, 21.85, "ook van goud was gemaakt."},
    {22.00, 25.45, "De zeven Slechte Varkens verbergen\nzich ergens in deze wereld."},
    {25.45, 27.95, "Als je ze vindt, kun je je\narmband vast ook wel vinden."},
    {27.95, 30.60, "Vergeet niet erg voorzichtig te zijn."},
};

static const SubCue SUBS_S[] = {
    {0.00, 3.60, "Hace tiempo, esta tierra era\nmaravillosa y tranquila,"},
    {3.85, 6.50, "hasta que llegaron\nlos siete Cerdiablos."},
    {6.65, 11.95, "De repente, usaron sus poderes para\ncambiar esta tierra en un mundo abominable."},
    {12.25, 14.30, "Los Cerdiablos recogen oro."},
    {14.40, 17.55, "Apuesto a que la pulsera de tu abuelo\nque robaron los Cerdos Koma"},
    {17.55, 19.35, "era también de oro."},
    {19.60, 22.90, "Los siete Cerdiablos se ocultan\nen algún lugar de este mundo."},
    {23.05, 27.70, "Si los encuentras, estoy seguro de que\ntambién encontrarás la pulsera."},
    {27.70, 30.50, "Recuerda, ten mucho cuidado..."},
};

static const SubCue SUBS_P[] = {
    {0.00, 4.00, "Há muito tempo atrás,\nesta era uma terra bela e calma."},
    {4.20, 6.45, "Até chegarem os sete Porcos Maus."},
    {6.60, 9.28, "Apareceram de repente\ne usaram os seus poderes"},
    {9.28, 11.95, "para transformar tudo\nnum mundo horrível."},
    {12.15, 15.40, "Os Porcos Maus andam a recolher ouro."},
    {15.55, 18.85, "Aposto que a pulseira do teu avô\nque foi roubada pelos Porcos Koma"},
    {18.85, 20.50, "era feita de ouro."},
    {20.60, 24.00, "Os sete Porcos Maus estão\nescondidos algures neste mundo."},
    {24.15, 28.00, "Se os achares, estou certo\nque vais achar a tua pulseira."},
    {28.00, 30.60, "Mas lembra-te, tem muito cuidado."},
};

static const SubCue SUBS_W[] = {
    {0.00, 3.10, "Detta var en gång\nett vackert land,"},
    {3.35, 6.70, "till dess att de sju\ngrymgrisarna anlände."},
    {6.95, 9.85, "Plötsligt fanns de här\noch använde sina krafter"},
    {9.85, 12.70, "för att skapa detta\nvedervärdiga land."},
    {13.10, 16.05, "Grymgrisarna samlade guld\nav någon anledning."},
    {16.15, 19.50, "Jag slår vad om att din farfars armband,\nsom stals av Koma-grisarna,"},
    {19.50, 21.25, "också var gjort av guld."},
    {21.40, 24.70, "De sju grymgrisarna gömmer sig\nnågonstans i denna värld."},
    {24.70, 27.15, "Om du hittar dem hittar\ndu nog ditt armband också."},
    {27.15, 30.40, "Kom ihåg att vara försiktig!"},
};

static const SubCue SUBS_D[] = {
    {0.00, 3.20, "Der var engang et smukt\nog fredeligt land."},
    {3.45, 6.35, "Men så kom de syv onde grise."},
    {6.75, 9.28, "De dukkede pludselig op\nog brugte deres ondskab"},
    {9.28, 12.00, "på at ændre landet\ntil en grim verden."},
    {12.40, 15.45, "Af en eller anden grund\nsamlede de onde grise på guld."},
    {15.55, 20.00, "Jeg er sikker på, at din bedstefars armbånd,\nsom blev stjålet af komagrisene,"},
    {20.00, 21.00, "også var af guld."},
    {21.15, 24.15, "De syv onde grise gemmer sig\net sted i denne verden."},
    {24.15, 27.15, "Hvis du kan finde dem, vil du sikkert\nogså finde armbåndet, min ven."},
    {27.15, 30.40, "Men du skal bare være meget forsigtig."},
};

#define NSUBS(a) (int)(sizeof(a) / sizeof(a[0]))
/* Polish: the dubbed intro of the Polish testing language (patches/pl_intro.wav, played through --movie-audio over
   MOVIE/100_B.STR or 100US.STR), transcribed from that file, with the names of the Polish text patch (Złe Świnie,
   Świnie Koma; patches/lang/pl_glossary.md). */
static const SubCue SUBS_PL[] = {
    {0.00, 3.28, "To była kiedyś piękna,\nspokojna kraina,"},
    {3.30, 6.30, "dopóki nie nadeszło\nsiedem Złych Świń."},
    {6.50, 9.45, "Pojawiły się znikąd\ni użyły swoich mocy,"},
    {9.54, 11.90, "by zmienić ten kraj\nw ohydne miejsce."},
    {12.10, 15.20, "Z jakiegoś powodu\nte Złe Świnie zbierają złoto."},
    {15.48, 19.75, "Założę się, że bransoletka twojego\ndziadka, którą ukradły Świnie Koma,"},
    {19.75, 21.00, "też była ze złota."},
    {21.10, 23.95, "Siedem Złych Świń ukrywa się\ngdzieś w tym świecie."},
    {24.00, 27.40, "Jeśli je znajdziesz, na pewno\nodzyskasz też swoją bransoletkę."},
    {27.44, 30.60, "Pamiętaj tylko,\nbądź bardziej ostrożny."},
};

/* Armenian (patches/hy_intro.wav): written from the dub, with the names of patches/lang/hy_glossary.md (Չարախոզ,
   Կոմա խոզեր, ապարանջան: the voice says "թևնոց") */
static const SubCue SUBS_HY[] = {
    {0.00, 3.52, "Սա մի ժամանակ գեղեցիկ\nու խաղաղ երկիր էր,"},
    {3.54, 6.76, "մինչև որ հայտնվեցին\nյոթ Չարախոզեր։"},
    {6.76, 9.38, "Նրանք անսպասելիորեն հայտնվեցին\nու իրենց ուժով"},
    {9.38, 12.26, "այս երկիրը տգեղ մի\nաշխարհի վերածեցին։"},
    {12.26, 16.42, "Չգիտես ինչու, այդ Չարախոզերը\nկարծես ոսկի են հավաքում։"},
    {16.50, 20.08, "Վստահ եմ՝ պապիկի ապարանջանը,\nոր Կոմա խոզերն են գողացել,"},
    {20.08, 21.22, "նույնպես ոսկուց է։"},
    {21.22, 24.50, "Յոթ Չարախոզերը թաքնվում են\nայս աշխարհում ինչ-որ տեղ։"},
    {24.50, 27.84, "Եթե գտնես նրանց, համոզված եմ,\nապարանջանն էլ կգտնես։"},
    {27.84, 30.60, "Միայն հիշիր՝\nչափազանց զգույշ եղիր։"},
};

static const struct {
    const char *iso;                        /* the movie's file on the disc */
    const SubCue *cues;
    int n;
} SUB_MOVIES[] = {
    {"MOVIE/100_B.STR", SUBS_B, NSUBS(SUBS_B)}, {"MOVIE/100US.STR", SUBS_B, NSUBS(SUBS_B)},
    {"MOVIE/100_F.STR", SUBS_F, NSUBS(SUBS_F)}, {"MOVIE/100_G.STR", SUBS_G, NSUBS(SUBS_G)},
    {"MOVIE/100_I.STR", SUBS_I, NSUBS(SUBS_I)}, {"MOVIE/100_H.STR", SUBS_H, NSUBS(SUBS_H)},
    {"MOVIE/100_S.STR", SUBS_S, NSUBS(SUBS_S)}, {"MOVIE/100_P.STR", SUBS_P, NSUBS(SUBS_P)},
    {"MOVIE/100_W.STR", SUBS_W, NSUBS(SUBS_W)}, {"MOVIE/100_D.STR", SUBS_D, NSUBS(SUBS_D)},
};

/* a dubbed intro (--movie-audio FILE, FILE named <key>_intro.wav) and its subtitles; a dub without an entry here has
   none (the disc's cues are for the disc's voice) */
static const struct {
    const char *key;
    const SubCue *cues;
    int n;
} SUB_DUBS[] = {
    {"pl", SUBS_PL, NSUBS(SUBS_PL)},
    {"hy", SUBS_HY, NSUBS(SUBS_HY)},
};
