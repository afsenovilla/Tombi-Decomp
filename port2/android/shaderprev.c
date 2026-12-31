/* libtombishader.so: the Android launcher's RetroArch shader previews (docs/PORT.md "RetroArch shaders").
 *
 * The port's own preset engine (shims/gpu_gl_shader.inc, the code the game draws with) compiled on its own, on an
 * OpenGL ES 3 pbuffer context of the launcher process: a native frame of the user's game in, the preset's picture
 * out, as the PC launcher's previews (`--shader-preview`), without starting the game.  The source frame is made once
 * by the game itself (TombiActivity, the same debug-select frame as on PC).  JNI: ShaderPreview.render;
 * port2/android/render/render.py builds it for the PC (Mesa EGL) for the launcher render test. */
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ANDROID__
#include <android/log.h>
#define TOMBI_SHADER_JNI 1
#endif
#ifdef TOMBI_SHADER_JNI   /* (also the PC build port2/android/render/render.py loads into the launcher's render test) */
#include <jni.h>
#endif

typedef unsigned char u8;
#define p_glActiveTexture glActiveTexture
#define p_glAttachShader glAttachShader
#define p_glBindBuffer glBindBuffer
#define p_glBindFramebuffer glBindFramebuffer
#define p_glBindTexture glBindTexture
#define p_glBufferData glBufferData
#define p_glCheckFramebufferStatus glCheckFramebufferStatus
#define p_glClear glClear
#define p_glClearColor glClearColor
#define p_glCompileShader glCompileShader
#define p_glCreateProgram glCreateProgram
#define p_glCreateShader glCreateShader
#define p_glDisable glDisable
#define p_glDisableVertexAttribArray glDisableVertexAttribArray
#define p_glDrawArrays glDrawArrays
#define p_glEnable glEnable
#define p_glEnableVertexAttribArray glEnableVertexAttribArray
#define p_glFramebufferTexture2D glFramebufferTexture2D
#define p_glGenBuffers glGenBuffers
#define p_glGenFramebuffers glGenFramebuffers
#define p_glGenTextures glGenTextures
#define p_glGenerateMipmap glGenerateMipmap
#define p_glGetAttribLocation glGetAttribLocation
#define p_glGetError glGetError
#define p_glGetProgramInfoLog glGetProgramInfoLog
#define p_glGetProgramiv glGetProgramiv
#define p_glGetShaderInfoLog glGetShaderInfoLog
#define p_glGetShaderiv glGetShaderiv
#define p_glGetUniformLocation glGetUniformLocation
#define p_glGetString glGetString
#define p_glLinkProgram glLinkProgram
#define p_glPixelStorei glPixelStorei
#define p_glReadPixels glReadPixels
#define p_glShaderSource glShaderSource
#define p_glTexImage2D glTexImage2D
#define p_glTexParameteri glTexParameteri
#define p_glUniform1f glUniform1f
#define p_glUniform1i glUniform1i
#define p_glUniform2f glUniform2f
#define p_glUniform4f glUniform4f
#define p_glUniformMatrix4fv glUniformMatrix4fv
#define p_glUseProgram glUseProgram
#define p_glVertexAttrib4f glVertexAttrib4f
#define p_glVertexAttribPointer glVertexAttribPointer
#define p_glViewport glViewport
#define p_glBindAttribLocation glBindAttribLocation

static int gl_es = 1;
static GLuint bprog, vbo, vram_tex;   /* (vram_tex: the port binds it back after a shader frame; 0 here) */
static char *log_out;
static size_t log_cap, log_len;
/* Writes to Android's log. */
static void port_printf(const char *fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
#ifdef __ANDROID__
    __android_log_write(ANDROID_LOG_INFO, "tombishader", b);
#endif
    if (log_out && log_len + 1 < log_cap) {
        size_t n = strlen(b);
        if (n > log_cap - 1 - log_len) n = log_cap - 1 - log_len;
        memcpy(log_out + log_len, b, n);
        log_len += n;
        log_out[log_len] = 0;
    }
}
/* what gpu_gl.c gives the .inc in the port */
const char *port_shader_path, *port_shader_preview;
char port_shader_params[32][96];
int port_n_shader_params;
/* a preset's LUT pictures (PNG): Android decodes them (ShaderPreview.png, BitmapFactory); elsewhere (the PC test)
   whoever links this file sets tombi_shader_png */
#ifdef TOMBI_SHADER_JNI
static JNIEnv *jenv;
/* Reads a PNG with Android's own decoder. */
unsigned char *port_png_rgba(const char *path, int *w, int *h) {
    JNIEnv *env = jenv;
    if (!env) return 0;
    jclass k = (*env)->FindClass(env, "io/github/tombi/port/ShaderPreview");
    jmethodID m = k ? (*env)->GetStaticMethodID(env, k, "png", "(Ljava/lang/String;)[I") : 0;
    if (!m) { (*env)->ExceptionClear(env); return 0; }
    jstring js = (*env)->NewStringUTF(env, path);
    jintArray a = (jintArray)(*env)->CallStaticObjectMethod(env, k, m, js);
    (*env)->DeleteLocalRef(env, js);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return 0; }
    if (!a) return 0;
    jsize n = (*env)->GetArrayLength(env, a);
    jint *px = (*env)->GetIntArrayElements(env, a, 0);
    unsigned char *o = 0;
    if (n >= 2 && px[0] > 0 && px[1] > 0 && (jlong)px[0] * px[1] + 2 == n && (o = malloc((size_t)px[0] * px[1] * 4))) {
        *w = px[0]; *h = px[1];
        for (jsize i = 2; i < n; i++) {   /* ARGB -> R, G, B, A */
            unsigned c = (unsigned)px[i];
            unsigned char *d = o + (size_t)(i - 2) * 4;
            d[0] = c >> 16; d[1] = c >> 8; d[2] = c; d[3] = c >> 24;
        }
    }
    (*env)->ReleaseIntArrayElements(env, a, px, JNI_ABORT);
    (*env)->DeleteLocalRef(env, a);
    return o;
}
#else
unsigned char *(*tombi_shader_png)(const char *path, int *w, int *h);
/* Reads a PNG with the decoder that the PC test gives. */
unsigned char *port_png_rgba(const char *path, int *w, int *h) { return tombi_shader_png ? tombi_shader_png(path, w, h) : 0; }
#endif
/* Not used here: always fails. */
int port_gpu_write_png(const char *p, const u8 *rgb, int w, int h) { (void)p; (void)rgb; (void)w; (void)h; return -1; }
/* Draws to the default surface: there is no VRAM here. */
static void __attribute__((unused)) bind_vram_fbo(void) { glBindFramebuffer(GL_FRAMEBUFFER, 0); }
/* Draws a textured rectangle. */
static void quad_draw(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1) {
    float q[24] = { x0, y1, u0, v0,  x1, y1, u1, v0,  x0, y0, u0, v1,   x1, y1, u1, v0,  x1, y0, u1, v1,  x0, y0, u0, v1 };
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (const void *)0);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 16, (const void *)8);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}
#include "../shims/gpu_gl_shader.inc"

/* the port's window blit (gpu_gl.c bvs_src / bfs_src, as its ES compile() prefixes them) */
static GLuint blit_program(void) {
    static const char *vs = "#version 100\nprecision highp float;\nprecision highp int;\n"
        "attribute vec2 a_pos; attribute vec2 a_uv; varying vec2 v_uv;\n"
        "void main() { gl_Position = vec4(a_pos, 0.0, 1.0); v_uv = a_uv; }\n";
    static const char *fs = "#version 100\nprecision highp float;\nprecision highp int;\n"
        "uniform sampler2D u_vram; varying vec2 v_uv;\n"
        "void main() { gl_FragColor = vec4(texture2D(u_vram, v_uv).rgb, 1.0); }\n";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    glShaderSource(v, 1, &vs, 0); glCompileShader(v);
    glShaderSource(f, 1, &fs, 0); glCompileShader(f);
    glAttachShader(p, v); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glBindAttribLocation(p, 2, "a_uv");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    return ok ? p : 0;
}

/* the .inc's state back to "nothing loaded" (each preview: its own context, so no GL object outlives it) */
static void sh_reset(void) {
    free(shp); shp = 0;
    free(sh_kv); sh_kv = 0;
    n_sh_kv = sh_file = sh_files = sh_n = sh_state = n_sh_par = n_sh_lut = 0;
    memset(sh_par, 0, sizeof sh_par);
    memset(sh_lut, 0, sizeof sh_lut);
    memset(sh_hist, 0, sizeof sh_hist); memset(sh_hist_fbo, 0, sizeof sh_hist_fbo);
    memset(sh_hist_w, 0, sizeof sh_hist_w); memset(sh_hist_h, 0, sizeof sh_hist_h);
    sh_hist_n = sh_hist_cur = sh_use_prev = 0;
    sh_frame = 0;
    sh_vbo = sh_win_fbo = sl_black = 0;
}

/* preset (NULL / "": the frame as it is), params "NAME=VALUE;..." -> out (W x H RGBA, top row first).
   0 = drawn through the preset; 1 = drawn without it (the preset failed: log says why); -1 = no OpenGL ES 3. */
int tombi_shader_render(const char *preset, const char *params, const u8 *rgba, int w, int h, u8 *out, int W, int H,
                        char *log, int logcap) {
    log_out = log; log_cap = (size_t)logcap; log_len = 0;
    if (log && logcap > 0) log[0] = 0;
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d == EGL_NO_DISPLAY || !eglInitialize(d, 0, 0)) { port_printf("[shader] no EGL display\n"); return -1; }
    eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint ca[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, 0x40 /* EGL_OPENGL_ES3_BIT */,
                          EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(d, ca, &cfg, 1, &n) || n < 1) { port_printf("[shader] no EGL config\n"); return -1; }
    const EGLint sa[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
    const EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLSurface s = eglCreatePbufferSurface(d, cfg, sa);
    EGLContext c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, xa);
    if (s == EGL_NO_SURFACE || c == EGL_NO_CONTEXT || !eglMakeCurrent(d, s, s, c)) {
        port_printf("[shader] no OpenGL ES 3 context\n");
        if (c != EGL_NO_CONTEXT) eglDestroyContext(d, c);
        if (s != EGL_NO_SURFACE) eglDestroySurface(d, s);
        return -1;
    }
    sh_reset();
    bprog = blit_program();
    glGenBuffers(1, &vbo);
    port_n_shader_params = 0;
    for (const char *p = params ? params : ""; *p && port_n_shader_params < 32;) {
        const char *e = strchr(p, ';');
        size_t l = e ? (size_t)(e - p) : strlen(p);
        if (l > 0 && l < 96 && memchr(p, '=', l)) {
            memcpy(port_shader_params[port_n_shader_params], p, l);
            port_shader_params[port_n_shader_params++][l] = 0;
        }
        p += l + (e ? 1 : 0);
    }
    port_shader_path = preset && *preset ? preset : 0;
    int rc = 1;
    GLuint t = sh_new_tex(0, GL_CLAMP_TO_EDGE), wt = 0;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    int ow = 0, oh = 0, of = 0;
    if (!sh_target(&wt, &sh_win_fbo, &ow, &oh, &of, W, H, GL_RGBA8)) port_printf("[shader] preview: no target\n");
    else {   /* as the port's sh_preview_run */
        glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
        glViewport(0, 0, W, H);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        if (port_shader_path && sh_present(t, 0, 0, 1, 1, h, W, H, w, h, h, W, H)) rc = 0;
        else {
            glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
            glViewport(0, 0, W, H);
            glBindTexture(GL_TEXTURE_2D, t);
            glUseProgram(bprog);
            quad_draw(-1, -1, 1, 1, 0, 0, 1, 1);
            rc = port_shader_path ? 1 : 0;
        }
        u8 *rb = (u8 *)malloc((size_t)W * H * 4);
        if (rb) {
            glBindFramebuffer(GL_FRAMEBUFFER, sh_win_fbo);
            glPixelStorei(GL_PACK_ALIGNMENT, 4);
            glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, rb);
            for (int y = 0; y < H; y++) memcpy(out + (size_t)y * W * 4, rb + (size_t)(H - 1 - y) * W * 4, (size_t)W * 4);
            for (size_t i = 3; i < (size_t)W * H * 4; i += 4) out[i] = 255;
            free(rb);
        } else rc = 1;
    }
    sh_reset();
    eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(d, c);
    eglDestroySurface(d, s);
    log_out = 0;
    return rc;
}

#ifdef TOMBI_SHADER_JNI
/* ShaderPreview.render(preset, params, srcRGBA, w, h, outRGBA, W, H): 0 / 1 / -1 as tombi_shader_render; the log
   (why a preset failed) goes to logcat */
JNIEXPORT jint JNICALL Java_io_github_tombi_port_ShaderPreview_render(JNIEnv *env, jclass cls, jstring jp, jstring jq,
        jbyteArray src, jint w, jint h, jbyteArray dst, jint W, jint H) {
    (void)cls;
    const char *p = jp ? (*env)->GetStringUTFChars(env, jp, 0) : 0, *q = jq ? (*env)->GetStringUTFChars(env, jq, 0) : 0;
    jbyte *s = (*env)->GetByteArrayElements(env, src, 0), *o = (*env)->GetByteArrayElements(env, dst, 0);
    static char log[4096];
    jenv = env;
    int rc = tombi_shader_render(p, q, (const u8 *)s, w, h, (u8 *)o, W, H, log, sizeof log);
    (*env)->ReleaseByteArrayElements(env, src, s, JNI_ABORT);
    (*env)->ReleaseByteArrayElements(env, dst, o, 0);
    if (p) (*env)->ReleaseStringUTFChars(env, jp, p);
    if (q) (*env)->ReleaseStringUTFChars(env, jq, q);
    jenv = 0;
    return rc;
}
#endif
