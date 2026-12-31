/* The message texts said for the keyboard (the user, 2026-12-13): with the keyboard button icons (--prompts keyboard,
 * or auto after a key was pressed) "Press the X button" reads "Press the X key", "el botón X" reads "la tecla X", and
 * the directional button is the arrow keys ("Press UP on the Directional button and the X button" -> "Press UP and the
 * X key": the arrow is drawn as its own key).
 *
 * Done when a message box opens (runtime/msg_fixes.c port_text_fix_message, called from openMessageBox): the dialogue's
 * words are read as characters (the glyphs of the loaded bank recognised by the sha1 of their pixels, kb_charmap.inc,
 * made by tools/kb_charmap_gen.py), the language's phrase rules below are applied, and the result is written back with
 * the bank's own glyphs into a copy that the box shows.  Nothing of the game's data is in this file: rules in plain
 * text and glyph hashes.  A dialogue that needs a letter its bank lacks keeps its original words, so does one whose
 * box would grow past the screen.  The box width ({BOX w h}) follows the widest line, + 16 as the game's own boxes.
 *
 * Rule syntax: a space matches a run of spaces / line breaks; '@' an arrow glyph, '#' a face-button glyph (both copied
 * to the replacement in order); letters match either case, and a match that starts with a capital gets a capital.  In
 * the replacement '|' is a space that takes the first line break the match consumed; the other consumed breaks are
 * dropped (the lines join).  When that makes a box too wide, a second pass gives them to the last spaces of the
 * replacement and also uses the rules that start with '~' (they keep a line break the others drop). */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

extern int port_prompt_style;   /* shims/prompts.c: 8 = PROMPT_KEYBOARD */
extern int port_lang;           /* 0..8 = "BFGIHSPWD" */
extern void port_sha1(const void *p, unsigned n, unsigned char out[20]);
extern int port_kb_wide_n(int k);          /* shims/prompts.c: key k's wide-key pieces, 0 = a square key */
extern int port_kb_wide_adv(int k, int j);

static const struct {
    unsigned char w, key[6];
    unsigned short ch;
} CHARMAP[] = {
#include "kb_charmap.inc"
};

typedef struct {
    const char *from, *to;
} Rule;
static const Rule RULES_B[] = {
    {"~@ on the directional button ", "@|"},
    {"@ on the directional button", "@"},
    {"@ directional button", "@ key"},
    {"and the directional button", "and|an arrow key"},
    {"the directional button and", "an arrow key|and"},
    {"the directional button", "the arrow keys"},
    {"directional button", "arrow keys"},
    {"buttons", "keys"},
    {"button", "key"},
    /* the testing languages run as the English game (port_lang 0) with their text patch (docs/PORT.md "Testing
       languages"): their words never occur in English, so their rules follow.  Polish: przycisk (m) -> klawisz (m),
       the cross pad (krzyżak) -> the arrows (strzałka, f) */
    {"~@ na krzyżaku ", "@|"},
    {"~@ na krzyżaku,", "@,|"},
    {"@ na krzyżaku", "@"},
    {"przeciwny kierunek na krzyżaku", "przeciwną strzałkę"},
    {"na krzyżaku kierunek, w który", "strzałkę w stronę,|w którą"},
    {"razem z krzyżakiem", "razem ze strzałką"},
    {"przycisk # i krzyżak", "klawisz #|i strzałki"},
    {"jednocześnie krzyżak", "jednocześnie strzałkę"},
    {"przyciskiem", "klawiszem"},
    {"przycisków", "klawiszy"},
    {"przyciski", "klawisze"},
    {"przycisku", "klawisza"},
    {"przycisk", "klawisz"},
    /* Armenian: կոճակ (button) -> ստեղն (key), the cross button (խաչաձև կոճակ) -> the arrow (սլաք) */
    {"~@ խաչաձև կոճակի վրա ", "@|"},
    {"~@ խաչաձև կոճակի վրա,", "@,|"},
    {"@ խաչաձև կոճակի վրա", "@"},
    {"խաչաձև կոճակի հակառակ ուղղությունը", "հակառակ սլաքը"},
    {"խաչաձև կոճակի վրա սեղմած պահելով ուզածդ ուղղությունը", "սեղմած պահելով|ուզածդ ուղղության սլաքը"},
    {"~խաչաձև կոճակը", "|սլաքը"},
    {"խաչաձև կոճակը", "սլաքը"},
    {"կոճակն ու", "ստեղնը և"},
    {"կոճակը", "ստեղնը"},
    {"կոճակի", "ստեղնի"},
    {"կոճակ", "ստեղն"},
    /* Russian: кнопка (button, f) -> клавиша (key, f); стрелка направления (the cross's arrow) -> стрелка */
    {"стрелку направления", "стрелку"},
    {"стрелкой направления", "стрелкой"},
    {"стрелка направления", "стрелка"},
    {"стрелки направления", "стрелки"},
    {"кнопку", "клавишу"},
    {"кнопка", "клавиша"},
    {"кнопки", "клавиши"},
    {0, 0}};
static const Rule RULES_S[] = {
    {"~@ en el botón de dirección ", "@|"},
    {"@ en el botón de dirección", "@"},
    {"mantienes en el botón de dirección el sentido hacia el que", "mantienes la flecha|hacia la que"},
    {"a la vez el botón de dirección y", "a la vez una flecha|y"},
    {"pulsado el botón de dirección @", "pulsada la flecha @"},
    {"pulsado el boton de dirección @", "pulsada la flecha @"},
    {"pulsado el botón de dirección", "pulsada una flecha"},
    {"y el botón de dirección @", "y|la flecha @"},
    {"el botón de dirección contraria", "la flecha contraria"},
    {"el botón de dirección @", "la flecha @"},
    {"el boton de dirección @", "la flecha @"},
    {"y el botón de dirección", "y|una flecha"},
    {"el botón de dirección", "las flechas"},
    {"pulsado el botón, no de cuándo lo pulses", "pulsada la tecla,|no de cuándo la pulses"},
    {"pulsado el botón", "pulsada la tecla"},
    {"del botón", "de la tecla"},
    {"el botón", "la tecla"},
    {"el boton", "la tecla"},
    {"un botón", "una tecla"},
    {"los botones", "las teclas"},
    {"botones", "teclas"},
    {"botón", "tecla"},
    {"boton", "tecla"},
    {0, 0}};

/* French, German, Italian, Dutch and Danish already call the buttons keys (touche, Taste, tasto, toets, tast): only
   the directional button becomes the arrow keys.  Portuguese and Swedish say button (botao, knapp): key (tecla,
   tangent).  Written from every dialogue of the European discs that shows a button or an arrow (the user,
   2026-12-13) */
static const Rule RULES_F[] = {
    {"@ sur le pavé directionnel et", "@ et"},
    {"~@ sur le pavé directionnel ", "@|"},
    {"@ sur le pavé directionnel", "@"},
    {"la touche directionnelle @", "la flèche @"},
    {"la touche directionnelle", "une flèche"},
    {"le pavé directionnel", "les flèches"},
    {0, 0}};
static const Rule RULES_G[] = {
    {"Richtungstasten", "Pfeiltasten"},
    {"Richtungs- taste", "Pfeil-|taste"},
    {"Richtungstaste", "Pfeiltaste"},
    {0, 0}};
static const Rule RULES_I[] = {
    {"~@ sul tasto direzionale ", "@|"},
    {"@ sul tasto direzionale", "@"},
    {"@ sui tasti direzionali", "@"},
    {"del salto sul tasto direzionale", "del salto"},
    {"e il tasto direzionale", "e una freccia"},
    {"il tasto direzionale", "le frecce"},
    {"tasto direzionale", "freccia"},
    {"tasti direzionali", "frecce"},
    {0, 0}};
static const Rule RULES_H[] = {
    {"@ op de richtingtoets en", "@ en"},
    {"~@ op de richtingtoets ", "@|"},
    {"@ op de richtingtoets", "@"},
    {"ingedrukt op de richtingtoets", "ingedrukt"},
    {"houdt op de richtingtoets", "houdt"},
    {"@ richtingtoets", "@ pijltjestoets"},
    {"en de richtingtoets", "en een pijltjestoets"},
    {"richtingtoets", "pijltjestoets"},
    {0, 0}};
static const Rule RULES_P[] = {
    {"~@ no Botão de direcção ", "@|"},
    {"@ no Botão de direcção", "@"},
    {"~@ nos Botões de direcção ", "@|"},
    {"@ nos Botões de direcção", "@"},
    {"primes no Botão de direcção na direcção", "primes a seta da direcção"},
    {"primes no Botão de direcção a direcção", "primes a seta da direcção"},
    {"o Botão de de Direcção @", "a seta @"},
    {"o Botão de direcção @", "a seta @"},
    {"e o Botão de direcção", "e uma seta"},
    {"o Botão de direcção", "as setas"},
    {"Botão de direcção", "seta"},
    {"o botão # button", "a tecla #"},
    {"o botão", "a tecla"},
    {"do botão", "da tecla"},
    {"no botão", "na tecla"},
    {"os botões", "as teclas"},
    {"botões", "teclas"},
    {"botão", "tecla"},
    {0, 0}};
static const Rule RULES_W[] = {
    {"och riktningsknappen", "och en piltangent"},
    {"riktningsknappen", "piltangenterna"},
    {"riktningsknapp", "piltangent"},
    {"knappen", "tangenten"},
    {"knapp", "tangent"},
    {0, 0}};
static const Rule RULES_D[] = {
    {"@ på retningstasten og", "@ og"},
    {"~@ på retningstasten ", "@|"},
    {"@ på retningstasten", "@"},
    {"nede på retningstasten", "nede"},
    {"retning på retningstasten", "retning"},
    {"og retningstasten", "og en piltast"},
    {"retnings- tast nr. @", "pil-|tast @"},
    {"retningstast nr. @", "piltast @"},
    {"tast @", "piltast @"},
    {"retningstasten", "piltasterne"},
    {"retningstast", "piltast"},
    {0, 0}};
static const Rule RULES_NONE[] = {{0, 0}};

/* The rules that change button names into key names, for the game's language. */
static const Rule *rules_for_lang(void) {
#if PORT_VERSION_JP
    return 0;
#else
    switch (port_lang) {
    case 0: return RULES_B;
    case 1: return RULES_F;
    case 2: return RULES_G;
    case 3: return RULES_I;
    case 4: return RULES_H;
    case 5: return RULES_S;
    case 6: return RULES_P;
    case 7: return RULES_W;
    case 8: return RULES_D;
    default: return RULES_NONE;
    }
#endif
}

/* Reads a 16-bit value from a text bank. */
static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
/* Reads a 32-bit value from a text bank. */
static unsigned rd32(const unsigned char *p) { return rd16(p) | rd16(p + 2) << 16; }

/* ---- the bank's glyphs as characters (cached per bank) ---- */
enum { MAX_GLYPHS = 512 };
static const unsigned char *cache_bank;
static unsigned cache_sum;
static unsigned short glyph_ch[MAX_GLYPHS];
static unsigned char glyph_used[MAX_GLYPHS];   /* by the dialogue being rewritten */

/* Finds which letter each glyph of a text bank is. */
static int bank_chars(const unsigned char *bank) {
    unsigned ng = rd16(bank + 14), sum = ng;
    if (ng > MAX_GLYPHS) return 0;
    for (unsigned g = 0; g < ng; g++) sum = sum * 31 + rd16(bank + 144 + 2 * g);
    sum = sum * 31 + rd32(bank + 8);
    if (bank == cache_bank && sum == cache_sum) return 1;
    for (unsigned g = 0; g < ng; g++) {
        const unsigned char *h = bank + rd16(bank + 144 + 2 * g);
        unsigned gh = rd16(h + 2), gw = rd16(h + 4);
        unsigned char s[20];
        glyph_ch[g] = 0;
        if (gh != 16 || !gw || gw > 32) continue;
        port_sha1(h + 8, (gw * gh + 1) / 2, s);
        for (unsigned k = 0; k < sizeof CHARMAP / sizeof CHARMAP[0]; k++)
            if (CHARMAP[k].w == gw && !memcmp(CHARMAP[k].key, s, 6)) {
                glyph_ch[g] = CHARMAP[k].ch;
                break;
            }
    }
    cache_bank = bank;
    cache_sum = sum;
    return 1;
}

/* ---- the text: one u16 per character; a glyph without a character or a control code is a placeholder
   (0xE000 + its index in `ops`, the original words it stands for) ---- */
enum { MAX_TEXT = 2048, MAX_OPS = 512, NL = '\n' };
typedef struct {
    unsigned short at, n;   /* words[at .. at + n) of the original */
} Op;
static unsigned short text[MAX_TEXT], out_text[MAX_TEXT];
static Op ops[MAX_OPS];

/* Checks if a letter is one of the direction buttons. */
static int is_arrow(unsigned c) { return c == 0x2B88 || c == 0x2B89 || c == 0x2B8A || c == 0x2B8B || c == 0x2B07; }
/* Checks if a letter is one of the four round buttons. */
static int is_face(unsigned c) { return c == 0x2715 || c == 0x25CB || c == 0x25A1 || c == 0x25B3; }
/* the port_prompt_key index of a button / arrow glyph's character, -1 none */
static int key_of(unsigned c) {
    switch (c) {
    case 0x2715: return 0;
    case 0x25CB: return 1;
    case 0x25A1: return 2;
    case 0x25B3: return 3;
    case 0x2B89: return 5;
    case 0x2B8B: case 0x2B07: return 6;
    case 0x2B88: return 7;
    case 0x2B8A: return 8;
    }
    return -1;
}
/* Checks if a letter is a space or a new line. */
static int is_sep(unsigned c) { return c == ' ' || c == NL; }
/* Latin-1, the Polish letters of Latin Extended-A (capital first in a pair, but Ł Ń Ź Ż: 0x141 0x143 0x179 0x17B are
   capitals at odd codes), Armenian (capitals 0x531..0x556, small + 0x30) and Russian */
static int ext_upper(unsigned c) {
    if (c >= 0x100 && c <= 0x137) return !(c & 1);
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return c & 1;
    if (c >= 0x14A && c <= 0x177) return !(c & 1);
    return 0;
}
/* Turns a letter into a small one. */
static unsigned fold(unsigned c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 32;
    if (ext_upper(c)) return c + 1;
    if (c >= 0x531 && c <= 0x556) return c + 0x30;
    if (c >= 0x410 && c <= 0x42F) return c + 0x20;
    if (c == 0x401) return 0x451;
    return c;
}
/* Checks if a letter is a capital. */
static int is_upper(unsigned c) { return fold(c) != c; }
/* Checks if it is a letter. */
static int is_letter(unsigned c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xFF && c != 0xD7 && c != 0xF7)
           || (c >= 0x100 && c <= 0x17F) || (c >= 0x531 && c <= 0x556) || (c >= 0x561 && c <= 0x587)
           || (c >= 0x410 && c <= 0x44F) || c == 0x401 || c == 0x451;
}
/* Turns a letter into a capital. */
static unsigned upper(unsigned c) {
    if ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7)) return c - 32;
    if (c >= 0x101 && c <= 0x17E && ext_upper(c - 1)) return c - 1;
    if (c >= 0x561 && c <= 0x586) return c - 0x30;
    if (c >= 0x430 && c <= 0x44F) return c - 0x20;
    if (c == 0x451) return 0x401;
    return c;
}

/* next code point of UTF-8 s (Latin-1 and the BMP: what the rules use) */
static unsigned utf8(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++;
    if (c >= 0xE0) {
        c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
        p += 2;
    } else if (c >= 0xC0) {
        c = (c & 31) << 6 | (p[0] & 63);
        p++;
    }
    *s = (const char *)p;
    return c;
}

/* the rule's pattern at text[i]: the end, the line breaks consumed and the wildcards' characters */
static int match(int n, int i, const char *pat, int *nl, unsigned short *caps, int *ncaps) {
    int j = i;
    unsigned last = 0;
    *nl = 0;
    *ncaps = 0;
    while (*pat) {
        unsigned pc = utf8(&pat);
        last = pc;
        if (pc == ' ') {
            if (j >= n || !is_sep(text[j])) return -1;
            while (j < n && is_sep(text[j])) *nl += text[j++] == NL;
        } else if (pc == '@' || pc == '#') {
            if (j >= n || !(pc == '@' ? is_arrow(text[j]) : is_face(text[j])) || *ncaps >= 8) return -1;
            caps[(*ncaps)++] = text[j++];
        } else {
            if (j >= n || fold(text[j]) != fold(pc)) return -1;
            j++;
        }
    }
    if (is_letter(last) && j < n && is_letter(text[j])) return -1;
    return j;
}

/* Applies the rules to a text. Returns its new length. */
static int apply_rules(int n, const Rule *rules, int second, int force) {
    int o = 0, i = 0, changed = 0;
    while (i < n) {
        int hit = -1, end = 0, nl = 0, ncaps = 0;
        unsigned short caps[8];
        if (i == 0 || !is_letter(text[i - 1]))
            for (int r = 0; rules[r].from; r++) {
                const char *from = rules[r].from;
                if (*from == '~' && !second) continue;
                if (*from == '~') from++;
                if ((end = match(n, i, from, &nl, caps, &ncaps)) >= 0) {
                    hit = r;
                    break;
                }
            }
        if (hit < 0) {
            if (o >= MAX_TEXT) return -1;
            out_text[o++] = text[i++];
            continue;
        }
        const char *rep = rules[hit].to;
        int bars = 0, spaces = 0, ci = 0, first = 1, sp = 0;
        for (const char *q = rep; *q; q++) bars += *q == '|', spaces += *q == ' ';
        int left = second && nl > bars ? nl - bars : 0;   /* second pass: breaks for the last `left` plain spaces */
        while (*rep) {
            unsigned c = utf8(&rep);
            if (o >= MAX_TEXT) return -1;
            if (c == '|') {
                out_text[o++] = nl ? NL : ' ';
                if (nl) nl--;
            } else if (c == ' ') {
                out_text[o++] = sp++ >= spaces - left ? NL : ' ';
            } else if (c == '@' || c == '#') {
                out_text[o++] = ci < ncaps ? caps[ci++] : ' ';
            } else {
                out_text[o++] = (unsigned short)(first && is_upper(text[i]) ? upper(c) : c);
            }
            first = 0;
        }
        i = end;
        changed = 1;
    }
    return changed || force ? o : 0;
}

/* ---- message box hook ---- */
enum { MAX_WORDS = 4096, BOX_MAX = 312 };
static unsigned short copies[4][MAX_WORDS];
static int next_copy;

/* How many values follow a control code of the texts. */
static int args_of(unsigned v) {
    if (v == 0xFFFA || v == 0xFFF6 || v == 0xFFF8) return 2;
    if (v == 0xFFF7 || v == 0xFFF9 || v == 0xFFF2) return 1;
    return 0;
}

/* the rewritten words into copies[next_copy]: 1 done, 0 a box too wide, -1 nothing to do / not possible */
static int rewrite(const unsigned char *p, const unsigned char *bank, unsigned ng, int n, int nops, unsigned fh,
                   unsigned fc, unsigned term, const Rule *rules, int second, int wide) {
    int m = apply_rules(n, rules, second, wide);
    if (m <= 0) return -1;
    int changed = !wide || m != n || memcmp(out_text, text, (size_t)m * sizeof text[0]);
    /* the text -> words, with the bank's glyphs of the dialogue's font */
    unsigned short *w = copies[next_copy];
    int o = 0, box_at = -1;
    for (int i = 0; i < m; i++) {
        unsigned c = out_text[i];
        if (o + 4 >= MAX_WORDS) return -1;
        if (c >= 0xE000 && c < 0xE000 + (unsigned)nops) {
            const Op *op = &ops[c - 0xE000];
            if (rd16(p + 2 * op->at) == 0xFFFA && box_at < 0) box_at = o;
            for (int k = 0; k < op->n; k++) w[o++] = (unsigned short)rd16(p + 2 * (op->at + k));
        } else if (c == NL) {
            w[o++] = 0xFFFD;
        } else if (key_of(c) >= 0 && port_kb_wide_n(key_of(c)) > 0
                   && !(is_arrow(c) && i + 1 < m && is_face(out_text[i + 1]))) {   /* a key with a name: its pieces */
            int k = key_of(c), np = port_kb_wide_n(k);
            if (o + np + 4 >= MAX_WORDS) return -1;
            for (int j = 0; j < np; j++) w[o++] = (unsigned short)(0x8000 | (0xF80 + k * 8 + j));
            changed = 1;
        } else if (is_arrow(c) && !(i + 1 < m && is_face(out_text[i + 1]))) {
            /* an arrow that means a direction: its arrow key (one piece); one right before a button glyph points at it
               ("Yes→✕") and stays the arrow */
            w[o++] = (unsigned short)(0x8000 | (0xF80 + key_of(c) * 8));
            changed = 1;
        } else {
            /* the glyph the dialogue itself writes the character with (a bank can have two: a text patch with a font of
               its own, and the disc's comma), else one of its font */
            unsigned g = 0, best = ng;
            for (; g < ng; g++)
                if (glyph_ch[g] == c && glyph_used[g]) break;
            for (g = g < ng ? g : 0; g < ng; g++) {
                if (glyph_ch[g] != c) continue;
                const unsigned char *h = bank + rd16(bank + 144 + 2 * g);
                if (glyph_used[g] || (rd16(h + 2) == fh && rd16(h) == fc)) break;
                if (best == ng) best = g;
            }
            if (g == ng) g = best;
            if (g == ng) return -1;   /* a letter the bank lacks: the original text */
            w[o++] = (unsigned short)(0x8000 | g);
        }
    }
    w[o++] = (unsigned short)term;
    if (!changed) return -1;
    /* the box: the widest line + 16 */
    if (box_at >= 0) {
        int line = 0, widest = 0;
        for (int i = 0; i < o - 1; i++) {
            unsigned v = w[i];
            if (v == 0xFFFD || v == 0xFFFB) line = 0;
            else if (v >= 0xFFF0) i += args_of(v);
            else if ((v & 0xF000) == 0x8000 && (v & 0xFFF) >= 0xF80) {
                line += port_kb_wide_adv((int)((v & 0xFFF) - 0xF80) / 8, (int)((v & 0xFFF) - 0xF80) % 8);
                if (line > widest) widest = line;
            } else if ((v & 0xF000) == 0x8000 && (v & 0xFFF) < ng) {
                line += (int)rd16(bank + rd16(bank + 144 + 2 * (v & 0xFFF)) + 4);
                if (line > widest) widest = line;
            }
        }
        int old_w = w[box_at + 1], new_w = widest + 16;
        /* a box at the default place ({MOVE 0 0}) or a wide one may grow to the screen's limit; one placed next to a
           speaker keeps at most its width */
        int moved = 0;
        for (int i = box_at + 3; i < o - 1 && i < box_at + 12; i++)
            if (w[i] == 0xFFF6) {
                moved = w[i + 1] || w[i + 2];
                break;
            }
        int lim = old_w >= 240 || !moved ? BOX_MAX : old_w;
        if (new_w > lim) return 0;   /* too wide: the second pass, or the original */
        w[box_at + 1] = (unsigned short)new_w;
    }
    return 1;
}

/* Changes the button names of a message into key names, when the player uses the keyboard. */
int port_kb_text(int words) {
    if (port_prompt_style != 8 || !words) return words;
    const Rule *rules = rules_for_lang();
    extern char *WFM3_DATA;
    const unsigned char *bank = (const unsigned char *)WFM3_DATA;
    const unsigned char *p = (const unsigned char *)(uintptr_t)(unsigned)words;
    int wide = 0;
    for (int k = 0; k < 9; k++) wide |= port_kb_wide_n(k) > 0;
    if (!rules || !bank || memcmp(bank, "WFM3", 4) || !bank_chars(bank)) return words;
    unsigned ng = rd16(bank + 14);
    /* the words -> text */
    int n = 0, nops = 0, nw = 0;
    unsigned fh = 0, fc = 0, font_votes = 0;
    memset(glyph_used, 0, sizeof glyph_used);
    while (nw < MAX_WORDS) {
        unsigned v = rd16(p + 2 * nw);
        if (v == 0xFFFE || v == 0xFFFF) break;
        if (n >= MAX_TEXT) return words;
        int len = 1 + args_of(v);
        if (v == 0xFFFD) text[n++] = NL;
        else if ((v & 0xF000) == 0x8000 && (v & 0xFFF) < ng && glyph_ch[v & 0xFFF]) {
            const unsigned char *h = bank + rd16(bank + 144 + 2 * (v & 0xFFF));
            text[n++] = glyph_ch[v & 0xFFF];
            glyph_used[v & 0xFFF] = 1;
            if (!font_votes++) fh = rd16(h + 2), fc = rd16(h);
        } else {
            if (nops >= MAX_OPS) return words;
            ops[nops].at = (unsigned short)nw;
            ops[nops].n = (unsigned short)len;
            text[n++] = (unsigned short)(0xE000 + nops++);
        }
        nw += len;
    }
    if (nw >= MAX_WORDS) return words;
    for (int i = 0; i < n && !wide; i++) wide |= is_arrow(text[i]);   /* (an arrow: written as its key) */
    if (rules == RULES_NONE && !wide) return words;
    unsigned term = rd16(p + 2 * nw);
    for (int pass = 0; pass < 2; pass++) {
        int r = rewrite(p, bank, ng, n, nops, fh, fc, term, rules, pass, wide);
        if (r == 1) break;
        if (r < 0 || pass) return words;
    }
    unsigned short *w = copies[next_copy];
    next_copy = (next_copy + 1) & 3;
    return (int)(uintptr_t)w;
}
