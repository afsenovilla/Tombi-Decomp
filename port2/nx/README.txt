Tombi! port for Nintendo Switch (homebrew)            ** EXPERIMENTAL **

This version is experimental. It has been run in an emulator, not on a real console yet: it may be slow, show
picture faults or close by itself. Keep a copy of your saves. If you try it, please report how it went (see the end).

WHAT YOU NEED
  - A console that runs homebrew (Atmosphere).
  - An image of your own disc: .chd, .bin or .iso. No game data is included. The discs it plays:
      Tombi! (Europe)   SCES-01331 and SCES-01330, Rev 1 and Rev 0
      Tomba! (USA)      SCUS-94236
      Tomba! (Japan)    SLPS-01144

INSTALL
  1. Extract this .zip and copy its "switch" folder to the root of the SD card. Copy all of it: the "games" folder
     inside holds the USA, Japanese and Rev 0 games.
  2. Copy your disc image to /switch/tombi/ on the SD card. The card then looks like this:
         /switch/tombi/tombi.nro
         /switch/tombi/games/tombi_usa.nro, tombi_jp.nro, tombi_rev0.nro
         /switch/tombi/your disc image.chd

PLAY
  3. Open the homebrew menu over a game: hold R while you start any installed game, and keep it held until the
     homebrew menu shows. Opening it from the Album leaves the port much less memory (it lowers its own picture
     options then).
  4. Choose "Tombi! port". With several disc images on the card, choose one in the menu: Disc.
  5. Set the language and the picture if you want, then Play.

CONTROLS
  The buttons go by their place on the PlayStation pad:
      B = Cross        A = Circle        Y = Square        X = Triangle
      + = Start        - = Select        L / R = L1 / R1   ZL / ZR = L2 / R2
  The menu takes the touch screen too.

SAVES
  Your memory cards are in /switch/tombi/saves/ (saves_usa, saves_jp and saves_rev0 for the other discs): the same
  files as the port's on PC and Android, so a save moves between them by copying it.

UPDATE
  Copy the "switch" folder of the new .zip over the old one. Your disc image, saves and settings stay.

IF SOMETHING FAILS
  The log is /switch/tombi/log.txt (log_prev.txt is the one of the start before). Report the problem with that file,
  the room you were in and what you did: https://github.com/afsenovilla/Tombi-Decomp/issues
