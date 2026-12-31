/* RetroArch shader presets (GLSL: .glslp, or one .glsl; slang: .slangp, gpu_gl_slang.inc) on the OpenGL renderer: --shader PATH, --shader-param
   NAME=VALUE (docs/PORT.md "RetroArch shaders").  Included by gpu_gl.c; the presets are libretro's glsl-shaders,
   which the user downloads (they are GPL and never shipped with the port).

   As RetroArch: every pass draws a quad, VertexCoord 0..1 through MVPMatrix, TexCoord 0..1; the uniforms
   FrameDirection, FrameCount (frame_count_modN), OutputSize, TextureSize, InputSize, Texture; Orig*, PassN*,
   PassPrevN*, PrevN* (the frames before), the aliases (aliasN) and the LUTs (textures =).  Every texture here is
   exactly its picture's size, so TextureSize = InputSize and every *TexCoord is the same 0..1.  Row 0 of every
   texture is the picture's top (RetroArch's own convention: a LUT, a bezel, read the same way up); the last pass
   flips onto the window.  The input is the game's native frame (the internal resolution box-filtered down to the
   PlayStation's scan lines), which is what these shaders are written for. */
extern const char *port_shader_path;   /* gpu.c (main.c sets them in every build) */
extern char port_shader_params[32][96];
extern int port_n_shader_params;
/* Copies a string into a limited buffer. */
static void sh_cpy(char *d, const char *s, size_t cap) {
    size_t n = strlen(s);
    if (n >= cap) n = cap - 1;
    memcpy(d, s, n);
    d[n] = 0;
}

#define SH_MAXP 24         /* passes */
#define SH_MAXL 8          /* LUT textures */
#define SH_MAXPAR 512      /* parameters (grade + guest-advanced: about 200) */
#define SH_HIST 8          /* Orig + Prev1..Prev6 (+1 spare) */
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER 0x812D
#endif
#ifndef GL_MIRRORED_REPEAT
#define GL_MIRRORED_REPEAT 0x8370
#endif
#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif
#ifndef GL_SRGB8_ALPHA8
#define GL_SRGB8_ALPHA8 0x8C43
#endif
#ifndef GL_FRAMEBUFFER_SRGB
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#endif
#ifndef GL_RGBA16F
#define GL_RGBA16F 0x881A
#endif
#ifndef GL_LINEAR_MIPMAP_LINEAR
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#endif
#ifndef GL_TRIANGLE_STRIP
#define GL_TRIANGLE_STRIP 0x0005
#endif

typedef struct { GLint tex, isize, tsize; } ShTexU;
#define SL_MAXU 384        /* a slang pass's uniforms (gpu_gl_slang.inc) */
typedef struct {
    char file[512], name[64];   /* name: aliasN */
    GLuint prog, fbo, tex;
    int w, h, ifmt;                 /* the output texture (0 x 0 = not made yet); ifmt: its internal format */
    int filter;                     /* how this pass samples its input: -1 unset, 0 nearest, 1 linear */
    GLenum wrap;
    int st_x, st_y;                 /* scale type: 0 source, 1 viewport, 2 absolute; -1 = unset */
    float sx, sy;
    int fl, srgb, mip, fcmod;
    GLint mvp, dir, count, out, tsize, isize, texu;
    ShTexU orig, pass[SH_MAXP + 1], pprev[SH_MAXP + 1], prev[SH_HIST], alias[SH_MAXP];
    GLint lut[SH_MAXL], par[SH_MAXPAR];
    GLint vtx_loc, col_loc, tc_loc[64];
    int n_tc;
    /* slang passes (gpu_gl_slang.inc): the blocks' instance names, the uniforms; a pass read back in the next frame */
    int slang, sl_ninst, sl_nu, fb;
    char sl_inst[4][32];
    struct { GLint loc; short kind, idx; } sl_u[SL_MAXU];
    GLuint fb_tex, fb_fbo;
    int fb_w, fb_h, fb_ifmt;
} ShPass;
static ShPass *shp;                 /* [SH_MAXP] */
static int sh_n, sh_state;          /* sh_state: 0 = not tried, 1 = ready, -1 = off (an error, logged) */
static struct { char name[64]; float v; } sh_par[SH_MAXPAR];
static int n_sh_par;
static struct { char name[64]; GLuint tex; int w, h; int linear, mip; GLenum wrap; } sh_lut[SH_MAXL];
static int n_sh_lut;
static GLuint sh_hist[SH_HIST], sh_hist_fbo[SH_HIST];
static int sh_hist_w[SH_HIST], sh_hist_h[SH_HIST], sh_hist_n, sh_hist_cur, sh_use_prev;
static unsigned sh_frame;
static GLuint sh_vbo;
static GLuint sl_black;             /* 1 x 1, black */
static GLuint sh_win_fbo;           /* the "window": 0, or the --shader-preview target */

/* ---- the preset file: "key = value" lines (values quoted or not), # comments, #reference "other.glslp" ---- */
typedef struct { char k[96], v[512]; int file; } ShKV;   /* file: which file set it (0: the port) */
#define SH_MAXKV 2048
static ShKV *sh_kv;
static int n_sh_kv, sh_file, sh_files;
/* Reads a whole text file. */
static char *sh_read(const char *path, long *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = n >= 0 ? (char *)malloc((size_t)n + 1) : 0;
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = 0; }
    fclose(f);
    if (b) b[n] = 0;
    if (len) *len = n;
    return b;
}
/* Folder of a file path. */
static void sh_dir(const char *path, char *dir, size_t cap) {
    sh_cpy(dir, path, cap);
    char *s = strrchr(dir, '/'), *b = strrchr(dir, '\\');
    if (b > s) s = b;
    if (s) s[1] = 0; else dir[0] = 0;
}
/* Joins a folder and a relative path. */
static void sh_join(char *out, size_t cap, const char *dir, const char *rel) {
    if (rel[0] == '/' || rel[0] == '\\' || (rel[0] && rel[1] == ':')) sh_cpy(out, rel, cap);
    else snprintf(out, cap, "%s%s", dir, rel);
    for (char *c = out; *c; c++) if (*c == '\\') *c = '/';
    /* "a/b/../c" -> "a/c" (a preset three folders deep: Windows counts the ".." into its 260 characters) */
    for (char *up, *from = out + (out[0] != 0); (up = strstr(from, "/../")); ) {
        char *b = up;
        while (b > out && b[-1] != '/') b--;
        if (b == up || (up - b == 2 && b[0] == '.' && b[1] == '.') || (up - b == 1 && b[0] == '.')) { from = up + 3; continue; }
        memmove(b, up + 4, strlen(up + 4) + 1);
        from = out + (out[0] != 0);
    }
}
/* Value of a preset setting, or 0. */
static const char *sh_get(const char *k) {
    for (int i = n_sh_kv - 1; i >= 0; i--) if (!strcmp(sh_kv[i].k, k)) return sh_kv[i].v;
    return 0;
}
/* Value of a numbered preset setting (name followed by a number). */
static const char *sh_getn(const char *k, int n) {
    char b[96];
    snprintf(b, sizeof b, "%s%d", k, n);
    return sh_get(b);
}
/* Reads a true/false setting. */
static int sh_bool(const char *v, int dflt) { return !v ? dflt : !strcmp(v, "true") || !strcmp(v, "1"); }
/* Stores a preset setting, with its path made absolute when it is a file. */
static void sh_set(const char *k, const char *v, const char *dir, int is_path) {
    /* a key twice in one file: the first one counts, as in RetroArch (a file over its #references: the last) */
    for (int i = 0; sh_file && i < n_sh_kv; i++) if (sh_kv[i].file == sh_file && !strcmp(sh_kv[i].k, k)) return;
    if (n_sh_kv >= SH_MAXKV) return;
    ShKV *e = &sh_kv[n_sh_kv++];
    sh_cpy(e->k, k, sizeof e->k);
    e->file = sh_file;
    if (is_path) sh_join(e->v, sizeof e->v, dir, v);
    else sh_cpy(e->v, v, sizeof e->v);
}
/* (paths in a preset are relative to the file that names them: shaderN and the LUT files are joined here) */
static int sh_parse(const char *path, int depth) {
    char *b = sh_read(path, 0), dir[512];
    if (!b) { port_printf("[shader] cannot read %s\n", path); return -1; }
    sh_dir(path, dir, sizeof dir);
    int up = sh_file, me = sh_file = ++sh_files;
    const char *luts = 0;
    for (char *line = b, *next; line; line = next) {
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        char *c = line;
        while (*c == ' ' || *c == '\t') c++;
        if (!strncmp(c, "#reference", 10)) {
            char *q = strchr(c, '"'), *e = q ? strchr(q + 1, '"') : 0, ref[512];
            if (!q || !e || depth > 8) continue;
            *e = 0;
            sh_join(ref, sizeof ref, dir, q + 1);
            if (sh_parse(ref, depth + 1) < 0) { free(b); return -1; }
            sh_file = me;
            continue;
        }
        if (*c == '#' || !*c) continue;
        char *eq = strchr(c, '=');
        if (!eq) continue;
        char *ke = eq;
        while (ke > c && (ke[-1] == ' ' || ke[-1] == '\t')) ke--;
        *ke = 0;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        if (*v == '"') {
            v++;
            char *e = strchr(v, '"');
            if (e) *e = 0;
        } else {
            char *e = v + strlen(v);
            while (e > v && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) e--;
            *e = 0;
            char *h = strchr(v, '#');
            if (h) { *h = 0; while (h > v && (h[-1] == ' ' || h[-1] == '\t')) *--h = 0; }
        }
        int is_path = !strncmp(c, "shader", 6) && c[6] >= '0' && c[6] <= '9';
        sh_set(c, v, dir, is_path);
        if (!strcmp(c, "textures")) luts = sh_get("textures");
    }
    sh_file = 0;
    if (luts) {                       /* the LUT files of this file: relative to it */
        char list[512];
        sh_cpy(list, luts, sizeof list);
        for (char *t = list, *n2; t && *t; t = n2) {
            n2 = strchr(t, ';');
            if (n2) *n2++ = 0;
            const char *p = sh_get(t);
            if (p) {
                char full[512];
                sh_join(full, sizeof full, dir, p);
                sh_set(t, full, "", 0);
            }
        }
    }
    free(b);
    sh_file = up;
    return 0;
}

/* ---- a pass's source: #pragma parameter, #version, the VERTEX / FRAGMENT halves ---- */
static int sh_param_index(const char *name) {
    for (int i = 0; i < n_sh_par; i++) if (!strcmp(sh_par[i].name, name)) return i;
    return -1;
}
/* Finds the "#pragma parameter" lines of a shader. */
static void sh_scan_params(const char *src) {
    for (const char *l = src; l; l = strchr(l, '\n'), l = l ? l + 1 : 0) {
        while (*l == ' ' || *l == '\t') l++;
        if (strncmp(l, "#pragma parameter", 17)) continue;
        char name[64];
        const char *c = l + 17;
        while (*c == ' ' || *c == '\t') c++;
        int k = 0;
        while (*c && *c != ' ' && *c != '\t' && *c != '\n' && k < 63) name[k++] = *c++;
        name[k] = 0;
        const char *q = strchr(c, '"'), *qe = q ? strchr(q + 1, '"') : 0, *nl = strchr(c, '\n');
        if (!q || !qe || (nl && qe > nl)) continue;
        float dflt = (float)atof(qe + 1);
        if (!name[0] || sh_param_index(name) >= 0 || n_sh_par >= SH_MAXPAR) continue;
        sh_cpy(sh_par[n_sh_par].name, name, sizeof sh_par[0].name);
        sh_par[n_sh_par++].v = dflt;
    }
}
/* GLSL ES refuses a global variable whose initializer is not a constant expression, which desktop GLSL allows and
   some presets use (pal-r57shell: bool USE_RAW = bool(USE_RAW_param); float RGB_y = Contrast/.../DeltaV, a uniform
   and a varying). On ES every global "TYPE NAME = EXPR;" that nothing assigns later becomes "#define NAME (TYPE(EXPR))"
   (the same value wherever it is read), before the first compile: Mesa refuses the original, but some phone drivers
   (Adreno) take it and give the global another value (crt-royale-pal came out green on the AYN Thor, 2026-12-18).
   If the changed pass does not compile, the pass as written is tried. */
static int sh_isw(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
/* Tells whether a whole word is at a position of the text. */
static int sh_word_at(const char *s, const char *p, const char *w, size_t n) {
    return !strncmp(p, w, n) && (p == s || !(sh_isw(p[-1])))
        && !(sh_isw(p[n]));
}
static const char *sh_types[] = { "bool", "int", "float", "vec2", "vec3", "vec4", "mat2", "mat3", "mat4",
                                  "float2", "float3", "float4", 0 };
/* Tells whether a word is a GLSL type. */
static int sh_is_type(const char *w, size_t n) {
    for (int t = 0; sh_types[t]; t++) if (strlen(sh_types[t]) == n && !strncmp(w, sh_types[t], n)) return 1;
    return 0;
}
/* Tells whether the shader assigns a value to a name after a position. */
static int sh_assigned(const char *src, const char *from, const char *name) {
    size_t n = strlen(name);
    for (const char *p = strstr(from, name); p; p = strstr(p + 1, name)) {
        if (!sh_word_at(src, p, name, n)) continue;
        const char *b = p;                   /* "TYPE NAME = ..." is a declaration (another #if branch's), not a write */
        while (b > src && (b[-1] == ' ' || b[-1] == '\t')) b--;
        const char *bw = b;
        while (bw > src && sh_isw(bw[-1])) bw--;
        if (bw < b && sh_is_type(bw, b - bw)) continue;
        const char *q = p + n;
        while (*q == ' ' || *q == '\t') q++;
        if (strchr("+-*/", *q) && q[1] == '=') return 1;
        if (*q == '=' && q[1] != '=') return 1;
    }
    return 0;
}
static char *sh_es_globals(char *src) {   /* a new string (caller frees), or src itself when nothing changes */
    const char **types = sh_types;
    size_t len = strlen(src);
    char *out = malloc(len * 2 + 64), *o = out;
    if (!out) return src;
    int depth = 0, changed = 0;
    for (char *l = src; *l; ) {
        char *nl = strchr(l, '\n'), *le = nl ? nl : l + strlen(l);
        char *c = l;
        while (*c == ' ' || *c == '\t') c++;
        if (!strncmp(c, "static", 6) && (c[6] == ' ' || c[6] == '\t')) {   /* (#define static, in Cg-style files) */
            c += 6;
            while (*c == ' ' || *c == '\t') c++;
        }
        int done = 0;
        if (depth == 0) {
            for (int t = 0; types[t] && !done; t++) {
                size_t tn = strlen(types[t]);
                if (strncmp(c, types[t], tn) || (c[tn] != ' ' && c[tn] != '\t')) continue;
                char *nm = c + tn, name[64];
                while (*nm == ' ' || *nm == '\t') nm++;
                int k = 0;
                while ((sh_isw(nm[k])) && k < 63) { name[k] = nm[k]; k++; }
                name[k] = 0;
                char *eq = nm + k;
                while (*eq == ' ' || *eq == '\t') eq++;
                char *semi = memchr(eq, ';', le - eq);
                if (!k || *eq != '=' || eq[1] == '=' || !semi) continue;
                if (sh_assigned(src, semi, name)) continue;
                o += sprintf(o, "#define %s (%s(", name, types[t]);
                memcpy(o, eq + 1, semi - eq - 1); o += semi - eq - 1;
                *o++ = ')'; *o++ = ')';
                memcpy(o, semi + 1, le - semi - 1); o += le - semi - 1;
                done = changed = 1;
            }
        }
        if (!done) { memcpy(o, l, le - l); o += le - l; }
        int cm = 0;                                /* braces outside // comments (enough for file scope) */
        for (char *p = l; p < le; p++) {
            if (p[0] == '/' && p[1] == '/') break;
            if (p[0] == '/' && p[1] == '*') cm = 1;
            if (cm && p[0] == '*' && p[1] == '/') cm = 0;
            if (!cm && *p == '{') depth++;
            if (!cm && *p == '}' && depth > 0) depth--;
        }
        if (!nl) break;
        *o++ = '\n';
        l = nl + 1;
    }
    *o = 0;
    if (!changed) { free(out); return src; }
    return out;
}
/* GL ES: every precision qualifier made highp (lowp / mediump words, the fragment half's default).  Presets are
   written for desktop GL, where they mean nothing; on ES mediump is 16-bit float, and pal-r57shell's PAL decode (its
   uniforms are mediump there) comes out teal / green (crt-royale-pal on the AYN Thor, 2026-12-18; Mesa lowers mediump
   too: same tint under PORT_GL_ES=1).  ES 3 guarantees highp in fragment shaders. */
static void sh_es_highp(char **psrc) {
    char *src = *psrc;
    size_t n = 0;
    for (char *p = src; *p; p++) if ((sh_word_at(src, p, "lowp", 4) || sh_word_at(src, p, "mediump", 7))) n++;
    if (!n) return;
    char *out = malloc(strlen(src) + n * 2 + 1), *o = out;
    if (!out) return;
    for (char *p = src; *p; ) {
        if (sh_word_at(src, p, "lowp", 4)) { memcpy(o, "highp", 5); o += 5; p += 4; }
        else if (sh_word_at(src, p, "mediump", 7)) { memcpy(o, "highp", 5); o += 5; p += 7; }
        else *o++ = *p++;
    }
    *o = 0;
    free(src);
    *psrc = out;
}
/* crt-royale (and uborder's crt-nobody bezels) take any picture of 289..576 lines for an interlaced one ("> 288.5 &&
   < 576.5") and draw every other line, the other half on the next frame.  The port's picture never is interlaced, but
   --zoom-out makes it that tall (PAL: 256 + 48 or 64 lines), and it flickered (the user, 2026-12-25): the lower limit
   goes over the upper one, so the test is never true.  (The other presets that do this start at 400 lines, more than
   the launchers' zoom levels give.) */
static void sh_no_interlace(char *src) {
    for (char *p = src; (p = strstr(p, "> 288.5")); p += 7) memcpy(p + 2, "999.5", 5);
}
/* Compiles one part of a shader preset's pass. */
static GLuint sh_compile(GLenum kind, const char *hdr, const char *src, const char *file, int quiet) {
    const char *parts[2] = { hdr, src };
    GLuint s = p_glCreateShader(kind);
    p_glShaderSource(s, 2, parts, 0);
    p_glCompileShader(s);
    GLint ok = 0;
    p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        if (quiet) return 0;   /* (a failed shader object is left, as everywhere here: a few per session) */
        p_glGetShaderInfoLog(s, sizeof log, &n, log);
        log[n < 2047 ? n : 2047] = 0;
        port_printf("[shader] %s (%s): %s\n", file, kind == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
        return 0;
    }
    return s;
}
/* Links a pass's two parts. */
static GLuint sh_link(GLuint vs, GLuint fs, const char *file) {
    GLuint p = p_glCreateProgram();
    p_glAttachShader(p, vs);
    p_glAttachShader(p, fs);
    p_glLinkProgram(p);
    GLint ok = 0;
    p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        p_glGetProgramInfoLog(p, sizeof log, &n, log);
        log[n < 2047 ? n : 2047] = 0;
        port_printf("[shader] %s (link): %s\n", file, log);
        return 0;
    }
    return p;
}
/* Loads and builds a pass's shader file, trying the GLSL versions it may need. */
static GLuint sh_program(const char *file) {
    char *src = sh_read(file, 0);
    if (!src) { port_printf("[shader] cannot read %s\n", file); return 0; }
    int ver = 0;
    char *v = strstr(src, "#version");
    if (v) {                       /* the version line goes into the header, before the defines */
        ver = atoi(v + 8);
        while (*v && *v != '\n') *v++ = ' ';
    }
    sh_scan_params(src);
    sh_no_interlace(src);
    if (gl_es) sh_es_highp(&src);
    char hv[160], hf[160];
    const char *vl = gl_es ? (ver >= 130 ? "#version 300 es\n" : "#version 100\n") : "";
    char vb[32] = "";
    if (!gl_es && ver) snprintf(vb, sizeof vb, "#version %d\n", ver);
    snprintf(hv, sizeof hv, "%s%s#define VERTEX\n#define PARAMETER_UNIFORM\n", gl_es ? vl : vb, "");
    snprintf(hf, sizeof hf, "%s%s#define FRAGMENT\n#define PARAMETER_UNIFORM\n", gl_es ? vl : vb,
                 gl_es ? "precision highp float;\n" : "");
    char *es = gl_es ? sh_es_globals(src) : src;   /* (see sh_es_globals; es != src: changed) */
    GLuint vs = sh_compile(GL_VERTEX_SHADER, hv, es, file, es != src);
    GLuint fs = vs ? sh_compile(GL_FRAGMENT_SHADER, hf, es, file, es != src) : 0;
    if (es != src && (!vs || !fs)) {   /* the change itself broke it: the pass as written */
        vs = sh_compile(GL_VERTEX_SHADER, hv, src, file, 0);
        fs = vs ? sh_compile(GL_FRAGMENT_SHADER, hf, src, file, 0) : 0;
    }
    if (es != src) free(es);
    free(src);
    if (!vs || !fs) return 0;
    return sh_link(vs, fs, file);
}
/* Looks up the uniforms that describe one input texture. */
static void sh_tex_uniforms(GLuint p, ShTexU *u, const char *prefix, ShPass *ps) {
    char b[96];
    snprintf(b, sizeof b, "%sTexture", prefix);
    u->tex = p_glGetUniformLocation(p, b);
    snprintf(b, sizeof b, "%sInputSize", prefix);
    u->isize = p_glGetUniformLocation(p, b);
    snprintf(b, sizeof b, "%sTextureSize", prefix);
    u->tsize = p_glGetUniformLocation(p, b);
    snprintf(b, sizeof b, "%sTexCoord", prefix);
    GLint a = p_glGetAttribLocation(p, b);
    if (a >= 0 && ps->n_tc < 64) ps->tc_loc[ps->n_tc++] = a;
}
/* Creates an empty texture with its filter and edge mode. */
static GLuint sh_new_tex(int linear, GLenum wrap) {
    GLuint t = 0;
    p_glGenTextures(1, &t);
    p_glBindTexture(GL_TEXTURE_2D, t);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    return t;
}
/* GL edge mode for a preset's name. */
static GLenum sh_wrap(const char *v) {
    if (!v) return gl_es ? GL_CLAMP_TO_EDGE : GL_CLAMP_TO_BORDER;
    if (!strcmp(v, "repeat")) return GL_REPEAT;
    if (!strcmp(v, "mirrored_repeat")) return GL_MIRRORED_REPEAT;
    if (!strcmp(v, "clamp_to_edge") || gl_es) return GL_CLAMP_TO_EDGE;
    return GL_CLAMP_TO_BORDER;
}
/* the presets meant for a high internal resolution (no scan lines, only a mask: Hari's "05 - Upscaled Internal
   Resolution") get the picture as it was drawn, not the native frame; "port_full_input = true" in any preset too */
static int sh_full_input(void) {
    return sh_bool(sh_get("port_full_input"), strstr(port_shader_path, "Upscaled Internal Resolution") != 0);
}
static GLuint sh_tex_of(int k, int *w, int *h);
unsigned char *port_png_rgba(const char *path, int *w, int *h);   /* texpack.c */
#include <stddef.h>
#include "gpu_gl_slang.inc"

/* Loads the chosen shader preset with its passes, textures and parameters. */
static int sh_load(void) {
    const char *path = port_shader_path;
    size_t pl = strlen(path);
    sh_kv = (ShKV *)calloc(SH_MAXKV, sizeof *sh_kv);
    shp = (ShPass *)calloc(SH_MAXP, sizeof *shp);
    if (!sh_kv || !shp) return -1;
    if (pl > 5 && (!strcmp(path + pl - 5, ".glsl") || !strcmp(path + pl - 5, ".GLSL") || sl_ends(path, ".slang"))) {   /* one shader: one pass onto the window */
        sh_set("shaders", "1", "", 0);
        sh_set("shader0", path, "", 0);
    } else if (sh_parse(path, 0) < 0) return -1;
    sh_n = sh_get("shaders") ? atoi(sh_get("shaders")) : 0;
    if (sh_n <= 0 || sh_n > SH_MAXP) { port_printf("[shader] %s: %d passes\n", path, sh_n); return -1; }
    for (int i = 0; i < sh_n; i++) {          /* the programs (each adds its #pragma parameters, defaults) */
        ShPass *ps = &shp[i];
        const char *f = sh_getn("shader", i), *v;
        if (!f) { port_printf("[shader] no shader%d\n", i); return -1; }
        sh_cpy(ps->file, f, sizeof ps->file);
        if (!(ps->prog = sl_ends(ps->file, ".slang") ? sl_program(ps->file, ps) : sh_program(ps->file))) return -1;
        v = sh_getn("filter_linear", i);
        ps->filter = v ? sh_bool(v, 0) : -1;
        ps->wrap = sh_wrap(sh_getn("wrap_mode", i));
        ps->st_x = ps->st_y = -1;
        ps->sx = ps->sy = 1;
        const char *st = sh_getn("scale_type", i), *stx = sh_getn("scale_type_x", i), *sty = sh_getn("scale_type_y", i);
        #define ST(s) (!(s) ? -1 : !strcmp(s, "viewport") ? 1 : !strcmp(s, "absolute") ? 2 : 0)
        ps->st_x = stx ? ST(stx) : ST(st);
        ps->st_y = sty ? ST(sty) : ST(st);
        #undef ST
        if ((v = sh_getn("scale", i))) ps->sx = ps->sy = (float)atof(v);
        if ((v = sh_getn("scale_x", i))) ps->sx = (float)atof(v);
        if ((v = sh_getn("scale_y", i))) ps->sy = (float)atof(v);
        if (ps->st_x < 0 && ps->st_y >= 0) ps->st_x = 0;   /* (one axis given: the other is the source) */
        if (ps->st_y < 0 && ps->st_x >= 0) ps->st_y = 0;
        ps->fl = sh_bool(sh_getn("float_framebuffer", i), 0);
        ps->srgb = sh_bool(sh_getn("srgb_framebuffer", i), 0);
        ps->mip = sh_bool(sh_getn("mipmap_input", i), 0);
        ps->fcmod = (v = sh_getn("frame_count_mod", i)) ? atoi(v) : 0;
        if ((v = sh_getn("alias", i))) sh_cpy(ps->name, v, sizeof ps->name);
    }
    /* the parameters: the shaders' defaults, then the preset's values, then --shader-param */
    for (int i = 0; i < n_sh_par; i++) {
        const char *v = sh_get(sh_par[i].name);
        if (v) sh_par[i].v = (float)atof(v);
    }
    for (int i = 0; i < port_n_shader_params; i++) {
        char k[96];
        sh_cpy(k, port_shader_params[i], sizeof k);
        char *eq = strchr(k, '=');
        if (!eq) continue;
        *eq = 0;
        int j = sh_param_index(k);
        if (j < 0) port_printf("[shader] --shader-param %s: no such parameter\n", k);
        else sh_par[j].v = (float)atof(eq + 1);
    }
    /* the LUTs */
    const char *luts = sh_get("textures");
    if (luts) {
        char list[512];
        sh_cpy(list, luts, sizeof list);
        for (char *t = list, *nx; t && *t && n_sh_lut < SH_MAXL; t = nx) {
            nx = strchr(t, ';');
            if (nx) *nx++ = 0;
            const char *p = sh_get(t);
            int w = 0, h = 0;
            unsigned char *px = p ? port_png_rgba(p, &w, &h) : 0;
            if (!px) { port_printf("[shader] LUT %s: cannot read %s\n", t, p ? p : "(no path)"); return -1; }
            char k[600];
            snprintf(k, sizeof k, "%s_linear", t);
            int lin = sh_bool(sh_get(k), 0);
            snprintf(k, sizeof k, "%s_wrap_mode", t);
            GLenum wr = sh_wrap(sh_get(k));
            snprintf(k, sizeof k, "%s_mipmap", t);
            int mip = sh_bool(sh_get(k), 0);
            GLuint tx = sh_new_tex(lin, wr);
            p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);   /* (row 0 = top) */
            p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            if (mip) {
                p_glGenerateMipmap(GL_TEXTURE_2D);
                p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            }
            free(px);
            sh_cpy(sh_lut[n_sh_lut].name, t, sizeof sh_lut[0].name);
            sh_lut[n_sh_lut].tex = tx;
            sh_lut[n_sh_lut].w = w;
            sh_lut[n_sh_lut].h = h;
            sh_lut[n_sh_lut].linear = lin;
            sh_lut[n_sh_lut].mip = mip;
            sh_lut[n_sh_lut++].wrap = wr;
        }
    }
    /* the uniform and attribute locations */
    for (int i = 0; i < sh_n; i++) {
        ShPass *ps = &shp[i];
        GLuint p = ps->prog;
        char b[96];
        if (ps->slang) { sl_locations(i); continue; }
        ps->mvp = p_glGetUniformLocation(p, "MVPMatrix");
        ps->dir = p_glGetUniformLocation(p, "FrameDirection");
        ps->count = p_glGetUniformLocation(p, "FrameCount");
        ps->out = p_glGetUniformLocation(p, "OutputSize");
        ps->tsize = p_glGetUniformLocation(p, "TextureSize");
        ps->isize = p_glGetUniformLocation(p, "InputSize");
        ps->texu = p_glGetUniformLocation(p, "Texture");
        ps->vtx_loc = p_glGetAttribLocation(p, "VertexCoord");
        ps->col_loc = p_glGetAttribLocation(p, "COLOR");
        GLint a = p_glGetAttribLocation(p, "TexCoord");
        if (a >= 0) ps->tc_loc[ps->n_tc++] = a;
        a = p_glGetAttribLocation(p, "LUTTexCoord");
        if (a >= 0) ps->tc_loc[ps->n_tc++] = a;
        sh_tex_uniforms(p, &ps->orig, "Orig", ps);
        for (int k = 1; k <= i; k++) {             /* PassK = the output of pass K-1 */
            snprintf(b, sizeof b, "Pass%d", k);
            sh_tex_uniforms(p, &ps->pass[k], b, ps);
        }
        for (int k = 1; k <= i + 1; k++) {         /* PassPrevK = K passes back (PassPrev1 = this pass's input) */
            snprintf(b, sizeof b, "PassPrev%d", k);
            sh_tex_uniforms(p, &ps->pprev[k], b, ps);
        }
        for (int k = 0; k < 7; k++) {              /* Prev, Prev1..Prev6: the frames before */
            if (k) snprintf(b, sizeof b, "Prev%d", k); else sh_cpy(b, "Prev", sizeof b);
            sh_tex_uniforms(p, &ps->prev[k], b, ps);
            if (ps->prev[k].tex >= 0 && k + 2 > sh_hist_n) sh_hist_n = k + 2;
        }
        for (int k = 0; k < i; k++)                /* an earlier pass by its alias */
            if (shp[k].name[0]) sh_tex_uniforms(p, &ps->alias[k], shp[k].name, ps);
            else ps->alias[k].tex = ps->alias[k].isize = ps->alias[k].tsize = -1;
        for (int k = 0; k < n_sh_lut; k++) ps->lut[k] = p_glGetUniformLocation(p, sh_lut[k].name);
        for (int k = 0; k < n_sh_par; k++) ps->par[k] = p_glGetUniformLocation(p, sh_par[k].name);
    }
    if (sh_hist_n < 1) sh_hist_n = 1;
    sh_use_prev = sh_hist_n > 1;
    p_glGenBuffers(1, &sh_vbo);
    port_printf("[shader] %s: %d pass%s, %d parameter%s, %d LUT%s%s\n", path, sh_n, sh_n == 1 ? "" : "es", n_sh_par,
                n_sh_par == 1 ? "" : "s", n_sh_lut, n_sh_lut == 1 ? "" : "s", sh_use_prev ? ", frame history" : "");
    for (int i = 0; i < n_sh_par; i++) port_printf("[shader]   %s = %g\n", sh_par[i].name, sh_par[i].v);
    return 0;
}

/* (re)make a render target: texture + framebuffer, w x h, ifmt (falls back to RGBA8) */
static int sh_target(GLuint *tex, GLuint *fbo, int *ow, int *oh, int *oifmt, int w, int h, int ifmt) {
    if (*tex && *ow == w && *oh == h && *oifmt == ifmt) return 1;
    if (!*tex) {
        *tex = sh_new_tex(0, GL_CLAMP_TO_EDGE);
        p_glGenFramebuffers(1, fbo);
    }
    p_glBindTexture(GL_TEXTURE_2D, *tex);
    for (int tries = 0; tries < 2; tries++) {
        while (p_glGetError() != GL_NO_ERROR) {}
        if (ifmt == GL_RGBA16F) p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
        else p_glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        p_glBindFramebuffer(GL_FRAMEBUFFER, *fbo);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
        if (p_glGetError() == GL_NO_ERROR && p_glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) break;
        if (ifmt == GL_RGBA8) { p_glBindFramebuffer(GL_FRAMEBUFFER, 0); return 0; }
        port_printf("[shader] no %s target %dx%d: RGBA8\n", ifmt == GL_RGBA16F ? "float" : "sRGB", w, h);
        ifmt = GL_RGBA8;
    }
    *ow = w;
    *oh = h;
    *oifmt = ifmt;
    return 1;
}
/* the texture of picture k: 0 = Orig (this frame's native copy), k >= 1 = the output of pass k-1 */
static GLuint sh_tex_of(int k, int *w, int *h) {
    if (!k) {
        *w = sh_hist_w[sh_hist_cur];
        *h = sh_hist_h[sh_hist_cur];
        return sh_hist[sh_hist_cur];
    }
    *w = shp[k - 1].w;
    *h = shp[k - 1].h;
    return shp[k - 1].tex;
}
static int sh_unit;
/* Binds an input texture and sets its uniforms. */
static void sh_bind(const ShTexU *u, GLuint tex, int w, int h, int linear) {
    if (u->tex < 0 && u->isize < 0 && u->tsize < 0) return;
    if (u->tex >= 0 && sh_unit < 15) {
        p_glActiveTexture(GL_TEXTURE0 + sh_unit);
        p_glBindTexture(GL_TEXTURE_2D, tex);
        if (linear >= 0) {
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        }
        p_glUniform1i(u->tex, sh_unit++);
    }
    if (u->isize >= 0) p_glUniform2f(u->isize, (float)w, (float)h);
    if (u->tsize >= 0) p_glUniform2f(u->tsize, (float)w, (float)h);
}

/* the whole chain from the source rectangle to the window's picture rectangle (fw x fh, centred); 0 = not drawn */
static int sh_present(GLuint tex, float u0, float v0, float u1, float v1, int dh, int W, int H, int tw, int th,
                      int lines, int fw, int fh) {
    if (sh_state == 0) {
        sh_state = sh_load() == 0 ? 1 : -1;
        if (sh_state < 0) port_printf("[shader] %s: off (see above)\n", port_shader_path);
    }
    if (sh_state < 0) return 0;
    int sw = (int)((u1 - u0) * tw + 0.5f), sh = (int)((v1 - v0) * th + 0.5f);
    int t = lines > 0 ? lines : dh > 300 ? 240 : dh;
    int k = t > 0 ? (sh + t / 2) / t : 1;
    if (k < 1 || sh_full_input()) k = 1;
    int nw = sw / k, nh = sh / k;
    if (nw < 1 || nh < 1 || fw < 1 || fh < 1) return 0;
    /* 1. the native frame: the source box-filtered (linear between the texels of each k x k block), top row first */
    if (sh_use_prev) sh_hist_cur = (sh_hist_cur + 1) % sh_hist_n;
    {
        static int hifmt[SH_HIST];
        if (!sh_target(&sh_hist[sh_hist_cur], &sh_hist_fbo[sh_hist_cur], &sh_hist_w[sh_hist_cur],
                       &sh_hist_h[sh_hist_cur], &hifmt[sh_hist_cur], nw, nh, GL_RGBA8)) {
            sh_state = -1;
            return 0;
        }
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_hist_fbo[sh_hist_cur]);
    p_glViewport(0, 0, nw, nh);
    p_glBindTexture(GL_TEXTURE_2D, tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, k > 1 ? GL_LINEAR : GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, k > 1 ? GL_LINEAR : GL_NEAREST);
    p_glUseProgram(bprog);
    quad_draw(-1, 1, 1, -1, u0, v0, u1, v1);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    /* 2. the passes */
    static const float quad[16] = { 0, 0, 0, 0,  1, 0, 1, 0,  0, 1, 0, 1,  1, 1, 1, 1 };
    p_glBindBuffer(GL_ARRAY_BUFFER, sh_vbo);
    p_glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STREAM_DRAW);
    for (int a = 0; a < 5; a++) p_glDisableVertexAttribArray(a);
    int vx = (W - fw) / 2, vy = (H - fh) / 2;
    sh_frame++;
    int last_to_window = 0;
    sl_swap_feedback();
    for (int i = 0; i < sh_n; i++) {
        ShPass *ps = &shp[i];
        int iw, ih;
        GLuint in = sh_tex_of(i, &iw, &ih);
        int last = i == sh_n - 1, ow, oh;
        int stx = ps->st_x, sty = ps->st_y;
        if (last && !ps->fb && (stx < 0 || (ps->slang && stx == 1 && sty == 1 && ps->sx == 1 && ps->sy == 1))) {
            /* the last pass, unscaled (slang: or the window's own size): straight onto the window */
            last_to_window = 1;
            ow = fw;
            oh = fh;
        } else {
            if (stx < 0) stx = sty = 0;
            ow = stx == 1 ? (int)(fw * ps->sx + 0.5f) : stx == 2 ? (int)ps->sx : (int)(iw * ps->sx + 0.5f);
            oh = sty == 1 ? (int)(fh * ps->sy + 0.5f) : sty == 2 ? (int)ps->sy : (int)(ih * ps->sy + 0.5f);
            if (ow < 1) ow = 1;
            if (oh < 1) oh = 1;
            if (ow > 8192) ow = 8192;
            if (oh > 8192) oh = 8192;
            int ifmt = ps->fl ? GL_RGBA16F : ps->srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
            if (!sh_target(&ps->tex, &ps->fbo, &ps->w, &ps->h, &ps->ifmt, ow, oh, ifmt)) {
                port_printf("[shader] pass %d: no target %dx%d: off\n", i, ow, oh);
                sh_state = -1;
                break;
            }
        }
        if (last_to_window) {
            p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
            p_glViewport(vx, vy, fw, fh);
        } else {
            p_glBindFramebuffer(GL_FRAMEBUFFER, ps->fbo);
            p_glViewport(0, 0, ow, oh);
        }
        if (!gl_es) {
            if (!last_to_window && ps->ifmt == GL_SRGB8_ALPHA8) p_glEnable(GL_FRAMEBUFFER_SRGB);
            else p_glDisable(GL_FRAMEBUFFER_SRGB);
        }
        p_glUseProgram(ps->prog);
        /* (row 0 of every texture is the top: the window, row 0 at the bottom, gets the picture flipped) */
        float fl = last_to_window ? -1.0f : 1.0f;
        float mvp[16] = { 2, 0, 0, 0,  0, 2 * fl, 0, 0,  0, 0, -1, 0,  -1, -fl, 0, 1 };
        if (ps->mvp >= 0) p_glUniformMatrix4fv(ps->mvp, 1, GL_FALSE, mvp);
        if (ps->dir >= 0) p_glUniform1i(ps->dir, 1);
        if (ps->count >= 0) p_glUniform1i(ps->count, (GLint)(ps->fcmod > 0 ? sh_frame % (unsigned)ps->fcmod : sh_frame));
        if (ps->out >= 0) p_glUniform2f(ps->out, (float)ow, (float)oh);
        if (ps->isize >= 0) p_glUniform2f(ps->isize, (float)iw, (float)ih);
        if (ps->tsize >= 0) p_glUniform2f(ps->tsize, (float)iw, (float)ih);
        for (int k2 = 0; k2 < n_sh_par; k2++) if (ps->par[k2] >= 0) p_glUniform1f(ps->par[k2], sh_par[k2].v);
        /* the textures: the input on unit 0 (its filter, wrap and mipmaps as this pass asks), then the others */
        p_glActiveTexture(GL_TEXTURE0);
        p_glBindTexture(GL_TEXTURE_2D, in);
        {
            int lin = ps->filter > 0;
            if (ps->mip) p_glGenerateMipmap(GL_TEXTURE_2D);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, ps->mip ? GL_LINEAR_MIPMAP_LINEAR : lin ? GL_LINEAR : GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, ps->wrap);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, ps->wrap);
        }
        if (ps->texu >= 0) p_glUniform1i(ps->texu, 0);
        if (ps->slang) sl_uniforms(ps, i, mvp, ow, oh, fw, fh);
        sh_unit = 1;
        {
            int w0, h0;
            GLuint o = sh_tex_of(0, &w0, &h0);
            sh_bind(&ps->orig, o, w0, h0, -1);
        }
        for (int k2 = 1; k2 <= i; k2++) {
            int w2, h2;
            GLuint tx = sh_tex_of(k2, &w2, &h2);
            sh_bind(&ps->pass[k2], tx, w2, h2, -1);
        }
        for (int k2 = 1; k2 <= i + 1; k2++) {
            int w2, h2;
            GLuint tx = sh_tex_of(i + 1 - k2, &w2, &h2);
            sh_bind(&ps->pprev[k2], tx, w2, h2, -1);
        }
        for (int k2 = 0; k2 < 7 && sh_use_prev; k2++) {
            int h_i = ((sh_hist_cur - 1 - k2) % sh_hist_n + sh_hist_n) % sh_hist_n;
            if (k2 + 1 >= sh_hist_n || !sh_hist[h_i]) h_i = sh_hist_cur;   /* (not yet that many frames: this one) */
            sh_bind(&ps->prev[k2], sh_hist[h_i], sh_hist_w[h_i] ? sh_hist_w[h_i] : nw, sh_hist_h[h_i] ? sh_hist_h[h_i] : nh, -1);
        }
        for (int k2 = 0; k2 < i; k2++) {
            int w2, h2;
            GLuint tx = sh_tex_of(k2 + 1, &w2, &h2);
            sh_bind(&ps->alias[k2], tx, w2, h2, -1);
        }
        for (int k2 = 0; k2 < n_sh_lut; k2++) {
            if (ps->lut[k2] < 0 || sh_unit >= 15) continue;
            p_glActiveTexture(GL_TEXTURE0 + sh_unit);
            p_glBindTexture(GL_TEXTURE_2D, sh_lut[k2].tex);
            p_glUniform1i(ps->lut[k2], sh_unit++);
        }
        p_glActiveTexture(GL_TEXTURE0);
        /* the quad */
        p_glBindBuffer(GL_ARRAY_BUFFER, sh_vbo);
        if (ps->vtx_loc >= 0) {
            p_glEnableVertexAttribArray((GLuint)ps->vtx_loc);
            p_glVertexAttribPointer((GLuint)ps->vtx_loc, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
        }
        for (int k2 = 0; k2 < ps->n_tc; k2++) {
            p_glEnableVertexAttribArray((GLuint)ps->tc_loc[k2]);
            p_glVertexAttribPointer((GLuint)ps->tc_loc[k2], 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
        }
        if (ps->col_loc >= 0) p_glVertexAttrib4f((GLuint)ps->col_loc, 1, 1, 1, 1);
        p_glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        if (ps->vtx_loc >= 0) p_glDisableVertexAttribArray((GLuint)ps->vtx_loc);
        for (int k2 = 0; k2 < ps->n_tc; k2++) p_glDisableVertexAttribArray((GLuint)ps->tc_loc[k2]);
    }
    if (!gl_es) p_glDisable(GL_FRAMEBUFFER_SRGB);
    /* 3. a last pass with its own scale: its output stretched onto the window (filter_linearN, N = the passes) */
    if (sh_state > 0 && !last_to_window) {
        ShPass *ps = &shp[sh_n - 1];
        const char *f = sh_getn("filter_linear", sh_n);
        int lin = f ? sh_bool(f, 1) : 1;
        p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
        p_glViewport(0, 0, W, H);
        p_glBindTexture(GL_TEXTURE_2D, ps->tex);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
        p_glUseProgram(bprog);
        for (int a = 0; a < 5; a++) p_glEnableVertexAttribArray(a);
        quad_draw(-(float)fw / W, -(float)fh / H, (float)fw / W, (float)fh / H, 0, 0, 1, 1);
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glViewport(0, 0, W, H);
    for (int a = 0; a < 5; a++) p_glEnableVertexAttribArray(a);
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    return sh_state > 0;
}

/* --shader-preview SRC.png:OUT.png:WxH (the launchers' previews): SRC, a native frame (--dump-frames), through the
   --shader preset into a W x H picture, written as OUT; then the port exits (0 = written).  Runs at the end of
   gl_start, before the game: needs only the GL context. */
extern const char *port_shader_preview;
/* Draws a test picture through the shader and writes it to a file, for the launcher's preview. */
static void sh_preview_run(void) {
    extern int port_gpu_write_png(const char *, const u8 *, int, int);
    char src[512], out[512];
    int W = 640, H = 480, rc = 1;
    const char *a = port_shader_preview, *c1 = strchr(a, ':');
    while (c1 && c1 - a == 1) c1 = strchr(c1 + 1, ':');           /* (a Windows drive letter: C:\...) */
    const char *c2 = c1 ? strchr(c1 + 1, ':') : 0;
    while (c2 && c2 - c1 == 2) c2 = strchr(c2 + 1, ':');
    if (!c1) { port_printf("[shader] --shader-preview SRC.png:OUT.png[:WxH]\n"); exit(2); }
    snprintf(src, sizeof src, "%.*s", (int)(c1 - a), a);
    if (c2) {
        snprintf(out, sizeof out, "%.*s", (int)(c2 - c1 - 1), c1 + 1);
        sscanf(c2 + 1, "%dx%d", &W, &H);
    } else snprintf(out, sizeof out, "%s", c1 + 1);
    if (W < 16 || H < 16 || W > 4096 || H > 4096) W = 640, H = 480;
    int w = 0, h = 0;
    unsigned char *px = port_png_rgba(src, &w, &h);
    if (!px) { port_printf("[shader] preview: cannot read %s\n", src); exit(1); }
    GLuint t = sh_new_tex(0, GL_CLAMP_TO_EDGE), wt = 0;
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);   /* (row 0 = top, as VRAM) */
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    free(px);
    int ow = 0, oh = 0, of = 0;
    if (!sh_target(&wt, &sh_win_fbo, &ow, &oh, &of, W, H, GL_RGBA8)) { port_printf("[shader] preview: no target\n"); exit(1); }
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
    p_glViewport(0, 0, W, H);
    p_glClearColor(0, 0, 0, 1);
    p_glClear(GL_COLOR_BUFFER_BIT);
    if (port_shader_path && sh_present(t, 0, 0, 1, 1, h, W, H, w, h, h, W, H)) rc = 0;
    else {   /* no preset (or it failed): the frame as it is, stretched */
        p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
        p_glViewport(0, 0, W, H);
        p_glBindTexture(GL_TEXTURE_2D, t);
        p_glUseProgram(bprog);
        quad_draw(-1, -1, 1, 1, 0, 0, 1, 1);
        rc = port_shader_path ? 1 : 0;
    }
    u8 *rb = (u8 *)malloc((size_t)W * H * 7);
    if (!rb) exit(1);
    u8 *flip = rb + (size_t)W * H * 4;
    p_glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, rb);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) memcpy(flip + ((size_t)y * W + x) * 3, rb + ((size_t)(H - 1 - y) * W + x) * 4, 3);
    if (port_gpu_write_png(out, flip, W, H) != 0 && rc == 0) rc = 1;
    port_printf("[shader] preview %s -> %s %dx%d: %s\n", src, out, W, H, rc ? "failed" : "written");
    exit(rc);
}
