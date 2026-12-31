/* RetroArch slang shaders (.slang, presets .slangp) for the preset engine: included by gpu_gl_shader.inc
   (docs/PORT.md "Slang presets").  A .slang file is Vulkan GLSL: one file for both stages ("#pragma stage"), the
   uniforms and the #pragma parameters in blocks (a push_constant one and a UBO), textures by name with a binding.
   RetroArch compiles it to SPIR-V and back; here the text is changed into plain GLSL (3.30, or ES 3.00):
     - #include is expanded, #pragma parameter collected, each stage gets the common part plus its own;
     - "layout(...) uniform NAME { members } inst;" becomes a struct and one uniform of it, so "inst.member" stays as
       written and every member is an ordinary uniform "inst.member" (a uint one is declared int and read as
       uint(inst.member): GL 2.1 loaders have no glUniform1ui);
     - the varyings lose their location; a fragment input whose name differs from the vertex output of the same
       location is #defined to it.
   What a pass can ask for: MVP, SourceSize, OriginalSize, OutputSize, FinalViewportSize, FrameCount, the sizes and
   textures Source, Original, OriginalHistoryN, PassOutputN, PassFeedbackN, aliases, aliasFeedback, the LUTs. */
typedef struct { char *s; size_t n, cap; } SlBuf;
/* Appends text to a growing buffer. */
static void sl_put(SlBuf *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) {
        size_t c = (b->n + n + 1) * 2;
        char *p = (char *)realloc(b->s, c);
        if (!p) return;
        b->s = p;
        b->cap = c;
    }
    memcpy(b->s + b->n, s, n);
    b->n += n;
    b->s[b->n] = 0;
}
/* Appends a string to a growing buffer. */
static void sl_puts(SlBuf *b, const char *s) { sl_put(b, s, strlen(s)); }
/* Tells whether a path has an extension. */
static int sl_ends(const char *path, const char *ext) {
    size_t n = strlen(path), e = strlen(ext);
    return n > e && !strcmp(path + n - e, ext);
}
/* Skips blanks. */
static const char *sl_ws(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

/* a file, its #includes expanded in place (no once-only rule: SMAA.hlsl is meant to be read twice) */
static int sl_include(const char *path, SlBuf *out, int depth) {
    char *src = sh_read(path, 0), dir[512];
    if (!src) { port_printf("[shader] cannot read %s\n", path); return -1; }
    sh_dir(path, dir, sizeof dir);
    for (char *l = src, *nx; l; l = nx) {
        nx = strchr(l, '\n');
        if (nx) *nx++ = 0;
        char *c = l;
        while (*c == ' ' || *c == '\t') c++;
        if (!strncmp(c, "#include", 8)) {
            char *q = strchr(c, '"'), *e = q ? strchr(q + 1, '"') : 0, inc[512];
            if (!q || !e || depth >= 16) { port_printf("[shader] %s: bad #include\n", path); free(src); return -1; }
            *e = 0;
            sh_join(inc, sizeof inc, dir, q + 1);
            if (sl_include(inc, out, depth + 1) < 0) { free(src); return -1; }
            sl_puts(out, "\n");
            continue;
        }
        sl_puts(out, l);
        sl_puts(out, "\n");
    }
    free(src);
    return 0;
}
/* comments out (every newline kept): the rest of this file reads the text word by word */
static void sl_strip_comments(char *s) {
    char *o = s;
    while (*s) {
        if (s[0] == '/' && s[1] == '/') { while (*s && *s != '\n') s++; }
        else if (s[0] == '/' && s[1] == '*') {
            s += 2;
            while (*s && !(s[0] == '*' && s[1] == '/')) { if (*s == '\n') *o++ = '\n'; s++; }
            if (*s) s += 2;
            *o++ = ' ';
        } else *o++ = *s++;
    }
    *o = 0;
}
/* common / vertex / fragment by "#pragma stage"; the other #pragma lines and #version dropped.  The parameters are
   collected before the comments go (a label may hold "//"). */
static void sl_stages(const char *src, SlBuf *vs, SlBuf *fs) {
    int stage = 3;
    for (const char *l = src; *l; ) {
        const char *nl = strchr(l, '\n'), *c = l;
        size_t n = nl ? (size_t)(nl - l) : strlen(l);
        while (*c == ' ' || *c == '\t') c++;
        if (!strncmp(c, "#pragma", 7)) {
            const char *a = c + 7;
            while (*a == ' ' || *a == '\t') a++;
            if (!strncmp(a, "stage", 5)) {
                a += 5;
                while (*a == ' ' || *a == '\t') a++;
                stage = !strncmp(a, "vertex", 6) ? 1 : 2;
            }
        } else if (strncmp(c, "#version", 8)) {
            if (stage & 1) sl_put(vs, l, n);
            if (stage & 2) sl_put(fs, l, n);
        }
        if (stage & 1) sl_puts(vs, "\n");
        if (stage & 2) sl_puts(fs, "\n");
        l += n + (nl ? 1 : 0);
        if (!nl) break;
    }
}

#define SL_MAXV 32
typedef struct { char inst[4][32]; int n_inst; char out[SL_MAXV][64]; } SlInfo;   /* the blocks' instance names; the vertex outputs by location */
static const char *const sl_uints[] = { "FrameCount", "Rotation", "TotalSubFrames", "CurrentSubFrame", "FrameTimeDelta", 0 };
/* Length of the word at a position. */
static size_t sl_word(const char *p) { size_t n = 0; while (sh_isw(p[n])) n++; return n; }

/* one stage's text -> plain GLSL */
static void sl_translate(const char *s, int frag, SlInfo *in, SlBuf *out) {
    SlBuf t = { 0, 0, 0 };
    const char *p = s;
    sl_puts(&t, "");
    while (*p) {
        if (!sh_isw(*p) || (p > s && sh_isw(p[-1]))) { sl_put(&t, p++, 1); continue; }
        size_t w = sl_word(p);
        const char *q = sl_ws(p + w), *e;
        if (w != 6 || strncmp(p, "layout", 6) || *q != '(' || !(e = strchr(q, ')'))) { sl_put(&t, p, w); p += w; continue; }
        int loc = 0;
        const char *lc = strstr(q, "location");
        if (lc && lc < e) { lc = sl_ws(lc + 8); if (*lc == '=') loc = atoi(sl_ws(lc + 1)); }
        const char *d = sl_ws(e + 1);
        size_t dw = sl_word(d);
        if (dw == 7 && !strncmp(d, "uniform", 7)) {
            const char *nm = sl_ws(d + 7), *br = sl_ws(nm + sl_word(nm)), *be = *br == '{' ? strchr(br, '}') : 0;
            if (!be) { p = d; continue; }                 /* a texture: only the layout goes */
            const char *is = sl_ws(be + 1), *en;
            size_t iw = sl_word(is);
            if (iw) {                                     /* a block with an instance name */
                sl_puts(&t, "struct sl_");
                sl_put(&t, nm, sl_word(nm));
                sl_puts(&t, " {");
                for (const char *m = br + 1; m < be; ) {
                    size_t mw = sl_word(m);
                    if (mw == 4 && !strncmp(m, "uint", 4)) { sl_puts(&t, "int"); m += 4; }
                    else if (mw) { sl_put(&t, m, mw); m += mw; }
                    else sl_put(&t, m++, 1);
                }
                sl_puts(&t, "};\nuniform sl_");
                sl_put(&t, nm, sl_word(nm));
                sl_puts(&t, " ");
                sl_put(&t, is, iw);
                int k = 0;
                while (k < in->n_inst && !(strlen(in->inst[k]) == iw && !strncmp(in->inst[k], is, iw))) k++;
                if (k == in->n_inst && k < 3 && iw < sizeof in->inst[0]) {
                    memcpy(in->inst[k], is, iw);
                    in->inst[k][iw] = 0;
                    in->n_inst++;
                }
                p = is + iw;
            } else {                                      /* no instance name: its members are plain uniforms */
                for (const char *m = sl_ws(br + 1); m < be; m = sl_ws(en + 1)) {
                    en = memchr(m, ';', (size_t)(be - m));
                    if (!en) break;
                    sl_puts(&t, "uniform ");
                    sl_put(&t, m, (size_t)(en - m));
                    sl_puts(&t, "; ");
                }
                p = *is == ';' ? is + 1 : is;
            }
            continue;
        }
        const char *semi = strchr(d, ';');
        int is_out = 0, is_in = 0;
        for (const char *m = d; semi && m < semi; ) {     /* (flat / noperspective before in / out) */
            size_t mw = sl_word(m);
            if (!mw) { m++; continue; }
            if (mw == 3 && !strncmp(m, "out", 3)) is_out = 1;
            if (mw == 2 && !strncmp(m, "in", 2)) is_in = 1;
            m += mw;
        }
        if (semi && ((is_out && !frag) || (is_in && frag)) && loc >= 0 && loc < SL_MAXV) {
            const char *ne = semi;                        /* the name: the last word before ; or [ */
            const char *sq = memchr(d, '[', (size_t)(semi - d));
            if (sq) ne = sq;
            while (ne > d && !sh_isw(ne[-1])) ne--;
            const char *n0 = ne;
            while (n0 > d && sh_isw(n0[-1])) n0--;
            char name[64];
            snprintf(name, sizeof name, "%.*s", (int)(ne - n0), n0);
            if (!frag) sh_cpy(in->out[loc], name, sizeof in->out[0]);
            else if (in->out[loc][0] && strcmp(in->out[loc], name)) {
                char def[160];
                snprintf(def, sizeof def, "\n#define %s %s\n", name, in->out[loc]);
                sl_puts(&t, def);
            }
            p = d;                                        /* the declaration without its layout */
            continue;
        }
        sl_put(&t, p, (size_t)(e + 1 - p));               /* a vertex input, a fragment output: as written */
        p = e + 1;
    }
    /* the uint members are ints now: every read of one gives a uint again */
    for (p = t.s; p && *p; ) {
        int done = 0;
        if (sh_isw(*p) && (p == t.s || (!sh_isw(p[-1]) && p[-1] != '.'))) {
            size_t w = sl_word(p);
            for (int k = 0; k < in->n_inst && !done; k++) {
                if (strlen(in->inst[k]) != w || strncmp(p, in->inst[k], w) || p[w] != '.') continue;
                size_t mw = sl_word(p + w + 1);
                for (int u = 0; sl_uints[u] && !done; u++)
                    if (strlen(sl_uints[u]) == mw && !strncmp(p + w + 1, sl_uints[u], mw)) {
                        sl_puts(out, "uint(");
                        sl_put(out, p, w + 1 + mw);
                        sl_puts(out, ")");
                        p += w + 1 + mw;
                        done = 1;
                    }
            }
            if (!done) { sl_put(out, p, w); p += w; done = 1; }
        }
        if (!done) sl_put(out, p++, 1);
    }
    free(t.s);
}

/* GLSL 4.20 lets a scalar be swizzled ("1.0.xx", "csize.xxx"), older versions and ES do not: every all-x swizzle
   becomes sl_x2 / sl_x3 / sl_x4 (EXPR), overloaded for a scalar and for a vector (SL_HEAD) */
static void sl_scalar_swizzles(SlBuf *b) {
    if (!b->s) return;
    for (size_t i = 1; i + 2 < b->n; i++) {
        char *s = b->s;
        size_t k = 0;
        if (s[i] != '.' || s[i + 1] != 'x') continue;
        while (s[i + 1 + k] == 'x') k++;
        if (k < 2 || k > 4 || sh_isw(s[i + 1 + k])) continue;
        size_t a = i;                                     /* back over the operand: names, numbers, "a.b", (...), [...] */
        for (;;) {
            size_t a0 = a;
            if (a && (s[a - 1] == ')' || s[a - 1] == ']')) {
                int depth = 0;
                do {
                    a--;
                    if (s[a] == ')' || s[a] == ']') depth++;
                    if (s[a] == '(' || s[a] == '[') depth--;
                } while (a && depth);
            }
            while (a && sh_isw(s[a - 1])) a--;
            if (a == a0) break;
            if (a && s[a - 1] == '.') { a--; continue; }
            if (s[a] == '[') continue;
            break;
        }
        if (a == i) continue;
        SlBuf o = { 0, 0, 0 };
        char f[16];
        snprintf(f, sizeof f, "sl_x%d(", (int)k);
        sl_put(&o, s, a);
        sl_puts(&o, f);
        sl_put(&o, s + a, i - a);
        sl_puts(&o, ")");
        sl_puts(&o, s + i + 1 + k);
        free(b->s);
        *b = o;
    }
}
#define SL_HEAD_X(n) "vec" n " sl_x" n "(float a) { return vec" n "(a); }\nvec" n " sl_x" n "(vec2 a) { return vec" n "(a.x); }\n" \
                     "vec" n " sl_x" n "(vec3 a) { return vec" n "(a.x); }\nvec" n " sl_x" n "(vec4 a) { return vec" n "(a.x); }\n"
static const char sl_head[] = SL_HEAD_X("2") SL_HEAD_X("3") SL_HEAD_X("4");
/* GLSL 4.00's fma and textureGather, for ES 3.00 and 3.30 */
static const char sl_head_old[] =
    "#define fma(a, b, c) ((a) * (b) + (c))\n"
    "vec4 sl_gather(sampler2D t, vec2 c, int k) {\n"
    "  ivec2 m = textureSize(t, 0) - ivec2(1), p = ivec2(floor(c * vec2(m + ivec2(1)) - 0.5)), z = ivec2(0);\n"
    "  return vec4(texelFetch(t, clamp(p + ivec2(0, 1), z, m), 0)[k], texelFetch(t, clamp(p + ivec2(1, 1), z, m), 0)[k],\n"
    "              texelFetch(t, clamp(p + ivec2(1, 0), z, m), 0)[k], texelFetch(t, clamp(p, z, m), 0)[k]); }\n"
    "vec4 sl_gather(sampler2D t, vec2 c) { return sl_gather(t, c, 0); }\n"
    "#define textureGather sl_gather\n";

/* GLSL ES has no int -> float conversion ("x * 2", "max(x, 0)" are errors): the integer literals become floats, except
   where the expression around them (the same parentheses, up to a comma, ; or && || ? :) has an int in it, in an index,
   in texelFetch / textureSize / textureLodOffset, in an array size and on preprocessor lines that test a value.  No
   type checker: enough for the presets that need it (only tried when the text as written does not compile). */
typedef struct { const char *p; int n; } SlName;
/* Tells whether a word is an integer type. */
static int sl_is_int_type(const char *p, size_t n) {
    static const char *const t[] = { "int", "uint", "ivec2", "ivec3", "ivec4", "uvec2", "uvec3", "uvec4", 0 };
    for (int i = 0; t[i]; i++) if (strlen(t[i]) == n && !strncmp(p, t[i], n)) return 1;
    return 0;
}
/* Tells whether a name is an integer variable or type. */
static int sl_known_int(const SlName *v, int nv, const char *p, size_t n) {
    if (sl_is_int_type(p, n)) return 1;
    for (int i = 0; i < nv; i++) if ((size_t)v[i].n == n && !strncmp(v[i].p, p, n)) return 1;
    return 0;
}
/* Tells whether a character ends an expression. */
static int sl_delim(const char *p, int in_def) {
    return *p == ',' || *p == ';' || *p == '{' || *p == '}' || *p == '?' || *p == ':' || (*p == '\n' && in_def)
        || (p[0] == '&' && p[1] == '&') || (p[0] == '|' && p[1] == '|');
}
/* p (a const int's name) stands beside floats: something with a "." or a name declared float in the same parentheses */
static int sl_beside_float(const char *s, const char *p, size_t w, const SlName *f, int nf) {
    int depth = 0;
    const char *a = p, *b = p + w;
    for (; a > s; a--) {
        char c = a[-1];
        if (c == ')' || c == ']') depth++;
        else if (c == '[' && !depth) return 0;
        else if (c == '(' || c == '[') { if (!depth) break; depth--; }
        else if (!depth && (c == ';' || c == '{' || c == '}')) break;
    }
    for (depth = 0; *b; b++) {
        if (*b == '(' || *b == '[') depth++;
        else if (*b == ')' || *b == ']') { if (!depth) break; depth--; }
        else if (!depth && (*b == ';' || *b == '{')) break;
    }
    depth = 0;
    for (const char *q = a; q < b; q++) {
        if (*q == '(' || *q == '[') depth++;
        else if (*q == ')' || *q == ']') depth--;
        else if (!depth && *q == '.') return 1;
        else if (!depth && sh_isw(*q) && (q == s || !sh_isw(q[-1])))
            for (int i = 0; i < nf; i++) if ((size_t)f[i].n == sl_word(q) && !strncmp(f[i].p, q, f[i].n)) return 1;
    }
    return 0;
}
/* Turns whole numbers into decimals where old GLSL versions need them. */
static void sl_float_literals(const char *s, SlBuf *out) {
    static SlName v[256], ci[64], fl[256];
    int nv = 0, nci = 0, nfl = 0;
    sl_puts(out, "");
    for (const char *p = s; *p; ) {                       /* the names declared int */
        size_t w = sl_word(p);
        if (!w) { p++; continue; }
        if (w == 5 && !strncmp(p, "float", 5) && nfl < 256 && sl_word(sl_ws(p + 5))) {
            fl[nfl].p = sl_ws(p + 5);
            fl[nfl].n = (int)sl_word(fl[nfl].p);
            nfl++;
        }
        if (w == 5 && !strncmp(p, "const", 5) && nci < 64) {
            const char *t = sl_ws(p + 5);
            if (sl_word(t) == 3 && !strncmp(t, "int", 3)) {
                ci[nci].p = sl_ws(t + 3);
                ci[nci].n = (int)sl_word(ci[nci].p);
                nci++;
            }
        }
        if (sl_is_int_type(p, w)) {
            const char *n = p + w;
            for (;;) {
                n = sl_ws(n);
                size_t nw = sl_word(n);
                if (!nw) break;
                if (nv < 256) { v[nv].p = n; v[nv++].n = (int)nw; }
                n += nw;
                int depth = 0;                            /* on to the next one of "int a = f(1, 2), b" */
                while (*n && (depth || (*n != ',' && *n != ';' && *n != ')' && *n != '{'))) {
                    if (*n == '(') depth++;
                    if (*n == ')') depth--;
                    n++;
                }
                if (*n != ',') break;
                n = sl_ws(n + 1);
                size_t tw = sl_word(n);                   /* (a parameter list: "int a, float b") */
                if (sh_isw(*sl_ws(n + tw))) break;
            }
        }
        p += w;
    }
    const char *line = s;
    for (const char *p = s; *p; ) {
        if (p > s && p[-1] == '\n') line = p;
        size_t w = sl_word(p);
        if (!w || (p > s && sh_isw(p[-1]))) { sl_put(out, p++, 1); continue; }
        if (w == 3 && !strncmp(p, "mod(uint(", 9)) { sl_puts(out, "mod(float("); p += 9; continue; }   /* (the frame count) */
        int beside = 0;
        for (int i = 0; i < nci && !beside; i++)
            beside = (size_t)ci[i].n == w && !strncmp(ci[i].p, p, w) && ci[i].p != p && sl_beside_float(s, p, w, fl, nfl);
        if (beside) {
            sl_puts(out, "float(");
            sl_put(out, p, w);
            sl_puts(out, ")");
            p += w;
            continue;
        }
        size_t dg = 0;
        while (p[dg] >= '0' && p[dg] <= '9') dg++;
        int keep = dg != w || p[w] == '.' || (p > s && p[-1] == '.');
        const char *lc = line;
        while (*lc == ' ' || *lc == '\t') lc++;
        int def = *lc == '#';
        if (def && strncmp(lc, "#define", 7)) keep = 1;
        if (dg && p > s + 1 && (p[-1] == '-' || p[-1] == '+') && (p[-2] == 'e' || p[-2] == 'E')) {   /* 1.0e-5 */
            const char *m = p - 2;
            while (m > s && (sh_isw(m[-1]) || m[-1] == '.')) m--;
            if (*m >= '0' && *m <= '9') keep = 1;
        }
        if (!keep && def) {                               /* "#define NAME 4" where a #if tests NAME */
            const char *n = lc + 7;
            while (*n == ' ' || *n == '\t') n++;
            size_t nw = sl_word(n);
            if (n + nw > p) keep = 1;
            for (const char *l = s; !keep && (l = strstr(l, "#")); l++) {
                if (strncmp(l, "#if ", 4) && strncmp(l, "#elif", 5)) continue;
                const char *e = strchr(l, '\n');
                for (const char *q = l; e && q < e; q++) if (sh_word_at(s, q, n, nw)) { keep = 1; break; }
            }
        }
        if (!keep) {                                      /* the expression around it */
            int depth = 0, call = 0;                      /* call: in min / max / clamp the other arguments count too */
            const char *q = p;
            for (const char *o = p; o > s; o--) {
                if (o[-1] == ')' || o[-1] == ']') depth++;
                else if (o[-1] == ';' || o[-1] == '{') break;
                else if (o[-1] == '(' || o[-1] == '[') {
                    if (depth--) continue;
                    const char *f = o - 1;
                    while (f > s && sh_isw(f[-1])) f--;
                    call = !strncmp(f, "min(", 4) || !strncmp(f, "max(", 4) || !strncmp(f, "clamp(", 6);
                    break;
                }
            }
            depth = 0;
            while (q > s) {
                q--;
                if (*q == ')' || *q == ']') depth++;
                else if (*q == '(' || *q == '[') {
                    if (!depth) {
                        if (*q == '[') keep = 1;
                        const char *fe = q, *f;
                        while (fe > s && (fe[-1] == ' ' || fe[-1] == '\t')) fe--;
                        f = fe;
                        while (f > s && sh_isw(f[-1])) f--;
                        if (fe - f == 6 && !strncmp(f, "layout", 6)) keep = 1;
                        if (fe - f == 10 && !strncmp(f, "texelFetch", 10)) keep = 1;
                        if (fe - f == 11 && !strncmp(f, "textureSize", 11)) keep = 1;
                        break;
                    }
                    depth--;
                } else if (!depth) {
                    if (*q == ',') {                      /* (an argument: which call is it?) */
                        const char *f = q;
                        int d2 = 0;
                        while (f > s && !(*f == '(' && !d2) && *f != ';') { if (*f == ')') d2++; if (*f == '(') d2--; f--; }
                        const char *fb = f;
                        while (fb > s && sh_isw(fb[-1])) fb--;
                        if ((f - fb == 10 && !strncmp(fb, "texelFetch", 10)) || (f - fb == 11 && !strncmp(fb, "textureSize", 11))) keep = 1;
                    }
                    if (sl_delim(q, def) && !(call && *q == ',')) break;
                    if (sh_isw(*q) && (q == s || !sh_isw(q[-1])) && sl_known_int(v, nv, q, sl_word(q))) { keep = 1; break; }
                }
                if (def && *q == '\n') break;
            }
            depth = 0;
            for (q = p + w; !keep && *q; q++) {
                if (*q == '(' || *q == '[') depth++;
                else if (*q == ')' || *q == ']') { if (!depth) break; depth--; }
                else if (!depth) {
                    if (sl_delim(q, def) && !(call && *q == ',')) break;
                    if (sh_isw(*q) && !sh_isw(q[-1]) && q[-1] != '.' && sl_known_int(v, nv, q, sl_word(q))) keep = 1;
                }
            }
        }
        sl_put(out, p, w);
        if (!keep) sl_puts(out, ".0");
        p += w;
    }
}

/* the "#version" and what every stage gets first */
static void sl_header(char *h, size_t cap) {
    int v = 330;
    if (!gl_es) {
        const char *g = (const char *)p_glGetString(GL_SHADING_LANGUAGE_VERSION);
        int a = 0, b = 0;
        if (g && sscanf(g, "%d.%d", &a, &b) == 2) v = a * 100 + (b < 10 ? b * 10 : b);
        v = v >= 450 ? 450 : v >= 420 ? 420 : v >= 400 ? 400 : 330;
        snprintf(h, cap, "#version %d\n%s%s", v, v < 400 ? sl_head_old : "", sl_head);
    } else snprintf(h, cap, "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n%s%s",
                    sl_head_old, sl_head);
}

/* a .slang file -> a program; the blocks' instance names go to ps */
static GLuint sl_program(const char *file, ShPass *ps) {
    SlBuf all = { 0, 0, 0 }, st[2] = { { 0, 0, 0 }, { 0, 0, 0 } }, gl[2] = { { 0, 0, 0 }, { 0, 0, 0 } };
    SlInfo in;
    GLuint sh[2] = { 0, 0 }, p = 0;
    memset(&in, 0, sizeof in);
    if (sl_include(file, &all, 0) == 0 && all.s) {
        sh_scan_params(all.s);
        sl_strip_comments(all.s);
        sl_stages(all.s, &st[0], &st[1]);
        static char hdr[4096];
        sl_header(hdr, sizeof hdr);
        for (int i = 0; i < 2 && st[i].s; i++) {
            sl_translate(st[i].s, i, &in, &gl[i]);
            if (!gl[i].s) break;
            sl_scalar_swizzles(&gl[i]);
            if (gl_es) sh_es_highp(&gl[i].s);
            for (int lit = 0; lit <= gl_es && !sh[i]; lit++) {       /* (ES: as written, then with float literals) */
                SlBuf fl = { 0, 0, 0 };
                if (lit) sl_float_literals(gl[i].s, &fl);
                char *txt = lit ? fl.s : gl[i].s, *es = gl_es && txt ? sh_es_globals(txt) : txt;
                if (!es) break;
                sh[i] = sh_compile(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER, hdr, es, file, gl_es && !lit);
                if (!sh[i] && lit == gl_es && getenv("PORT_SLANG_DUMP")) fprintf(stderr, "%s%s\n", hdr, es);
                if (es != txt) free(es);
                free(fl.s);
            }
            if (!sh[i]) break;
        }
        if (sh[0] && sh[1]) p = sh_link(sh[0], sh[1], file);
    }
    memcpy(ps->sl_inst, in.inst, sizeof ps->sl_inst);
    ps->sl_ninst = in.n_inst;
    ps->slang = 1;
    free(all.s);
    for (int i = 0; i < 2; i++) { free(st[i].s); free(gl[i].s); }
    return p;
}

/* ---- what a pass reads: a list of uniform locations, filled once ---- */
enum { SLU_MVP, SLU_SIZE, SLU_OUT, SLU_FINAL, SLU_COUNT, SLU_ONE, SLU_INT0, SLU_FPS, SLU_ASPECT, SLU_PARAM, SLU_TEX };
/* the textures: 0 = Original, 1..SH_MAXP = a pass's output, SLT_FB + pass, SLT_HIST + frames back, SLT_LUT + n */
#define SLT_FB 100
#define SLT_HIST 200
#define SLT_LUT 300
/* Adds a uniform to the list a pass has to set. */
static void sl_add(ShPass *ps, GLint loc, int kind, int idx) {
    if (loc < 0 || ps->sl_nu >= SL_MAXU) return;
    ps->sl_u[ps->sl_nu].loc = loc;
    ps->sl_u[ps->sl_nu].kind = (short)kind;
    ps->sl_u[ps->sl_nu++].idx = (short)idx;
}
/* Looks up a member of the shader's uniform blocks by name. */
static void sl_member(ShPass *ps, const char *name, int kind, int idx) {
    char b[160];
    for (int k = 0; k < ps->sl_ninst; k++) {
        snprintf(b, sizeof b, "%s.%s", ps->sl_inst[k], name);
        sl_add(ps, p_glGetUniformLocation(ps->prog, b), kind, idx);
    }
    sl_add(ps, p_glGetUniformLocation(ps->prog, name), kind, idx);
}
/* a texture by name, and its NAMESize; 1 = the pass samples it */
static int sl_texture(ShPass *ps, const char *name, int idx) {
    char b[160];
    GLint t = p_glGetUniformLocation(ps->prog, name);
    int n0 = ps->sl_nu;
    sl_add(ps, t, SLU_TEX, idx);
    snprintf(b, sizeof b, "%sSize", name);
    sl_member(ps, b, SLU_SIZE, idx);
    return ps->sl_nu > n0;
}
/* Finds every built-in uniform a slang pass uses. */
static void sl_locations(int i) {
    ShPass *ps = &shp[i];
    char b[160];
    /* the GLSL presets' uniforms: none (0 would be a real location) */
    memset(&ps->mvp, 0xFF, offsetof(ShPass, vtx_loc) - offsetof(ShPass, mvp));
    ps->col_loc = -1;
    sl_member(ps, "MVP", SLU_MVP, 0);
    sl_member(ps, "OutputSize", SLU_OUT, 0);
    sl_member(ps, "FinalViewportSize", SLU_FINAL, 0);
    sl_member(ps, "FrameCount", SLU_COUNT, 0);
    sl_member(ps, "FrameDirection", SLU_ONE, 0);
    sl_member(ps, "TotalSubFrames", SLU_ONE, 0);
    sl_member(ps, "CurrentSubFrame", SLU_ONE, 0);
    sl_member(ps, "Rotation", SLU_INT0, 0);
    sl_member(ps, "OriginalFPS", SLU_FPS, 0);
    sl_member(ps, "OriginalAspect", SLU_ASPECT, 0);
    sl_member(ps, "OriginalAspectRotated", SLU_ASPECT, 0);
    sl_texture(ps, "Source", i);
    sl_texture(ps, "Original", 0);
    for (int k = 0; k < SH_HIST - 1; k++) {
        snprintf(b, sizeof b, "OriginalHistory%d", k);
        if (sl_texture(ps, b, k ? SLT_HIST + k : 0) && k + 1 > sh_hist_n) sh_hist_n = k + 1;
    }
    for (int k = 0; k < sh_n; k++) {
        if (k < i) {
            snprintf(b, sizeof b, "PassOutput%d", k);
            sl_texture(ps, b, k + 1);
            if (shp[k].name[0]) sl_texture(ps, shp[k].name, k + 1);
        }
        snprintf(b, sizeof b, "PassFeedback%d", k);
        int fb = sl_texture(ps, b, SLT_FB + k);
        if (shp[k].name[0]) {
            snprintf(b, sizeof b, "%sFeedback", shp[k].name);
            fb |= sl_texture(ps, b, SLT_FB + k);
        }
        if (fb) shp[k].fb = 1;
    }
    for (int k = 0; k < n_sh_lut; k++) sl_texture(ps, sh_lut[k].name, SLT_LUT + k);
    for (int k = 0; k < n_sh_par; k++) sl_member(ps, sh_par[k].name, SLU_PARAM, k);
    GLint a = p_glGetAttribLocation(ps->prog, "Position");
    ps->vtx_loc = a;
    a = p_glGetAttribLocation(ps->prog, "TexCoord");
    if (a >= 0) ps->tc_loc[ps->n_tc++] = a;
}

/* before the passes: what a feedback pass drew in the last frame becomes its "before" texture */
static void sl_swap_feedback(void) {
    for (int i = 0; i < sh_n; i++) {
        ShPass *ps = &shp[i];
        if (!ps->fb) continue;
        GLuint t = ps->tex, f = ps->fbo;
        int w = ps->w, h = ps->h, m = ps->ifmt;
        ps->tex = ps->fb_tex; ps->fbo = ps->fb_fbo; ps->w = ps->fb_w; ps->h = ps->fb_h; ps->ifmt = ps->fb_ifmt;
        ps->fb_tex = t; ps->fb_fbo = f; ps->fb_w = w; ps->fb_h = h; ps->fb_ifmt = m;
    }
}
static GLuint sl_black_tex(void) {   /* (feedback before there is a frame) */
    if (!sl_black) {
        static const unsigned char z[4] = { 0, 0, 0, 0 };
        sl_black = sh_new_tex(0, GL_CLAMP_TO_EDGE);
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, z);
    }
    return sl_black;
}
/* Returns the texture behind a slang name, with its size. */
static GLuint sl_tex(int idx, int *w, int *h) {
    if (idx >= SLT_LUT) {
        *w = sh_lut[idx - SLT_LUT].w;
        *h = sh_lut[idx - SLT_LUT].h;
        return sh_lut[idx - SLT_LUT].tex;
    }
    if (idx >= SLT_HIST) {
        int k = ((sh_hist_cur - (idx - SLT_HIST)) % sh_hist_n + sh_hist_n) % sh_hist_n;
        if (!sh_hist[k]) k = sh_hist_cur;
        *w = sh_hist_w[k];
        *h = sh_hist_h[k];
        return sh_hist[k];
    }
    if (idx >= SLT_FB) {
        ShPass *ps = &shp[idx - SLT_FB];
        *w = ps->fb_tex ? ps->fb_w : 1;
        *h = ps->fb_tex ? ps->fb_h : 1;
        return ps->fb_tex ? ps->fb_tex : sl_black_tex();
    }
    return sh_tex_of(idx, w, h);
}
/* the uniforms and textures of pass ps (its input is already on unit 0, with this pass's filter) */
static void sl_uniforms(ShPass *ps, int i, const float *mvp, int ow, int oh, int fw, int fh) {
    int unit = 1, w, h;
    for (int k = 0; k < ps->sl_nu; k++) {
        GLint loc = ps->sl_u[k].loc;
        int idx = ps->sl_u[k].idx;
        switch (ps->sl_u[k].kind) {
        case SLU_MVP: p_glUniformMatrix4fv(loc, 1, GL_FALSE, mvp); break;
        case SLU_SIZE:
            sl_tex(idx, &w, &h);
            p_glUniform4f(loc, (float)w, (float)h, 1.0f / (w ? w : 1), 1.0f / (h ? h : 1));
            break;
        case SLU_OUT: p_glUniform4f(loc, (float)ow, (float)oh, 1.0f / ow, 1.0f / oh); break;
        case SLU_FINAL: p_glUniform4f(loc, (float)fw, (float)fh, 1.0f / fw, 1.0f / fh); break;
        case SLU_COUNT: p_glUniform1i(loc, (GLint)(ps->fcmod > 0 ? sh_frame % (unsigned)ps->fcmod : sh_frame)); break;
        case SLU_ONE: p_glUniform1i(loc, 1); break;
        case SLU_INT0: p_glUniform1i(loc, 0); break;
        case SLU_FPS: p_glUniform1f(loc, 50.0f); break;
        case SLU_ASPECT: p_glUniform1f(loc, (float)fw / fh); break;
        case SLU_PARAM: p_glUniform1f(loc, sh_par[idx].v); break;
        case SLU_TEX:
            if (idx == i) { p_glUniform1i(loc, 0); break; }   /* the input under any of its names */
            if (unit >= 15) break;
            p_glActiveTexture(GL_TEXTURE0 + unit);
            p_glBindTexture(GL_TEXTURE_2D, sl_tex(idx, &w, &h));
            p_glUniform1i(loc, unit++);
            break;
        }
    }
    p_glActiveTexture(GL_TEXTURE0);
}
