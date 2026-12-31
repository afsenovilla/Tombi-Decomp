/* Text errors of the PAL Rev 0 disc (Steam's t_data_e.car) that Rev 1 corrected, fixed when the game starts
 * (docs/REV0_DIFF.md section 5, docs/STEAM.md).
 *
 * Portuguese, Haunted Mansion (AREA04/MFNT040P.WFM, the same file in AREA12): a translator's note line,
 * "#MSG# item it039", joined messages 41 and 42 ("Saco Laranja do Porco" and "Saco Amarelo do Porco") into one, so
 * the file has 257 messages where the game reads 258, and every message from 42 on is the one meant for the next
 * number: the item names from the Yellow Evil Pig Bag on and every line of the mansion's characters.  Message 154
 * also holds "Comer do Peixe" where the game wants the Million Year Old Bell's name.  The file is rebuilt from its
 * own words: message 41 split in two without the note (each box one line high, as in Rev 1), and the bell's name
 * spelled with the file's own glyphs as Rev 1 spells it ("Sino De 1 Milhão dAnos").  The 258 texts then read as
 * Rev 1's (checked with tools/wfm_py.py: the same text message for message, glyph numbers aside).  The result is
 * 8 bytes shorter, so it is served in the file's own sectors (shims/tpatch.c port_tpatch_add).
 *
 * Only a file with the exact Rev 0 bytes (sha1: Steam's or an original disc's) is touched, and not when a text patch
 * already rebuilds it (the patch was made from the disc's own file and wins). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

#if PORT_VERSION_REV0
extern unsigned char *port_cd_read_named(const char *path, unsigned *size);
extern unsigned char *port_tpatch_named(const char *path, unsigned *size);
extern int port_tpatch_add(const char *path, unsigned char *data, unsigned size);
extern void port_sha1(const void *p, unsigned n, unsigned char out[20]);

static const unsigned char MFNT040P_REV0[20] = {0x8c, 0x78, 0x9a, 0x1e, 0x36, 0xad, 0xa7, 0x7a, 0x1d, 0xbd,
                                                0xf4, 0x92, 0x77, 0x6f, 0xf3, 0x21, 0x6d, 0x59, 0x8c, 0x19};
static const unsigned char MFNT040P_FIXED[20] = {0x73, 0xaa, 0x89, 0x0a, 0xc3, 0x67, 0x10, 0x71, 0x85, 0x2f,
                                                 0x7e, 0x1f, 0xad, 0x68, 0xaf, 0x09, 0x6e, 0x40, 0xb2, 0xdf};
/* the same two on an original Rev 0 disc: PlayStation button glyphs where Steam's image has letters */
static const unsigned char MFNT040P_ORIG[20] = {0x89, 0xa5, 0x5e, 0xb5, 0x33, 0xe2, 0x27, 0xfa, 0xdf, 0xb2,
                                                0x8e, 0x1f, 0xda, 0x0e, 0x85, 0x99, 0xe2, 0x84, 0x3c, 0xfe};
static const unsigned char MFNT040P_ORIG_FIXED[20] = {0x4e, 0x4e, 0x3a, 0x2a, 0xd0, 0x1e, 0xd8, 0xa0, 0x0c, 0x0e,
                                                      0x3f, 0x74, 0xe8, 0xd4, 0x99, 0xad, 0x3a, 0xba, 0x3a, 0x6b};
/* "Sino De 1 Milhão dAnos" in a one-line box 192 wide, glyphs of the Rev 0 file (all below its two '#' glyphs, so
   numbered as in Rev 1) */
static const unsigned short BELL[] = {0xFFFA, 0xC0, 0x1D, 0x8011, 0x8009, 0x800F, 0x8010, 0x8005, 0x8012, 0x8004,
                                      0x8005, 0x801A, 0x8005, 0x802B, 0x8009, 0x801E, 0x801C, 0x8026, 0x8010, 0x8005,
                                      0x800C, 0x800B, 0x800F, 0x8010, 0x8001, 0xFFFD, 0xFFFE};

/* Reads a 16-bit value from a text bank. */
static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
/* Writes a 16-bit value to a text bank. */
static void wr16(unsigned char *p, unsigned v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

/* the rebuilt Portuguese mansion file (malloc'd, *out_n its size), 0 when src is not Rev 0's */
static unsigned char *fix_mfnt040p(const unsigned char *src, unsigned n, unsigned *out_n) {
    unsigned char sum[20];
    port_sha1(src, n, sum);
    int orig = !memcmp(sum, MFNT040P_ORIG, 20);
    if (!orig && memcmp(sum, MFNT040P_REV0, 20)) return 0;
    unsigned dpt = src[8] | src[9] << 8 | src[10] << 16 | (unsigned)src[11] << 24, cnt = rd16(src + 12);
    if (cnt != 257 || dpt + 2 * cnt > n) return 0;
    unsigned char *out = malloc(n + 64), *w;
    if (!out) return 0;
    memcpy(out, src, dpt);
    wr16(out + 12, cnt + 1);
    unsigned char *table = out + dpt;
    w = table + 2 * (cnt + 1);
    int m = 0;
#define PUT(word) (wr16(w, (word)), w += 2)
#define START() wr16(table + 2 * m++, (unsigned)(w - table))
    for (unsigned k = 0; k < cnt; k++) {
        const unsigned char *a = src + dpt + rd16(src + dpt + 2 * k),
                            *b = k + 1 < cnt ? src + dpt + rd16(src + dpt + 2 * (k + 1)) : src + n;
        unsigned words = (unsigned)(b - a) / 2;
        if (k == 41) {   /* BOX 184 55, line 1 (21 glyphs + NL), the note (17 words), line 3 (21 glyphs + NL), end */
            if (words != 65) {
                free(out);
                return 0;
            }
            for (int part = 0; part < 2; part++) {
                START();
                PUT(0xFFFA), PUT(0xB8), PUT(0x1D);
                for (unsigned i = part ? 42 : 3; i < (part ? 64u : 25u); i++) PUT(rd16(a + 2 * i));
                PUT(rd16(a + 2 * (words - 1)));
            }
        } else if (k == 154) {
            START();
            for (unsigned i = 0; i < sizeof BELL / sizeof BELL[0]; i++) PUT(BELL[i]);
        } else {
            START();
            memcpy(w, a, 2 * words);
            w += 2 * words;
        }
    }
#undef PUT
#undef START
    *out_n = (unsigned)(w - out);
    port_sha1(out, *out_n, sum);
    if (memcmp(sum, orig ? MFNT040P_ORIG_FIXED : MFNT040P_FIXED, 20)) {
        port_printf("[port2] rev0 text: the rebuilt AREA04/MFNT040P.WFM is not the expected one: not used\n");
        free(out);
        return 0;
    }
    return out;
}

/* First revision of the European disc: corrects the text banks that differ. */
void port_rev0_text_fixes(void) {
    static const char *const paths[] = {"AREA04/MFNT040P.WFM", "AREA12/MFNT040P.WFM"};
    for (int i = 0; i < 2; i++) {
        unsigned n = 0, fixed_n = 0;
        unsigned char *t = port_tpatch_named(paths[i], &n);
        if (t) {   /* a text patch rebuilds it */
            free(t);
            continue;
        }
        unsigned char *src = port_cd_read_named(paths[i], &n), *fixed = src ? fix_mfnt040p(src, n, &fixed_n) : 0;
        free(src);
        if (!fixed) continue;
        if (port_tpatch_add(paths[i], fixed, fixed_n))
            port_printf("[port2] rev0 text: %s, the Portuguese mansion messages put back in order (as Rev 1)\n",
                        paths[i]);
        else
            free(fixed);
    }
}
#else
/* Other versions: nothing to correct. */
void port_rev0_text_fixes(void) {}
#endif
