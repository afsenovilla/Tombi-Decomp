/* Errors in the original English dialogue, fixed when the message box opens (port/fixes.txt hooks openMessageBox).
 *
 * The box keeps a pointer to the dialogue's words (o->d94); when the words are exactly the original wrong ones, the
 * pointer is moved to a corrected copy here.  The copy uses only glyph numbers of the same bank (the glyphs are drawn
 * from the bank in memory), so nothing of the game's data is in this file but glyph indices and box codes.  Matching the
 * whole word stream keeps every other bank, language and disc untouched.
 *
 * English, the Village (AREA00 / AREA13 MFNT001B.WFM dialogue 109, PAL Rev 1, PAL Rev 0 / Steam): "What?  Your heading
 * back home already?" -> "You're heading back home already?" ('\'' and 'e' are glyphs 0x4E and 0x4A of the bank; the
 * line gets 16 px wider, so the box goes from 152 to 168, the game's rule of widest line + 16).
 *
 * Item popups in Italian and French (every MFNTnnnI / MFNTnnnF bank, PAL Rev 1 and Rev 0): "obtained" is one word for
 * all items, written after the name in the feminine ("Bastone Presa", "Bâton Reçue!"), so it is wrong for most of them
 * (Steam forum, 2024).  The popup now says the verb first in a form that agrees with every item, as the improved
 * Spanish does ("Obtienes ..."): "Ottieni Bastone", "Tu obtiens Bâton" ("Obtiens ..." when the name is so long that the
 * line would not fit on the screen: "Lettre du vieux de 10 000 ans", the widest French item; the name alone when even
 * that does not fit).  The letters are the bank's own 8-px glyphs,
 * found by the sha1 of their pixels (the keys of tools/wfm_charmap.json); a bank that lacks one keeps the original. */
#include <stdint.h>
#include <string.h>
#include "port_runtime.h"

static const unsigned short HEADING_OLD[] = {
    0xFFFA, 0x98, 0x37, 0xFFF8, 0x6, 0x0, 0xFFF6, 0x0, 0x0, 0x8047, 0x803D, 0x803E, 0x803F, 0x8046, 0xFFFD, 0x804C,
    0x8045, 0x804D, 0x804B, 0x8040, 0x803D, 0x804A, 0x803E, 0x8044, 0x8050, 0x8057, 0x805A, 0x8040, 0x805D, 0x803E,
    0x804F, 0x805F, 0xFFFD, 0x803D, 0x8045, 0x803A, 0x804A, 0x8040, 0x803E, 0x8042, 0x804B, 0x804A, 0x803E, 0x8044,
    0x8048, 0x8046, 0xFFFC, 0xFFFB, 0xFFFF};
static const unsigned short HEADING_NEW[] = {
    0xFFFA, 0xA8, 0x37, 0xFFF8, 0x6, 0x0, 0xFFF6, 0x0, 0x0, 0x8047, 0x803D, 0x803E, 0x803F, 0x8046, 0xFFFD, 0x804C,
    0x8045, 0x804D, 0x804E, 0x804B, 0x804A, 0x8040, 0x803D, 0x804A, 0x803E, 0x8044, 0x8050, 0x8057, 0x805A, 0x8040,
    0x805D, 0x803E, 0x804F, 0x805F, 0xFFFD, 0x803D, 0x8045, 0x803A, 0x804A, 0x8040, 0x803E, 0x8042, 0x804B, 0x804A,
    0x803E, 0x8044, 0x8048, 0x8046, 0xFFFC, 0xFFFB, 0xFFFF};

static const struct {
    const unsigned short *old, *fixed;
    unsigned n;   /* words of old, the end code included */
} FIXES[] = {
    {HEADING_OLD, HEADING_NEW, sizeof HEADING_OLD / sizeof HEADING_OLD[0]},
};

/* words: the dialogue the box is about to show; returns it, or the corrected copy */
int port_text_fix_message(int words, int index) {
    (void)index;
    const unsigned char *p = (const unsigned char *)(uintptr_t)(unsigned)words;
    if (!p) return words;
    for (unsigned f = 0; f < sizeof FIXES / sizeof FIXES[0]; f++) {
        unsigned i = 0;
        for (; i < FIXES[f].n; i++)
            if ((unsigned)(p[2 * i] | p[2 * i + 1] << 8) != FIXES[f].old[i]) break;
        if (i == FIXES[f].n) {
            words = (int)(uintptr_t)FIXES[f].fixed;
            break;
        }
    }
    extern int port_kb_text(int);
    return port_kb_text(words);   /* runtime/kb_text.c: "button" -> "key" when the keyboard icons are on */
}

/* ---- item popup verb (Italian / French) ---- */
extern void port_sha1(const void *p, unsigned n, unsigned char out[20]);
typedef struct {
    char ch;
    unsigned char key[6];   /* first bytes of the sha1 of the 8x8 glyph's pixels */
} GlyphKey;
static const GlyphKey KEYS[] = {
    {' ', {0xde, 0x8a, 0x84, 0x7b, 0xff, 0x8c}}, {'O', {0x52, 0x56, 0xb0, 0x80, 0x07, 0x5b}},
    {'t', {0xb7, 0x45, 0x82, 0x5d, 0xba, 0x85}}, {'i', {0x91, 0xcd, 0x42, 0xfc, 0x54, 0x43}},
    {'e', {0x98, 0xa9, 0xa0, 0x02, 0x3e, 0x92}}, {'n', {0xd6, 0x42, 0x10, 0x71, 0x29, 0xb1}},
    {'T', {0x60, 0x77, 0x3f, 0x63, 0x99, 0x90}}, {'u', {0x96, 0xde, 0xaf, 0xe8, 0x35, 0x9d}},
    {'o', {0x40, 0x63, 0xbe, 0x1d, 0x5f, 0xa4}}, {'b', {0x3d, 0xe6, 0x0a, 0xa0, 0x78, 0x71}},
    {'s', {0xea, 0xcc, 0x62, 0x19, 0x53, 0x53}}, {'P', {0x71, 0x06, 0x17, 0x48, 0x7e, 0xa5}},
    {'r', {0x36, 0x10, 0x6b, 0x52, 0x22, 0x38}}, {'a', {0x6c, 0x75, 0x84, 0xd9, 0xd1, 0xac}},
    {'R', {0xb1, 0x35, 0xce, 0x13, 0x08, 0x1b}}, {'c', {0x92, 0x75, 0x42, 0x62, 0xcc, 0xb9}},   /* c: the c cedilla */
    {'!', {0x0a, 0x6c, 0x0a, 0x02, 0xaf, 0xf9}},
};
static const struct {
    const char *orig, *verb, *shorter;   /* dialogue 2 of the bank (c = c cedilla), the verb drawn before the name and
                                            the one for a name too wide for it */
} VERBS[] = {
    {" Presa", "Ottieni ", "Ottieni "},
    {" Recue!", "Tu obtiens ", "Obtiens "},
    /* a name too wide even for the shorter verb is shown alone ("Lettera del vecchio dai 10.000 anni", two lines in
       the bank, one in the popup: the original's "... Presa" ran past the box too) */
};
enum { POPUP_TEXT_MAX = 0x138 - 16 };   /* printInfoMessage's port_fit_box: box at most 0x138, 8 pixels of margin on each side */

/* Reads a 16-bit value from a text bank. */
static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
/* Reads a 32-bit value from a text bank. */
static unsigned rd32(const unsigned char *p) { return rd16(p) | rd16(p + 2) << 16; }

/* the character of glyph g of the bank (only the 8-px letters above), 0 if none */
static char glyph_char(const unsigned char *bank, unsigned g) {
    unsigned ng = rd16(bank + 14);
    if (g >= ng) return 0;
    const unsigned char *h = bank + rd16(bank + 144 + 2 * g);
    if (rd16(h + 2) != 8 || rd16(h + 4) != 8) return 0;
    unsigned char sum[20];
    port_sha1(h + 8, 32, sum);
    for (unsigned k = 0; k < sizeof KEYS / sizeof KEYS[0]; k++)
        if (!memcmp(sum, KEYS[k].key, 6)) return KEYS[k].ch;
    return 0;
}

/* bank: the loaded WFM3 bank (WFM3_DATA).  When its dialogue 2 is one of the gendered words above, out (16 words) gets
   the glyph words of the verb to draw before the name and the count is returned, -1 for no verb at all (the name
   alone); 0 when the bank is not one of them (out may be 0: just asks) */
static int popup_name = -1;   /* the dialogue printInfoMessage is about to show as the item name */

/* the glyph words of verb in the bank, 0 when a letter is missing */
static int verb_words(const unsigned char *bank, const char *verb, short *out) {
    unsigned ng = rd16(bank + 14), n = 0;
    for (; verb[n]; n++) {
        unsigned g = 0;
        if (n >= 16) return 0;
        while (g < ng && glyph_char(bank, g) != verb[n]) g++;
        if (g == ng) return 0;
        out[n] = (short)(0x8000 | g);
    }
    return (int)n;
}

/* pixels of the glyphs of dialogue k (the advance widths of the glyph headers) */
static int dialogue_width(const unsigned char *bank, unsigned k) {
    if (k >= rd16(bank + 12)) return 0;
    const unsigned char *d = bank + rd32(bank + 8), *w = d + rd16(d + 2 * k);
    unsigned ng = rd16(bank + 14);
    int px = 0;
    for (unsigned i = 0; i < 64; i++) {
        unsigned v = rd16(w + 2 * i);
        if (v >= 0xFFFE) break;
        if (v == 0xFFFA) i += 2;
        else if (v == 0xFFF8 || v == 0xFFF6) i += 2;
        else if (v < 0xFFF0 && (v & 0x8000) && (v & 0xFFF) < ng) px += rd16(bank + rd16(bank + 144 + 2 * (v & 0xFFF)) + 4);
    }
    return px;
}

/* bank: the loaded WFM3 bank (WFM3_DATA).  When its dialogue 2 is one of the gendered words above, out (16 words) gets
   the glyph words of the verb to draw before the name and the count is returned, -1 for no verb at all (the name
   alone); 0 when the bank is not one of them (out may be 0: just asks) */
int port_popup_verb(int bank_addr, short *out) {
    const unsigned char *bank = (const unsigned char *)(uintptr_t)(unsigned)bank_addr;
    if (!bank || memcmp(bank, "WFM3", 4) || rd16(bank + 12) < 3) return 0;
    static const unsigned char *last_bank;
    static unsigned last_sum;
    static int last_n, last_short_n;
    static short last[16], last_short[16];
    const unsigned char *d = bank + rd32(bank + 8);
    const unsigned char *w = d + rd16(d + 4);   /* dialogue 2 */
    /* cache: the same bank address, dialogue 2 words and glyph table (another area's bank is loaded at the same place) */
    unsigned sum = rd16(bank + 14), nw = 0;
    for (unsigned g = 0; g < rd16(bank + 14); g++) sum = sum * 31 + rd16(bank + 144 + 2 * g);
    while (nw < 24 && rd16(w + 2 * nw) < 0xFFFE) sum = sum * 31 + rd16(w + 2 * nw++);
    if (bank != last_bank || sum != last_sum) {
        last_bank = bank;
        last_sum = sum;
        last_n = last_short_n = 0;
        char text[24];
        unsigned t = 0;
        for (unsigned i = 0; i < nw; i++) {
            unsigned v = rd16(w + 2 * i);
            if (v == 0xFFFA) {   /* BOX w h */
                i += 2;
                continue;
            }
            if (v >= 0xFFF0) continue;
            char c = v & 0x8000 ? glyph_char(bank, v & 0xFFF) : 0;
            if (!c || t + 1 >= sizeof text) {
                t = 0;
                break;
            }
            text[t++] = c;
        }
        text[t] = 0;
        for (unsigned k = 0; t && k < sizeof VERBS / sizeof VERBS[0]; k++) {
            if (strcmp(text, VERBS[k].orig)) continue;
            last_n = verb_words(bank, VERBS[k].verb, last);
            last_short_n = verb_words(bank, VERBS[k].shorter, last_short);
            if (!last_short_n) last_n = 0;
            break;
        }
    }
    int name = popup_name >= 0 ? dialogue_width(bank, (unsigned)popup_name) : 0;
    if (!last_n) {
        /* a verb-first text patch (the improved Spanish: "Obtienes ..."): the name alone when both do not fit on the
           screen ("Carta del Anciano de 10.000 años") */
        extern int port_verb_first;
        return port_verb_first && popup_name >= 0 && dialogue_width(bank, 2) + name > POPUP_TEXT_MAX ? -1 : 0;
    }
    if (last_n * 8 + name <= POPUP_TEXT_MAX) {
        if (out) memcpy(out, last, sizeof(short) * (unsigned)last_n);
        return last_n;
    }
    if (last_short_n * 8 + name <= POPUP_TEXT_MAX) {
        if (out) memcpy(out, last_short, sizeof(short) * (unsigned)last_short_n);
        return last_short_n;
    }
    return -1;
}

/* printInfoMessage: verb first?  name: the item name's dialogue (-1 when not known) */
int port_popup_verb_first(int bank_addr, int name) {
    extern int port_verb_first;
    popup_name = name;
    return port_verb_first || port_popup_verb(bank_addr, 0) != 0;
}

/* printInfoMessage, a line break inside an item name (the popup draws the name on one line): the glyph word of the
   bank's space when the break sits between two glyphs that are not spaces, else 0 */
int port_popup_space(int bank_addr, int before, int after) {
    const unsigned char *bank = (const unsigned char *)(uintptr_t)(unsigned)bank_addr;
    unsigned b = (unsigned short)before, a = (unsigned short)after;
    if (!bank || memcmp(bank, "WFM3", 4) || b < 0x8000 || b >= 0xFFF0 || a < 0x8000 || a >= 0xFFF0) return 0;
    if (glyph_char(bank, b & 0xFFF) == ' ' || glyph_char(bank, a & 0xFFF) == ' ') return 0;
    unsigned ng = rd16(bank + 14);
    for (unsigned g = 0; g < ng; g++)
        if (glyph_char(bank, g) == ' ') return (int)(0x8000 | g);
    return 0;
}

/* An item popup text (MFNT dialogue 0 "used", 1 "equipped", 2 "obtained") with a line break followed by more glyphs
   ("Zdobyto {NL}!", "{NL} w użyciu!", the Polish testing language): the part before the break goes before the item
   name and the rest after it ("Zdobyto Niebieski proszek!", "Kiścień w użyciu!").  A text with nothing after its
   break is drawn whole where the game draws it.  port_popup_part says which part drawInfoMessageText draws of such a
   text: 0 before the name, 1 after it; port_popup_last is the dialogue drawn last (the verb printInfoMessage chose). */
int port_popup_part = 1, port_popup_last = -1;
/* Checks if a pop-up text has words both before and after the name of the item. */
int port_popup_split_idx(int bank_addr, int idx) {
    const unsigned char *bank = (const unsigned char *)(uintptr_t)(unsigned)bank_addr;
    if (!bank || memcmp(bank, "WFM3", 4) || idx < 0 || idx > 2) return 0;
    const unsigned char *base = bank + (short)rd16(bank + 8);
    const unsigned char *p = base + (short)rd16(base + 2 * idx);
    int brk = 0;
    for (unsigned i = 0; i < 64; i++, p += 2) {
        unsigned v = rd16(p);
        if (v == 0xFFFE || v == 0xFFFF) return 0;
        if (v == 0xFFFD) brk = 1;
        else if (v == 0xFFFA) p += 4;
        else if (v < 0xFFF0 && brk) return 1;
    }
    return 0;
}
/* Same, for the text of the items. */
int port_popup_split(int bank_addr) { return port_popup_split_idx(bank_addr, 2); }
