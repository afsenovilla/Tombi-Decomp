"""The launcher's window for the port's link option (tools/port_link.py): the player's name, a room made or joined by its
code, and Play.  Opened by tools/port_launcher.py; the Android launcher has the same page in LauncherActivity.java."""
import secrets
import threading

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QGuiApplication
from PySide6.QtWidgets import QComboBox, QDialog, QFrame, QHBoxLayout, QLabel, QLineEdit, QPushButton, QVBoxLayout

import i18n
import port_link as L
from i18n import tr

KEYS = ("title", "intro", "name", "create", "or", "code", "join", "copy", "copied", "room", "share", "play", "wait",
        "noroom", "full", "version", "net", "soon", "badcode")
TEXTS = {
    "en": ("Play together",
           "Up to four players share one adventure over the internet, each with their own hair colour. An event finished "
           "by one is finished for everybody, and so are the items and AP. Start a new game or load your save: the room "
           "keeps the progress. These saves are kept apart from your own.",
           "Your name", "Create a room", "or join a friend's", "Room code", "Join", "Copy code", "Copied",
           "You are in room", "Send this code to your friends so that they can join.", "Play", "Connecting…",
           "There is no room with that code.", "The room is full: four players are already in it.",
           "Your version is too old for this room: update the port.", "The server cannot be reached. Check your connection.",
           "The server is not open yet.", "The code has six letters or numbers."),
    "es": ("Jugar juntos",
           "Hasta cuatro jugadores comparten una aventura por internet, cada uno con su color de pelo. Si uno completa un "
           "evento queda completado para todos, y lo mismo con los objetos y los AP. Empieza una partida nueva o carga la "
           "tuya: la sala guarda el progreso. Estas partidas se guardan aparte de las tuyas.",
           "Tu nombre", "Crear una sala", "o entra en la de un amigo", "Código de la sala", "Entrar", "Copiar código",
           "Copiado", "Estás en la sala", "Envía este código a tus amigos para que puedan entrar.", "Jugar",
           "Conectando…", "No hay ninguna sala con ese código.", "La sala está llena: ya hay cuatro jugadores.",
           "Tu versión es demasiado antigua para esta sala: actualiza el port.",
           "No se puede conectar con el servidor. Comprueba tu conexión.", "El servidor todavía no está abierto.",
           "El código tiene seis letras o números."),
    "fr": ("Jouer ensemble",
           "Jusqu'à quatre joueurs partagent une aventure par Internet, chacun avec sa couleur de cheveux. Un événement "
           "terminé par l'un l'est pour tous, de même que les objets et les AP. Commencez une nouvelle partie ou chargez "
           "la vôtre : le salon garde la progression. Ces sauvegardes sont séparées des vôtres.",
           "Votre nom", "Créer un salon", "ou rejoindre celui d'un ami", "Code du salon", "Rejoindre", "Copier le code",
           "Copié", "Vous êtes dans le salon", "Envoyez ce code à vos amis pour qu'ils vous rejoignent.", "Jouer",
           "Connexion…", "Aucun salon n'a ce code.", "Le salon est plein : quatre joueurs y sont déjà.",
           "Votre version est trop ancienne pour ce salon : mettez le port à jour.",
           "Le serveur est injoignable. Vérifiez votre connexion.", "Le serveur n'est pas encore ouvert.",
           "Le code a six lettres ou chiffres."),
    "de": ("Zusammen spielen",
           "Bis zu vier Spieler teilen sich ein Abenteuer über das Internet, jeder mit eigener Haarfarbe. Ein Ereignis, das "
           "einer abschließt, ist für alle abgeschlossen, ebenso Gegenstände und AP. Beginne ein neues Spiel oder lade "
           "deines: Der Raum behält den Fortschritt. Diese Spielstände sind von deinen eigenen getrennt.",
           "Dein Name", "Raum erstellen", "oder dem eines Freundes beitreten", "Raumcode", "Beitreten", "Code kopieren",
           "Kopiert", "Du bist im Raum", "Schick diesen Code deinen Freunden, damit sie beitreten können.", "Spielen",
           "Verbinden…", "Es gibt keinen Raum mit diesem Code.", "Der Raum ist voll: Es sind schon vier Spieler darin.",
           "Deine Version ist zu alt für diesen Raum: Aktualisiere den Port.",
           "Der Server ist nicht erreichbar. Prüfe deine Verbindung.", "Der Server ist noch nicht offen.",
           "Der Code hat sechs Buchstaben oder Ziffern."),
    "it": ("Giocare insieme",
           "Fino a quattro giocatori condividono un'avventura via Internet, ognuno con il suo colore di capelli. Un evento "
           "completato da uno è completato per tutti, e così gli oggetti e gli AP. Inizia una nuova partita o carica la "
           "tua: la stanza conserva i progressi. Questi salvataggi sono separati dai tuoi.",
           "Il tuo nome", "Crea una stanza", "o entra in quella di un amico", "Codice della stanza", "Entra",
           "Copia codice", "Copiato", "Sei nella stanza", "Invia questo codice ai tuoi amici perché possano entrare.",
           "Gioca", "Connessione…", "Non c'è nessuna stanza con quel codice.",
           "La stanza è piena: ci sono già quattro giocatori.",
           "La tua versione è troppo vecchia per questa stanza: aggiorna il port.",
           "Il server non è raggiungibile. Controlla la connessione.", "Il server non è ancora aperto.",
           "Il codice ha sei lettere o numeri."),
    "nl": ("Samen spelen",
           "Tot vier spelers delen één avontuur via internet, elk met een eigen haarkleur. Een gebeurtenis die één speler "
           "voltooit, is voor iedereen voltooid, en dat geldt ook voor voorwerpen en AP. Begin een nieuw spel of laad het "
           "jouwe: de kamer bewaart de voortgang. Deze saves staan los van je eigen saves.",
           "Je naam", "Kamer maken", "of ga naar die van een vriend", "Kamercode", "Meedoen", "Code kopiëren",
           "Gekopieerd", "Je bent in kamer", "Stuur deze code naar je vrienden zodat ze mee kunnen doen.", "Spelen",
           "Verbinden…", "Er is geen kamer met die code.", "De kamer is vol: er zijn al vier spelers.",
           "Je versie is te oud voor deze kamer: werk de port bij.",
           "De server is niet bereikbaar. Controleer je verbinding.", "De server is nog niet open.",
           "De code heeft zes letters of cijfers."),
    "pt": ("Jogar em conjunto",
           "Até quatro jogadores partilham uma aventura pela Internet, cada um com a sua cor de cabelo. Um evento concluído "
           "por um fica concluído para todos, tal como os objetos e os AP. Começa um jogo novo ou carrega o teu: a sala "
           "guarda o progresso. Estas gravações ficam separadas das tuas.",
           "O teu nome", "Criar uma sala", "ou entra na de um amigo", "Código da sala", "Entrar", "Copiar código",
           "Copiado", "Estás na sala", "Envia este código aos teus amigos para que possam entrar.", "Jogar",
           "A ligar…", "Não há nenhuma sala com esse código.", "A sala está cheia: já tem quatro jogadores.",
           "A tua versão é demasiado antiga para esta sala: atualiza o port.",
           "Não é possível contactar o servidor. Verifica a tua ligação.", "O servidor ainda não está aberto.",
           "O código tem seis letras ou números."),
    "sv": ("Spela tillsammans",
           "Upp till fyra spelare delar ett äventyr över internet, var och en med sin egen hårfärg. En händelse som en "
           "spelare klarar är klar för alla, och detsamma gäller föremål och AP. Börja ett nytt spel eller ladda ditt: "
           "rummet behåller framstegen. De här sparfilerna hålls åtskilda från dina egna.",
           "Ditt namn", "Skapa ett rum", "eller gå med i en väns", "Rumskod", "Gå med", "Kopiera kod", "Kopierad",
           "Du är i rummet", "Skicka koden till dina vänner så att de kan gå med.", "Spela", "Ansluter…",
           "Det finns inget rum med den koden.", "Rummet är fullt: det är redan fyra spelare i det.",
           "Din version är för gammal för det här rummet: uppdatera porten.",
           "Servern kan inte nås. Kontrollera din anslutning.", "Servern är inte öppen än.",
           "Koden har sex bokstäver eller siffror."),
    "da": ("Spil sammen",
           "Op til fire spillere deler ét eventyr over internettet, hver med sin egen hårfarve. En begivenhed, som én "
           "fuldfører, er fuldført for alle, og det samme gælder genstande og AP. Start et nyt spil eller indlæs dit: "
           "rummet gemmer fremskridtet. Disse gemte spil holdes adskilt fra dine egne.",
           "Dit navn", "Opret et rum", "eller deltag i en vens", "Rumkode", "Deltag", "Kopiér kode", "Kopieret",
           "Du er i rummet", "Send koden til dine venner, så de kan deltage.", "Spil", "Forbinder…",
           "Der er ikke noget rum med den kode.", "Rummet er fuldt: der er allerede fire spillere i det.",
           "Din version er for gammel til dette rum: opdater porten.",
           "Serveren kan ikke nås. Tjek din forbindelse.", "Serveren er ikke åben endnu.",
           "Koden har seks bogstaver eller tal."),
    "pl": ("Grajcie razem",
           "Do czterech graczy dzieli jedną przygodę przez internet, każdy z własnym kolorem włosów. Wydarzenie ukończone "
           "przez jednego jest ukończone dla wszystkich, tak samo przedmioty i AP. Zacznij nową grę lub wczytaj swoją: "
           "pokój pamięta postępy. Te zapisy są osobno od twoich własnych.",
           "Twoje imię", "Utwórz pokój", "lub dołącz do pokoju znajomego", "Kod pokoju", "Dołącz", "Kopiuj kod",
           "Skopiowano", "Jesteś w pokoju", "Wyślij ten kod znajomym, aby mogli dołączyć.", "Graj", "Łączenie…",
           "Nie ma pokoju z tym kodem.", "Pokój jest pełny: jest w nim już czterech graczy.",
           "Twoja wersja jest za stara dla tego pokoju: zaktualizuj port.",
           "Nie można połączyć się z serwerem. Sprawdź połączenie.", "Serwer nie jest jeszcze otwarty.",
           "Kod ma sześć liter lub cyfr."),
    "hy": ("Խաղալ միասին",
           "Մինչև չորս խաղացող ինտերնետով կիսում են մեկ արկած, ամեն մեկն իր մազերի գույնով։ Մեկի ավարտած իրադարձությունն "
           "ավարտված է բոլորի համար, նույնը՝ իրերն ու AP-ն։ Սկսիր նոր խաղ կամ բեռնիր քոնը. սենյակը պահում է առաջընթացը։ "
           "Այս պահումներն առանձին են քո սեփականներից։",
           "Քո անունը", "Ստեղծել սենյակ", "կամ միացիր ընկերոջ սենյակին", "Սենյակի կոդը", "Միանալ", "Պատճենել կոդը",
           "Պատճենված է", "Դու սենյակում ես", "Ուղարկիր այս կոդը ընկերներիդ, որ կարողանան միանալ։", "Խաղալ",
           "Միացում…", "Այդ կոդով սենյակ չկա։", "Սենյակը լի է. արդեն չորս խաղացող կա։",
           "Քո տարբերակը շատ հին է այս սենյակի համար. թարմացրու պորտը։",
           "Սերվերին հնարավոր չէ միանալ։ Ստուգիր կապը։", "Սերվերը դեռ բաց չէ։", "Կոդը վեց տառ կամ թիվ է։"),
}
# the character of the games played from this launcher, alone too (runtime/guise.c, --character)
WHO = {
    "en": ("Character", "100 Year Old Man"),
    "es": ("Personaje", "Anciano de 100 años"),
    "fr": ("Personnage", "Vieil homme de 100 ans"),
    "de": ("Figur", "100-jähriger Mann"),
    "it": ("Personaggio", "Vecchio di 100 anni"),
    "nl": ("Personage", "Man van 100 jaar"),
    "pt": ("Personagem", "Ancião de 100 anos"),
    "sv": ("Figur", "100-årig gubbe"),
    "da": ("Figur", "100-årig mand"),
    "pl": ("Postać", "Stuletni starzec"),
    "hy": ("Կերպար", "100-ամյա ծերունի"),
}
i18n.add({l: {"lk.who": a, "lk.old": b} for l, (a, b) in WHO.items()})
i18n.add({l: {"lk." + k: t for k, t in zip(KEYS, v)} for l, v in TEXTS.items()})


class LinkDialog(QDialog):
    """exec() returns True with .link connected when the player chose Play."""
    result = Signal(object, str)            # the Link or None, and the key of what went wrong

    def __init__(self, parent, settings):
        super().__init__(parent)
        self.s, self.link, self.busy, self.closed = settings, None, False, False
        self.setWindowTitle(tr("lk.title"))
        self.setMinimumWidth(460)
        v = QVBoxLayout(self)
        v.setContentsMargins(22, 20, 22, 20)
        v.setSpacing(12)
        intro = QLabel(tr("lk.intro"))
        intro.setWordWrap(True)
        v.addWidget(intro)
        v.addWidget(QLabel(tr("lk.name")))
        self.name = QLineEdit(settings.get("link_name") or "")
        self.name.setMaxLength(16)
        self.name.setPlaceholderText("Tombi")
        v.addWidget(self.name)
        v.addWidget(QLabel(tr("lk.who")))
        self.who = QComboBox()
        self.who.addItems(["Tombi", tr("lk.old")])
        self.who.setCurrentIndex(1 if settings.get("character") == 1 else 0)
        self.who.currentIndexChanged.connect(lambda i: settings.__setitem__("character", i))
        v.addWidget(self.who)

        self.choose = QFrame()              # before a room
        c = QVBoxLayout(self.choose)
        c.setContentsMargins(0, 0, 0, 0)
        c.setSpacing(12)
        self.make = QPushButton(tr("lk.create"))
        self.make.setAutoDefault(False)
        self.make.clicked.connect(lambda: self.connect_to(L.new_code(), False))
        c.addWidget(self.make)
        o = QLabel(tr("lk.or"))
        o.setAlignment(Qt.AlignCenter)
        c.addWidget(o)
        row = QHBoxLayout()
        self.code = QLineEdit(settings.get("link_room") or "")
        self.code.setPlaceholderText(tr("lk.code"))
        self.code.setMaxLength(12)
        self.go = QPushButton(tr("lk.join"))
        self.go.clicked.connect(self.join)
        row.addWidget(self.code, 1)
        row.addWidget(self.go)
        c.addLayout(row)
        v.addWidget(self.choose)

        self.inside = QFrame()              # in one
        c = QVBoxLayout(self.inside)
        c.setContentsMargins(0, 0, 0, 0)
        c.setSpacing(10)
        t = QLabel(tr("lk.room"))
        t.setAlignment(Qt.AlignCenter)
        c.addWidget(t)
        self.big = QLabel()
        f = self.big.font()
        f.setPointSizeF(f.pointSizeF() * 2.4)
        f.setBold(True)
        f.setLetterSpacing(f.SpacingType.AbsoluteSpacing, 6)
        self.big.setFont(f)
        self.big.setAlignment(Qt.AlignCenter)
        self.big.setTextInteractionFlags(Qt.TextSelectableByMouse)
        c.addWidget(self.big)
        t = QLabel(tr("lk.share"))
        t.setAlignment(Qt.AlignCenter)
        t.setWordWrap(True)
        c.addWidget(t)
        row = QHBoxLayout()
        self.copy = QPushButton(tr("lk.copy"))
        self.copy.setAutoDefault(False)
        self.copy.clicked.connect(self.copy_code)
        self.play = QPushButton(tr("lk.play"))
        self.play.setObjectName("primary")
        self.play.clicked.connect(self.accept)
        row.addWidget(self.copy, 1)
        row.addWidget(self.play, 1)
        c.addLayout(row)
        self.inside.hide()
        v.addWidget(self.inside)

        v.addStretch(1)
        self.note = QLabel("" if L.RELAY else tr("lk.soon"))
        self.note.setWordWrap(True)
        self.note.setAlignment(Qt.AlignCenter)
        v.addWidget(self.note)
        for b in (self.make, self.go):
            b.setEnabled(bool(L.RELAY))
        self.result.connect(self.connected)

    def copy_code(self):
        QGuiApplication.clipboard().setText(self.big.text())
        self.copy.setText(tr("lk.copied"))

    def join(self):
        code = L.clean_code(self.code.text())
        if not code:
            self.note.setText(tr("lk.badcode"))
            return
        self.connect_to(code, True)

    def connect_to(self, code, join):
        if self.busy:
            return
        if not self.s.get("link_id"):
            self.s["link_id"] = secrets.token_hex(12)       # who the room's colour belongs to: random, only for this
        self.s["link_name"] = self.name.text().strip()
        self.busy = True
        for w in (self.make, self.go, self.name, self.code):
            w.setEnabled(False)
        self.note.setText(tr("lk.wait"))
        link = L.Link(code, self.s["link_name"] or "Tombi", self.s["link_id"], join=join)

        def work():
            why = ""
            try:
                link.connect()
            except L.Refused as e:
                why = str(e) if str(e) in ("noroom", "full", "version") else "net"
            except Exception:               # no network, no such host, TLS
                why = "net"
            if why or self.closed:
                link.close()
            if not self.closed:
                self.result.emit(None if why else link, why)
        threading.Thread(target=work, daemon=True).start()

    def connected(self, link, why):
        self.busy = False
        self.link = link
        if link is None:
            for w in (self.make, self.go, self.name, self.code):
                w.setEnabled(True)
            self.note.setText(tr("lk." + why))
            return
        self.s["link_room"] = link.code
        self.note.setText("")
        self.big.setText(link.code)
        self.choose.hide()
        self.inside.show()
        self.play.setDefault(True)
        self.play.setFocus()
        self.adjustSize()

    def done(self, r):
        self.closed = True
        if not r and self.link:
            self.link.close()
            self.link = None
        super().done(r)
