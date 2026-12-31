/* OpenGL backend of the PS1 GPU (gpu_backend.h; docs/PORT.md "M3: the OpenGL renderer").
 *
 * VRAM is one 1024x512 RGBA8 texture, also the colour attachment of a framebuffer object, so every primitive the
 * decoder of gpu.c hands over is drawn by the GPU of the host into VRAM itself: the 5-bit channels of a PS1 word
 * are the texture's 8-bit channels (k -> k*255/31), the mask bit is its alpha.  A fragment shader samples the
 * 4/8-bit texture pages and their CLUTs, or the 15-bit pages, from that same texture with PS1 semantics (texture
 * window, 0x0000 = transparent, modulation, 15-bit quantisation); the four semi-transparency modes are the GL blend
 * modes, textured semi-transparent primitives go in two passes (opaque texels, then the texels with bit 15 set).
 * Consecutive primitives with the same state (blend mode, texture window, drawing area, mask bits, textured or
 * not) share one draw call; the texture page and CLUT are vertex attributes, so they do not break a batch.
 *
 * The CPU mirror vram[] of gpu.c stays in step through two hooks: a rectangle the host writes (LoadImage, CLUTs,
 * the texture patches) is uploaded with glTexSubImage2D right away, a rectangle the host reads (StoreImage, the
 * frame readout for the PNG dumps, --dump-vram) is read back with glReadPixels first.  MoveImage and the GP0 copy
 * are glCopyTexSubImage2D, fills are scissored clears.  The window shows the display area with a textured quad,
 * integer-scaled, vsync through SDL_GL_SetSwapInterval.  Only GL 2.1-level features are used (shaders, FBO, VBO,
 * separate blend functions); the functions are loaded with SDL_GL_GetProcAddress (no GLEW, no link-time GL
 * dependency on Linux; opengl32 on Windows).  The differences from the software rasteriser are listed in
 * docs/PORT.md ("what is approximated"). */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#endif
#ifdef __wasm__
#include "../wasm/gl_wasm.h"      /* port2/wasm (64-bit hosts): every GL call is an import the native host serves */
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#endif
#include "port_runtime.h"
#include "gpu_backend.h"
/* GLSL for "return port_prompt_clut[i]" over entries lo..hi-1, as nested ifs */
static int pclut_tree(char *o, int cap, int lo, int hi) {
    if (hi - lo == 1) return snprintf(o, cap, "return %d.0;\n", port_prompt_clut[lo]);
    int mid = (lo + hi) / 2,
        n = snprintf(o, cap, "if (i < %d.5) {\n", mid - 1);
    n += pclut_tree(o + n, cap - n, lo, mid);
    n += snprintf(o + n, cap - n, "} else {\n");
    n += pclut_tree(o + n, cap - n, mid, hi);
    return n + snprintf(o + n, cap - n, "}\n");
}

typedef gpu_u8 u8;
typedef gpu_u16 u16;
typedef gpu_u32 u32;

/* ------------------------------------------------------------------ GL entry points */
/* (all through SDL_GL_GetProcAddress) */
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_CONSTANT_COLOR
#define GL_CONSTANT_COLOR 0x8001
#endif
#ifndef GL_FUNC_ADD
#define GL_FUNC_ADD 0x8006
#define GL_FUNC_REVERSE_SUBTRACT 0x800B
#endif
#ifndef GL_UNSIGNED_SHORT_1_5_5_5_REV
#define GL_UNSIGNED_SHORT_1_5_5_5_REV 0x8366
#endif
#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#endif

#define GL_FUNCS(X) \
    X(GLenum, glGetError, (void)) \
    X(const GLubyte *, glGetString, (GLenum)) \
    X(void, glGetIntegerv, (GLenum, GLint *)) \
    X(void, glEnable, (GLenum)) \
    X(void, glDisable, (GLenum)) \
    X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glClear, (GLbitfield)) \
    X(void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) \
    X(void, glBlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) \
    X(void, glBlendEquationSeparate, (GLenum, GLenum)) \
    X(void, glBlendColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glGenTextures, (GLsizei, GLuint *)) \
    X(void, glBindTexture, (GLenum, GLuint)) \
    X(void, glTexParameteri, (GLenum, GLenum, GLint)) \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
    X(void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) \
    X(void, glCopyTexSubImage2D, (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei)) \
    X(void, glPixelStorei, (GLenum, GLint)) \
    X(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei)) \
    X(void, glFlush, (void)) \
    X(void, glLineWidth, (GLfloat)) \
    X(void, glGenFramebuffers, (GLsizei, GLuint *)) \
    X(void, glBindFramebuffer, (GLenum, GLuint)) \
    X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum)) \
    X(void, glGenBuffers, (GLsizei, GLuint *)) \
    X(void, glBindBuffer, (GLenum, GLuint)) \
    X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
    X(GLuint, glCreateShader, (GLenum)) \
    X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
    X(void, glCompileShader, (GLuint)) \
    X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) \
    X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
    X(GLuint, glCreateProgram, (void)) \
    X(void, glAttachShader, (GLuint, GLuint)) \
    X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
    X(void, glLinkProgram, (GLuint)) \
    X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) \
    X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
    X(void, glUseProgram, (GLuint)) \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) \
    X(void, glUniform1i, (GLint, GLint)) \
    X(void, glUniform1f, (GLint, GLfloat)) \
    X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glUniform2f, (GLint, GLfloat, GLfloat)) \
    X(void, glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) \
    X(GLint, glGetAttribLocation, (GLuint, const GLchar *)) \
    X(void, glVertexAttrib4f, (GLuint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glGenerateMipmap, (GLenum)) \
    X(void, glEnableVertexAttribArray, (GLuint)) \
    X(void, glDisableVertexAttribArray, (GLuint)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
    X(void, glActiveTexture, (GLenum))

#ifdef __wasm__
/* the imports of gl_wasm.h, called directly (a constant pointer folds to a direct call); the host says what exists */
#define GLF_DECL(ret, name, args) static ret (*const p_##name) args = name;
#else
#define GLF_DECL(ret, name, args) static ret (APIENTRY *p_##name) args;
#endif
GL_FUNCS(GLF_DECL)
static void (APIENTRY *p_glTextureBarrier)(void);     /* optional: ARB/NV_texture_barrier */
/* optional (GL 3.2 / ARB_sync / GLES 3): fences, so --fps knows when the GPU has finished an interpolated frame */
static void *(APIENTRY *p_glFenceSync)(GLenum, GLbitfield);
static GLenum (APIENTRY *p_glClientWaitSync)(void *, GLbitfield, unsigned long long);
static void (APIENTRY *p_glDeleteSync)(void *);
#define GLF_LOAD(ret, name, args) \
    p_##name = (ret (APIENTRY *) args)SDL_GL_GetProcAddress(#name); \
    if (!p_##name) p_##name = (ret (APIENTRY *) args)SDL_GL_GetProcAddress(#name "EXT"); \
    if (!p_##name) p_##name = (ret (APIENTRY *) args)SDL_GL_GetProcAddress(#name "ARB"); \
    if (!p_##name) { port_printf("[gpu] OpenGL: no %s\n", #name); return -1; }
#ifdef __wasm__
#undef GLF_LOAD
#define GLF_LOAD(ret, name, args) if (!port_gl_has(#name)) { port_printf("[gpu] OpenGL: no %s\n", #name); return -1; }
#define SDL_GL_GetProcAddress(name) (port_gl_has(name) ? port_gl_import(name) : (void *)0)
/* Returns a GL function by name for the shared code, or 0. */
static void *port_gl_import(const char *name) {
    if (!strcmp(name, "glTextureBarrier") || !strcmp(name, "glTextureBarrierNV")) return (void *)glTextureBarrier;
    if (!strcmp(name, "glFenceSync")) return (void *)glFenceSync;
    if (!strcmp(name, "glClientWaitSync")) return (void *)glClientWaitSync;
    if (!strcmp(name, "glDeleteSync")) return (void *)glDeleteSync;
    return 0;
}
#endif
/* Looks up the GL functions the renderer uses. */
static int gl_load(void) {
    GL_FUNCS(GLF_LOAD)
    p_glTextureBarrier = (void (APIENTRY *)(void))SDL_GL_GetProcAddress("glTextureBarrier");
    if (!p_glTextureBarrier) p_glTextureBarrier = (void (APIENTRY *)(void))SDL_GL_GetProcAddress("glTextureBarrierNV");
    {   /* (a GLX lookup returns an address for any name: the version or the extension decides) */
        const char *ver_str = (const char *)p_glGetString(GL_VERSION);
        int es = ver_str && !strncmp(ver_str, "OpenGL ES ", 10),
            major = ver_str ? SDL_atoi(ver_str + (es ? 10 : 0)) : 0,
            minor = 0;
        const char *dot = ver_str ? strchr(ver_str + (es ? 10 : 0), '.') : 0;
        if (dot) minor = SDL_atoi(dot + 1);
        if (es ? major >= 3 : major > 3 || (major == 3 && minor >= 2) || SDL_GL_ExtensionSupported("GL_ARB_sync")) {
            p_glFenceSync = (void *(APIENTRY *)(GLenum, GLbitfield))SDL_GL_GetProcAddress("glFenceSync");
            p_glClientWaitSync =
                (GLenum(APIENTRY *)(void *, GLbitfield, unsigned long long))SDL_GL_GetProcAddress("glClientWaitSync");
            p_glDeleteSync = (void (APIENTRY *)(void *))SDL_GL_GetProcAddress("glDeleteSync");
            if (!p_glFenceSync || !p_glClientWaitSync || !p_glDeleteSync) p_glFenceSync = 0;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ shaders */
/* a_pos: VRAM pixels (continuous; polygons are shifted by half a pixel so the GL sample points are the PS1's);
   a_col: 8-bit colour;
   a_uv: texels, truncated like the PS1 does (+1/64 against float error): rounding to nearest made the sub-pixels of
   the last texel column/row past its middle (internal res > 1) sample the texel beyond the sprite (stray lines);
   a_tex: CLUT x/y, texture page x + depth * 1024, texture page y */
static const char vs_src[] =
    "uniform float u_hw;\n"
    "attribute vec2 a_pos; attribute vec4 a_col; attribute vec2 a_uv; attribute vec4 a_tex; attribute vec4 a_lim;\n"
    "varying vec4 v_col; varying vec2 v_uv; varying vec4 v_tex; varying vec4 v_lim;\n"
    "void main() {\n"
    "  gl_Position = vec4(a_pos.x / u_hw - 1.0, a_pos.y / 256.0 - 1.0, 0.0, 1.0);\n"
    "  v_col = a_col; v_uv = a_uv; v_tex = a_tex; v_lim = a_lim;\n"
    "}\n";
/* u_tex: 0 flat/gouraud, 1 textured + modulated, 2 textured raw; u_pass: 0 all texels, 1 only the opaque ones
   (bit 15 clear), 2 only the semi-transparent ones; u_tw: texture window mask x, offset x, mask y, offset y in
   texels (the offset already masked); u_setmask: the mask bit to write.  All integer arithmetic is on floats
   (exact below 2^24): a VRAM word is rebuilt from the 8-bit channels and taken apart with floor/mod. */
static const char fs_src[] =
    /* --texture-pack: the replacement, its texel box in the page */
    "uniform sampler2D u_rep; uniform int u_reps; uniform vec4 u_repr;\n"
    "uniform sampler2D u_vram; uniform int u_tex; uniform int u_pass; uniform vec4 u_tw; uniform float u_setmask; "
    "uniform float u_half; uniform int u_filt;\n"
    "varying vec4 v_col; varying vec2 v_uv; varying vec4 v_tex; varying vec4 v_lim;\n"
    "float vword(float x, float y) {\n"
    "  vec4 t = texture2D(u_vram, vec2((x + u_half) / 1024.0, (y + u_half) / 512.0));\n"
    "  return floor(t.r * 31.0 + 0.5) + floor(t.g * 31.0 + 0.5) * 32.0 + floor(t.b * 31.0 + 0.5) * 1024.0 + "
        "floor(t.a + 0.5) * 32768.0;\n"
    "}\n"
    "float mword(float x, float y) {\n"
    "  vec4 t = texture2D(u_rep, vec2((x + 0.5) / 64.0, (y + 0.5) / 256.0));\n"
    "  return floor(t.r * 31.0 + 0.5) + floor(t.g * 31.0 + 0.5) * 32.0 + floor(t.b * 31.0 + 0.5) * 1024.0 + "
        "floor(t.a + 0.5) * 32768.0;\n"
    "}\n"
    /* (u & ~mask) | off, bit by bit over the 5 window bits */
    "float twin(float u, float mask, float off) {\n"
    "  if (mask < 1.0) return u;\n"
    "  float r = mod(u, 8.0), b = 8.0;\n"
    "  for (int i = 0; i < 5; i++) { "
        "float mb = mod(floor(mask / b), 2.0), ub = mod(floor(u / b), 2.0); "
        "r += (1.0 - mb) * ub * b; b *= 2.0; }\n"
    "  return r + off;\n"
    "}\n"
    /* the 15-bit word of texel (u, v) (window applied) of the page / CLUT in tp */
    "float texw(float u, float v, vec4 tp) {\n"
    "  float depth = floor(tp.z / 1024.0), tx = tp.z - depth * 1024.0, ty = tp.w, w;\n"
    /* a 3D model: its texels and CLUTs are in a texture of their own (PortTexRep.idx 2) */
    "  if (u_reps == 3) {\n"
    "    w = mword(tx + floor(u / 4.0), v);\n"
    "    float sh = mod(u, 4.0), dv = sh < 0.5 ? 1.0 : sh < 1.5 ? 16.0 : sh < 2.5 ? 256.0 : 4096.0;\n"
    "    w = mword(tp.x + mod(floor(w / dv), 16.0), tp.y);\n"
    "  } else if (depth < 0.5) {\n"
    "    w = vword(mod(tx + floor(u / 4.0), 1024.0), mod(ty + v, 512.0));\n"
    "    float sh = mod(u, 4.0), dv = sh < 0.5 ? 1.0 : sh < 1.5 ? 16.0 : sh < 2.5 ? 256.0 : 4096.0;\n"
    "    float idx = mod(floor(w / dv), 16.0);\n"
    "    w = tp.y > 511.5 ? pclut(tp.x + idx) : vword(mod(tp.x + idx, 1024.0), tp.y);\n"
    "  } else if (depth < 1.5) {\n"
    "    float idx;\n"
    /* an overhead map's strip: the index from the map picture's own texture (PortTexRep.idx) */
    "    if (u_reps == 2) idx = floor(texture2D(u_rep, (vec2(u, v) - u_repr.xy + 0.5) / u_repr.zw).r * 255.0 + 0.5);\n"
    "    else {\n"
    "      w = vword(mod(tx + floor(u / 2.0), 1024.0), mod(ty + v, 512.0));\n"
    "      idx = mod(floor(w / (mod(u, 2.0) < 0.5 ? 1.0 : 256.0)), 256.0);\n"
    "    }\n"
    "    w = tp.y > 511.5 ? pclut(tp.x + mod(idx, 16.0)) : vword(mod(tp.x + idx, 1024.0), tp.y);\n"
    "  } else w = vword(mod(tx + u, 1024.0), mod(ty + v, 512.0));\n"
    "  return w;\n"
    "}\n"
    "vec3 rgb5(float w) { return vec3(mod(w, 32.0), mod(floor(w / 32.0), 32.0), mod(floor(w / 1024.0), 32.0)); }\n"
    "void main() {\n"
    "  vec3 c = floor(v_col.rgb * 255.0 + 0.5);\n"
    "  float a = u_setmask; vec3 o;\n"
    "  if (u_tex == 0) o = floor(c / 8.0);\n"
    "  else {\n"
    "    vec4 tp = floor(v_tex + 0.5);\n"
    "    float u = twin(mod(floor(v_uv.x + 0.015625), 256.0), u_tw.x, u_tw.y), "
        "v = twin(mod(floor(v_uv.y + 0.015625), 256.0), u_tw.z, u_tw.w);\n"
    /* texel (u, v) of the box, the sub-texel position kept: the replacement is any multiple of it */
    "    if (u_reps == 1) {\n"
    "      vec2 rp = vec2(u, v) - u_repr.xy + fract(v_uv + 0.015625);\n"
    "      if (rp.x >= 0.0 && rp.y >= 0.0 && rp.x < u_repr.z && rp.y < u_repr.w) {\n"
    "        vec4 rc = texture2D(u_rep, rp / u_repr.zw);\n"
    "        if (rc.a < 0.25) discard;\n"
    "        float ra = rc.a < 0.75 ? 1.0 : 0.0;\n"
    "        if (u_pass == 1 && ra > 0.5) discard;\n"
    "        if (u_pass == 2 && ra < 0.5) discard;\n"
    "        o = rc.rgb * 31.0;\n"
    "        if (u_tex == 1) o = min(o * c / 128.0, 31.0);\n"
    "        gl_FragColor = vec4(o / 31.0, max(a, ra));\n"
    "        return;\n"
    "      }\n"
    "    }\n"
    "    if (u_filt > 0 && v_lim.x < 1023.5) {\n"
    /* --texture-filter: bilinear over the four nearest texels, each decoded as the PS1 does; the taps stay inside the
       primitive's own texels (v_lim: u min, v min, u max, v max), transparent ones (0x0000) carry no weight, the
       result is drawn where they cover at least half of it; bit 15 (the semi-transparency class) is the heaviest
       tap's */
    "      vec2 p = v_uv - 0.5 + 0.015625, f = fract(p), i0 = floor(p);\n"
    "      vec2 q0 = clamp(i0, v_lim.xy, v_lim.zw), q1 = clamp(i0 + 1.0, v_lim.xy, v_lim.zw);\n"
    "      float ua = twin(mod(q0.x, 256.0), u_tw.x, u_tw.y), ub = twin(mod(q1.x, 256.0), u_tw.x, u_tw.y), "
        "va = twin(mod(q0.y, 256.0), u_tw.z, u_tw.w), vb = twin(mod(q1.y, 256.0), u_tw.z, u_tw.w);\n"
    "      float w0 = texw(ua, va, tp), w1 = texw(ub, va, tp), w2 = texw(ua, vb, tp), w3 = texw(ub, vb, tp);\n"
    "      vec4 k = vec4((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);\n"
    "      vec4 op = vec4(w0 > 0.5 ? 1.0 : 0.0, w1 > 0.5 ? 1.0 : 0.0, w2 > 0.5 ? 1.0 : 0.0, w3 > 0.5 ? 1.0 : 0.0);\n"
    "      vec4 kw = k * op; float cov = kw.x + kw.y + kw.z + kw.w;\n"
    "      if (cov < 0.5) discard;\n"
    "      float wm = w0, km = kw.x;\n"
    "      if (kw.y > km) { wm = w1; km = kw.y; }\n"
    "      if (kw.z > km) { wm = w2; km = kw.z; }\n"
    "      if (kw.w > km) wm = w3;\n"
    "      float ta = floor(wm / 32768.0);\n"
    "      if (u_pass == 1 && ta > 0.5) discard;\n"
    "      if (u_pass == 2 && ta < 0.5) discard;\n"
    "      o = (kw.x * rgb5(w0) + kw.y * rgb5(w1) + kw.z * rgb5(w2) + kw.w * rgb5(w3)) / cov;\n"
    "      if (u_tex == 1) o = min(o * c / 128.0, 31.0);\n"
    "      gl_FragColor = vec4(o / 31.0, max(a, ta));\n"
    "      return;\n"
    "    }\n"
    "    float w = texw(u, v, tp);\n"
    "    if (w < 0.5) discard;\n"
    "    float ta = floor(w / 32768.0);\n"
    "    if (u_pass == 1 && ta > 0.5) discard;\n"
    "    if (u_pass == 2 && ta < 0.5) discard;\n"
    "    o = rgb5(w);\n"
    "    if (u_tex == 1) o = min(floor(o * c / 128.0), 31.0);\n"
    "    a = max(a, ta);\n"
    "  }\n"
    "  gl_FragColor = vec4(o / 31.0, a);\n"
    "}\n";
/* the window blit: the display area of VRAM onto the window */
static const char bvs_src[] =
    "attribute vec2 a_pos; attribute vec2 a_uv; varying vec2 v_uv;\n"
    "void main() { gl_Position = vec4(a_pos, 0.0, 1.0); v_uv = a_uv; }\n";
static const char bfs_src[] =
    "uniform sampler2D u_vram; varying vec2 v_uv;\n"
    "void main() { gl_FragColor = vec4(texture2D(u_vram, v_uv).rgb, 1.0); }\n";

static const char ofs_src[] =   /* the --show-fps counter: RGBA, blended */
    "uniform sampler2D u_vram; varying vec2 v_uv;\n"
    "void main() { gl_FragColor = texture2D(u_vram, v_uv); }\n";

/* ---- the graphics options' passes (docs/PORT.md "Graphics options"); none of them runs while all are off */
/* --aa fxaa: the frame at the internal resolution into the post target, edges smoothed along their direction (the
   FXAA idea: four diagonal lumas give the edge's direction, two or four taps along it are averaged, the wider average
   is kept only when it stays inside the local luma range).  u_img: the source (linear), u_rect: its rectangle (texture
   coordinates), u_px: one source texel; the taps stay inside the rectangle (the next frame buffer is beside it) */
static const char fxfs_src[] =
    "uniform sampler2D u_img; uniform vec4 u_rect; uniform vec4 u_px; uniform float u_res; varying vec2 v_uv;\n"
    "vec3 tp(vec2 q) { return texture2D(u_img, clamp(q, u_rect.xy + 0.5 * u_px.xy, u_rect.zw - 0.5 * u_px.xy)).rgb; }\n"
    "float lu(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }\n"
    "void main() {\n"
    "  vec2 q = mix(u_rect.xy, u_rect.zw, v_uv), d = u_px.xy;\n"
    "  vec3 m = tp(q);\n"
    /* a whole PS1 pixel of one colour (its N x N block at N x internal resolution) is pixel art or a texture's texel,
       not a polygon edge: left alone (FXAA rounded the corners of the sprites' pixels: Tombi's pupils became crosses) */
    "  vec2 bp = floor(q * u_px.zw / u_res) * u_res, b0 = (bp + 0.5) * u_px.xy, b1 = (bp + u_res - 0.5) * u_px.xy;\n"
    "  vec3 c00 = tp(b0), c11 = tp(b1), c01 = tp(vec2(b0.x, b1.y)), c10 = tp(vec2(b1.x, b0.y));\n"
    "  vec3 dv = abs(c00 - c11) + abs(c01 - c10) + abs(c00 - c01) + abs(c00 - m);\n"
    "  if (max(dv.r, max(dv.g, dv.b)) < 0.004) { gl_FragColor = vec4(m, 1.0); return; }\n"
    "  float nw = lu(tp(q + vec2(-d.x, -d.y))), ne = lu(tp(q + vec2(d.x, -d.y))), "
        "sw = lu(tp(q + vec2(-d.x, d.y))), se = lu(tp(q + vec2(d.x, d.y))), lm = lu(m);\n"
    "  float lmin = min(lm, min(min(nw, ne), min(sw, se))), lmax = max(lm, max(max(nw, ne), max(sw, se)));\n"
    "  if (lmax - lmin < max(0.0312, lmax * 0.125)) { gl_FragColor = vec4(m, 1.0); return; }\n"
    "  vec2 dir = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));\n"
    "  float red = max((nw + ne + sw + se) * 0.03125, 0.0078125);\n"
    "  dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + red), -8.0, 8.0) * d;\n"
    "  vec3 a = 0.5 * (tp(q - dir / 6.0) + tp(q + dir / 6.0));\n"
    "  vec3 b = 0.5 * a + 0.25 * (tp(q - dir * 0.5) + tp(q + dir * 0.5));\n"
    "  float lb = lu(b);\n"
    "  gl_FragColor = vec4(lb < lmin || lb > lmax ? a : b, 1.0);\n"
    "}\n";
/* the final pass onto the window.  u_mode: 1 = downsample (--aa ssaa: a 4 x 4 box over each window pixel's footprint),
   2..4 = --crt 1..3.  u_rect: the picture's rectangle in the source (texture coordinates), u_px: one source texel
   (x, y) and the source's size in texels; u_out: the picture's size on the window, its scan lines (the PS1's display
   height), the window pixels per mask triad.  CRT: every scan line is a beam whose height grows with its brightness
   (gaussian, in linear light), drawn from the line's own colour and its neighbour's; across the line the picture is
   read with a sharpened linear filter; then the phosphor mask (aperture grille: R G B columns; slot mask: the columns
   staggered every other row), a glow from a wider read, a brightness lift for what the dark gaps take, and for the
   TV style a slight curvature and a vignette. */
static const char pfs_src[] =
    "uniform sampler2D u_img; uniform int u_mode; uniform vec4 u_rect; uniform vec4 u_px; uniform vec4 u_out;\n"
    "varying vec2 v_uv;\n"
    "vec3 rd(vec2 p) { return texture2D(u_img, clamp(mix(u_rect.xy, u_rect.zw, p), u_rect.xy + 0.5 * u_px.xy, "
        "u_rect.zw - 0.5 * u_px.xy)).rgb; }\n"
    /* one scan line's colour at picture x p.x, sharpened across: the texel position's fraction pushed towards 0 / 1 */
    "vec3 line(float x, float l, float sharp) {\n"
    "  float sw = (u_rect.z - u_rect.x) * u_px.z, t = x * sw - 0.5, f = fract(t);\n"
    "  f = clamp((f - 0.5) * sharp + 0.5, 0.0, 1.0);\n"
    "  float x2 = (floor(t) + f + 0.5) / sw;\n"
    /* down the line: its height in the source averaged (4 reads; one source row at 1x, the N rows of a line at N x) */
    "  vec3 c = vec3(0.0);\n"
    "  for (int k = 0; k < 4; k++) { vec3 r = rd(vec2(x2, (l + (float(k) + 0.5) * 0.25) / u_out.z)); c += r * r; }\n"
    "  return c * 0.25;\n"   /* (gamma 2 into linear light) */
    "}\n"
    "float beam(float d, float lum, float wmin, float wmax) {\n"
    "  float w = mix(wmin, wmax, sqrt(lum));\n"
    "  return exp(-d * d / (2.0 * w * w));\n"
    "}\n"
    "void main() {\n"
    "  vec2 p = v_uv;\n"
    "  if (u_mode == 0) { gl_FragColor = vec4(rd(p), 1.0); return; }\n"
    "  if (u_mode == 1) {\n"
    "    vec2 fp = (u_rect.zw - u_rect.xy) / u_out.xy; vec3 s = vec3(0.0);\n"
    "    vec2 q = mix(u_rect.xy, u_rect.zw, p);\n"
    "    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++)\n"
    "      s += texture2D(u_img, q + (vec2(float(i), float(j)) + 0.5 - 2.0) * 0.25 * fp).rgb;\n"
    "    gl_FragColor = vec4(s / 16.0, 1.0); return;\n"
    "  }\n"
    "  float sharp = 2.5, wmin = 0.16, wmax = 0.32, mask = 0.0, glow = 0.06, lift = 1.35, slot = 0.0;\n"
    "  if (u_mode == 3) { sharp = 3.0; wmin = 0.14; wmax = 0.30; mask = 0.28; glow = 0.08; lift = 1.6; }\n"
    "  if (u_mode == 4) { sharp = 1.6; wmin = 0.20; wmax = 0.36; mask = 0.22; glow = 0.12; lift = 1.45; slot = 1.0; }\n"
    "  if (u_mode == 4) {\n"   /* curvature: a slight barrel */
    "    vec2 c = p * 2.0 - 1.0; c *= 1.0 + vec2(0.035, 0.05) * (c.yx * c.yx); p = c * 0.5 + 0.5;\n"
    "    if (p.x < 0.0 || p.y < 0.0 || p.x > 1.0 || p.y > 1.0) { gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0); return; }\n"
    "  }\n"
    "  float y = p.y * u_out.z - 0.5, l0 = floor(y), dy = y - l0;\n"
    "  vec3 a = line(p.x, max(l0, 0.0), sharp), b = line(p.x, min(l0 + 1.0, u_out.z - 1.0), sharp);\n"
    "  vec3 lw = vec3(0.299, 0.587, 0.114);\n"
    "  vec3 o = a * beam(dy, dot(a, lw), wmin, wmax) + b * beam(1.0 - dy, dot(b, lw), wmin, wmax);\n"
    "  o *= lift;\n"
    "  if (glow > 0.0) {\n"
    "    vec2 g = vec2(0.75, 1.0) / u_out.z;\n"
    "    vec3 gc = rd(p + vec2(g.x, 0.0)) + rd(p - vec2(g.x, 0.0)) + rd(p + vec2(0.0, g.y)) + rd(p - vec2(0.0, g.y));\n"
    "    o += glow * gc * gc / 4.0;\n"
    "  }\n"
    "  if (mask > 0.0) {\n"
    "    float px = floor(gl_FragCoord.x / u_out.w), py = floor(gl_FragCoord.y / u_out.w);\n"
    "    float k = mod(px, 3.0);\n"
    "    vec3 m = vec3(1.0 - mask);\n"
    "    if (k < 1.0) m.r = 1.0; else if (k < 2.0) m.g = 1.0; else m.b = 1.0;\n"
    /* slot mask: a dark row every 4, half a cell lower on every other triad */
    "    if (slot > 0.0 && mod(py + 2.0 * mod(floor(px / 3.0), 2.0), 4.0) < 1.0) m *= 1.0 - mask;\n"
    "    o *= m;\n"
    "  }\n"
    "  if (u_mode == 4) { vec2 v = p * (1.0 - p); o *= pow(16.0 * v.x * v.y, 0.12); }\n"
    "  gl_FragColor = vec4(sqrt(clamp(o, 0.0, 1.0)), 1.0);\n"
    "}\n";

/* Compiles a shader; logs the error when it fails. */
static GLuint compile(GLenum kind, const char *src, const char *what) {
    const char *parts[2];
    int es = 0;
    {
        int profile = 0;
        SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
        es = profile == SDL_GL_CONTEXT_PROFILE_ES;
    }
    parts[0] = es ? "#version 100\nprecision highp float;\nprecision highp int;\n" : "#version 110\n";
    parts[1] = src;
    GLuint s = p_glCreateShader(kind);
    p_glShaderSource(s, 2, parts, 0);
    p_glCompileShader(s);
    GLint ok = 0;
    p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        p_glGetShaderInfoLog(s, sizeof log, &n, log);
        log[n < 2047 ? n : 2047] = 0;
        port_printf("[gpu] OpenGL: %s shader: %s\n", what, log);
        return 0;
    }
    return s;
}
/* Builds a shader program from its two parts. */
static GLuint link(const char *vs, const char *fs, const char *what) {
    GLuint v = compile(GL_VERTEX_SHADER, vs, what),
           f = compile(GL_FRAGMENT_SHADER, fs, what);
    if (!v || !f) return 0;
    GLuint p = p_glCreateProgram();
    p_glAttachShader(p, v);
    p_glAttachShader(p, f);
    p_glBindAttribLocation(p, 0, "a_pos");
    p_glBindAttribLocation(p, 1, "a_col");
    p_glBindAttribLocation(p, 2, "a_uv");
    p_glBindAttribLocation(p, 3, "a_tex");
    p_glBindAttribLocation(p, 4, "a_lim");
    p_glLinkProgram(p);
    GLint ok = 0;
    p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        p_glGetProgramInfoLog(p, sizeof log, &n, log);
        log[n < 2047 ? n : 2047] = 0;
        port_printf("[gpu] OpenGL: %s program: %s\n", what, log);
        return 0;
    }
    return p;
}

/* ------------------------------------------------------------------ the command list */
/* lu0 .. lv1: --texture-filter, the primitive's texel box (u min, v min, u max, v max; lu0 >= 1024: not filtered) */
typedef struct { float x, y; u8 r, g, b, a; float u, v; u16 cx, cy, tx, ty; u16 lu0, lv0, lu1, lv1; } GVtx; /* 36 B */
/* the state a batch shares (equal keys: one draw call); rep..: --texture-pack (PortTexRep), 0 = none */
typedef struct {
    int semi, abr, tex, raw, twmx, twmy, twox, twoy, x1, y1, x2, y2, set_mask, check_mask, prim, wide;
    unsigned rep;
    int rou, rov, rw, rh, ridx;
} Key;
enum { OP_DRAW, OP_FILL, OP_COPY };
#define MAX_SAMPLED 12
/* sr: VRAM rectangles the batch samples */
typedef struct { int kind; Key key; int first, count; int r[6]; u16 col; int ns; short sr[MAX_SAMPLED][4]; } Op;

#define MAX_VTX 65536
#define MAX_OPS 8192
static GVtx *vtx;   /* MAX_VTX, allocated by gl_start: not in the program image of builds without OpenGL (the 3DS) */
static Op *ops;     /* MAX_OPS, the same */
static int n_vtx, n_ops;
static GLuint vram_tex, fbo, vbo, prog, bprog;
static GLint u_tex, u_pass, u_tw, u_setmask, bu_vram, u_hw, u_reps, u_repr;
/* --internal-res N (docs/PORT.md "HD"): the VRAM and wide targets are N times larger in both axes; primitives are
   rasterised at that resolution (the vertex shader works in normalised coordinates, so only the viewport, scissors and
   copies scale), texels and CLUT entries are read at the centre sub-pixel of each PS1 word (sub-pixel N / 2: the one
   whose centre is the native sample point when N is odd), host uploads are replicated N x N, readbacks take that same
   sub-pixel.  1 = the original path, bit for bit. */
int port_internal_res = 1;   /* 1..PORT_MAX_INTERNAL_RES (gpu_backend.h) */
/* --texture-filter (docs/PORT.md "Graphics options"): 0 = nearest (the PS1), 1 = bilinear on everything, 2 = bilinear
   on the 3D only (the 2D sprites stay sharp: GP0 rectangles and polygons mapped without rotation or shear) */
int port_tex_filter;
static int R = 1;
/* --widescreen: the wide plane (gpu.c "widescreen"), 2048x512 RGBA8 with its own framebuffer; drawn into, never
   sampled */
static GLuint wide_tex, wide_fbo;
static int bound_wide = -1;
static int gl_ready, check_mask_semi_warned;
/* the VRAM rectangle drawn since the last texture barrier: a batch that samples inside it needs one first (the GL
   leaves sampling a texture that is also the render target undefined; the PS1 reads what was drawn before) */
static int dirty_any, dirty_x1, dirty_y1, dirty_x2, dirty_y2;
static unsigned long long stat_barriers;
/* Adds a rectangle to the area drawn since the last barrier. */
static void dirty_add(int x1, int y1, int x2, int y2) {
    if (!dirty_any) {
        dirty_x1 = x1;
        dirty_y1 = y1;
        dirty_x2 = x2;
        dirty_y2 = y2;
        dirty_any = 1;
        return;
    }
    if (x1 < dirty_x1) dirty_x1 = x1;
    if (y1 < dirty_y1) dirty_y1 = y1;
    if (x2 > dirty_x2) dirty_x2 = x2;
    if (y2 > dirty_y2) dirty_y2 = y2;
}
/* Tells whether a rectangle touches the area drawn since the last barrier. */
static int dirty_hits(int x1, int y1, int x2, int y2) {
    return dirty_any && x1 <= dirty_x2 && x2 >= dirty_x1 && y1 <= dirty_y2 && y2 >= dirty_y1;
}
/* Asks for a barrier when a texture is read from an area just drawn. */
static void barrier_if(int x1, int y1, int x2, int y2) {
    if (!dirty_hits(x1, y1, x2, y2)) return;
    if (port_verbose && stat_barriers < 40)
        port_printf("[gpu] texture barrier (frame %d): drawn %d,%d-%d,%d sampled %d,%d-%d,%d\n", port_frame, dirty_x1,
                    dirty_y1, dirty_x2, dirty_y2, x1, y1, x2, y2);
    if (p_glTextureBarrier) p_glTextureBarrier();
    dirty_any = 0;
    stat_barriers++;
}
/* the VRAM rectangles a primitive with this texture page / CLUT can sample (the page is 256 rows, its width in
   words depends on the depth; the CLUT 16 or 256 words), kept as a short list per batch (a union would span the
   frame buffers between pages above and CLUTs below them); wrap-around at the VRAM edge is clamped */
static void op_sample_rect(Op *op, int x1, int y1, int x2, int y2) {
    if (x2 > 1023) x2 = 1023;
    if (y2 > 511) y2 = 511;
    for (int i = 0; i < op->ns; i++)
        if (op->sr[i][0] == x1 && op->sr[i][1] == y1 && op->sr[i][2] == x2 && op->sr[i][3] == y2) return;
    if (op->ns < MAX_SAMPLED) {
        op->sr[op->ns][0] = (short)x1;
        op->sr[op->ns][1] = (short)y1;
        op->sr[op->ns][2] = (short)x2;
        op->sr[op->ns][3] = (short)y2;
        op->ns++;
        return;
    }
    short *r = op->sr[MAX_SAMPLED - 1];     /* full: the last entry becomes a union */
    if (x1 < r[0]) r[0] = (short)x1;
    if (y1 < r[1]) r[1] = (short)y1;
    if (x2 > r[2]) r[2] = (short)x2;
    if (y2 > r[3]) r[3] = (short)y2;
}
/* Notes which VRAM area a drawing operation reads. */
static void op_sample(Op *op, const GpuTex *t) {
    if (t->rep && t->rep->idx == 2) return;
    int pw = t->depth == 0 ? 64 : t->depth == 1 ? 128 : 256;
    if (!t->rep || !t->rep->idx) op_sample_rect(op, t->tx, t->ty, t->tx + pw - 1, t->ty + 255);
    if (t->depth < 2 && t->cy != PORT_CLUT_Y)
        op_sample_rect(op, t->cx, t->cy, t->cx + (t->depth == 0 ? 16 : 256) - 1, t->cy);
}
static u16 *stage;     /* 2048 x 512 x R x R words (uploads, replicated) */
static u8 *stage8;     /* the same in RGBA8 (readbacks) */
static unsigned long long stat_draws, stat_ops, stat_ups, stat_up_px,   /* (uploads: VRAM rectangles, texels sent) */
                          stat_reads, stat_models;

static const GpuState *gs = &port_gs;
/* Tells whether two operations need the same GL state. */
static int same_key(const Key *a, const Key *b) { return memcmp(a, b, sizeof *a) == 0; }
/* Fills in the GL state that an operation needs. */
static void make_key(Key *k, int semi, int tex, int raw, int prim) {
    memset(k, 0, sizeof *k);
    k->semi = semi ? 1 : 0;
    k->abr = semi ? gs->abr : 0;
    k->tex = tex;
    k->raw = tex ? (raw ? 1 : 0) : 0;
    if (tex) {
        k->twmx = gs->twmx;
        k->twmy = gs->twmy;
        k->twox = gs->twox;
        k->twoy = gs->twoy;
    }
    k->x1 = gs->x1;
    k->y1 = gs->y1;
    k->x2 = gs->x2;
    k->y2 = gs->y2;
    k->set_mask = gs->set_mask;
    k->check_mask = gs->check_mask;
    k->prim = prim;
    k->wide = gs->wide && wide_fbo;
}
/* Adds the replacement texture to an operation's state. */
static void key_rep(Key *k, const PortTexRep *r) {
    k->rep = r->gltex;
    k->rou = r->ou;
    k->rov = r->ov;
    k->rw = r->w;
    k->rh = r->h;
    k->ridx = r->idx;
}
static void submit(void);
/* which words of vram[] the GPU has drawn over since they were last the same as the texture's, in cells of 16 x 1 (a
   4-bit CLUT): port_gl_mirror_fresh spares a readback, which stops the CPU until the GPU has caught up */
static u8 stale[512][64];
static int stale_last[4];            /* the last rectangle marked, as long as nothing was cleared since */
static int hfr_swapped;
/* Marks an area of the CPU's VRAM copy as out of date. */
static void stale_mark(int x, int y, int w, int h) {
    if (hfr_swapped || w <= 0 || h <= 0) return;
    if (stale_last[0] == x && stale_last[1] == y && stale_last[2] == w && stale_last[3] == h) return;
    stale_last[0] = x;
    stale_last[1] = y;
    stale_last[2] = w;
    stale_last[3] = h;
    int x2 = x + w > 1024 ? 1023 : x + w - 1,
        y2 = y + h > 512 ? 511 : y + h - 1;
    for (int j = y; j <= y2; j++) memset(&stale[j][x >> 4], 1, (size_t)((x2 >> 4) - (x >> 4) + 1));
}
/* the rectangle is the same on both sides now: the cells wholly inside it */
static void stale_clear(int x, int y, int w, int h) {
    int a = (x + 15) >> 4,
        b = (x + w) >> 4;
    if (hfr_swapped || b <= a) return;
    for (int j = y; j < y + h; j++) memset(&stale[j][a], 0, (size_t)(b - a));
    stale_last[2] = 0;
}
/* Tells whether the CPU's copy of a VRAM area is up to date. */
int port_gl_mirror_fresh(int x, int y, int w, int h) {
    if (!gl_ready || x < 0 || y < 0 || w <= 0 || x + w > 1024 || y + h > 512) return 0;
    for (int j = y; j < y + h; j++) for (int i = x >> 4; i <= (x + w - 1) >> 4; i++) if (stale[j][i]) return 0;
    return 1;
}
/* x0..y1: the primitive's bounding box.  A textured semi-transparent batch is drawn in two passes (all its opaque
   texels, then all its semi-transparent ones), which reorders overlapping primitives of one batch: a later sprite's
   opaque texels ended under an earlier sprite's blended ones (the HUD "AP" label, raw semi-transparent glyphs
   over the semi-transparent box tiles, came out washed out).  Such a batch is ended where a primitive overlaps
   what it already holds (r[0..3]: the batch's bounding box). */
static GVtx *alloc_vtx(int n, const Key *k, const GpuTex *t, int x0, int y0, int x1, int y1) {
    if (n_vtx + n > MAX_VTX || n_ops >= MAX_OPS) submit();
    Op *op = n_ops ? &ops[n_ops - 1] : 0;
    if (!op || op->kind != OP_DRAW || !same_key(&op->key, k)
        || (k->tex && k->semi && x0 < op->r[2] && x1 > op->r[0] && y0 < op->r[3] && y1 > op->r[1])) {
        op = &ops[n_ops++];
        op->kind = OP_DRAW;
        op->key = *k;
        if (!k->wide) stale_mark(k->x1, k->y1, k->x2 - k->x1 + 1, k->y2 - k->y1 + 1);
        op->first = n_vtx;
        op->count = 0;
        op->ns = 0;
        op->r[0] = x0;
        op->r[1] = y0;
        op->r[2] = x1;
        op->r[3] = y1;
    } else {
        if (x0 < op->r[0]) op->r[0] = x0;
        if (y0 < op->r[1]) op->r[1] = y0;
        if (x1 > op->r[2]) op->r[2] = x1;
        if (y1 > op->r[3]) op->r[3] = y1;
    }
    if (t) op_sample(op, t);
    op->count += n;
    GVtx *v = &vtx[n_vtx];
    n_vtx += n;
    return v;
}
/* Fills in a vertex for GL. */
static void set_vtx(GVtx *o, float x, float y, int r, int g, int b, float u, float v, const GpuTex *t) {
    o->x = x;
    o->y = y;
    o->r = (u8)r;
    o->g = (u8)g;
    o->b = (u8)b;
    o->a = 255;
    o->u = u;
    o->v = v;
    if (t) {
        o->cx = (u16)t->cx;
        o->cy = (u16)t->cy;
        o->tx = (u16)(t->tx + t->depth * 1024);
        o->ty = (u16)t->ty;
    } else
        o->cx = o->cy = o->tx = o->ty = 0;
    o->lu0 = 1024;
    o->lv0 = o->lu1 = o->lv1 = 0;
}
/* --texture-filter: the texel box of the n vertices just set (u min .. max, v min .. max); sprite: a GP0 rectangle or
   a polygon mapped as one (gl_tri), filtered only with --texture-filter bilinear */
static void set_lim(GVtx *v, int n, int u0, int v0, int u1, int v1, int sprite) {
    if (!port_tex_filter || (sprite && port_tex_filter != 1)) return;
    for (int i = 0; i < n; i++) {
        v[i].lu0 = (u16)u0;
        v[i].lv0 = (u16)v0;
        v[i].lu1 = (u16)u1;
        v[i].lv1 = (u16)v1;
    }
}
/* PS1 sample points are the integer pixel positions; GL samples pixel centres, so polygons move by +0.5 and by
   -1/64 (both axes) so that a centre exactly on an edge follows the PS1's top-left rule whatever the driver's own
   tie rule is (a top or left edge includes it, a bottom or right one does not).  At internal res R the GL samples
   sub-pixel centres (m + 0.5) / R: the shift is divided by R, so that sub-pixel m samples the PS1 point m / R and
   the R sub-pixels of PS1 pixel x land on x .. x + (R - 1) / R, inside it.  A full half-pixel shift at R > 1 put
   the first sub-pixels of a polygon before its first PS1 pixel: they were covered (edge moved left/up by
   0.5 - 0.5 / R) and their interpolated u/v fell below the first texel, so they read the texel before it (stray
   lines along dialogue box borders and under text rows). */
#define POLY_SHIFT ((0.5f - 1.0f / 64.0f) / (float)R)

/* GL renderer: queues a triangle. */
static void gl_tri(const GpuVtx *a, const GpuVtx *b, const GpuVtx *c, int shade, const GpuTex *tex, int semi, int raw) {
    Key k;
    (void)shade;
    if (!gl_ready) return;
    make_key(&k, semi, tex ? (raw ? 2 : 1) : 0, raw, GL_TRIANGLES);
    if (tex && tex->rep) key_rep(&k, tex->rep);
    int bx0 = a->x < b->x ? a->x : b->x,
        bx1 = a->x > b->x ? a->x : b->x,
        by0 = a->y < b->y ? a->y : b->y,
        by1 = a->y > b->y ? a->y : b->y;
    if (c->x < bx0) bx0 = c->x;
    if (c->x > bx1) bx1 = c->x;
    if (c->y < by0) by0 = c->y;
    if (c->y > by1) by1 = c->y;
    float subpx[3][2] = { { 0, 0 }, { 0, 0 }, { 0, 0 } };
    int grow = port_gpu_subpx_on && R > 1;          /* (a sub-pixel replay: the box grows by the pixel it may cross) */
    if (grow) memcpy(subpx, port_gpu_subpx, sizeof subpx);
    GVtx *v = alloc_vtx(3, &k, tex, bx0 - grow, by0 - grow, bx1 + 1 + grow, by1 + 1 + grow);
    set_vtx(v + 0, a->x + POLY_SHIFT + subpx[0][0], a->y + POLY_SHIFT + subpx[0][1], a->r, a->g, a->b, (float)a->u,
            (float)a->v, tex);
    set_vtx(v + 1, b->x + POLY_SHIFT + subpx[1][0], b->y + POLY_SHIFT + subpx[1][1], b->r, b->g, b->b, (float)b->u,
            (float)b->v, tex);
    set_vtx(v + 2, c->x + POLY_SHIFT + subpx[2][0], c->y + POLY_SHIFT + subpx[2][1], c->r, c->g, c->b, (float)c->u,
            (float)c->v, tex);
    if (tex) {
        int u0 = a->u < b->u ? a->u : b->u, u1 = a->u > b->u ? a->u : b->u,
            v0 = a->v < b->v ? a->v : b->v, v1 = a->v > b->v ? a->v : b->v;
        if (c->u < u0) u0 = c->u;
        if (c->u > u1) u1 = c->u;
        if (c->v < v0) v0 = c->v;
        if (c->v > v1) v1 = c->v;
        /* a 2D sprite drawn as a polygon (Tombi himself, the NPCs, the HUD): the texture is mapped without rotation or
           shear (u follows x only, v follows y only); --texture-filter 3d leaves it sharp like a GP0 rectangle */
        int sprite = 0;
        float d = (float)(b->x - a->x) * (c->y - a->y) - (float)(c->x - a->x) * (b->y - a->y);
        if (d != 0) {
            float dudy = ((float)(c->u - a->u) * (b->x - a->x) - (float)(b->u - a->u) * (c->x - a->x)) / d,
                  dvdx = ((float)(b->v - a->v) * (c->y - a->y) - (float)(c->v - a->v) * (b->y - a->y)) / d;
            sprite = dudy > -0.02f && dudy < 0.02f && dvdx > -0.02f && dvdx < 0.02f;
        }
        /* POLY_SHIFT's -1/64 / R puts the GL sample 1/64 / R right of and below the PS1 point, so the interpolated
           u/v are the PS1's plus (du/dx + du/dy) / 64R.  On a mirrored 2D sprite (u falling by one texel a pixel:
           Tombi facing left) that cancels the shader's +1/64 exactly and the texel came out of float rounding, which
           differs from one VRAM slot to another: Tombi's two alternating slots (u 4.. and 68..) drew him one pixel
           apart every other frame (he shook standing still).  Sprites mapped backwards get that offset taken back
           out of their u/v, so the shader sees the PS1's values (the software renderer's texels); everything else is
           drawn as before. */
        if (sprite) {
            float e = 1.0f / (64.0f * (float)R),
                  gu = ((float)(b->u - a->u) * (c->y - a->y) - (float)(c->u - a->u) * (b->y - a->y)) / d,
                  gv = ((float)(c->v - a->v) * (b->x - a->x) - (float)(b->v - a->v) * (c->x - a->x)) / d;
            if (gu > 0) gu = 0;   /* (only where the texture runs backwards: elsewhere the offset adds to the +1/64) */
            if (gv > 0) gv = 0;
            for (int i = 0; i < 3; i++) {
                v[i].u -= gu * e;
                v[i].v -= gv * e;
            }
        }
        set_lim(v, 3, u0, v0, u1, v1, sprite);
    }
}
/* GL renderer: queues a rectangle. */
static void gl_rect(int x, int y, int w, int h, u32 col, const GpuTex *tex, int u0, int v0, int semi, int raw) {
    Key k;
    if (!gl_ready) return;
    make_key(&k, semi, tex ? (raw ? 2 : 1) : 0, raw, GL_TRIANGLES);
    if (tex && tex->rep) key_rep(&k, tex->rep);
    int r = col & 255,
        g = (col >> 8) & 255,
        b = (col >> 16) & 255;
    /* texel (u0 + i, v0 + j) for pixel (x + i, y + j): uv runs u0..u0 + w over the pixel span, truncated in the
       shader */
    float ua = (float)u0,
          ub = (float)(u0 + w),
          va = (float)v0,
          vb = (float)(v0 + h);
    float xa = (float)x,
          xb = (float)(x + w),
          ya = (float)y,
          yb = (float)(y + h);
    int grow = port_gpu_subpx_on && R > 1;
    if (grow) {
        xa += port_gpu_subpx[0][0];
        xb += port_gpu_subpx[0][0];
        ya += port_gpu_subpx[0][1];
        yb += port_gpu_subpx[0][1];
    }
    GVtx *v = alloc_vtx(6, &k, tex, x - grow, y - grow, x + w + grow, y + h + grow);
    set_vtx(v + 0, xa, ya, r, g, b, ua, va, tex);
    set_vtx(v + 1, xb, ya, r, g, b, ub, va, tex);
    set_vtx(v + 2, xa, yb, r, g, b, ua, vb, tex);
    set_vtx(v + 3, xb, ya, r, g, b, ub, va, tex);
    set_vtx(v + 4, xb, yb, r, g, b, ub, vb, tex);
    set_vtx(v + 5, xa, yb, r, g, b, ua, vb, tex);
    if (tex) set_lim(v, 6, u0, v0, u0 + w - 1, v0 + h - 1, 1);
}
/* GL renderer: queues a line. */
static void gl_line(int x0, int y0, u32 c0, int x1, int y1, u32 c1, int shade, int semi) {
    Key k;
    if (!gl_ready) return;
    if (!shade) c1 = c0;
    make_key(&k, semi, 0, 0, GL_LINES);
    GVtx *v = alloc_vtx(2, &k, 0, 0, 0, 0, 0);
    /* a GL line leaves out its last pixel (diamond exit); the PS1 draws both ends: extend by half a pixel */
    float dx = (float)(x1 - x0),
          dy = (float)(y1 - y0),
          len = (float)SDL_sqrt(dx * dx + dy * dy);
    float ex = len > 0 ? dx / len * 0.5f : 0,
          ey = len > 0 ? dy / len * 0.5f : 0;
    set_vtx(v + 0, x0 + 0.5f, y0 + 0.5f, c0 & 255, (c0 >> 8) & 255, (c0 >> 16) & 255, 0, 0, 0);
    set_vtx(v + 1, x1 + 0.5f + ex, y1 + 0.5f + ey, c1 & 255, (c1 >> 8) & 255, (c1 >> 16) & 255, 0, 0, 0);
    /* a single point: a short horizontal line */
    if (len == 0) {
        v[1].x += 0.75f;
    }
}
/* GL renderer: queues a fill. */
static void gl_fill(int x, int y, int w, int h, u16 c) {
    if (!gl_ready) return;
    if (n_ops >= MAX_OPS) submit();
    Op *op = &ops[n_ops++];
    op->kind = OP_FILL;
    op->r[0] = x;
    op->r[1] = y;
    op->r[2] = w;
    op->r[3] = h;
    op->col = c;
    op->r[4] = 0;
    stale_mark(x, y, w, h);
}
/* GL renderer: queues a fill of the wide frame buffer. */
static void gl_ws_fill(int x, int y, int w, int h, u16 c) {
    if (!gl_ready || !wide_fbo) return;
    if (n_ops >= MAX_OPS) submit();
    Op *op = &ops[n_ops++];
    op->kind = OP_FILL;
    op->r[0] = x;
    op->r[1] = y;
    op->r[2] = w;
    op->r[3] = h;
    op->col = c;
    op->r[4] = 1;
}
/* GL renderer: queues a VRAM copy. */
static void gl_copy(int sx, int sy, int dx, int dy, int w, int h) {
    if (!gl_ready) return;
    if (n_ops >= MAX_OPS) submit();
    Op *op = &ops[n_ops++];
    op->kind = OP_COPY;
    op->r[0] = sx;
    op->r[1] = sy;
    op->r[2] = dx;
    op->r[3] = dy;
    op->r[4] = w;
    op->r[5] = h;
    stale_mark(dx, dy, w, h);
}

/* ------------------------------------------------------------------ submitting the list */
static void bind_target(int wide) {
    if (bound_wide == wide) return;
    bound_wide = wide;
    p_glBindFramebuffer(GL_FRAMEBUFFER, wide ? wide_fbo : fbo);
    p_glViewport(0, 0, (wide ? 2048 : 1024) * R, 512 * R);
    p_glUseProgram(prog);
    p_glUniform1f(u_hw, wide ? 1024.0f : 512.0f);
}
/* Selects VRAM as the drawing target. */
static void bind_vram_fbo(void) {
    bound_wide = -1;
    bind_target(0);
}
/* Sets the GL blending for one of the console's semi-transparency modes. */
static void set_blend(const Key *k, int pass) {
    if (k->semi && pass != 1) {
        p_glEnable(GL_BLEND);
        p_glBlendEquationSeparate(k->abr == 2 ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD, GL_FUNC_ADD);
        switch (k->abr) {
        case 0:
            p_glBlendColor(0.5f, 0.5f, 0.5f, 0);
            p_glBlendFuncSeparate(GL_CONSTANT_COLOR, GL_CONSTANT_COLOR, GL_ONE, GL_ZERO);
            break;
        case 1:
        case 2:
            p_glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ONE, GL_ZERO);
            break;
        default:
            p_glBlendColor(0.25f, 0.25f, 0.25f, 0);
            p_glBlendFuncSeparate(GL_CONSTANT_COLOR, GL_ONE, GL_ONE, GL_ZERO);
            break;
        }
        if (k->check_mask && !check_mask_semi_warned++)
            port_printf("[gpu] OpenGL: mask check on semi-transparent primitives is not emulated\n");
    } else if (k->check_mask) {
        /* mask check: a destination pixel with bit 15 set keeps its value (exact through destination alpha) */
        p_glEnable(GL_BLEND);
        p_glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
        p_glBlendFuncSeparate(GL_ONE_MINUS_DST_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_ALPHA);
    } else
        p_glDisable(GL_BLEND);
}
/* Runs one queued operation. */
static void draw_op(const Op *op, int pass) {
    const Key *k = &op->key;
    int w = k->x2 - k->x1 + 1,
        h = k->y2 - k->y1 + 1;
    if (w <= 0 || h <= 0) return;
    bind_target(k->wide);
    p_glScissor(k->x1 * R, k->y1 * R, w * R, h * R);
    set_blend(k, pass);
    p_glUniform1i(u_tex, k->tex);
    p_glUniform1i(u_pass, pass);
    p_glUniform4f(u_tw, (float)(k->twmx * 8), (float)((k->twox & k->twmx) * 8), (float)(k->twmy * 8),
                  (float)((k->twoy & k->twmy) * 8));
    p_glUniform1f(u_setmask, k->set_mask ? 1.0f : 0.0f);
    if (u_reps >= 0) {
        p_glUniform1i(u_reps, !k->rep ? 0 : k->ridx + 1);
        if (k->rep) {
            p_glUniform4f(u_repr, (float)k->rou, (float)k->rov, (float)k->rw, (float)k->rh);
            p_glActiveTexture(GL_TEXTURE0 + 1);
            p_glBindTexture(GL_TEXTURE_2D, k->rep);
            p_glActiveTexture(GL_TEXTURE0);
        }
    }
    for (int i = 0; i < op->ns && dirty_any; i++) barrier_if(op->sr[i][0], op->sr[i][1], op->sr[i][2], op->sr[i][3]);
    p_glDrawArrays(k->prim, op->first, op->count);
    if (!k->wide) dirty_add(k->x1, k->y1, k->x2, k->y2);
    stat_draws++;
}
/* Sends every queued operation to the graphics card. */
static void submit(void) {
    if (!gl_ready || !n_ops) {
        n_vtx = n_ops = 0;
        return;
    }
    bind_vram_fbo();
    p_glEnable(GL_SCISSOR_TEST);
    p_glUseProgram(prog);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    if (n_vtx) p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(n_vtx * sizeof(GVtx)), vtx, GL_STREAM_DRAW);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GVtx), (const void *)0);
    p_glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GVtx), (const void *)8);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GVtx), (const void *)12);
    p_glVertexAttribPointer(3, 4, GL_UNSIGNED_SHORT, GL_FALSE, sizeof(GVtx), (const void *)20);
    p_glVertexAttribPointer(4, 4, GL_UNSIGNED_SHORT, GL_FALSE, sizeof(GVtx), (const void *)28);
    for (int i = 0; i < n_ops; i++) {
        const Op *op = &ops[i];
        stat_ops++;
        if (op->kind == OP_FILL) {
            u16 c = op->col;
            bind_target(op->r[4]);
            p_glScissor(op->r[0] * R, op->r[1] * R, op->r[2] * R, op->r[3] * R);
            p_glClearColor((c & 31) / 31.0f, ((c >> 5) & 31) / 31.0f, ((c >> 10) & 31) / 31.0f,
                           (c >> 15) ? 1.0f : 0.0f);
            p_glClear(GL_COLOR_BUFFER_BIT);
            if (!op->r[4]) dirty_add(op->r[0], op->r[1], op->r[0] + op->r[2] - 1, op->r[1] + op->r[3] - 1);
        } else if (op->kind == OP_COPY) {
            int sx = op->r[0],
                sy = op->r[1],
                dx = op->r[2],
                dy = op->r[3],
                w = op->r[4],
                h = op->r[5];
            if (sx + w > 1024) w = 1024 - sx;
            if (dx + w > 1024) w = 1024 - dx;
            if (sy + h > 512) h = 512 - sy;
            if (dy + h > 512) h = 512 - dy;
            if (w > 0 && h > 0) {
                bind_target(0);
                barrier_if(sx, sy, sx + w - 1, sy + h - 1);
                p_glCopyTexSubImage2D(GL_TEXTURE_2D, 0, dx * R, dy * R, sx * R, sy * R, w * R, h * R);
                dirty_add(dx, dy, dx + w - 1, dy + h - 1);
            }
        } else if (op->key.tex && op->key.semi) {
            draw_op(op, 1);
            draw_op(op, 2);
        } else
            draw_op(op, 0);
    }
    p_glDisable(GL_BLEND);
    bind_vram_fbo();
    n_vtx = n_ops = 0;
}
/* End of a drawing list: sends what is queued. */
static void gl_list_end(void) {
    submit();
    p_glFlush();
}

/* ------------------------------------------------------------------ coherence with vram[] */
/* an OpenGL ES context (Android): no GL_UNSIGNED_SHORT_1_5_5_5_REV uploads (the texture was never made and the VRAM
   framebuffer came out incomplete, so the software rasteriser took over); the words go up as RGBA8 */
static int gl_es;
/* w x h 15-bit words at (x, y) of the bound texture (texels, not PS1 pixels) */
static void tex_put_words(int x, int y, int w, int h, const u16 *src) {
    if (!gl_es) {
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        p_glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_RGBA, GL_UNSIGNED_SHORT_1_5_5_5_REV, src);
        return;
    }
    u8 *d = stage8;
    for (size_t i = 0, n = (size_t)w * h; i < n; i++, d += 4) {
        u16 c = src[i];
        d[0] = (u8)(((c & 31) * 255 + 15) / 31);
        d[1] = (u8)((((c >> 5) & 31) * 255 + 15) / 31);
        d[2] = (u8)((((c >> 10) & 31) * 255 + 15) / 31);
        d[3] = c & 0x8000 ? 255 : 0;
    }
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, stage8);
}
/* stage[] (w x h words) into the bound texture at (x, y) PS1 pixels, each word replicated R x R */
static void upload_stage(int x, int y, int w, int h) {
    if (R == 1) {
        tex_put_words(x, y, w, h, stage);
        return;
    }
    u16 *big = stage + (size_t)w * h;            /* after the source words (the buffer holds 2048x512xRxR + that) */
    for (int j = 0; j < h; j++) {
        u16 *row = big + (size_t)j * R * w * R;
        for (int i = 0; i < w; i++) for (int k = 0; k < R; k++) row[i * R + k] = stage[j * w + i];
        for (int k = 1; k < R; k++) memcpy(row + (size_t)k * w * R, row, (size_t)w * R * 2);
    }
    tex_put_words(x * R, y * R, w * R, h * R, big);
}
/* the bound framebuffer's (x, y, w, h) PS1 pixels as 15-bit words (the centre sub-pixel of each) */
static void read_words(int x, int y, int w, int h, u16 *dst, int stride) {
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(x * R, y * R, w * R, h * R, GL_RGBA, GL_UNSIGNED_BYTE, stage8);
    /* 8-bit channels back to 5 bits (round to nearest, the inverse of the upload's k * 255 / 31) */
    for (int j = 0; j < h; j++) {
        const u8 *s = stage8 + ((size_t)(j * R + R / 2) * w * R + R / 2) * 4;
        u16 *d = dst + (size_t)j * stride;
        for (int i = 0; i < w; i++, s += 4 * R)
            d[i] = (u16)(((s[0] * 31 + 127) / 255) | (((s[1] * 31 + 127) / 255) << 5)
                         | (((s[2] * 31 + 127) / 255) << 10) | (s[3] >= 128 ? 0x8000 : 0));
    }
}
/* Sends an area written by the CPU to the GL copy of VRAM. */
static void gl_vram_written(int x, int y, int w, int h) {
    if (!gl_ready) return;
    submit();
    const u16 *vram = port_vram();
    x &= 1023;
    y &= 511;
    if (x + w > 1024) w = 1024 - x;      /* (a wrapping rectangle is clipped) */
    if (y + h > 512) h = 512 - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) memcpy(stage + j * w, vram + (y + j) * 1024 + x, (size_t)w * 2);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    upload_stage(x, y, w, h);
    stale_clear(x, y, w, h);
    stat_ups++;
    stat_up_px += (unsigned long long)w * h * R * R;
}
/* Brings an area of the GL VRAM back to the CPU. */
static void gl_vram_read(int x, int y, int w, int h) {
    if (!gl_ready) return;
    submit();
    u16 *vram = port_vram();
    x &= 1023;
    y &= 511;
    if (x + w > 1024) w = 1024 - x;
    if (y + h > 512) h = 512 - y;
    if (w <= 0 || h <= 0) return;
    bind_vram_fbo();
    read_words(x, y, w, h, vram + y * 1024 + x, 1024);
    stale_clear(x, y, w, h);
    stat_reads++;
}

/* --texture-pack (texpack.c): a replacement image as its own texture (nearest: the alpha classes must stay exact) */
unsigned port_gl_rep_texture(const u8 *rgba, int w, int h) {
    GLuint t = 0;
    if (!gl_ready) return 0;
    submit();
    p_glGenTextures(1, &t);
    p_glBindTexture(GL_TEXTURE_2D, t);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    if (p_glGetError() != GL_NO_ERROR) port_printf("[gpu] OpenGL: replacement texture %dx%d failed\n", w, h);
    return t;
}

/* An overhead map's picture (8-bit indices, w x h of them, stride bytes a row) as a texture of its own, for
   PortTexRep.idx; 0 = no OpenGL.  It is sent once and then only the rows that changed: the copy kept here is compared
   on every call (one a frame).  Two are kept, so that a --fps record of the picture before still finds its own. */
#ifndef GL_LUMINANCE
#define GL_LUMINANCE 0x1909
#endif
/* Uploads the panel's map picture as a texture; returns its number. */
unsigned port_gl_map_texture(const u8 *pic, int stride, int w, int h) {
    static struct { GLuint tex; const u8 *pic; int w, h; u8 *copy; } maps[2];
    static int last;
    if (!gl_ready || w <= 0 || h <= 0) return 0;
    int i = maps[last].pic == pic && maps[last].w == w && maps[last].h == h ? last : !last;
    if (maps[i].pic != pic || maps[i].w != w || maps[i].h != h) {
        u8 *copy = (u8 *)realloc(maps[i].copy, (size_t)w * h);
        if (!copy) return 0;
        for (int y = 0; y < h; y++) memcpy(copy + (size_t)y * w, pic + (size_t)y * stride, (size_t)w);
        maps[i].copy = copy;
        maps[i].pic = pic;
        maps[i].w = w;
        maps[i].h = h;
        submit();
        if (!maps[i].tex) p_glGenTextures(1, &maps[i].tex);
        p_glBindTexture(GL_TEXTURE_2D, maps[i].tex);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, w, h, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, copy);
        p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    } else {
        int y0 = h, y1 = -1;
        for (int y = 0; y < h; y++) {
            u8 *c = maps[i].copy + (size_t)y * w;
            if (!memcmp(c, pic + (size_t)y * stride, (size_t)w)) continue;
            memcpy(c, pic + (size_t)y * stride, (size_t)w);
            if (y < y0) y0 = y;
            y1 = y;
        }
        if (y1 >= 0) {
            submit();
            p_glBindTexture(GL_TEXTURE_2D, maps[i].tex);
            p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, y0, w, y1 - y0 + 1, GL_LUMINANCE, GL_UNSIGNED_BYTE,
                              maps[i].copy + (size_t)y0 * w);
            p_glBindTexture(GL_TEXTURE_2D, vram_tex);
        }
    }
    last = i;
    return maps[i].tex;
}

/* A 3D model's texture (gpu.c t3d_tris).  Swapping it in and out of the VRAM texture took, for every model of every
   frame, a readback (the CPU waits until the GPU is done with all it has) and two uploads into the texture being drawn
   into (a tile-based GPU stores and loads all of it again): at 4x a Snapdragon 8 Gen 2 fell from 60 to about 20 pictures
   a second.  A texture is found again by its contents: a pig's palettes follow its sprite's, Tomba's never change.  As
   many are kept as the --fps records still showing may name. */
#define MODELS 64
/* Turns a 3D model's texture into a GL texture, kept for the next time. */
const PortTexRep *port_gl_model_texture(const u16 *words, int h) {
    static struct { PortTexRep rep; unsigned long long sum; unsigned used; } pool[MODELS];
    static unsigned now;
    static u8 px[PORT_MODEL_H][PORT_MODEL_W][4];
    if (!gl_ready || u_reps < 0 || h <= 0 || h > PORT_MODEL_H) return 0;
    unsigned long long sum = 14695981039346656037ull + (unsigned)h;
    for (int i = 0; i < PORT_MODEL_W * h; i += 4) {
        unsigned long long q;
        memcpy(&q, words + i, 8);
        sum = (sum ^ q) * 1099511628211ull;
        sum ^= sum >> 32;
    }
    int at = 0;
    now++;
    for (int i = 0; i < MODELS; i++) {
        if (pool[i].used && pool[i].sum == sum) {
            pool[i].used = now;
            return &pool[i].rep;
        }
        if (pool[i].used < pool[at].used) at = i;
    }
    memset(px, 0, sizeof px);
    for (int j = 0; j < h; j++) for (int i = 0; i < PORT_MODEL_W; i++) {
        u16 c = words[j * PORT_MODEL_W + i];
        px[j][i][0] = (u8)(((c & 31) * 255 + 15) / 31);
        px[j][i][1] = (u8)((((c >> 5) & 31) * 255 + 15) / 31);
        px[j][i][2] = (u8)((((c >> 10) & 31) * 255 + 15) / 31);
        px[j][i][3] = c & 0x8000 ? 255 : 0;
    }
    if (pool[at].used) submit();             /* (what waits to be drawn may still use it) */
    PortTexRep *r = &pool[at].rep;
    int made = r->gltex != 0;
    if (!made) p_glGenTextures(1, &r->gltex);
    p_glBindTexture(GL_TEXTURE_2D, r->gltex);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (made)
        p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, PORT_MODEL_W, PORT_MODEL_H, GL_RGBA, GL_UNSIGNED_BYTE, px);
    else {
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, PORT_MODEL_W, PORT_MODEL_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    }
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    r->w = PORT_MODEL_W;
    r->h = PORT_MODEL_H;
    r->idx = 2;
    pool[at].sum = sum;
    pool[at].used = now;
    stat_models++;
    return r;
}

/* ------------------------------------------------------------------ the --widescreen plane */
static void gl_ws_copy_down(int wx, int wy, int vx, int vy, int w, int h) {
    if (!gl_ready || !wide_fbo) return;
    stale_mark(vx, vy, w, h);
    submit();
    p_glBindFramebuffer(GL_FRAMEBUFFER, wide_fbo);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    p_glCopyTexSubImage2D(GL_TEXTURE_2D, 0, vx * R, vy * R, wx * R, wy * R, w * R, h * R);
    bind_vram_fbo();
}
/* GL renderer: writes pixels in the wide frame buffer. */
static void gl_ws_upload(int wx, int wy, int w, int h, const u16 *src, int stride) {
    if (!gl_ready || !wide_fbo || w <= 0 || h <= 0) return;
    submit();
    for (int j = 0; j < h; j++) memcpy(stage + j * w, src + j * stride, (size_t)w * 2);
    p_glBindTexture(GL_TEXTURE_2D, wide_tex);
    upload_stage(wx, wy, w, h);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
}
/* GL renderer: reads pixels from the wide frame buffer. */
static void gl_ws_read(int wx, int wy, int w, int h, u16 *dst, int stride) {
    if (!gl_ready || !wide_fbo || w <= 0 || h <= 0) return;
    submit();
    bind_target(1);
    read_words(wx, wy, w, h, dst, stride);
    bind_vram_fbo();
}
static int gl_ws_present(int wx, int wy, int w, int h);

/* ------------------------------------------------------------------ the window */
/* the display area (a rectangle of the VRAM texture, or the whole 24-bit frame texture) onto the window: the
   logical frame is 320 pixels wide whatever the display mode (a 512-wide mode shows at the same size), integer-scaled
   to the largest multiple that fits, centred; smaller windows get the fit */
static int img_x, img_y, img_w, img_h;   /* the picture's rectangle on the window (last blit), for the overlays */
/* --crt 0..3, --aa 0 = off / 1 = fxaa / 2 = ssaa (docs/PORT.md "Graphics options"); --texture-filter: port_tex_filter */
int port_crt, port_aa;
static GLuint fxprog, pprog, pp_tex, pp_fbo;
static GLint fx_rect, fx_px, pp_mode, pp_rect, pp_px, pp_out;
static int pp_w, pp_h;
/* Draws one textured rectangle. */
static void quad_draw(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1) {
    float q[24] = { x0, y1, u0, v0,  x1, y1, u1, v0,  x0, y0, u0, v1,   x1, y1, u1, v0,  x1, y0, u1, v1,  x0, y0, u0, v1 };
    p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    p_glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STREAM_DRAW);
    p_glDisableVertexAttribArray(1);
    p_glDisableVertexAttribArray(3);
    p_glDisableVertexAttribArray(4);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    p_glDrawArrays(GL_TRIANGLES, 0, 6);
    p_glEnableVertexAttribArray(1);
    p_glEnableVertexAttribArray(3);
    p_glEnableVertexAttribArray(4);
}
/* --aa fxaa: the source rectangle (sw x sh texels) through the FXAA pass into pp_tex; 0 = not available */
static int fxaa_pass(GLuint tex, float u0, float v0, float u1, float v1, int tw, int th, int sw, int sh, int W, int H) {
    if (!fxprog || sw <= 0 || sh <= 0) return 0;
    if (!pp_tex || sw > pp_w || sh > pp_h) {
        int nw = sw > pp_w ? sw : pp_w, nh = sh > pp_h ? sh : pp_h;
        if (!pp_tex) {
            p_glGenTextures(1, &pp_tex);
            p_glGenFramebuffers(1, &pp_fbo);
        }
        p_glBindTexture(GL_TEXTURE_2D, pp_tex);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        while (p_glGetError() != GL_NO_ERROR) {}
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, nw, nh, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        p_glBindFramebuffer(GL_FRAMEBUFFER, pp_fbo);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pp_tex, 0);
        if (p_glGetError() != GL_NO_ERROR || p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            port_printf("[gpu] OpenGL: no post-processing target %dx%d: FXAA off\n", nw, nh);
            fxprog = 0;
            p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return 0;
        }
        pp_w = nw;
        pp_h = nh;
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, pp_fbo);
    p_glViewport(0, 0, sw, sh);
    p_glBindTexture(GL_TEXTURE_2D, tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    p_glUseProgram(fxprog);
    p_glUniform4f(fx_rect, u0, v0, u1, v1);
    p_glUniform4f(fx_px, 1.0f / tw, 1.0f / th, (float)tw, (float)th);
    /* (row 0 of the target = the picture's top, as in VRAM: v_uv.y 0 at y = -1) */
    quad_draw(-1, 1, 1, -1, 0, 0, 1, 1);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glViewport(0, 0, W, H);
    return 1;
}
#include "gpu_gl_shader.inc"   /* --shader: RetroArch GLSL presets */
/* tw x th: the source texture's size in texels; lines: the PS1 picture's scan lines (--crt) */
static void blit(GLuint tex, float u0, float v0, float u1, float v1, int dh, int W, int H, int tw, int th, int lines) {
    int fx, fy, fw, fh;
    port_window_fit(W, H, dh, &fx, &fy, &fw, &fh);   /* 4:3 as a PAL TV (or square pixels), centred */
    img_x = fx;
    img_y = fy;
    img_w = fw;
    img_h = fh;
    float ow = (float)fw,
          oh = (float)fh;
    float x0 = -ow / W,
          x1 = ow / W,
          y0 = -oh / H,
          y1 = oh / H;
    static int from = -1;   /* PORT_SHADER_FROM=N (testing): the shader from frame N, a heavy one takes long in software */
    if (from < 0) from = getenv("PORT_SHADER_FROM") ? atoi(getenv("PORT_SHADER_FROM")) : 0;
    if (port_shader_path && port_frame >= from && sh_present(tex, u0, v0, u1, v1, dh, W, H, tw, th, lines, fw, fh)) return;
    int sw = (int)((u1 - u0) * tw + 0.5f),
        sh = (int)((v1 - v0) * th + 0.5f);
    int mode = port_crt >= 1 && port_crt <= 3 ? 1 + port_crt : port_aa == 2 && (sw > fw || sh > fh) ? 1 : 0;
    if (port_aa == 1 && lines > 0 && fxaa_pass(tex, u0, v0, u1, v1, tw, th, sw, sh, W, H)) {
        tex = pp_tex;
        u0 = v0 = 0;
        u1 = (float)sw / pp_w;
        v1 = (float)sh / pp_h;
        tw = pp_w;
        th = pp_h;
        if (!mode) mode = -1;   /* (the plain blit, from pp_tex: linear) */
    }
    if (mode && pprog) {
        p_glBindTexture(GL_TEXTURE_2D, tex);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        p_glUseProgram(pprog);
        p_glUniform1i(pp_mode, mode < 0 ? 0 : mode);
        p_glUniform4f(pp_rect, u0, v0, u1, v1);
        p_glUniform4f(pp_px, 1.0f / tw, 1.0f / th, (float)tw, (float)th);
        {
            int m = H / 1080 > 1 ? H / 1080 : 1;    /* the mask triad: 3 window pixels, 6 from 2160 lines */
            p_glUniform4f(pp_out, ow, oh, (float)(lines > 0 ? lines : dh > 300 ? 240 : dh), (float)m);
        }
        quad_draw(x0, y0, x1, y1, 0, 0, 1, 1);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        p_glBindTexture(GL_TEXTURE_2D, vram_tex);
        return;
    }
    /* a non-integer horizontal scale (4:3) samples between texels: filter the blit linearly, the VRAM texture
       goes back to nearest for the game's own sampling */
    p_glBindTexture(GL_TEXTURE_2D, tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, port_window_square ? GL_NEAREST : GL_LINEAR);
    /* N x internal in a smaller window */
    if (R > 1) p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    p_glUseProgram(bprog);
    quad_draw(x0, y0, x1, y1, u0, v0, u1, v1);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
}
/* the overlays, blended over the frame just blitted at the window's resolution, then the swap: the --show-fps counter
   (runtime/fps_overlay.c) over the top-left corner of the picture, the movie subtitles (runtime/movie_subs.c) centred
   at its bottom */
static GLuint oprog;
typedef struct {
    GLuint tex;
    int w, h;
} OverlayTex;
static OverlayTex fps_tex, subs_tex, toast_tex, am_tex;
/* Draws an overlay picture at a given size in the window. */
static void overlay_draw_sized(OverlayTex *o, const unsigned char *px, int w, int h, int changed, int x, int y, int dw,
                               int dh, int W, int H) {
    if (!o->tex) {
        p_glGenTextures(1, &o->tex);
        p_glBindTexture(GL_TEXTURE_2D, o->tex);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        changed = 1;
    } else
        p_glBindTexture(GL_TEXTURE_2D, o->tex);
    if (changed || w != o->w || h != o->h) {
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        o->w = w;
        o->h = h;
    }
    /* (drawn at another size than its own: smoothed) */
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, dw != w || dh != h ? GL_LINEAR : GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, dw != w || dh != h ? GL_LINEAR : GL_NEAREST);
    float x0 = 2.0f * x / W - 1,
          x1 = 2.0f * (x + dw) / W - 1;
    float y0 = 1 - 2.0f * y / H,
          y1 = 1 - 2.0f * (y + dh) / H;
    float verts[24] = { x0, y0, 0, 0,  x1, y0, 1, 0,  x0, y1, 0, 1,   x1, y0, 1, 0,  x1, y1, 1, 1,  x0, y1, 0, 1 };
    p_glEnable(GL_BLEND);
    p_glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    p_glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    p_glUseProgram(oprog);
    p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    p_glBufferData(GL_ARRAY_BUFFER, sizeof verts, verts, GL_STREAM_DRAW);
    p_glDisableVertexAttribArray(1);
    p_glDisableVertexAttribArray(3);
    p_glDisableVertexAttribArray(4);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    p_glDrawArrays(GL_TRIANGLES, 0, 6);
    p_glEnableVertexAttribArray(1);
    p_glEnableVertexAttribArray(3);
    p_glEnableVertexAttribArray(4);
    p_glDisable(GL_BLEND);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
}
/* Draws an overlay picture in the window. */
static void overlay_draw(OverlayTex *o, const unsigned char *px, int w, int h, int changed, int x, int y, int W, int H) {
    overlay_draw_sized(o, px, w, h, changed, x, y, w, h, W, H);
}
/* --dump-window DIR: what the window shows (the graphics options included), every --dump-every frames */
static int dump_window_due(void) {
    extern const char *port_dump_window_dir;
    extern int port_dump_every, port_dump_from;
    return port_dump_window_dir && port_dump_every > 0 && port_frame % port_dump_every == 0 && port_frame >= port_dump_from;
}
/* Writes the window's contents to a file, when it was asked for. */
static void dump_window(int W, int H, const char *suffix) {
    extern const char *port_dump_window_dir;
    extern int port_gpu_write_png(const char *, const u8 *, int, int);
    extern void port_mkdir(const char *);
    if (W <= 0 || H <= 0) return;
    u8 *px8 = (u8 *)SDL_malloc((size_t)W * H * 7);
    if (!px8) return;
    char path[512];
    u8 *flip = px8 + (size_t)W * H * 4;
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px8);   /* (RGBA: the one format GL ES must read) */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) memcpy(flip + ((size_t)y * W + x) * 3, px8 + ((size_t)(H - 1 - y) * W + x) * 4, 3);
    port_mkdir(port_dump_window_dir);
    snprintf(path, sizeof path, "%s/window_%06d%s.png", port_dump_window_dir, port_frame, suffix);
    port_gpu_write_png(path, flip, W, H);
    SDL_free(px8);
}
/* PORT_DUMP_POST_VARIANTS=1 with --dump-window (testing): the same frame also through every --crt / --aa fxaa
   combination, window_NNNNNN_crtC_aaA.png, so the options can be compared on one game state */
static void blit(GLuint tex, float u0, float v0, float u1, float v1, int dh, int W, int H, int tw, int th, int lines);
/* Debug aid: writes the same frame with several picture filters. */
static void dump_post_variants(GLuint tex, float u0, float v0, float u1, float v1, int dh, int W, int H, int tw, int th,
                               int lines) {
    static int on = -1;
    if (on < 0) on = getenv("PORT_DUMP_POST_VARIANTS") != 0;
    if (!on || !dump_window_due() || !pprog || !fxprog) return;
    int sc = port_crt, sa = port_aa;
    for (int c = 0; c <= 3; c++)
        for (int a = 0; a <= 1; a++) {
            char suf[32];
            port_crt = c;
            port_aa = a;
            p_glClear(GL_COLOR_BUFFER_BIT);
            blit(tex, u0, v0, u1, v1, dh, W, H, tw, th, lines);
            snprintf(suf, sizeof suf, "_crt%d_aa%d", c, a);
            dump_window(W, H, suf);
        }
    port_crt = sc;
    port_aa = sa;
    p_glClear(GL_COLOR_BUFFER_BIT);
}
/* Draws the overlays (frame counter, messages, touch buttons) and shows the frame. */
static void overlay_swap(int W, int H) {
    extern const unsigned char *port_fps_overlay(int, int *, int *, int *);
    extern const unsigned char *port_subs_overlay(int, int, int *, int *, int *);
    extern int port_subs_margin(int);
    int w = 0,
        h = 0,
        changed = 0;
    const unsigned char *px = W > 0 && H > 0 ? port_fps_overlay(img_h, &w, &h, &changed) : 0;
    if (px && oprog) overlay_draw(&fps_tex, px, w, h, changed, img_x + h / 4, img_y + h / 4, W, H);
    px = W > 0 && H > 0 ? port_subs_overlay(img_w, img_h, &w, &h, &changed) : 0;
    if (px && oprog)
        overlay_draw(&subs_tex, px, w, h, changed, img_x + (img_w - w) / 2, img_y + img_h - h - port_subs_margin(img_h),
                     W, H);
    {   /* the achievements screen (runtime/ach_menu.c), over the whole picture */
        extern const unsigned char *port_am_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        int x, y, dw, dh;
        px = W > 0 && H > 0 ? port_am_overlay(img_w, img_h, &w, &h, &changed, &x, &y, &dw, &dh) : 0;
        if (px && oprog) overlay_draw_sized(&am_tex, px, w, h, changed, img_x + x, img_y + y, dw, dh, W, H);
    }
    {   /* the Check Tracker (runtime/fuzzy_tracker.c), at the right of the picture */
        extern const unsigned char *port_tracker_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        static OverlayTex tracker_tex;
        int x, y, dw, dh;
        px = W > 0 && H > 0 ? port_tracker_overlay(img_w, img_h, &w, &h, &changed, &x, &y, &dw, &dh) : 0;
        if (px && oprog) {
            extern void port_tracker_placed(int, int, int, int);
            overlay_draw_sized(&tracker_tex, px, w, h, changed, img_x + x, img_y + y, dw, dh, W, H);
            port_tracker_placed(img_x + x, img_y + y, dw, dh);
        }
    }
    {   /* the Steam achievement pop-up (runtime/ach_toast.c) */
        extern const unsigned char *port_toast_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        int x, y, dw, dh;
        px = W > 0 && H > 0 ? port_toast_overlay(img_w, img_h, &w, &h, &changed, &x, &y, &dw, &dh) : 0;
        if (px && oprog) overlay_draw_sized(&toast_tex, px, w, h, changed, img_x + x, img_y + y, dw, dh, W, H);
    }
    if (dump_window_due()) dump_window(W, H, "");
    port_window_gl_swap();
}
/* Starts showing a frame: window size and queued work. */
static int present_begin(int *W, int *H) {
    if (!gl_ready || !port_window) return 0;
    submit();
    *W = *H = 0;
    port_window_gl_size(W, H);
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glDisable(GL_SCISSOR_TEST);
    p_glDisable(GL_BLEND);
    p_glViewport(0, 0, *W, *H);
    p_glClearColor(0, 0, 0, 1);
    p_glClear(GL_COLOR_BUFFER_BIT);
    return 1;
}
/* GL renderer: shows the game's picture in the window. */
static int gl_present(int dx, int dy, int dw, int dh, int masked) {
    int W, H;
    if (!present_begin(&W, &H)) return 0;
    if (W > 0 && H > 0 && !masked) {
        dump_post_variants(vram_tex, dx / 1024.0f, dy / 512.0f, (dx + dw) / 1024.0f, (dy + dh) / 512.0f, dh, W, H,
                           1024 * R, 512 * R, dh);
        blit(vram_tex, dx / 1024.0f, dy / 512.0f, (dx + dw) / 1024.0f, (dy + dh) / 512.0f, dh, W, H, 1024 * R, 512 * R,
             dh);
    }
    overlay_swap(W, H);
    return 1;
}
/* GL renderer: shows the wide picture in the window. */
static int gl_ws_present(int wx, int wy, int w, int h) {
    extern int port_window_fit_wide;
    int W, H;
    if (!wide_fbo || !present_begin(&W, &H)) return 0;
    port_window_fit_wide = 1;
    if (W > 0 && H > 0) {
        dump_post_variants(wide_tex, wx / 2048.0f, wy / 512.0f, (wx + w) / 2048.0f, (wy + h) / 512.0f, h, W, H,
                           2048 * R, 512 * R, h);
        blit(wide_tex, wx / 2048.0f, wy / 512.0f, (wx + w) / 2048.0f, (wy + h) / 512.0f, h, W, H, 2048 * R, 512 * R, h);
    }
    port_window_fit_wide = 0;
    overlay_swap(W, H);
    bound_wide = -1;
    return 1;
}
/* the 24-bit display mode (the MDEC movies): the frame gpu.c read out of VRAM as RGB8 goes to its own texture and
   is blitted the same way.  The software path hands it to an SDL_Renderer instead (port_window_frame); here that
   renderer would be a second device on the window that already has the GL context (on Windows a Direct3D one),
   and the picture ends up in whichever surface the compositor shows last.  Until this the movies were blank on the
   Windows build with the OpenGL renderer. */
static GLuint frame_tex;
static int frame_w, frame_h;
/* GL renderer: shows a 24-bit picture (movies). */
static int gl_present_rgb(const gpu_u8 *rgb, int w, int h) {
    int W, H;
    if (!present_begin(&W, &H)) return 0;
    if (W > 0 && H > 0 && w > 0 && h > 0) {
        if (!frame_tex) {
            p_glGenTextures(1, &frame_tex);
            p_glBindTexture(GL_TEXTURE_2D, frame_tex);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        } else
            p_glBindTexture(GL_TEXTURE_2D, frame_tex);
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (w != frame_w || h != frame_h) {
            /* (an HD frame, --lrg-videos: smoothed when scaled; the disc's 320 wide: sharp pixels) */
            GLint f = w > 640 ? GL_LINEAR : GL_NEAREST;
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
            p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
            frame_w = w;
            frame_h = h;
        } else
            p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, rgb);
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        extern int port_window_fit_w;
        port_window_fit_w = h > 512 ? w : 0;       /* (--lrg-videos: its own shape) */
        blit(frame_tex, 0.0f, 0.0f, 1.0f, 1.0f, h, W, H, w, h, 0);   /* (no FXAA on a movie; CRT lines: 240) */
        port_window_fit_w = 0;
    }
    overlay_swap(W, H);
    return 1;
}

/* --dump-frames with --internal-res N > 1: the display area (15-bit mode, VRAM or wide plane) at the internal
   resolution, as RGB8 (rgb holds w * R x h * R pixels); 0 = done, -1 = not available */
int port_gl_frame_hd(gpu_u8 *rgb, int x, int y, int w, int h, int wide, int *ow, int *oh) {
    if (!gl_ready || R == 1 || (wide && !wide_fbo)) return -1;
    submit();
    bind_target(wide);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    *ow = w * R;
    *oh = h * R;
    /* (RGBA: OpenGL ES reads nothing as RGB, the pictures came out black) */
    p_glReadPixels(x * R, y * R, w * R, h * R, GL_RGBA, GL_UNSIGNED_BYTE, stage8);
    for (int i = 0, n = *ow * *oh; i < n; i++) memcpy(rgb + 3 * i, stage8 + 4 * i, 3);
    bind_vram_fbo();
    return 0;
}

/* ------------------------------------------------------------------ --fps: snapshots and work targets
   gpu.c (hfr.inc) records every vblank's drawing operations and replays the displayed one with interpolated vertices
   for the in-between presents.  The GL side only keeps copies of the VRAM texture (and the wide plane) as they were
   when each record started (one per record slot), and the work targets a replay draws into: while a replay runs,
   vram_tex / fbo (wide_tex / wide_fbo) are the work targets, so every backend function, the presents and the
   readbacks see the replayed frame.  Nothing here runs without --fps. */
#define HFR_SLOTS 4
static GLuint snapV[HFR_SLOTS], snapVfbo[HFR_SLOTS], snapW[HFR_SLOTS], snapWfbo[HFR_SLOTS];
static GLuint workV, workVfbo, workW, workWfbo, sv_tex, sv_fbo, sv_wtex, sv_wfbo;
static int sv_dirty[5];
/* work_gen: the snapshot the work targets hold, apart from what its replays drew */
static unsigned snap_gen[HFR_SLOTS], snap_seq, work_gen;
static void *hfr_fence;                                       /* the GPU work of the last replay */
/* a snapshot or work target the GPU had no memory for (6x/8x: 216 / 384 MiB each with the wide plane): --fps stops
   interpolating instead of drawing from an empty target */
static int hfr_oom;
/* Creates a texture with its frame buffer; returns 0 on failure. */
static void new_target(int w, int h, GLuint *tex, GLuint *fb) {
    while (p_glGetError() != GL_NO_ERROR) {}
    p_glGenTextures(1, tex);
    p_glBindTexture(GL_TEXTURE_2D, *tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w * R, h * R, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    if (p_glGetError() != GL_NO_ERROR && !hfr_oom) {
        hfr_oom = 1;
        port_printf("[gpu] OpenGL: no memory for the --fps copies at %dx: in-between frames off\n", R);
    }
    p_glGenFramebuffers(1, fb);
    p_glBindFramebuffer(GL_FRAMEBUFFER, *fb);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
    bound_wide = -1;
}
/* the whole of framebuffer src into texture dst (w x h PS1 pixels) */
static void copy_target(GLuint src_fb, GLuint dst_tex, int w, int h) {
    p_glBindFramebuffer(GL_FRAMEBUFFER, src_fb);
    p_glBindTexture(GL_TEXTURE_2D, dst_tex);
    p_glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w * R, h * R);
    bound_wide = -1;
}
/* a record starts in slot: keep the targets as they are now */
void port_gl_hfr_snap(int slot) {
    if (!gl_ready || slot < 0 || slot >= HFR_SLOTS || hfr_swapped || hfr_oom) return;
    submit();
    if (!snapV[slot]) new_target(1024, 512, &snapV[slot], &snapVfbo[slot]);
    copy_target(fbo, snapV[slot], 1024, 512);
    if (wide_fbo) {
        if (!snapW[slot]) new_target(2048, 512, &snapW[slot], &snapWfbo[slot]);
        copy_target(wide_fbo, snapW[slot], 2048, 512);
    }
    snap_gen[slot] = ++snap_seq;
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    bind_vram_fbo();
}
/* a replay of the record of slot begins: the work targets get its snapshot and stand in for the real ones; 0 = no
   snapshot. wr: the n rectangles (x1 y1 x2 y2 wide, inclusive) the record's replay writes, n < 0 = not known.  When the
   work targets already hold this snapshot (the presents before replayed the same record), only those rectangles are
   copied back: at 4x internal resolution the whole VRAM is 32 MB, the display area about a seventh of it. */
int port_gl_hfr_begin(int slot, const short (*wr)[5], int n) {
    if (!gl_ready || slot < 0 || slot >= HFR_SLOTS || !snapV[slot] || hfr_swapped || (wide_fbo && !snapW[slot])
        || hfr_oom)
        return 0;
    submit();
    if (!workV) {
        new_target(1024, 512, &workV, &workVfbo);
        work_gen = 0;
    }
    if (wide_fbo && !workW) {
        new_target(2048, 512, &workW, &workWfbo);
        work_gen = 0;
    }
    if (hfr_oom) {
        p_glBindTexture(GL_TEXTURE_2D, vram_tex);
        bind_vram_fbo();
        return 0;
    }
    if (n >= 0 && work_gen && work_gen == snap_gen[slot]) {
        for (int i = 0; i < n; i++) {
            int wide = wr[i][4],
                x = wr[i][0],
                y = wr[i][1],
                w = wr[i][2] - x + 1,
                h = wr[i][3] - y + 1;
            if (w <= 0 || h <= 0 || (wide && !wide_fbo)) continue;
            p_glBindFramebuffer(GL_FRAMEBUFFER, wide ? snapWfbo[slot] : snapVfbo[slot]);
            p_glBindTexture(GL_TEXTURE_2D, wide ? workW : workV);
            p_glCopyTexSubImage2D(GL_TEXTURE_2D, 0, x * R, y * R, x * R, y * R, w * R, h * R);
        }
        bound_wide = -1;
    } else {
        copy_target(snapVfbo[slot], workV, 1024, 512);
        if (wide_fbo) copy_target(snapWfbo[slot], workW, 2048, 512);
        work_gen = n >= 0 ? snap_gen[slot] : 0;
    }
    sv_tex = vram_tex;
    sv_fbo = fbo;
    sv_wtex = wide_tex;
    sv_wfbo = wide_fbo;
    sv_dirty[0] = dirty_any;
    sv_dirty[1] = dirty_x1;
    sv_dirty[2] = dirty_y1;
    sv_dirty[3] = dirty_x2;
    sv_dirty[4] = dirty_y2;
    vram_tex = workV;
    fbo = workVfbo;
    if (wide_fbo) {
        wide_tex = workW;
        wide_fbo = workWfbo;
    }
    dirty_any = 0;
    bound_wide = -1;
    hfr_swapped = 1;
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    bind_vram_fbo();
    return 1;
}
/* Ends the drawing of an extra in-between frame and restores the real targets. */
void port_gl_hfr_end(void) {
    if (!hfr_swapped) return;
    submit();
    vram_tex = sv_tex;
    fbo = sv_fbo;
    wide_tex = sv_wtex;
    wide_fbo = sv_wfbo;
    dirty_any = sv_dirty[0];
    dirty_x1 = sv_dirty[1];
    dirty_y1 = sv_dirty[2];
    dirty_x2 = sv_dirty[3];
    dirty_y2 = sv_dirty[4];
    hfr_swapped = 0;
    bound_wide = -1;
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    bind_vram_fbo();
}
/* after a replay: a fence behind its GPU work, then wait for it until timeout_us has passed (0 = only look).  1 = the
   GPU has finished it, 0 = not yet (the fence stays: port_gl_hfr_busy), -1 = no fences on this context */
int port_gl_hfr_fence(unsigned long long timeout_us) {
    if (!gl_ready || !p_glFenceSync) return -1;
    submit();
    if (hfr_fence) p_glDeleteSync(hfr_fence);
    hfr_fence = p_glFenceSync(0x9117 /* GL_SYNC_GPU_COMMANDS_COMPLETE */, 0);
    if (!hfr_fence) return -1;
    GLenum r = p_glClientWaitSync(hfr_fence, 1 /* GL_SYNC_FLUSH_COMMANDS_BIT */, timeout_us * 1000ull);
    if (r == 0x911D /* GL_WAIT_FAILED */) {
        p_glDeleteSync(hfr_fence);
        hfr_fence = 0;
        return -1;
    }
    if (r == 0x911B /* GL_TIMEOUT_EXPIRED */) return 0;
    p_glDeleteSync(hfr_fence);
    hfr_fence = 0;
    return 1;
}
/* 1 = the GPU is still on the last replay (its fence has not signalled) */
int port_gl_hfr_busy(void) {
    if (!gl_ready || !hfr_fence) return 0;
    GLenum r = p_glClientWaitSync(hfr_fence, 0, 0);
    if (r == 0x911B /* GL_TIMEOUT_EXPIRED */) return 1;
    p_glDeleteSync(hfr_fence);
    hfr_fence = 0;
    return 0;
}

/* ------------------------------------------------------------------ start / stop */
static int gl_start(void) {
    if (port_window_gl_start() < 0) return -1;
    if (gl_load() < 0) return -1;
    const char *ren = (const char *)p_glGetString(GL_RENDERER),
                *ver = (const char *)p_glGetString(GL_VERSION);
    port_printf("[gpu] OpenGL: %s, %s, GLSL %s%s%s\n", ren ? ren : "?", ver ? ver : "?",
                p_glGetString(GL_SHADING_LANGUAGE_VERSION) ? (const char *)p_glGetString(GL_SHADING_LANGUAGE_VERSION)
                                                           : "?",
                p_glTextureBarrier ? ", texture barrier" : "", p_glFenceSync ? ", fences" : "");
    gl_es = ver && !strncmp(ver, "OpenGL ES", 9);
    R = port_internal_res < 1 ? 1 : port_internal_res > PORT_MAX_INTERNAL_RES ? PORT_MAX_INTERNAL_RES : port_internal_res;
    if (port_aa == 2) {    /* --aa ssaa: twice the internal resolution, averaged down to the window by the final pass */
        R = R * 2 > PORT_MAX_INTERNAL_RES ? PORT_MAX_INTERNAL_RES : R * 2;
        port_printf("[gpu] OpenGL: SSAA, drawn at %dx\n", R);
        port_internal_res = R;
    }
    {
        GLint max_tex = 0;
        p_glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_tex);
        while (R > 1 && 2048 * R > max_tex) R--;
        if (R != port_internal_res)
            port_printf("[gpu] OpenGL: internal resolution %dx (asked %dx)\n", R, port_internal_res);
        port_internal_res = R;
    }
    /* the host staging buffers (130 + 256 MiB at 8x) and, above 4x, the GPU targets (VRAM 72 / 128 MiB and wide plane
       144 / 256 MiB at 6x / 8x, allocated together as a probe): where one does not fit (a failed malloc,
       GL_OUT_OF_MEMORY when the driver allocates at once) the next lower factor is tried, 8 -> 6 -> 4 */
    for (;;) {
        extern int port_widescreen;
        int ok;
        stage = (u16 *)SDL_malloc((size_t)2048 * 512 * (R * R + 1) * 2);
        stage8 = (u8 *)SDL_malloc((size_t)2048 * 512 * R * R * 4);
        ok = stage && stage8;
        if (ok && R > 4) {
            GLuint t[2] = { 0, 0 };
            while (p_glGetError() != GL_NO_ERROR) {}
            p_glGenTextures(2, t);
            for (int i = 0; i < (port_widescreen ? 2 : 1) && ok; i++) {
                p_glBindTexture(GL_TEXTURE_2D, t[i]);
                p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (i ? 2048 : 1024) * R, 512 * R, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                               0);
                ok = p_glGetError() == GL_NO_ERROR;
            }
            for (int i = 0; i < 2; i++) {   /* freed by a 1x1 image: glDeleteTextures is no import of the wasm2c build */
                p_glBindTexture(GL_TEXTURE_2D, t[i]);
                p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
            }
            p_glBindTexture(GL_TEXTURE_2D, 0);
            while (p_glGetError() != GL_NO_ERROR) {}
        }
        if (ok || R == 1) break;
        SDL_free(stage);
        SDL_free(stage8);
        stage = 0;
        stage8 = 0;
        R = R > 6 ? 6 : R - 1;
        port_printf("[gpu] OpenGL: out of memory, internal resolution %dx\n", R);
        port_internal_res = R;
    }
    if (R > 1) port_printf("[gpu] OpenGL: internal resolution %dx (%dx%d VRAM)\n", R, 1024 * R, 512 * R);
    if (!stage || !stage8) return -1;
    if (!vtx) vtx = (GVtx *)SDL_malloc(sizeof(GVtx) * MAX_VTX);
    if (!ops) ops = (Op *)SDL_malloc(sizeof(Op) * MAX_OPS);
    if (!vtx || !ops) return -1;
    {   /* the fragment shader, after pclut(): the port-only CLUT (gpu_backend.h PORT_CLUT_Y) as constants */
        /* a binary search (8 comparisons), not a chain of 208 ifs: Mesa's llvmpipe returned a wrong constant past row 8
           of a long chain (the custom rows 9..12 came out as one flat colour) */
        static char fs_full[sizeof fs_src + 96 * PORT_CLUT_ROWS * 16];   /* i = 16 * row + index (GpuTex.cx + index) */
        int n = snprintf(fs_full, sizeof fs_full, "float pclut(float i) {\n");
        n += pclut_tree(fs_full + n, (int)sizeof fs_full - n, 0, PORT_CLUT_ROWS * 16);
        n += snprintf(fs_full + n, sizeof fs_full - n, "}\n");
        snprintf(fs_full + n, sizeof fs_full - n, "%s", fs_src);
        prog = link(vs_src, fs_full, "gpu");
    }
    bprog = link(bvs_src, bfs_src, "blit");
    oprog = link(bvs_src, ofs_src, "overlay");
    int all_passes = getenv("PORT_DUMP_POST_VARIANTS") != 0;   /* (testing: dump_post_variants) */
    if (port_aa == 1 || all_passes) {
        fxprog = link(bvs_src, fxfs_src, "fxaa");
        if (fxprog) {
            p_glUseProgram(fxprog);
            p_glUniform1i(p_glGetUniformLocation(fxprog, "u_img"), 0);
            fx_rect = p_glGetUniformLocation(fxprog, "u_rect");
            fx_px = p_glGetUniformLocation(fxprog, "u_px");
            p_glUniform1f(p_glGetUniformLocation(fxprog, "u_res"), (float)R);
        }
    }
    if (port_aa || port_crt || all_passes) {
        pprog = link(bvs_src, pfs_src, "post");
        if (pprog) {
            p_glUseProgram(pprog);
            p_glUniform1i(p_glGetUniformLocation(pprog, "u_img"), 0);
            pp_mode = p_glGetUniformLocation(pprog, "u_mode");
            pp_rect = p_glGetUniformLocation(pprog, "u_rect");
            pp_px = p_glGetUniformLocation(pprog, "u_px");
            pp_out = p_glGetUniformLocation(pprog, "u_out");
        }
        if (!pprog || (port_aa == 1 && !fxprog)) port_printf("[gpu] OpenGL: graphics options unavailable\n");
        if (!pprog) fxprog = 0;
    }
    if (!prog || !bprog) return -1;
    p_glUseProgram(prog);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_vram"), 0);
    u_tex = p_glGetUniformLocation(prog, "u_tex");
    u_pass = p_glGetUniformLocation(prog, "u_pass");
    u_tw = p_glGetUniformLocation(prog, "u_tw");
    u_setmask = p_glGetUniformLocation(prog, "u_setmask");
    u_hw = p_glGetUniformLocation(prog, "u_hw");
    p_glUniform1f(u_hw, 512.0f);
    u_reps = p_glGetUniformLocation(prog, "u_reps");
    p_glUniform1i(p_glGetUniformLocation(prog, "u_filt"), port_tex_filter);
    u_repr = p_glGetUniformLocation(prog, "u_repr");
    p_glUniform1i(p_glGetUniformLocation(prog, "u_rep"), 1);
    p_glUniform1f(p_glGetUniformLocation(prog, "u_half"), (R / 2 + 0.5f) / R);
    if (R > 1) p_glLineWidth((float)R);
    p_glUseProgram(bprog);
    bu_vram = p_glGetUniformLocation(bprog, "u_vram");
    p_glUniform1i(bu_vram, 0);
    /* VRAM: RGBA8, nearest, uploaded from the mirror (whatever LoadImage wrote before the backend started) */
    p_glGenTextures(1, &vram_tex);
    p_glBindTexture(GL_TEXTURE_2D, vram_tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    if (gl_es)
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1024 * R, 512 * R, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    else
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1024 * R, 512 * R, 0, GL_RGBA, GL_UNSIGNED_SHORT_1_5_5_5_REV,
                       R == 1 ? port_vram() : 0);
    if (R > 1 || gl_es) {
        memcpy(stage, port_vram(), 1024 * 512 * 2);
        upload_stage(0, 0, 1024, 512);
    }
    p_glGenFramebuffers(1, &fbo);
    p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, vram_tex, 0);
    GLenum fb_status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (fb_status != GL_FRAMEBUFFER_COMPLETE) {
        port_printf("[gpu] OpenGL: VRAM framebuffer incomplete (0x%x)\n", (unsigned)fb_status);
        return -1;
    }
    {
        extern int port_widescreen;
        if (port_widescreen) {
            static const u16 zero[2048 * PORT_MAX_INTERNAL_RES];
            p_glGenTextures(1, &wide_tex);
            p_glBindTexture(GL_TEXTURE_2D, wide_tex);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2048 * R, 512 * R, 0, GL_RGBA,
                           gl_es ? GL_UNSIGNED_BYTE : GL_UNSIGNED_SHORT_1_5_5_5_REV, 0);
            for (int y = 0; y < 512 * R; y++) tex_put_words(0, y, 2048 * R, 1, zero);
            p_glGenFramebuffers(1, &wide_fbo);
            p_glBindFramebuffer(GL_FRAMEBUFFER, wide_fbo);
            p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, wide_tex, 0);
            if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                port_printf("[gpu] OpenGL: widescreen framebuffer incomplete: 4:3 only\n");
                wide_fbo = 0;
                port_widescreen = 0;
            }
            p_glBindTexture(GL_TEXTURE_2D, vram_tex);
            p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        }
    }
    p_glGenBuffers(1, &vbo);
    p_glEnableVertexAttribArray(0);
    p_glEnableVertexAttribArray(1);
    p_glEnableVertexAttribArray(2);
    p_glEnableVertexAttribArray(3);
    p_glEnableVertexAttribArray(4);
    p_glDisable(GL_DEPTH_TEST);
    p_glDisable(GL_CULL_FACE);
    p_glDisable(GL_DITHER);
    p_glColorMask(1, 1, 1, 1);
    GLenum err = p_glGetError();
    if (err) port_printf("[gpu] OpenGL: error 0x%x during setup\n", (unsigned)err);
    gl_ready = 1;
    if (port_shader_preview) sh_preview_run();   /* (writes the picture and exits) */
    return 0;
}
/* Frees everything the GL renderer created. */
static void gl_stop(void) {
    if (!gl_ready) return;
    if (hfr_fence) {
        p_glDeleteSync(hfr_fence);
        hfr_fence = 0;
    }
    if (port_verbose)
        port_printf("[gpu] OpenGL: %llu draw calls, %llu list operations, %llu texture barriers, "
                    "%llu VRAM uploads (%llu K texels), %llu readbacks, %llu model textures in %d frames\n",
                    stat_draws, stat_ops, stat_barriers, stat_ups, stat_up_px >> 10, stat_reads, stat_models, port_frame);
    gl_ready = 0;
}

const GpuBackend port_gpu_gl = { "OpenGL", gl_start, gl_stop, gl_tri, gl_rect, gl_line, gl_fill, gl_copy,
                                 gl_vram_written, gl_vram_read, gl_list_end, gl_present, gl_present_rgb,
                                 gl_ws_fill, gl_ws_copy_down, gl_ws_upload, gl_ws_read, gl_ws_present };
