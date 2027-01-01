/* --text-patch FILE (docs/PORT.md "Standalone (no launcher) mode"): text patches applied in memory, from the disc image
   (or a pristine data/), with no launcher and no Python: what tools/data_patch.py writes into data/ for the PC
   launcher. FILE is a .tpatch (tools/tpatch_build.py: the patched files as COPY runs of the disc's own files, GLYPH ops
   that build a moved/composed glyph bitmap from rows of the disc's glyphs, and LITERAL bytes of our own encoded text
   only) or the *.tombipatch.json it was compiled from (the .tpatch next to it is used; its recorded sha1 of the JSON
   must match, else the patch is refused as stale).  Each rebuilt file is checked against its sha1 and served for the
   LBA ranges it occupies (its own place, plus the LBA past the end of the disc a grown file moved to, which the patched
   MAINn.EXE table points at) and for reads by name (port_cd_read_named).  Sources and results are verified by sha1: a
   different disc gets no patch at all (logged), never half of one. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

extern unsigned char *port_cd_read_named(const char *path, unsigned *size);

/* ---- sha1 (FIPS 180-1), small and portable */
typedef struct {
    unsigned h[5];
    unsigned long long n;
    unsigned char b[64];
} Sha1;
/* Rotates a 32-bit number to the left. */
static unsigned rol(unsigned x, int k) { return x << k | x >> (32 - k); }
/* one 64-byte block into the state */
static void sha1_block(Sha1 *s, const unsigned char *p) {
    unsigned w[80], a, b, c, d, e, t;
    int i;
    for (i = 0; i < 16; i++)
        w[i] = (unsigned)p[4 * i] << 24 | p[4 * i + 1] << 16 | p[4 * i + 2] << 8 | p[4 * i + 3];
    for (; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    a = s->h[0];
    b = s->h[1];
    c = s->h[2];
    d = s->h[3];
    e = s->h[4];
    for (i = 0; i < 80; i++) {
        unsigned f, k;
        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    s->h[0] += a;
    s->h[1] += b;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
}
/* SHA-1 of some bytes. */
static void sha1(const unsigned char *p, unsigned n, unsigned char out[20]) {
    Sha1 s = { { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 }, 0, { 0 } };
    unsigned i, rest_len = n;
    while (rest_len >= 64) {
        sha1_block(&s, p);
        p += 64;
        rest_len -= 64;
    }
    unsigned char last[128] = { 0 };
    memcpy(last, p, rest_len);
    last[rest_len] = 0x80;
    unsigned padded = rest_len + 1 + 8 <= 64 ? 64 : 128;
    unsigned long long bits = (unsigned long long)n * 8;
    for (i = 0; i < 8; i++) last[padded - 1 - i] = (unsigned char)(bits >> (8 * i));
    sha1_block(&s, last);
    if (padded == 128) sha1_block(&s, last + 64);
    for (i = 0; i < 20; i++) out[i] = (unsigned char)(s.h[i / 4] >> (24 - 8 * (i % 4)));
}
/* a 20-byte digest as 40 lowercase hex digits */
static void hex(const unsigned char *d, char *o) {
    static const char *digits = "0123456789abcdef";
    for (int i = 0; i < 20; i++) {
        o[2*i] = digits[d[i] >> 4];
        o[2*i+1] = digits[d[i] & 15];
    }
    o[40] = 0;
}

/* ---- the installed overlay */
typedef struct {
    char path[64];
    unsigned char *data;
    unsigned size;
    int nr;
    unsigned lba[4], sec[4];
    int from;
    long off;
} TpFile;
/* port_tpatch_store (a path; the 3DS's entry point sets it, TOMBI_TPATCH_STORE tries it elsewhere): the rebuilt files
   are kept in that file, not in memory.  A 3DS has no room for the 335 disc files a translation is built from at once,
   nor for the 12 MB it rebuilds: there the sources are read as each file needs them and let go, each rebuilt file is
   appended to the store (data == 0, off its place there), and the next start finds the store made (its head: "TPC1",
   the patch's sha1) and reads from it.  port_tpatch_progress, if set, is told how far a build is. */
const char *port_tpatch_store;
/* 1: the store at path was made from this patch (the 3DS's options screen says the translation is ready, not that it
   will be prepared) */
int port_tpatch_store_ok(const char *path, const void *patch, unsigned n) {
    unsigned char key[20], head[24];
    int ok = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    sha1(patch, n, key);
    if (fread(head, 1, sizeof head, f) == sizeof head && !memcmp(head, "TPC1", 4) && !memcmp(head + 4, key, 20))
        ok = 1;
    fclose(f);
    return ok;
}
void (*port_tpatch_progress)(int done, int total);
static FILE *tp_store;
#define STORE_HEAD 24
/* the file each installed patch came from (log of the overlap rule below) */
static char tp_names[16][160];
static int tp_npatches;
static TpFile tp_files[512];
static int tp_nfiles, tp_busy;      /* tp_busy: reading the sources (the original files, not the overlay) */
int port_tpatch_count;              /* files served from text patches */

/* a whole file in a malloc'd buffer (*n: its size), 0 when it cannot be read */
static unsigned char *slurp(const char *path, long *n) {
    FILE *f = fopen(path, "rb");
    unsigned char *file_buf;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    file_buf = malloc(*n > 0 ? (size_t)*n : 1);
    if (file_buf && (long)fread(file_buf, 1, (size_t)*n, f) != *n) {
        free(file_buf);
        file_buf = 0;
    }
    fclose(f);
    return file_buf;
}
/* Reads a little-endian 32-bit number. */
static unsigned u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
/* Reads a little-endian 16-bit number. */
static unsigned u16(const unsigned char *p) { return p[0] | p[1] << 8; }

/* ---- GAM files taken unpacked (the USA disc: its text banks are sections of GAM-packed area containers,
   tools/usa_text.py cmd_tpatch).  A name ending in "|gam": as a source, the file unpacked; as a rebuilt file, the
   operations make the unpacked bytes and the game gets them packed again under the name without the suffix. */
extern unsigned char *port_gam_unpack(const unsigned char *d, unsigned n, unsigned *out_n);
/* Tells whether a patch entry is the unpacked content of a .GAM file. */
static int tp_is_gam(const char *name) {
    size_t l = strlen(name);
    return l > 4 && !strcmp(name + l - 4, "|gam");
}
/* Reads the original file that a patch entry changes. */
static unsigned char *tp_read_source(const char *name, unsigned *size) {
    extern unsigned char *port_cd_read_named(const char *path, unsigned *size);
    if (!tp_is_gam(name)) return port_cd_read_named(name, size);
    char plain[256];
    snprintf(plain, sizeof plain, "%.*s", (int)(strlen(name) - 4), name);
    unsigned raw_n = 0;
    unsigned char *raw = port_cd_read_named(plain, &raw_n), *u;
    if (!raw) return 0;
    u = port_gam_unpack(raw, raw_n, size);
    free(raw);
    return u;
}
/* tools/gam_py.py encode(), the same stream byte for byte: "GAM\0", u32 size, 16-bit flag words (bit 0 first; 1 = a
   copy: back offset byte, length byte; 0 = a literal byte).  Greedy; a copy is 5..255 bytes from at most 255 back and
   no longer than its offset (a 5-byte one may be), the candidates ranked by (min(length, offset), length), a full tie
   to the farthest; a full last flag word is followed by one more empty word. */
static unsigned char *tp_gam_pack(const unsigned char *d, unsigned n, unsigned *out_n) {
    unsigned char *out = malloc(8 + n + n / 8 + 16);
    unsigned o = 8, i = 0, flag_at = 0, toks = 0;
    if (!out) return 0;
    memcpy(out, "GAM", 4);
    out[4] = (unsigned char)n; out[5] = (unsigned char)(n >> 8); out[6] = (unsigned char)(n >> 16); out[7] = (unsigned char)(n >> 24);
    while (i < n) {
        unsigned best_off = 0, best_len = 0, bk0 = 0, bk1 = 0;
        if (!(toks & 15)) {
            flag_at = o;
            out[o++] = 0;
            out[o++] = 0;
        }
        if (i + 5 <= n) {
            unsigned lim = n - i < 255 ? n - i : 255, max_off = i < 255 ? i : 255;
            for (unsigned off = 1; off <= max_off; off++) {     /* nearest first; a tie goes to the farthest */
                const unsigned char *p = d + i - off;
                if (p[0] != d[i] || memcmp(p, d + i, 5)) continue;
                unsigned mx = lim < off ? lim : off, ln = 5;
                while (ln < mx && p[ln] == d[i + ln]) ln++;
                unsigned k0 = ln < off ? ln : off;
                if (!best_len || k0 > bk0 || (k0 == bk0 && ln >= bk1)) {
                    bk0 = k0;
                    bk1 = ln;
                    best_off = off;
                    best_len = ln;
                }
            }
        }
        if (best_len) {
            out[flag_at + (toks & 15) / 8] |= (unsigned char)(1u << (toks & 7));
            out[o++] = (unsigned char)best_off;
            out[o++] = (unsigned char)best_len;
            i += best_len;
        } else
            out[o++] = d[i++];
        toks++;
    }
    if (toks && !(toks & 15)) {
        out[o++] = 0;
        out[o++] = 0;
    }
    *out_n = o;
    return out;
}

#if PORT_VERSION_REV0
/* The _rev0 patches are compiled from Steam's image, and Limited Run drew letters over the button glyphs of the dialogue
   fonts it offers (French, German, Italian, Portuguese, Spanish) and saved those languages' MAINn.EXE again: on an
   original Rev 0 disc these files have other bytes at the same places (docs/REV0.md, "The original disc").  A patch
   takes them as they are, with the disc's own glyphs; any other source still has to be the exact one. */
static int tp_steam_edited(const char *name) {
    size_t l = strlen(name);
    if (!strncmp(name, "AREA", 4) && l == 19 && !strncmp(name + 6, "/MFNT", 5) && !strcmp(name + 15, ".WFM"))
        return strchr("FGIPS", name[14]) != 0;
    return !strncmp(name, "EXE/MAIN", 8) && l == 13 && !strcmp(name + 9, ".EXE") && strchr("12356", name[8]) != 0;
}
#else
/* Tells whether the Steam edition changed that file (this build: never). */
static int tp_steam_edited(const char *name) { (void)name; return 0; }
#endif
/* returns the number of files installed, -1 on error (nothing installed) */
int port_tpatch_load(const char *arg) {
    char path[1200], json_sha[48] = "";
    long n = 0;
    unsigned char *pbuf, *json;
    size_t arg_len = strlen(arg);
    const char *json_suffix = ".tombipatch.json";
    snprintf(path, sizeof path, "%s", arg);
    /* the JSON the launcher knows: its compiled twin */
    if (arg_len > strlen(json_suffix) && !strcmp(arg + arg_len - strlen(json_suffix), json_suffix)) {
        long json_len;
        unsigned char digest[20];
        if ((json = slurp(arg, &json_len))) {
            sha1(json, (unsigned)json_len, digest);
            hex(digest, json_sha);
            free(json);
        } else {
            port_printf("[tpatch] cannot read %s\n", arg);
            return -1;
        }
        snprintf(path + (arg_len - strlen(json_suffix)), sizeof path - (arg_len - strlen(json_suffix)), ".tpatch");
    }
#if PORT_VERSION_REV0
    /* the PAL Rev 0 disc (Steam) has other file bytes: its own compile of the same text, NAME_rev0.tpatch, comes first */
    {
        size_t pl = strlen(path);
        if (pl > 7 && !strcmp(path + pl - 7, ".tpatch") && (pl < 12 || strcmp(path + pl - 12, "_rev0.tpatch"))) {
            char alt[1200];
            FILE *t;
            snprintf(alt, sizeof alt, "%.*s_rev0.tpatch", (int)(pl - 7), path);
            if ((t = fopen(alt, "rb"))) {
                fclose(t);
                snprintf(path, sizeof path, "%s", alt);
            }
        }
    }
#endif
    if (!(pbuf = slurp(path, &n)) || n < 58 || memcmp(pbuf, "TPCH", 4) || u32(pbuf + 4) != 2) {
        port_printf("[tpatch] %s: %s\n", path,
                    pbuf ? "not a version 2 .tpatch (tools/tpatch_build.py)"
                         : "cannot open (compile the JSON with tools/tpatch_build.py)");
        free(pbuf);
        return -1;
    }
    /* header: "TPCH", version, source count, file count, the JSON's sha1 (40 hex digits), the title */
    unsigned n_sources = u32(pbuf + 8),
             n_files = u32(pbuf + 12),
             pos = 16 + 40,
             i,
             k,
             skip = 0;
    if (json_sha[0] && memcmp(pbuf + 16, json_sha, 40)) {
        port_printf("[tpatch] %s was compiled from another version of %s (sha1 %.12s, file %.12s): "
                    "rebuild it with tools/tpatch_build.py\n", path, arg, (char *)pbuf + 16, json_sha);
        free(pbuf);
        return -1;
    }
    unsigned title_len = u16(pbuf + pos);
    pos += 2;
    port_printf("[tpatch] %s: \"%.*s\", %u files from %u disc files\n", path, (int)title_len, (char *)pbuf + pos,
                n_files, n_sources);
    {   /* the Armenian testing language (its title "Հայերեն ..."): its dialogue letters sit higher in the 16 px cell, so
           the keyboard keys drawn in its dialogues go 1 px up too (shims/prompts.c kb_raise; the user, 2026-12-13) */
        extern int port_text_armenian;
        static const char hy[] = "\xD5\x80\xD5\xA1\xD5\xB5";   /* "Հայ" */
        if (title_len >= sizeof hy - 1 && !memcmp(pbuf + pos, hy, sizeof hy - 1)) port_text_armenian = 1;
    }
    {   /* which testing language it is, for the texts the port writes itself (runtime/stats_text.c) */
        extern int port_text_testlang;
        static const char *const names[3] = { "Polski", "\xD5\x80\xD5\xA1\xD5\xB5", "\xD0\xA0\xD1\x83\xD1\x81" };   /* "Հայ", "Рус" */
        for (int j = 0; j < 3; j++)
            if (title_len >= 6 && !memcmp(pbuf + pos, names[j], 6)) port_text_testlang = j + 1;
    }
    pos += title_len;
    unsigned char **src = calloc(n_sources ? n_sources : 1, sizeof *src);
    unsigned *src_size = calloc(n_sources ? n_sources : 1, sizeof *src_size);
    /* (store mode: where each source's entry is, read when a file needs it) */
    unsigned *src_entry = calloc(n_sources ? n_sources : 1, sizeof *src_entry);
    /* (Rev 0: a source that Steam's image may have edited; 2 = this disc's is known to be another one) */
    unsigned char *src_edit = calloc(n_sources ? n_sources : 1, 1);
    int own_sources = 0, own_files = 0;
    int ok = 1, base = tp_nfiles;
    const char *store = port_tpatch_store ? port_tpatch_store : getenv("TOMBI_TPATCH_STORE");
    int made = 0;                       /* the store is there already: nothing is rebuilt */
    unsigned char key[20];
    long store_off = 0;
    unsigned loaded = 0;
    if (store && tp_store) store = 0;   /* (one patch's store at a time: a second patch is kept in memory) */
    if (store) {
        unsigned char head[STORE_HEAD];
        sha1(pbuf, (unsigned)n, key);
        tp_store = fopen(store, "rb");
        if (tp_store && fread(head, 1, STORE_HEAD, tp_store) == STORE_HEAD && !memcmp(head, "TPC1", 4)
            && !memcmp(head + 4, key, 20)) made = 1;
        else {
            if (tp_store) fclose(tp_store);
            tp_store = fopen(store, "wb");
            if (!tp_store) {
                port_printf("[tpatch] cannot write %s: the patch is kept in memory\n", store);
                store = 0;
            } else {
                memset(head, 0, sizeof head);
                memcpy(head, "TPC0", 4);
                fwrite(head, 1, STORE_HEAD, tp_store);
            }
        }
        /* (the screen says so from the start) */
        if (!made && store && port_tpatch_progress) port_tpatch_progress(0, (int)n_files);
        port_printf("[tpatch] store %s: %s\n", port_tpatch_store ? port_tpatch_store : "(TOMBI_TPATCH_STORE)",
                    made ? "found" : store ? "being made (the first start with this patch)" : "not used");
    }
    /* the source entries: name, size, sha1 (checked now unless a store is made or read) */
    tp_busy = 1;
    for (i = 0; i < n_sources && ok; i++) {
        unsigned name_len = u16(pbuf + pos);
        char name[256];
        unsigned char digest[20];
        src_entry[i] = pos;
        snprintf(name, sizeof name, "%.*s", (int)name_len, (char *)pbuf + pos + 2);
        pos += 2 + name_len;
        unsigned want = u32(pbuf + pos);
        pos += 4;
        src_edit[i] = (unsigned char)tp_steam_edited(name);
        if (store) {
            src_size[i] = want;
            pos += 20;
            continue;
        }
        src[i] = tp_read_source(name, &src_size[i]);
        if (!src[i] || src_size[i] != want) {
            port_printf("[tpatch] source %s: %s\n", name,
                        src[i] ? "size differs (not the PAL disc SCES-01331?)" : "not on the disc");
            ok = 0;
        } else {
            sha1(src[i], src_size[i], digest);
            if (memcmp(digest, pbuf + pos, 20) && src_edit[i]) {
                src_edit[i] = 2;
                own_sources++;
            } else if (memcmp(digest, pbuf + pos, 20)) {
                port_printf("[tpatch] source %s: sha1 differs (not the PAL disc SCES-01331, or already patched)\n",
                            name);
                ok = 0;
            }
        }
        pos += 20;
    }
    tp_busy = 0;
    /* the rebuilt files: path, size, sha1, LBA ranges, then the operations that build the bytes */
    for (i = 0; i < n_files && ok; i++) {
        if (tp_nfiles >= 512) {
            ok = 0;
            break;
        }
        TpFile *f = &tp_files[tp_nfiles];
        unsigned name_len = u16(pbuf + pos);
        unsigned char digest[20];
        snprintf(f->path, sizeof f->path, "%.*s", (int)name_len, (char *)pbuf + pos + 2);
        pos += 2 + name_len;
        /* the first patch loaded owns its files: a later one that rebuilds any of them is skipped whole (a patch's
           files and its MAINn.EXE tables belong together, half of two patches is never a consistent game).
           open_text_patches loads the player's own translation file first, so it wins over the improved translation
           passed by a launcher */
        for (int j = 0; j < base; j++)
            if (!strcmp(tp_files[j].path, f->path)) {
                port_printf("[tpatch] %s skipped: %s is already provided by %s (loaded first)\n", path, f->path,
                            tp_files[j].from >= 0 && tp_files[j].from < 16 ? tp_names[tp_files[j].from]
                                                                            : "another patch");
                skip = 1;
                ok = 0;
                break;
            }
        if (!ok) break;
        f->from = tp_npatches < 16 ? tp_npatches : -1;
        f->size = u32(pbuf + pos);
        pos += 4;
        const unsigned char *want = pbuf + pos;
        pos += 20;
        f->nr = pbuf[pos++];
        for (k = 0; k < (unsigned)f->nr; k++) {
            if (k < 4) {
                f->lba[k] = u32(pbuf + pos);
                f->sec[k] = u32(pbuf + pos + 4);
            }
            pos += 8;
        }
        if (f->nr > 4) f->nr = 4;
        unsigned op_count = u32(pbuf + pos),
                 o = 0;
        pos += 4;
        f->off = store_off;
        store_off += f->size;
        if (made && tp_is_gam(f->path)) {
            ok = 0;
            break;
        }
        if (made) {   /* in the store: the operations are only stepped over */
            for (k = 0; k < op_count; k++) {
                if (pbuf[pos] == 0) pos += 11;
                else if (pbuf[pos] == 2) pos += 5 + 8u * u16(pbuf + pos + 3);
                else pos += 5 + u32(pbuf + pos + 1);
            }
            f->data = 0;
            tp_nfiles++;
            continue;
        }
        /* (store mode: the sources this file reads, loaded now and checked as the others are above) */
        /* (no sha1 of a source here: each rebuilt file's own is checked, and hashing 60 MB of sources was most of the
           minutes a store took to make) */
        int own = 0;                    /* the file is built from a source the disc has with its own bytes */
        #define NEED(s_) do { \
            unsigned s__ = (s_); \
            if (s__ < n_sources && (src_edit[s__] == 2 || (store && src_edit[s__]))) own = 1; \
            if (store && s__ < n_sources && !src[s__]) { \
                unsigned q = src_entry[s__], name_len = u16(pbuf + q); \
                char name[256]; \
                unsigned char dd[20]; \
                unsigned got = 0; \
                snprintf(name, sizeof name, "%.*s", (int)name_len, (char *)pbuf + q + 2); \
                tp_busy = 1; \
                src[s__] = tp_read_source(name, &got); \
                tp_busy = 0; \
                if (!src[s__] || got != src_size[s__]) { \
                    port_printf("[tpatch] source %s: %s\n", name, \
                                src[s__] ? "size differs (not the PAL disc SCES-01331?)" \
                                         : "not on the disc (or no memory for it)"); \
                    ok = 0; \
                    src_size[s__] = 0; \
                } else { \
                    (void)dd; \
                    loaded += got; \
                } \
            } \
        } while (0)
        f->data = malloc(f->size + 4);
        if (!f->data) {
            port_printf("[tpatch] no memory for %s (%u bytes)\n", f->path, f->size);
            ok = 0;
        }
        for (k = 0; k < op_count && ok; k++) {
            if (pbuf[pos] == 0) {       /* COPY: len bytes of source s from off */
                unsigned s = u16(pbuf + pos + 1),
                         off = u32(pbuf + pos + 3),
                         len = u32(pbuf + pos + 7);
                pos += 11;
                NEED(s);
                if (!ok) break;
                if (s >= n_sources || off + len > src_size[s] || o + len > f->size) ok = 0;
                else {
                    memcpy(f->data + o, src[s] + off, len);
                    o += len;
                }
            } else if (pbuf[pos] == 2) {     /* GLYPH: w x h 4bpp bitmap, each row a (shifted) row of a disc glyph */
                unsigned w = u16(pbuf + pos + 1),
                         h = u16(pbuf + pos + 3),
                         len = (w * h + 1) / 2,
                         r,
                         c;
                pos += 5;
                if (o + len > f->size || pos + 8u * h > (unsigned)n) {
                    ok = 0;
                    break;
                }
                memset(f->data + o, 0, len);
                for (r = 0; r < h && ok; r++, pos += 8) {
                    unsigned s = u16(pbuf + pos),
                             off = u32(pbuf + pos + 2),
                             src_row = pbuf[pos + 6];
                    int dx = (signed char)pbuf[pos + 7];
                    if (src_row == 0xFF) continue;
                    if (src_row == 0xFE) {   /* the row's own pixels, a nibble each (w <= 8): tools/usa_text.py */
                        for (c = 0; c < w && c < 8; c++) {
                            unsigned q = r * w + c;
                            f->data[o + q / 2] |= (unsigned char)((off >> 4 * c & 15) << (q & 1 ? 4 : 0));
                        }
                        continue;
                    }
                    NEED(s);
                    if (!ok) break;
                    if (s >= n_sources || src_row >= h || off + (w * h + 1) / 2 > src_size[s]) {
                        ok = 0;
                        break;
                    }
                    for (c = 0; c < w; c++) {
                        int src_col = (int)c - dx;
                        if (src_col < 0 || src_col >= (int)w) continue;
                        unsigned k = src_row * w + src_col,
                                 q = r * w + c,
                                 pix = src[s][off + k / 2] >> (k & 1 ? 4 : 0) & 15;
                        f->data[o + q / 2] |= (unsigned char)(pix << (q & 1 ? 4 : 0));
                    }
                }
                o += len;
            } else if (pbuf[pos] == 3) {     /* SPANS (tools/usa_text.py explain_spans): w x h 4bpp bitmap, each row a
                                                 few stretches of rows of disc glyphs: u8 count, count * (u16 source,
                                                 u32 glyph offset, u8 row, i8 dx, u8 first column, u8 end column) */
                unsigned w = u16(pbuf + pos + 1),
                         h = u16(pbuf + pos + 3),
                         len = (w * h + 1) / 2,
                         r,
                         c;
                pos += 5;
                if (o + len > f->size) {
                    ok = 0;
                    break;
                }
                memset(f->data + o, 0, len);
                for (r = 0; r < h && ok; r++) {
                    if (pos >= (unsigned)n) {
                        ok = 0;
                        break;
                    }
                    unsigned count = pbuf[pos++];
                    for (; count && ok; count--, pos += 10) {
                        if (pos + 10 > (unsigned)n) {
                            ok = 0;
                            break;
                        }
                        unsigned s = u16(pbuf + pos),
                                 off = u32(pbuf + pos + 2),
                                 src_row = pbuf[pos + 6],
                                 c0 = pbuf[pos + 8],
                                 c1 = pbuf[pos + 9];
                        int dx = (signed char)pbuf[pos + 7];
                        NEED(s);
                        if (!ok) break;
                        if (s >= n_sources || src_row >= h || c1 > w || off + len > src_size[s]) {
                            ok = 0;
                            break;
                        }
                        for (c = c0; c < c1; c++) {
                            int src_col = (int)c - dx;
                            if (src_col < 0 || src_col >= (int)w) continue;
                            unsigned k2 = src_row * w + src_col,
                                     q = r * w + c,
                                     pix = src[s][off + k2 / 2] >> (k2 & 1 ? 4 : 0) & 15;
                            f->data[o + q / 2] |= (unsigned char)(pix << (q & 1 ? 4 : 0));
                        }
                    }
                }
                o += len;
            } else {                    /* LITERAL: len bytes of the patch itself */
                unsigned len = u32(pbuf + pos + 1);
                pos += 5;
                if (o + len > f->size || pos + len > (unsigned)n) ok = 0;
                else {
                    memcpy(f->data + o, pbuf + pos, len);
                    o += len;
                    pos += len;
                }
            }
        }
        if (ok && o == f->size) {
            sha1(f->data, f->size, digest);
            if (memcmp(digest, want, 20)) {
                if (own) own_files++;
                else ok = 0;
            }
        } else ok = 0;
        if (!ok) {
            port_printf("[tpatch] %s: rebuilt file does not match its sha1 (corrupt .tpatch?)\n", f->path);
            free(f->data);
            f->data = 0;
            break;
        }
        if (tp_is_gam(f->path)) {   /* the unpacked bytes are right: packed for the game, under the file's own name */
            unsigned packed_n = 0;
            unsigned char *packed = store ? 0 : tp_gam_pack(f->data, f->size, &packed_n);
            if (!packed) {
                port_printf("[tpatch] %s: %s\n", f->path, store ? "a packed file cannot go to a store" : "no memory");
                free(f->data);
                f->data = 0;
                ok = 0;
                break;
            }
            free(f->data);
            f->data = packed;
            f->size = packed_n;
            f->path[strlen(f->path) - 4] = 0;
        }
        if (store) {   /* to the store, and out of memory; the sources too once they add up */
            if (fwrite(f->data, 1, f->size, tp_store) != f->size) {
                port_printf("[tpatch] cannot write %s (the SD card is full?)\n", store);
                ok = 0;
            }
            free(f->data);
            f->data = 0;
            if (loaded > (3u << 20)) {
                for (unsigned j = 0; j < n_sources; j++) {
                    free(src[j]);
                    src[j] = 0;
                }
                loaded = 0;
            }
            if (port_tpatch_progress) port_tpatch_progress((int)i + 1, (int)n_files);
            if (!ok) break;
        }
        tp_nfiles++;
    }
    #undef NEED
    if (store && !made) {   /* the store is whole: its head says so, and it is read from now on */
        if (ok) {
            unsigned char head[STORE_HEAD];
            memcpy(head, "TPC1", 4);
            memcpy(head + 4, key, 20);
            if (fseek(tp_store, 0, SEEK_SET) || fwrite(head, 1, STORE_HEAD, tp_store) != STORE_HEAD) ok = 0;
        }
        fclose(tp_store);
        tp_store = ok ? fopen(store, "rb") : 0;
        if (!tp_store) ok = 0;
    }
    if (tp_store) {
        static char sbuf[32768];
        setvbuf(tp_store, sbuf, _IOFBF, sizeof sbuf);
    }
    for (i = 0; i < n_sources; i++) free(src[i]);
    free(src);
    free(src_size);
    free(src_entry);
    free(src_edit);
    free(pbuf);
    if (!ok) {
        if ((store || made) && tp_store) {
            fclose(tp_store);
            tp_store = 0;
        }
        while (tp_nfiles > base) free(tp_files[--tp_nfiles].data);
        if (!skip) port_printf("[tpatch] %s NOT applied: the game runs with the disc's own text\n", path);
        return -1;
    }
    if (own_sources || own_files)
        port_printf("[tpatch] an original Rev 0 disc, not Steam's image: %d source files and %d rebuilt ones with the "
                    "disc's own button glyphs\n", own_sources, own_files);
    if (tp_npatches < 16) snprintf(tp_names[tp_npatches], sizeof tp_names[0], "%s", path);
    tp_npatches++;
    port_tpatch_count = tp_nfiles;
    /* TOMBI_TPATCH_DUMP=DIR: write the rebuilt files (tools/tpatch_check.py compares them with the Python pipeline) */
    {
        const char *dd = getenv("TOMBI_TPATCH_DUMP");
        if (dd && *dd)
            for (int j = base; j < tp_nfiles; j++) {
                char o[1400];
                FILE *w;
                snprintf(o, sizeof o, "%s/", dd);
                size_t l = strlen(o);
                snprintf(o + l, sizeof o - l, "%s", tp_files[j].path);
                for (char *c = o + l; *c; c++) if (*c == '/') *c = '_';
                if (tp_files[j].data && (w = fopen(o, "wb"))) {
                    fwrite(tp_files[j].data, 1, tp_files[j].size, w);
                    fclose(w);
                }
            }
    }
    if (port_verbose)
        for (int j = base; j < tp_nfiles; j++)
            port_printf("[tpatch]   %s %u bytes, lba %u\n", tp_files[j].path, tp_files[j].size, tp_files[j].lba[0]);
    return tp_nfiles - base;
}

/* 1 when lba belongs to a patched file: d gets the sector (bytes 2048, or 2340/2352-style raw with the data at +12) */
int port_tpatch_sector(int lba, unsigned char *d, int bytes) {
    if (tp_busy || !tp_nfiles) return 0;
    for (int i = tp_nfiles - 1; i >= 0; i--) {
        TpFile *f = &tp_files[i];
        for (int r = 0; r < f->nr; r++) {
            if ((unsigned)lba < f->lba[r] || (unsigned)lba >= f->lba[r] + f->sec[r]) continue;
            unsigned off = (lba - f->lba[r]) * 2048u;
            unsigned char *user_data = bytes == 2048 ? d : d + 12;
            if (bytes != 2048) memset(d, 0, bytes);
            unsigned avail = off >= f->size ? 0 : f->size - off > 2048 ? 2048 : f->size - off;
            if (!f->data) {   /* in the store */
                if (!tp_store || fseek(tp_store, STORE_HEAD + f->off + (long)off, SEEK_SET)
                    || fread(user_data, 1, avail, tp_store) != avail) avail = 0;
            } else
                memcpy(user_data, f->data + off, avail);
            memset(user_data + avail, 0, 2048 - avail);
            return 1;
        }
    }
    return 0;
}
/* MAIN0's file table is compiled into the port (src/cdLoadTask.c FILE_LINKS: CdlLOC + size of every file), so with
   --lang 0 the game asks for a patched file at its original place with its original size: a file a patch made bigger
   than its sectors (the event titles of a new language, AREAnn/CFNT999B.WFM) reached memory cut at that size, and
   every title stored past the cut showed tiles of glyph 0.  The entries of the rebuilt files follow the patch here:
   the place of the file's longest range (tools/data_patch.py moves a grown file past the end of the disc) and its
   real size.  The other languages read MAINn's own table, which the patch rebuilds. */
#if PORT_VERSION_JP      /* (no text patches there, and its table has another name) */
void port_tpatch_fix_links(void) {}
#else
/* Updates the game's file table with the patched files' sizes. */
void port_tpatch_fix_links(void) {
    extern struct {
        unsigned char m, s, f, pad;
        int size;
    } FILE_LINKS[1119];
    int fixed = 0;
    for (int i = 0; i < tp_nfiles; i++) {
        TpFile *f = &tp_files[i];
        if (f->nr <= 0) continue;
        int nr = f->nr < 4 ? f->nr : 4, best = 0;
        for (int r = 1; r < nr; r++)
            if (f->sec[r] > f->sec[best]) best = r;
        for (int e = 0; e < 1119; e++) {
            unsigned char *q = &FILE_LINKS[e].m;
            unsigned lba = ((q[0] >> 4) * 10 + (q[0] & 15)) * 60u * 75u + ((q[1] >> 4) * 10 + (q[1] & 15)) * 75u
                           + ((q[2] >> 4) * 10 + (q[2] & 15)) - 150u;
            int hit = 0;
            for (int r = 0; r < nr; r++)
                if (lba == f->lba[r]) hit = 1;
            if (!hit) continue;
            if ((unsigned)FILE_LINKS[e].size == f->size && lba == f->lba[best]) break;
            unsigned n = f->lba[best] + 150u;
            q[0] = (unsigned char)((n / 4500 / 10) << 4 | (n / 4500 % 10));
            q[1] = (unsigned char)((n / 75 % 60 / 10) << 4 | (n / 75 % 60 % 10));
            q[2] = (unsigned char)((n % 75 / 10) << 4 | (n % 75 % 10));
            FILE_LINKS[e].size = (int)f->size;
            fixed++;
            break;
        }
    }
    if (fixed) port_printf("[tpatch] %d entries of MAIN0's file table follow the patched files\n", fixed);
}
#endif
/* The pause / Select menu words of a language the disc lacks (--lang 0 + a patch + its --patch-tex pack, --gfx-loc).
   They live in MAIN0's data, which is compiled into the port, so the patch's rebuilt EXE/MAIN0.EXE (tools/pause_text.py
   apply_strip: the words written with the letters the pack draws into the strip's cells) never reaches the game by
   itself: the four entry lists of drawPauseMenu take their x, y and strings from it here.  port_pause_strip then makes
   drawPauseMenu take a glyph's place from its code (cell = code - 1, port/fixes.txt), as the strip has more letters
   than MAIN0's 23-entry UV table. */
int port_pause_strip;
unsigned char *port_pause_quit[2];   /* the 4th Start menu entry and its question (runtime/launcher_exit.c), or 0 */
unsigned char *port_tpatch_named(const char *path, unsigned *size);
#if PORT_VERSION_PAL || PORT_VERSION_USA || PORT_VERSION_REV0
/* Points the pause menu at the patch's texts. */
void port_tpatch_install_pause(void) {
    typedef struct {
        short x, y;
        unsigned char *s;
    } Ent;
#if PORT_VERSION_USA      /* the one executable of the USA disc: the same lists (func_8004F5A4), no entry of the port */
    extern Ent D_8007ED10[], D_8007ED30[], D_8007ED50[], D_8007ED70[];
    static const unsigned off[4] = { 0x6F510, 0x6F530, 0x6F550, 0x6F570 };       /* file offsets: RAM - 0x8000F800 */
    Ent *const list[4] = { D_8007ED10, D_8007ED30, D_8007ED50, D_8007ED70 };
    static const char name[] = "SCUS_942.36";
    const unsigned need = 0x6F590;
#else
    extern Ent D_8008037c[], D_8008039c[], D_800803bc[], D_800803dc[];
#if PORT_VERSION_REV0     /* PAL Rev 0: the same lists 0x514 bytes lower (the names are Rev 1's, resolved to Rev 0's places) */
    static const unsigned off[4] = { 0x70668, 0x70688, 0x706A8, 0x706C8 };
    const unsigned need = 0x706EC;
#else
    static const unsigned off[4] = { 0x70B7C, 0x70B9C, 0x70BBC, 0x70BDC };       /* file offsets: RAM - 0x8000F800 */
    const unsigned need = 0x70C00;
#endif
    Ent *const list[4] = { D_8008037c, D_8008039c, D_800803bc, D_800803dc };
    static const char name[] = "EXE/MAIN0.EXE";
#endif
    unsigned n = 0;
    unsigned char *exe = port_tpatch_named(name, &n);
    if (!exe) return;
    if (n < need) {
        free(exe);
        return;
    }
    for (int k = 0; k < 4; k++) {
        const unsigned char *q = exe + off[k];
        Ent *e = list[k];
        for (; e->x != -1 && q + 8 <= exe + n; e++, q += 8) {
            short x = (short)(q[0] | q[1] << 8), y = (short)(q[2] | q[3] << 8);
            unsigned ptr = q[4] | q[5] << 8 | q[6] << 16 | (unsigned)q[7] << 24;
            if (x == -1 || ptr < 0x8000F800u || ptr - 0x8000F800u >= n) break;
            e->x = x;
            e->y = y;
            e->s = exe + (ptr - 0x8000F800u);            /* exe stays allocated: the lists point into it */
        }
    }
    port_pause_strip = 1;
    /* "pauseQuit" (tools/pause_text.py): the words of the port's own 4th Start menu entry and of its question, in the
       strip's letters, in the header's padding */
    if (!memcmp(exe + 0x300, "PQLX", 4)) {
        unsigned char *a = exe + 0x304, *end = exe + 0x360, *b = memchr(a, 0xff, end - a);
        if (b && b > a && b + 1 < end && b[1] != 0xff && memchr(b + 1, 0xff, end - (b + 1))) {
            port_pause_quit[0] = a;
            port_pause_quit[1] = b + 1;
        }
    }
    port_printf("[tpatch] pause / Select menu words from the patch's %s%s\n", name,
                port_pause_quit[0] ? " (with the entry that leaves the game)" : "");
}
#else
/* Nothing to do in this version. */
void port_tpatch_install_pause(void) {}
#endif
/* The Status page's words that are sprite frames ("Next", "Normal", the bitten states...) of a language the disc lacks:
   the patch stores them as list-font strings in the padding of EXE/MAIN0.EXE's header (tools/subscreen_text.py
   status_block: "TSLB", then {frame, glyphs..., -3, -1} per word, then frame -1), and the Status page draws a string
   where port_status_label has one for the frame (port/fixes.txt, subScreenDraw). */
short *port_status_label[64];
/* where the list font is from a word sprite's place: strings are drawn 16 px lower than sprites; PAL has the font on
   the next texture page, the USA disc on the sprites' own page */
const int port_status_dy = 16, port_status_dp = PORT_VERSION_USA ? 0 : 1;
/* Points the status screen at the patch's texts. */
void port_tpatch_install_status(void) {
    unsigned n = 0;
#if PORT_VERSION_USA
    static const char name[] = "SCUS_942.36";      /* the USA disc's one executable (tools/usa_text.py) */
#else
    static const char name[] = "EXE/MAIN0.EXE";
#endif
    unsigned char *exe = port_tpatch_named(name, &n);
    if (!exe) return;
    int got = 0;
    if (n >= 0x800 && !memcmp(exe + 0x400, "TSLB", 4)) {
        static short text[0x200];
        memcpy(text, exe + 0x404, 0x3FC);
        text[0x1FE] = -1;                                  /* a cut block still ends */
        for (int i = 0; i < 0x1FE && text[i] != -1;) {
            int frame = text[i++], at = i;
            while (i < 0x1FD && !(text[i] == -3 && text[i + 1] == -1)) i++;
            if (i >= 0x1FD) break;
            i += 2;
            if (frame >= 0 && frame < 64) {
                port_status_label[frame] = text + at;
                got++;
            }
        }
    }
    free(exe);
    if (got) port_printf("[tpatch] %d Status page words from the patch's %s\n", got, name);
}
/* a file rebuilt by the port itself (runtime/rev0_text.c), served in its own place on the disc like a patch's: it
   must not need more sectors than the original.  data is kept (malloc'd).  0: not added */
int port_cd_file_place(const char *path, int *lba, int *size);
/* SHA-1 of some bytes, for the other files. */
void port_sha1(const void *p, unsigned n, unsigned char out[20]) { sha1(p, n, out); }
/* Adds a text patch, from a file or from memory. */
int port_tpatch_add(const char *path, unsigned char *data, unsigned size) {
    int lba = 0, orig = 0;
    if (tp_nfiles >= (int)(sizeof tp_files / sizeof tp_files[0]) || strlen(path) >= sizeof tp_files[0].path) return 0;
    if (!port_cd_file_place(path, &lba, &orig) || orig <= 0 || (size + 2047) / 2048 > ((unsigned)orig + 2047) / 2048)
        return 0;
    TpFile *f = &tp_files[tp_nfiles];
    memset(f, 0, sizeof *f);
    snprintf(f->path, sizeof f->path, "%s", path);
    f->data = data;
    f->size = size;
    f->nr = 1;
    f->lba[0] = (unsigned)lba;
    f->sec[0] = ((unsigned)orig + 2047) / 2048;
    f->from = -1;
    port_tpatch_count = ++tp_nfiles;
    return 1;
}
/* a malloc'd copy of a patched file read by name (EXE/MAIN5.EXE...), else 0 */
unsigned char *port_tpatch_named(const char *path, unsigned *size) {
    if (tp_busy) return 0;
    for (int i = tp_nfiles - 1; i >= 0; i--)
        if (!strcmp(tp_files[i].path, path)) {
            unsigned char *copy = malloc(tp_files[i].size + 4);
            if (!copy) return 0;
            if (!tp_files[i].data) {   /* in the store */
                if (!tp_store || fseek(tp_store, STORE_HEAD + tp_files[i].off, SEEK_SET)
                    || fread(copy, 1, tp_files[i].size, tp_store) != tp_files[i].size) {
                    free(copy);
                    return 0;
                }
            } else
                memcpy(copy, tp_files[i].data, tp_files[i].size);
            *size = tp_files[i].size;
            return copy;
        }
    return 0;
}
