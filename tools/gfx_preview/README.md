# Preview scripts for the localised graphics (work in progress)

Scratch scripts of the session that drew the NOW LOADING / LOAD / SAVE / TRY AGAIN redraws for the other PAL languages
(`tools/gfx_es`), the Polish and Armenian drafts (`newlangs.py`: shapes the generators lack come from a system font) and
the Select menu labels (`menu.py`, a Python composer on `tools/subscreen_glyphs.py`).  They build the review page
(a private web page with one tab per language) and are kept here so the work is not lost; they are not part of the port.

The exception is `lang_tbtx.py` (with `newlangs.py` and `menu.py` behind it): its `build(out, lang, data, patch)` draws
the graphics pack of a testing language (Polski, Հայերեն) and the PC launcher calls it at Play, so the launcher's exe
carries these three modules (docs/PORT.md "Testing languages").  They read everything from the data folder they are
given and find their fonts through `tools/port_fonts.py`.

They still carry the session's scratch paths (the page file, the VRAM dumps the palettes are read from): point them at
your own before running.  Nothing here is game data.
