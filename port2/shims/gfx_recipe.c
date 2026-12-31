/* --gfx-recipe FILE: the graphics pack of a language the disc does not have, rebuilt from the player's own disc.
 *
 * A recipe (TBTR, made by tools/tbtx_recipe.py from a --patch-tex pack) says where on the disc every run of texels of
 * the pack's rects is ("copy N texels of this file, from this one on") and carries only the runs found nowhere on it
 * (short fragments of letters the pack's generator drew).  Run here at startup, it gives the same TBTK image the
 * generator made on a PC, which goes to the --patch-tex loader (port_tex_patch_add_mem, shims/gpu.c).  A source file
 * that is not the one the recipe was made from (its FNV-1a) leaves the recipe unused: the English graphics stay.
 *
 * TBTR, little endian:
 *   "TBTR", u32 version (1), u32 sources, u32 rects
 *   per source: u8 name length, the name ("SYSTEM/A10003.GAM"; a .GAM is unpacked first), u32 FNV-1a of the file
 *   per rect:   8 x u16 x, y, w (16-bit words), h, key x, y, w, h; u32 key hash; u32 bytes of ops
 *   ops, until the rect's w * 4 * h texels are made (4 bits each, the low nibble of a byte first):
 *      0x00..0x7F  n = byte + 1 literal texels, then (n + 1) / 2 bytes of them
 *      0x80 | s    copy from source s: u8 n - 1, u24 the first texel's index in the source
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__has_include)
#if __has_include("port_version.h")
#include "port_version.h"
#endif
#endif
#ifndef PORT_VERSION_REV0
#define PORT_VERSION_REV0 0
#endif

typedef unsigned char u8;
typedef unsigned int u32;

extern unsigned char *port_cd_read_named(const char *path, unsigned *size);
extern unsigned char *port_gam_unpack(const unsigned char *d, unsigned n, unsigned *out_n);
extern void port_printf(const char *fmt, ...);
extern int port_tex_patch_add_mem(const char *name, unsigned char *buf, unsigned n);

#define RECIPE_MAX_SRC 64

/* Reads a little-endian 32-bit number. */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
/* Reads a little-endian 16-bit number. */
static u32 rd16(const u8 *p) { return p[0] | p[1] << 8; }

/* FNV-1a hash of some bytes. */
static u32 fnv1a(const u8 *d, unsigned n) {
    u32 h = 2166136261u;
    while (n--) h = (h ^ *d++) * 16777619u;
    return h;
}

/* the TBTK image a recipe makes (malloc'd, *out_n bytes), 0 with *why set when it cannot be made */
static u8 *recipe_run(const u8 *r, unsigned n, unsigned *out_n, const char **why) {
    u8 *src[RECIPE_MAX_SRC] = { 0 }, *out = 0;
    unsigned src_n[RECIPE_MAX_SRC] = { 0 };
    static char msg[160];
    u32 nsrc, nrect, o = 16, i, total = 8, len = 8;
    *why = "damaged recipe";
    if (n < 16 || memcmp(r, "TBTR", 4) || rd32(r + 4) != 1) {
        *why = "not a TBTR recipe (version 1)";
        return 0;
    }
    nsrc = rd32(r + 8);
    nrect = rd32(r + 12);
    if (nsrc > RECIPE_MAX_SRC) return 0;
    for (i = 0; i < nsrc; i++) {
        char name[256];
        unsigned l, size = 0;
        u8 *d;
        if (o + 1 > n || o + 1 + (l = r[o]) + 4 > n) goto done;
        memcpy(name, r + o + 1, l);
        name[l] = 0;
        d = port_cd_read_named(name, &size);
        if (!d || fnv1a(d, size) != rd32(r + o + 1 + l)) {
            snprintf(msg, sizeof msg, "%s is %s", name, d ? "not the file the recipe was made from" : "missing");
            *why = msg;
            free(d);
            goto done;
        }
        if (l > 4 && !strcmp(name + l - 4, ".GAM")) {
            u8 *u = port_gam_unpack(d, size, &size);
            free(d);
            if (!(d = u)) {
                snprintf(msg, sizeof msg, "%s does not unpack", name);
                *why = msg;
                goto done;
            }
        }
        src[i] = d;
        src_n[i] = size * 2; /* texels */
        o += 1 + l + 4;
    }
    {   /* the size of the pack: its header and each rect's 20 bytes + words */
        u32 p = o;
        for (i = 0; i < nrect; i++) {
            if (p + 24 > n) goto done;
            total += 20 + 2 * rd16(r + p + 4) * rd16(r + p + 6);
            p += 24 + rd32(r + p + 20);
            if (p > n || total > 0x400000) goto done;
        }
    }
    if (!(out = (u8 *)calloc(1, total))) goto done;
    memcpy(out, "TBTK", 4);
    out[4] = (u8)nrect, out[5] = (u8)(nrect >> 8), out[6] = (u8)(nrect >> 16), out[7] = (u8)(nrect >> 24);
    for (i = 0; i < nrect; i++) {
        u32 want = rd16(r + o + 4) * 4 * rd16(r + o + 6), end = o + 24 + rd32(r + o + 20), t = 0;
        u8 *px = out + len + 20;
        memcpy(out + len, r + o, 20);
        o += 24;
#define PUT(v) (px[t >> 1] |= (u8)((v) << (4 * (t & 1))), t++)
        while (o < end) {
            u32 c = r[o], k, cnt;
            if (c & 0x80) {
                u32 s = c & 0x7F, p;
                if (o + 5 > end || s >= nsrc) goto bad;
                cnt = r[o + 1] + 1;
                p = r[o + 2] | r[o + 3] << 8 | (u32)r[o + 4] << 16;
                if (p + cnt > src_n[s] || t + cnt > want) goto bad;
                for (k = 0; k < cnt; k++, p++) PUT((src[s][p >> 1] >> (4 * (p & 1))) & 15);
                o += 5;
            } else {
                cnt = c + 1;
                if (o + 1 + (cnt + 1) / 2 > end || t + cnt > want) goto bad;
                for (k = 0; k < cnt; k++) PUT((r[o + 1 + (k >> 1)] >> (4 * (k & 1))) & 15);
                o += 1 + (cnt + 1) / 2;
            }
        }
#undef PUT
        if (t != want) goto bad;
        len += 20 + want / 2;
    }
    *out_n = len;
    *why = 0;
    goto done;
bad:
    free(out);
    out = 0;
done:
    for (i = 0; i < RECIPE_MAX_SRC; i++) free(src[i]);
    return out;
}

/* called once the game data and the text patches are open (runtime/main.c) */
void port_gfx_recipe_load(const char *path) {
    FILE *f = 0;
#if PORT_VERSION_REV0
    /* the PAL Rev 0 disc (Steam): its own recipe, NAME_rev0.tbtr, when there is one (other page bytes) */
    {
        char alt[1200];
        size_t pl = strlen(path);
        if (pl > 5 && !strcmp(path + pl - 5, ".tbtr") && (pl < 10 || strcmp(path + pl - 10, "_rev0.tbtr"))) {
            snprintf(alt, sizeof alt, "%.*s_rev0.tbtr", (int)(pl - 5), path);
            f = fopen(alt, "rb");
            if (f) port_printf("[gfx_recipe] PAL Rev 0: %s\n", alt);
        }
    }
#endif
    if (!f) f = fopen(path, "rb");
    u8 *r, *pack;
    long n;
    unsigned pack_n = 0;
    const char *why = 0;
    if (!f) {
        port_printf("[gfx_recipe] cannot open %s: the English graphics stay\n", path);
        return;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    r = n > 0 && n < 0x400000 ? (u8 *)malloc((size_t)n) : 0;
    if (!r || fread(r, 1, (size_t)n, f) != (size_t)n) n = 0;
    fclose(f);
    pack = n ? recipe_run(r, (unsigned)n, &pack_n, &why) : 0;
    free(r);
    if (!pack) {
        port_printf("[gfx_recipe] %s: %s: the English graphics stay\n", path, why ? why : "cannot be read");
        return;
    }
    port_printf("[gfx_recipe] %s: %u bytes of graphics rebuilt from the disc data\n", path, pack_n);
    if (port_tex_patch_add_mem("gfx_recipe (rebuilt from the disc data)", pack, pack_n) < 0) free(pack);
}
