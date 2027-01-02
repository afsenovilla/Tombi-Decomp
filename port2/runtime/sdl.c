/* --window: an SDL2 window in-process.  With the OpenGL renderer (shims/gpu_gl.c, the default) the window carries a
 * GL context and the GPU backend blits the display area itself (port_window_gl_start / _size / _swap); with the
 * software rasteriser every vblank the GPU hands the displayed frame (RGB24, the DISPENV
 * area) to port_window_frame, which uploads it to a streaming texture; the audio device pulls the sound
 * ring (shims/sound.c) from its callback thread; the keyboard and a game controller feed port 1 of the pad.
 * Keys: arrows = d-pad, X = cross, Z = square, D = circle, S = triangle, Q/W = L1/R1, A/E = L2/R2, Return = start,
 * Backspace = select, F11 = fullscreen, Escape = quit (--keys up=Up,cross=X,... remaps them: SDL key names).
 * Game controller (SDL GameController): A = cross, B = circle, X = square, Y = triangle, LB / RB = L1 / R1, the
 * triggers (axes, past half way) = L2 / R2, Back = select, Start, the d-pad; --pad-map r1=rightshoulder,l2=b6,...
 * rebinds a PS1 button to a controller button or axis (SDL names, "lefttrigger", "leftx-"...) or to a raw joystick
 * button / axis / hat of the controller (bN, aN+ / aN-, hN.M); it replaces that button's defaults.
 * Android: TombiActivity reads the controller itself (its Android key codes / axes, the launcher's button mapping) and
 * hands the PS1 buttons over through nativePadState (registered here); SDL's controller events then stay unused.
 * Closing the window ends the game. */
#include <string.h>
#include <SDL2/SDL.h>
#include "port_runtime.h"
#include "../shims/gpu_backend.h"
#ifdef __SWITCH__
#define PORT_NX_AUDIO_AS_SDL       /* the sound goes out through nx/nx_audio.c, not SDL's driver */
#include "../nx/nx_audio.h"
#endif

#ifndef PORT2_WASM_HOST   /* (port2/wasm: these live in the wasm module, port2/wasm/sdl_bridge.h) */
int port_window;
int port_window_scale = 2;
int port_window_square = 0;   /* 0: the 320x256 frame shows at 4:3 as on a PAL TV; 1: square pixels (5:4) */
int port_window_fullscreen;        /* --fullscreen */
int port_no_vsync;                 /* --vsync off */
int port_window_px_lines;          /* --pixels square: the lines of the picture (224 / 256), 0: the wide frame has a TV's pixels */
#endif
#include "icon_rgba.h"
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int tex_w, tex_h;
static SDL_GLContext glctx;
static void pump(void);
static SDL_Window *pwin;          /* --second-screen: the panel's window (runtime/panel.c) */
static int pwin_closed;
static int win_hidden;             /* --headless --renderer gl: a hidden window carries the context */
static SDL_AudioDeviceID dev;
static SDL_GameController *ctrl;
static unsigned keys_down, ctrl_down, seen_since;   /* PS1 bits (P_*), and the port's actions over them (A_*) */
#ifdef __ANDROID__
static volatile unsigned java_down, java_seen;   /* TombiActivity.nativePadState (PS1 bits and A_* actions) */
static int java_pad;                                    /* its natives are registered: Java reads the controller */
static void android_pad_register(void);
#endif
static void ctrl_opened(void);
static void ctrl_add(int device);
static void prompts_update(void);

/* the audio device pulls the mixer (shims/sound.c): audio time is what the device consumes, so the sequencer's
   tempo cannot depend on the game thread's pace; the game thread's calls into the mixer take the device lock */
static void audio_cb(void *ud, Uint8 *stream, int len) {
    (void)ud;
#ifdef __3DS__
    /* (n3ds/pica_c3d.c) */
    {
        extern void port_n3ds_audio_thread_boost(void);
        port_n3ds_audio_thread_boost();
    }
#endif
    port_sound_pull((short *)stream, len / 4);
}
/* (lock_wanted: the game thread is waiting for the lock.  The 3DS's audio thread shares a throttled core and holds
   the lock for a whole callback, tens of milliseconds there: port_audio_yield, between the callback's pieces,
   lets the game thread in) */
static volatile int lock_wanted;
/* (counted with atomic steps: the game's thread and, on an Old 3DS, the mixer's on the other core both come here, and
   a count lost between them stayed above zero for good: every yield then waited its 20 ms, the mixer made a seventh
   of the samples, and the sound broke up and held the game) */
void port_audio_lock(void) {
    if (dev) {
        __atomic_add_fetch(&lock_wanted, 1, __ATOMIC_SEQ_CST);
        SDL_LockAudioDevice(dev);
        __atomic_sub_fetch(&lock_wanted, 1, __ATOMIC_SEQ_CST);
    }
}
/* Lets the sound thread go on. */
void port_audio_unlock(void) {
    if (dev) SDL_UnlockAudioDevice(dev);
}
/* Lets the sound thread work if it is waiting (3DS). */
void port_audio_yield(void) {
#ifdef __3DS__
    if (dev && lock_wanted) {
        SDL_UnlockAudioDevice(dev);
        for (int i = 0; i < 20 && lock_wanted; i++) SDL_Delay(1);
        SDL_LockAudioDevice(dev);
    }
#endif
}

/* Windows: the port draws in the display's own pixels (per-monitor DPI aware).  Without it, Windows with display
   scaling (200 % on a 2880 x 1800 laptop: the user, 2026-12-16) took the 3x window's 1701 x 960 as logical pixels,
   made it 3402 x 1920 (bigger than the screen: cut on every side) and stretched the picture (blurred, CRT masks
   smeared).  Set before SDL's video starts. */
static void dpi_aware(void) {
#ifdef _WIN32
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
}

/* the desktop size of display 0 (--widescreen auto); 0 = ok */
int port_display_size(int *w, int *h) {
    SDL_DisplayMode m;
    int r = -1;
    SDL_SetMainReady();
    dpi_aware();
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
        if (SDL_GetDesktopDisplayMode(0, &m) == 0) {
            *w = m.w;
            *h = m.h;
            r = 0;
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
    return r;
}

static void gl_es_attributes(void);   /* (below, before port_window_gl_start) */
void port_window_start(void) {
    SDL_SetMainReady();     /* (no SDL2main on Windows: main() is the plain C one, the launcher captures stderr) */
    /* positional face buttons on Nintendo pads too (SDL "A" = south), so Cross is the bottom button on every pad and
       the button icons (shims/prompts.c) can name the printed label by position */
    SDL_SetHint("SDL_GAMECONTROLLER_USE_BUTTON_LABELS", "0");
    dpi_aware();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0)
        port_fatal("SDL_Init: %s", SDL_GetError());
    int want_gl = port_renderer != 0 && port_renderer != 2;   /* (2: --renderer pica, no GL context of its own) */
    /* (the SDL_Renderer of the software path is made on first use, so a failed GL start can fall back) */
    if (want_gl) {
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    }
    extern int port_widescreen;
#ifndef PORT2_WASM_HOST
    extern int port_ntsc;
    int tvh = port_ntsc ? 240 : 256;       /* the NTSC picture: a 4:3 NTSC screen (240 lines, the game's 224 centred) */
#else
    int tvh = 256;
#endif
    /* (--zoom-start off: the window of the screen without the zoom out, which the zoom action may turn on later; the
       picture then fits the window as when it is resized) */
    extern int port_zoom_user_off, port_zoom_base_pad;
    int wpad = port_zoom_user_off ? port_zoom_base_pad : port_widescreen;
    int ww = (port_window_square ? 320 : tvh * 4 / 3) * port_window_scale;
    if (wpad)        /* the same logical width port_window_fit uses, times the scale (scaling the rounded 4:3
                                   width came out a pixel short of k * lw, so the fit dropped to 1x) */
        ww = (port_window_px_lines ? tvh * (320 + 2 * wpad) / port_window_px_lines : tvh * 4 * (320 + 2 * wpad) / (3 * 320)) *
             port_window_scale;
#ifdef __3DS__
    /* the top screen */
    ww = 400;
    tvh = 240;
    port_window_scale = 1;
#endif
#ifdef __SWITCH__
    /* the whole screen: 1280x720 in the hand, 1920x1080 docked (SDL resizes a resizable window when that changes) */
    port_window_fullscreen = 0;
    ww = port_nx_docked() ? 1920 : 1280;
    tvh = port_nx_docked() ? 1080 : 720;
    port_window_scale = 1;
#endif
    /* (--zoom-out: the rows above and below the frame make the window taller by as many lines) */
    extern int port_zoom_top, port_zoom_bot;
#ifndef __SWITCH__
    tvh += port_widescreen && !port_zoom_user_off ? port_zoom_top + port_zoom_bot : 0;
#endif
    if (want_gl) gl_es_attributes();
    /* the window on the screen: as big as the scale asks times the display's scaling (Windows 150 %: 1.5; the same size
       on the desk as before it was DPI aware, now sharp), never bigger than the desktop's usable area less a title bar
       (then the largest that fits, same shape); the picture fits whatever size the window has (port_window_fit) */
    int wh = tvh * port_window_scale;
#if !defined(__3DS__) && !defined(__ANDROID__) && !defined(__SWITCH__)
    if (!port_window_fullscreen) {
        float f = 1.0f, ddpi = 0;
#ifdef _WIN32
        if (SDL_GetDisplayDPI(0, &ddpi, NULL, NULL) == 0 && ddpi > 100.0f) f = ddpi / 96.0f;
#endif
        SDL_Rect ub = {0, 0, 0, 0};
        float w = ww * f, h = wh * f;
        if (SDL_GetDisplayUsableBounds(0, &ub) == 0 && ub.w > 0 && ub.h > 0) {
            float bw = (float)ub.w, bh = (float)ub.h - 40.0f * (f > 1.0f ? f : 1.0f);   /* (the title bar) */
            float s = bw / w < bh / h ? bw / w : bh / h;
            if (s < 1.0f) { w *= s; h *= s; }
        }
        if ((int)(w + 0.5f) != ww || (int)(h + 0.5f) != wh)
            port_printf("[port2] window %dx%d -> %dx%d (display scaling %.0f %%, desktop %dx%d)\n", ww, wh,
                        (int)(w + 0.5f), (int)(h + 0.5f), f * 100.0f, ub.w, ub.h);
        ww = (int)(w + 0.5f);
        wh = (int)(h + 0.5f);
    }
#endif
    win = SDL_CreateWindow("Tombi! (PC port)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww,
                           wh, SDL_WINDOW_RESIZABLE | (want_gl ? SDL_WINDOW_OPENGL : 0) |
                           (port_window_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!win && want_gl) {
        port_printf("[port2] SDL_CreateWindow (OpenGL): %s; trying without\n", SDL_GetError());
        port_renderer = 0;
        win = SDL_CreateWindow("Tombi! (PC port)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww,
                               wh,
                               SDL_WINDOW_RESIZABLE | (port_window_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    }
    if (!win) port_fatal("SDL_CreateWindow: %s", SDL_GetError());
    {   /* the taskbar / title bar icon */
        SDL_Surface *ic = SDL_CreateRGBSurfaceFrom((void *)port_icon_rgba, 64, 64, 32, 64 * 4,
                                                   0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        if (ic) {
            SDL_SetWindowIcon(win, ic);
            SDL_FreeSurface(ic);
        }
    }
    SDL_AudioSpec want, have;
    SDL_zero(want);
/* (--audio-half, an Old 3DS's: port_sound_half lives in shims/sound.c, inside the wasm module there) */
#ifndef PORT2_WASM_HOST
    {
        extern int port_sound_half;
        want.freq = port_sound_half ? 22050 : 44100;
        want.samples = port_sound_half ? 512 : 1024;
    }
#else
    want.freq = 44100;
    want.samples = 1024;
#endif
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.callback = audio_cb;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
#ifdef __3DS__
    {   /* an Old 3DS (--audio-half): the mixer on its own thread on the second core (shims/sound.c, n3ds/pica_c3d.c) */
        extern int port_sound_half;
        extern void port_sound_mixer_run(void);
        extern int port_n3ds_thread_core1(void (*)(void));
        /* (with the second core's share raised to 80 % for it the system's own services there, the SD card and the
           GPU's, starved: loads took seconds.  At 30 %, the share the panel's worker runs with, the mixer's 3.5 ms
           of every 20 fit, and they are a sixth of what the game's core has; if the thread falls behind, the
           callback takes the mixing back (shims/sound.c).  --audio-main: no thread.) */
        extern int port_audio_main;
        if (dev && port_sound_half && !port_audio_main) port_n3ds_thread_core1(port_sound_mixer_run);
    }
#endif
    if (dev) {
        port_sound_pulled(1);
        SDL_PauseAudioDevice(dev, 0);
    } else
        port_printf("[port2] no audio device: %s (the mixer runs per vblank, without output)\n", SDL_GetError());
    for (int i = 0; i < SDL_NumJoysticks(); i++) ctrl_add(i);
    if (!ctrl) prompts_update();   /* (the keyboard's, with the layout SDL knows now) */
#ifdef __ANDROID__
    android_pad_register();
#endif
    port_printf("[port2] window %dx%d (scale %d, %s)%s\n", ww, wh, port_window_scale,
                port_window_square ? "square pixels" : "4:3", dev ? ", audio 44.1 kHz (device pulls the mixer)" : "");
}

/* Closes the window, on the main thread. */
static void window_stop_h(void *u) {
    (void)u;
#ifdef __3DS__
    /* (a console froze after "window closed", power button and all: each step of the way out is logged, and citro3d,
       its command queue and interrupt handlers, is closed before SDL takes the screens away under it) */
    {
        extern void port_n3ds_gpu_fini(void);
        extern void port_flush_log(void);
        extern void port_n3ds_threads_stop(void);
        port_printf("[3ds] quit: threads\n");
        port_flush_log();
        port_n3ds_threads_stop();
        port_printf("[3ds] quit: renderer\n");
        port_flush_log();
        port_n3ds_gpu_fini();
        port_printf("[3ds] quit: renderer closed\n");
        port_flush_log();
        port_printf("[3ds] quit: audio\n");
        port_flush_log();
        if (dev) {
            port_sound_pulled(0);
            SDL_CloseAudioDevice(dev);
        }
        dev = 0;
        port_printf("[3ds] quit: SDL\n");
        port_flush_log();
        if (win) SDL_Quit();
        win = 0;
        port_printf("[3ds] quit: done\n");
        port_flush_log();
    }
#endif
    if (dev) {
        port_sound_pulled(0);
        SDL_CloseAudioDevice(dev);
    }
    if (glctx) SDL_GL_DeleteContext(glctx);
    if (win) SDL_Quit();
    win = 0;
    dev = 0;
    glctx = 0;
}
/* Closes the window. */
void port_window_stop(void) { port_host_call(window_stop_h, 0); }

/* the OpenGL backend (shims/gpu_gl.c): a context on the window, or on a hidden one in headless mode */
/* OpenGL ES 3.0 (shims/gpu_gl.c needs it: RGBA8 render targets): always on Android and the Switch, where SDL would ask
   for ES 2.0;
   on a PC with PORT_GL_ES=1, to test the Android path (docs/PORT.md "Graphics options") */
static void gl_es_attributes(void) {
#if !defined(__ANDROID__) && !defined(__SWITCH__)
    if (!getenv("PORT_GL_ES")) return;
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
}
/* Opens a window for OpenGL. */
int port_window_gl_start(void) {
    if (!win) {
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO) < 0) {
            port_printf("[port2] SDL_Init (video, for OpenGL): %s\n", SDL_GetError());
            return -1;
        }
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        gl_es_attributes();
        win = SDL_CreateWindow("Tombi! (PC port)", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 64, 64,
                               SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
        if (!win) {
            port_printf("[port2] SDL_CreateWindow (hidden, OpenGL): %s\n", SDL_GetError());
            return -1;
        }
        win_hidden = 1;
    }
    if (!(SDL_GetWindowFlags(win) & SDL_WINDOW_OPENGL)) return -1;
    glctx = SDL_GL_CreateContext(win);
    if (!glctx) {
        port_printf("[port2] SDL_GL_CreateContext: %s\n", SDL_GetError());
        return -1;
    }
    SDL_GL_MakeCurrent(win, glctx);
    if (!win_hidden) {
        /* vsync: the swap blocks until the display's refresh; the pacing of shims/psyq.c is an absolute schedule,
           so its sleep shrinks by what the swap took (the fps line shows it as present) */
        extern int port_hfr_fps;   /* --fps unlimited: no vsync, the presents go as fast as they can */
        if (SDL_GL_SetSwapInterval(port_hfr_fps == -2 || port_no_vsync ? 0 : 1) < 0)
            port_printf("[port2] vsync not available: %s\n", SDL_GetError());
    }
    return 0;
}
/* Gives the size of the window in pixels, on the main thread. */
static void gl_size_h(void *a) {
    int **p = a;
    if (win)
        SDL_GL_GetDrawableSize(win, p[0], p[1]);
    else
        *p[0] = *p[1] = 0;
}
/* Size of the window in pixels. */
void port_window_gl_size(int *w, int *h) {
    int *p[2] = { w, h };
    port_host_call(gl_size_h, p);
}
/* Shows the finished picture, on the main thread. */
static void gl_swap_h(void *u) {
    (void)u;
    pump();
    SDL_GL_SwapWindow(win);
}
/* Shows the finished picture. */
void port_window_gl_swap(void) {
    if (!win || win_hidden) return;
    port_host_call(gl_swap_h, 0);
}

enum { P_SELECT = 1, P_START = 8, P_UP = 0x10, P_RIGHT = 0x20, P_DOWN = 0x40, P_LEFT = 0x80, P_L2 = 0x100, P_R2 = 0x200,
       P_L1 = 0x400, P_R1 = 0x800, P_TRI = 0x1000, P_CIRCLE = 0x2000, P_CROSS = 0x4000, P_SQUARE = 0x8000 };
/* the port's own actions (docs/PORT.md "Port actions"; shims/pad.c port_actions_step), bound like the PS1 buttons
   (--keys zoom=A, --pad-map turbo=righttrigger): toggle the zoom out, fast forward while held, go back in time while
   held (runtime/rewind.c).  The game reads no L2 / R2 (2026-12-17, the PAL code), so the triggers and the keys of L2 /
   R2 went to zoom / turbo by default; rewind is unbound until the player binds it
   (the user, 2026-12-18) */
enum { A_ZOOM = 0x10000, A_TURBO = 0x20000, A_REWIND = 0x40000 };
#define N_TARGETS 17
static const char *button_names[N_TARGETS] = { "select", "start", "up", "right", "down", "left", "l2", "r2", "l1", "r1",
                                        "triangle", "circle", "cross", "square", "zoom", "turbo", "rewind" };
static const unsigned button_bits[N_TARGETS] = { P_SELECT, P_START, P_UP, P_RIGHT, P_DOWN, P_LEFT, P_L2, P_R2, P_L1,
                                                P_R1, P_TRI, P_CIRCLE, P_CROSS, P_SQUARE, A_ZOOM, A_TURBO, A_REWIND };
static SDL_Scancode keymap[N_TARGETS][2] = {
    { SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_RSHIFT }, { SDL_SCANCODE_RETURN, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_UP, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN },   /* L2, R2 */
    { SDL_SCANCODE_Q, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_W, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_S, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_D, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_X, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_Z, SDL_SCANCODE_UNKNOWN },
    { SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN }, { SDL_SCANCODE_E, SDL_SCANCODE_UNKNOWN },               /* zoom, turbo */
    { SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN },                                                    /* rewind: unbound */
};
/* Buttons of the console for a key. */
static unsigned key_mask(SDL_Scancode k) {
    unsigned m = 0;
    if (k == SDL_SCANCODE_UNKNOWN) return 0;
    for (int i = 0; i < N_TARGETS; i++) if (keymap[i][0] == k || keymap[i][1] == k) m |= button_bits[i];
    return m;
}
/* the keyboard button icons (shims/prompts.c, --prompts keyboard): the key of cross, circle, square, triangle and
   start (the title's wide key), as the layout prints it (SDL_GetKeyFromScancode: a character, upper-cased there) or
   0x100 + the scancode for a key without one (arrows, Return...; also every key before SDL_Init, when SDL has no
   keymap yet); 0 = no key */
extern int port_prompt_key[9];
/* Tells the button icons which key does each action. */
static void keys_to_prompts(void) {
    /* keymap rows of cross, circle, square, triangle, start, up, down, left, right */
    static const int row[9] = { 12, 11, 13, 10, 1, 2, 4, 5, 3 };
    for (int f = 0; f < 9; f++) {
        SDL_Scancode sc = keymap[row[f]][0];
        int code = 0;
        if (sc != SDL_SCANCODE_UNKNOWN) {
            SDL_Keycode kc = SDL_GetKeyFromScancode(sc);
            code = kc > ' ' && kc < 0x100 && kc != 0x7F ? (int)kc : 0x100 + (int)sc;
        }
        port_prompt_key[f] = code;
    }
}
/* --keys up=Up,cross=X,...: SDL key names (SDL_GetScancodeFromName; may run before SDL_Init) */
void port_window_keys(const char *spec) {
    char buf[512];
    strncpy(buf, spec, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char *eq = strchr(tok, '=');
        if (!eq) continue;
        *eq = 0;
        SDL_Scancode sc = SDL_GetScancodeFromName(eq + 1);
        if (sc == SDL_SCANCODE_UNKNOWN) {
            port_printf("[port2] --keys: unknown key '%s' for %s\n", eq + 1, tok);
            continue;
        }
        if (!strcmp(tok, "start") && sc != SDL_SCANCODE_RETURN) {   /* (Start is always Enter: the user 2026-12-13) */
            port_printf("[port2] --keys: Start stays Enter\n");
            continue;
        }
        if (sc == SDL_SCANCODE_CAPSLOCK) {   /* (it toggles: no game key, the user 2026-12-13) */
            port_printf("[port2] --keys: Caps Lock cannot be bound (%s)\n", tok);
            continue;
        }
        for (int i = 0; i < N_TARGETS; i++)
            if (!strcmp(tok, button_names[i])) {
                keymap[i][0] = sc;
                keymap[i][1] = SDL_SCANCODE_UNKNOWN;
            }
    }
    keys_to_prompts();
}
/* the controller -> PS1 bindings: SDL GameController buttons / axes, or the raw joystick's buttons / axes / hats */
enum { CB_BUTTON, CB_AXIS, CB_JBUTTON, CB_JAXIS, CB_JHAT };
typedef struct {
    unsigned char kind, idx, dir;   /* dir: axis +1 / -1 (0 = +), hat mask */
    unsigned bit;
} CtrlBind;
static CtrlBind cbind[64];
#ifdef __SWITCH__
extern int port_dualshock;
#endif
static int ncbind;
/* Adds a button of the controller for an action. */
static void cbind_add(int kind, int idx, int dir, unsigned bit) {
    if (ncbind < 64) {
        CtrlBind b = { (unsigned char)kind, (unsigned char)idx, (unsigned char)dir, bit };
        cbind[ncbind++] = b;
    }
}
/* Sets the usual buttons of the controller. */
static void cbind_defaults(void) {
    static const struct { int b; unsigned short m; } d[] = {
        { SDL_CONTROLLER_BUTTON_DPAD_UP, P_UP }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, P_DOWN }, { SDL_CONTROLLER_BUTTON_DPAD_LEFT, P_LEFT },
        { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, P_RIGHT }, { SDL_CONTROLLER_BUTTON_A, P_CROSS }, { SDL_CONTROLLER_BUTTON_B, P_CIRCLE },
        { SDL_CONTROLLER_BUTTON_X, P_SQUARE }, { SDL_CONTROLLER_BUTTON_Y, P_TRI }, { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, P_L1 },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, P_R1 }, { SDL_CONTROLLER_BUTTON_START, P_START }, { SDL_CONTROLLER_BUTTON_BACK, P_SELECT } };
    ncbind = 0;
    for (unsigned i = 0; i < sizeof d / sizeof d[0]; i++) {
        unsigned short m = d[i].m;
#ifdef __3DS__
        /* (the four face buttons are read from the console itself, ctrl_state: SDL's names for them were one way in
           an emulator on a handheld and the other on a console) */
        if (m == P_CROSS || m == P_CIRCLE || m == P_SQUARE || m == P_TRI) continue;
#endif
        cbind_add(CB_BUTTON, d[i].b, 0, m);
    }
    /* the triggers: the port's actions (the game reads no L2 / R2; --pad-map l2=lefttrigger gives them back) */
    cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 1, A_ZOOM);
    cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 1, A_TURBO);
    /* (rewind is unbound by default: the player gives it a key or button, the user 2026-12-18) */
#if defined(__3DS__) || defined(__SWITCH__)
    /* the Circle Pad / left stick moves as the d-pad does (the console's main stick; the game is digital).  (The
       Switch's face buttons need nothing here: SDL's A is its lower button, the one with Nintendo's B on it) */
#ifdef __SWITCH__
    if (!port_dualshock)   /* (--dualshock gives it to the game as a stick) */
#endif
    {
        cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_LEFTX, 2, P_LEFT);
        cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_LEFTX, 1, P_RIGHT);
        cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_LEFTY, 2, P_UP);
        cbind_add(CB_AXIS, SDL_CONTROLLER_AXIS_LEFTY, 1, P_DOWN);
    }
#endif
}
/* --pad-map ps1=src[+src],...: src = an SDL controller button or axis name ("rightshoulder", "lefttrigger", "leftx-"),
   bN (raw joystick button), aN+ / aN- (raw axis), hN.M (raw hat N, direction mask M: 1 up 2 right 4 down 8 left) */
static const char *pad_map_spec;
static void cbind_apply_map(void);
/* Sets the player's own button mapping. */
void port_window_pad_map(const char *spec) {
    pad_map_spec = spec;
    cbind_apply_map();
    port_printf("[port2] --pad-map: %d controller bindings\n", ncbind);
}
/* Reads the player's own button mapping. */
static void cbind_apply_map(void) {
    char buf[512];
    cbind_defaults();
    if (!pad_map_spec) return;
    strncpy(buf, pad_map_spec, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char *eq = strchr(tok, '=');
        int bi = -1;
        if (!eq) continue;
        *eq = 0;
        for (int i = 0; i < N_TARGETS; i++) if (!strcmp(tok, button_names[i])) bi = i;
        if (bi < 0) {
            port_printf("[port2] --pad-map: unknown PS1 button '%s'\n", tok);
            continue;
        }
        /* the defaults go */
        for (int k = 0; k < ncbind; k++)
            if (cbind[k].bit == button_bits[bi]) {
                cbind[k--] = cbind[--ncbind];
            }
        for (char *src = eq + 1, *nx; src && *src; src = nx) {
            nx = strchr(src, '+');
            int n, m;
            char sign = 0;
            /* a trailing +/- of an axis is not a separator */
            if (nx && (nx[1] == 0 || nx[1] == '+' || nx[1] == ',')) {
                sign = '+';
                *nx = 0;
                nx = nx[1] == '+' ? nx + 2 : NULL;
            } else if (nx)
                *nx++ = 0;
            size_t L = strlen(src);
            if (L && src[L - 1] == '-') {
                sign = '-';
                src[--L] = 0;
            }
            SDL_GameControllerButton gb = SDL_GameControllerGetButtonFromString(src);
            SDL_GameControllerAxis ga = SDL_GameControllerGetAxisFromString(src);
            if (gb != SDL_CONTROLLER_BUTTON_INVALID) cbind_add(CB_BUTTON, gb, 0, button_bits[bi]);
            else if (ga != SDL_CONTROLLER_AXIS_INVALID) cbind_add(CB_AXIS, ga, sign == '-' ? 2 : 1, button_bits[bi]);
            else if (sscanf(src, "b%d", &n) == 1 && n >= 0 && n < 64) cbind_add(CB_JBUTTON, n, 0, button_bits[bi]);
            else if (sscanf(src, "a%d", &n) == 1 && n >= 0 && n < 16)
                cbind_add(CB_JAXIS, n, sign == '-' ? 2 : 1, button_bits[bi]);
            else if (sscanf(src, "h%d.%d", &n, &m) == 2 && n >= 0 && n < 4)
                cbind_add(CB_JHAT, n, m & 15, button_bits[bi]);
            else port_printf("[port2] --pad-map: unknown source '%s' for %s\n", src, tok);
        }
    }
}
/* the PS1 buttons held on the controller now (polled state: no event can be missed or doubled) */
static unsigned ctrl_state(void) {
    unsigned m = 0;
    SDL_Joystick *j = ctrl ? SDL_GameControllerGetJoystick(ctrl) : NULL;
#ifdef __3DS__
    {   /* the face buttons by place, as a PlayStation pad's: B (the lower one) cross, A circle, Y square, X triangle */
        extern unsigned port_n3ds_face_buttons(void);
        unsigned f = port_n3ds_face_buttons();
        if (f & 1) m |= P_CROSS;
        if (f & 2) m |= P_CIRCLE;
        if (f & 4) m |= P_SQUARE;
        if (f & 8) m |= P_TRI;
    }
    if (!ctrl) return m;
#endif
    if (!ctrl) return 0;
    for (int k = 0; k < ncbind; k++) {
        const CtrlBind *b = &cbind[k];
        int on = 0, v;
        switch (b->kind) {
        case CB_BUTTON:
            on = SDL_GameControllerGetButton(ctrl, (SDL_GameControllerButton)b->idx);
            break;
        case CB_AXIS:
            v = SDL_GameControllerGetAxis(ctrl, (SDL_GameControllerAxis)b->idx);
            on = b->dir == 2 ? v < -16384 : v > 16384;
            break;
        case CB_JBUTTON:
            on = j && b->idx < SDL_JoystickNumButtons(j) && SDL_JoystickGetButton(j, b->idx);
            break;
        case CB_JAXIS:
            if (j && b->idx < SDL_JoystickNumAxes(j)) {
                v = SDL_JoystickGetAxis(j, b->idx);
                on = b->dir == 2 ? v < -16384 : v > 16384;
            }
            break;
        case CB_JHAT:
            on = j && b->idx < SDL_JoystickNumHats(j) && (SDL_JoystickGetHat(j, b->idx) & b->dir) != 0;
            break;
        }
        if (on) m |= b->bit;
    }
    return m;
}
/* button prompts (shims/prompts.c): which physical button gives each PS1 face button with the bindings, and with
   --prompts auto the look of the controller (SDL's type); no controller, or the keyboard pressed last (kb_last): the
   keyboard's key caps (not on Android, whose launcher picks the style) */
extern int port_prompt_option, port_prompt_style, port_prompt_src[4], port_prompt_map_fixed;
static int kb_last;
/* Tells the button icons which button does each action. */
static void prompts_update(void) {
    static const unsigned short face[4] = { P_CROSS, P_CIRCLE, P_SQUARE, P_TRI };
#ifdef __3DS__
    /* the console's own buttons, by place (ctrl_state): B, A, Y, X as Nintendo letters; a prompt was a blank disc */
    if (!port_prompt_map_fixed) for (int f = 0; f < 4; f++) port_prompt_src[f] = f;
    if (port_prompt_option == -1) port_prompt_style = 2;
    (void)face;
    port_printf("[port2] button prompts: nintendo, by place\n");
    return;
#endif
    keys_to_prompts();
    if (!port_prompt_map_fixed)
        for (int f = 0; f < 4; f++) {
            /* none; no controller yet (no bindings): the default places, or a chosen style drew blank discs */
            int src = ncbind ? 8 : f;
            for (int k = 0; k < ncbind && src == 8; k++) {
                const CtrlBind *b = &cbind[k];
                if (b->bit != face[f]) continue;
                if (b->kind == CB_BUTTON) switch (b->idx) {
                    case SDL_CONTROLLER_BUTTON_A:
                        src = 0;
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        src = 1;
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                        src = 2;
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        src = 3;
                        break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        src = 4;
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        src = 5;
                        break;
                }
                else if (b->kind == CB_AXIS && b->idx == SDL_CONTROLLER_AXIS_TRIGGERLEFT) src = 6;
                else if (b->kind == CB_AXIS && b->idx == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) src = 7;
            }
            port_prompt_src[f] = src;
        }
    if (port_prompt_option == -1) {
        int st = 0;
        if (ctrl) switch (SDL_GameControllerGetType(ctrl)) {
            case SDL_CONTROLLER_TYPE_PS3: case SDL_CONTROLLER_TYPE_PS4: case SDL_CONTROLLER_TYPE_PS5:
                st = 0;
                break;
            case SDL_CONTROLLER_TYPE_XBOX360: case SDL_CONTROLLER_TYPE_XBOXONE: case SDL_CONTROLLER_TYPE_AMAZON_LUNA:
            case SDL_CONTROLLER_TYPE_GOOGLE_STADIA: case SDL_CONTROLLER_TYPE_NVIDIA_SHIELD:
                st = 1;
                break;
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT: case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
                st = 2;
                break;
            default: /* virtual / unknown: the generic position diamond */
                st = 3;
                break;
        }
#ifdef __SWITCH__
        st = 2;                         /* the console's own letters */
#elif !defined(__ANDROID__)
        if (!ctrl || kb_last) st = 8;   /* the keyboard */
#endif
        port_prompt_style = st;
    }
    port_printf("[port2] button prompts: %s (cross %d circle %d square %d triangle %d; keys 0x%x 0x%x 0x%x 0x%x)\n",
                (const char *[]){ "playstation", "xbox", "nintendo", "generic", "thor", "thor-black", "thor-white",
                                  "custom", "keyboard" }[port_prompt_style > 8 ? 3 : port_prompt_style],
                port_prompt_src[0], port_prompt_src[1], port_prompt_src[2], port_prompt_src[3], port_prompt_key[0],
                port_prompt_key[1], port_prompt_key[2], port_prompt_key[3]);
}
/* Writes the new controller to the log and looks at what it can do. */
static void ctrl_opened(void) {
    SDL_Joystick *j = SDL_GameControllerGetJoystick(ctrl);
    char *map = SDL_GameControllerMapping(ctrl);
    cbind_apply_map();
    prompts_update();
    port_printf("[port2] controller: %s (%d buttons, %d axes, %d hats; mapping %s)\n", SDL_GameControllerName(ctrl),
                j ? SDL_JoystickNumButtons(j) : -1, j ? SDL_JoystickNumAxes(j) : -1, j ? SDL_JoystickNumHats(j) : -1,
                map ? map : "none");
    SDL_free(map);
}
/* Every controller is kept open and the game listens to the last one used (ctrl): with the first of the list only, a
   pad was dead when Windows listed another device before it (a virtual pad, a wheel, a keyboard with a joystick of its
   own), though the launcher, which reads them all, had assigned its buttons (dimx, Steam forum; GitHub issue 9) */
#define MAX_CTRLS 8
extern int port_dualshock, port_pad_lx, port_pad_ly;
static SDL_GameController *ctrls[MAX_CTRLS];
/* A joystick that SDL has no button names for gets the usual ones of a DirectInput pad, numbered as on a PlayStation
   adapter (the launcher, PadListener._name_buttons, gives the same).  Wheels, throttles and the like are left out. */
static void joy_name_buttons(int device) {
    SDL_JoystickType t = SDL_JoystickGetDeviceType(device);
    SDL_Joystick *j;
    char guid[40], map[512];
    if (t != SDL_JOYSTICK_TYPE_UNKNOWN && t != SDL_JOYSTICK_TYPE_GAMECONTROLLER && t != SDL_JOYSTICK_TYPE_ARCADE_STICK
        && t != SDL_JOYSTICK_TYPE_DANCE_PAD && t != SDL_JOYSTICK_TYPE_ARCADE_PAD) return;
    if (!(j = SDL_JoystickOpen(device))) {
        port_printf("[port2] joystick: cannot open %s: %s\n", SDL_JoystickNameForIndex(device), SDL_GetError());
        return;
    }
    int buttons = SDL_JoystickNumButtons(j), axes = SDL_JoystickNumAxes(j), hats = SDL_JoystickNumHats(j);
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(j), guid, sizeof guid);
    SDL_JoystickClose(j);
    if (buttons < 4 || (axes < 2 && !hats)) return;
    snprintf(map, sizeof map, "%s,Joystick,x:b0,a:b1,b:b2,y:b3,leftshoulder:b4,rightshoulder:b5,lefttrigger:b6,"
             "righttrigger:b7,back:b8,start:b9,leftstick:b10,rightstick:b11,%s", guid,
             hats ? "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,leftx:a0,lefty:a1,"
                  : "dpup:-a1,dpright:+a0,dpdown:+a1,dpleft:-a0,");
    SDL_GameControllerAddMapping(map);
    port_printf("[port2] joystick: %s (%d buttons, %d axes, %d hats) has no button names in SDL: a usual pad's are taken\n",
                SDL_JoystickNameForIndex(device), buttons, axes, hats);
}
/* Opens a controller that is there or has just been plugged in. */
static void ctrl_add(int device) {
    SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(device);
    SDL_GameController *c;
    for (int k = 0; k < MAX_CTRLS; k++)
        if (ctrls[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ctrls[k])) == id) return;
    if (!SDL_IsGameController(device)) joy_name_buttons(device);
    if (!SDL_IsGameController(device)) {
        port_printf("[port2] joystick: %s is not a controller (type %d)\n", SDL_JoystickNameForIndex(device),
                    SDL_JoystickGetDeviceType(device));
        return;
    }
    for (int k = 0; k < MAX_CTRLS; k++) {
        if (ctrls[k]) continue;
        if (!(c = SDL_GameControllerOpen(device))) {
            port_printf("[port2] controller: cannot open %s: %s\n", SDL_GameControllerNameForIndex(device), SDL_GetError());
            return;
        }
        ctrls[k] = c;
        if (!ctrl) {
            ctrl = c;
            ctrl_opened();
        } else
            port_printf("[port2] controller: %s too (press a button on it to use it)\n", SDL_GameControllerName(c));
        return;
    }
}
/* Makes the controller that was touched the game's. */
static void ctrl_use(SDL_JoystickID id) {
    if (ctrl && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ctrl)) == id) return;
    for (int k = 0; k < MAX_CTRLS; k++)
        if (ctrls[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ctrls[k])) == id) {
            if (ctrl) SDL_GameControllerRumble(ctrl, 0, 0, 0);
            ctrl = ctrls[k];
            ctrl_opened();
            return;
        }
}
/* Closes a controller that was unplugged; another one that is in takes its place. */
static void ctrl_remove(SDL_JoystickID id) {
    for (int k = 0; k < MAX_CTRLS; k++) {
        SDL_GameController *c = ctrls[k];
        if (!c || SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c)) != id) continue;
        ctrls[k] = NULL;
        if (c == ctrl) {
            ctrl = NULL;
            ctrl_down = 0;
            port_pad_lx = port_pad_ly = 0x80;
            for (int n = 0; n < MAX_CTRLS && !ctrl; n++) ctrl = ctrls[n];
            if (ctrl) ctrl_opened();
            else prompts_update();
        }
        SDL_GameControllerClose(c);
        return;
    }
}
/* --dualshock: the left stick for the pad's analog bytes (shims/pad.c): a 15 % dead zone, full deflection from 90 %
   (a real stick seldom reaches the ends, where the game reads the d-pad bits) */
/* Turns a position of the stick into the console's, without the centre's noise. */
static int stick_byte(int v) {
    float f = v / 32767.0f, a = f < 0 ? -f : f;
    if (a < 0.15f) return 0x80;
    a = (a - 0.15f) / 0.75f;
    if (a > 1) a = 1;
    int r = (int)(a * 127.5f + 0.5f);
    return f < 0 ? (0x80 - r < 0 ? 0 : 0x80 - r) : (0x7F + r > 0xFF ? 0xFF : 0x7F + r);
}
/* Reads the controller. */
static void ctrl_update(void) {
    unsigned m = ctrl_state();
    if ((m & ~ctrl_down) && kb_last) {   /* a button after the keyboard: the controller's icons again */
        kb_last = 0;
        if (port_prompt_option == -1) prompts_update();
    }
    seen_since |= m & ~ctrl_down;
    ctrl_down = m;
    if (port_dualshock && ctrl) {
        port_pad_lx = stick_byte(SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTX));
        port_pad_ly = stick_byte(SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTY));
    }
}
/* the game's vibration (shims/pad.c, --dualshock): small motor on / off, big motor 0..255 */
#ifdef __ANDROID__
static void android_rumble(int small, int big);
#endif
/* --rumble N: intensity in percent (0..200, default 100; 0 = off), scaling both motors (clamped to full) */
#ifndef PORT2_WASM_HOST   /* (port2/wasm: these live in the wasm module, port2/wasm/sdl_bridge.h) */
int port_rumble_pct = 100;
#endif
/* Vibration with the strength that the player chose. */
static int rumble_scale(int v) {
    v = v * port_rumble_pct / 100;
    return v < 0 ? 0 : v > 255 ? 255 : v;
}
typedef struct {
    int small, big;
} RumbleArgs;
/* Makes the controller vibrate, on the main thread. */
static void rumble_h(void *a) {
    RumbleArgs *r = (RumbleArgs *)a;
    int big = rumble_scale(r->big);
#ifdef __ANDROID__
    /* TombiActivity.rumble: the small motor as a level 0..255 (160 at 100 %, the device vibrator's "on") */
    if (java_pad) {
        android_rumble(r->small ? rumble_scale(160) : 0, big);
        return;
    }
#endif
    if (!ctrl) return;
    /* low frequency = the big motor, high frequency = the small one (full at 100 %); refreshed by every change the
       game makes, capped at 2 s in case a stop never comes */
    int small = r->small ? rumble_scale(255) : 0;
    SDL_GameControllerRumble(ctrl, (Uint16)(big * 257), (Uint16)(small * 257), small || big ? 2000 : 0);
}
/* Makes the controller vibrate. */
void port_window_rumble(int small, int big) {
    if (!win || (port_rumble_pct <= 0 && (small || big))) return;
    RumbleArgs a = { small, big };
    port_host_call(rumble_h, &a);
}

/* Handles the window's messages, on the main thread. */
static void pump_h(void *u) {
    (void)u;
    pump();
}
/* Handles the window's messages: keys, controllers, size and closing. */
static void pump(void) {
#ifdef __3DS__   /* the bottom screen's touches to the panel (n3ds/pica_c3d.c) */
    {
        extern void port_n3ds_touch(void);
        port_n3ds_touch();
    }
#endif
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            port_printf("[port2] window closed\n");
            port_quit(0);
        /* two windows (--second-screen): closing the game's ends the game, closing the panel's hides it */
        case SDL_WINDOWEVENT:
            if (e.window.event != SDL_WINDOWEVENT_CLOSE) break;
            if (pwin && e.window.windowID == SDL_GetWindowID(pwin)) {
                SDL_DestroyWindow(pwin);
                pwin = NULL;
                pwin_closed = 1;
                break;
            }
            {   /* runtime/fuzzy_tracker.c: its own window closed (hidden) */
                extern int port_tracker_window_closed(unsigned);
                if (port_tracker_window_closed(e.window.windowID)) break;
            }
            if (win && e.window.windowID == SDL_GetWindowID(win)) {
                port_printf("[port2] window closed\n");
                port_quit(0);
            }
            break;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
        case SDL_MOUSEMOTION: { /* the panel window (runtime/panel.c) */
            extern void port_panel_touch(int, int, int);
            Uint32 id = e.type == SDL_MOUSEMOTION ? e.motion.windowID : e.button.windowID;
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {   /* runtime/fuzzy_tracker.c */
                extern int port_tracker_click(unsigned, int, int, int);
                if (port_tracker_click(id, win && id == SDL_GetWindowID(win), e.button.x, e.button.y)) break;
            } else if (win && id == SDL_GetWindowID(win)) {   /* (its edges drag) */
                extern int port_tracker_drag(int, int, int);
                int move = e.type == SDL_MOUSEMOTION;
                if (port_tracker_drag(move ? e.motion.x : e.button.x, move ? e.motion.y : e.button.y,
                                      move && (e.motion.state & SDL_BUTTON_LMASK))) break;
            }
            if (!pwin || id != SDL_GetWindowID(pwin)) break;
            if (e.type == SDL_MOUSEMOTION) {
                if (e.motion.state & SDL_BUTTON_LMASK) port_panel_touch(e.motion.x, e.motion.y, 2);
            } else if (e.button.button == SDL_BUTTON_LEFT)
                port_panel_touch(e.button.x, e.button.y, e.type == SDL_MOUSEBUTTONDOWN ? 0 : 1);
            break;
        }
        case SDL_MOUSEWHEEL:   /* the panel window: continuous zoom of the map tab at the cursor (as a touch pinch) */
            {   /* runtime/fuzzy_tracker.c: the wheel scrolls it while it shows */
                extern int port_tracker_wheel(int);
                if (e.wheel.y && (!pwin || e.wheel.windowID != SDL_GetWindowID(pwin)) && port_tracker_wheel(e.wheel.y)) break;
            }
            if (pwin && e.wheel.windowID == SDL_GetWindowID(pwin) && e.wheel.y) {
                extern void port_panel_pinch(float, int, int);
                int mx, my;
                SDL_GetMouseState(&mx, &my);
                port_panel_pinch(e.wheel.y > 0 ? 1.15f : 1 / 1.15f, mx, my);
            }
            break;
        case SDL_KEYDOWN:
            /* keys typed in the panel window drive the panel, not the game */
            if (pwin && e.key.windowID == SDL_GetWindowID(pwin)) {
                extern void port_panel_key(int);
                static const struct { SDL_Scancode sc; int a; } pk[] = { {SDL_SCANCODE_UP, 1}, {SDL_SCANCODE_DOWN, 2}, {SDL_SCANCODE_LEFT, 3},
                    {SDL_SCANCODE_RIGHT, 4}, {SDL_SCANCODE_RETURN, 5}, {SDL_SCANCODE_BACKSPACE, 6}, {SDL_SCANCODE_Q, 7}, {SDL_SCANCODE_E, 8},
                    {SDL_SCANCODE_PAGEDOWN, 9}, {SDL_SCANCODE_MINUS, 9}, {SDL_SCANCODE_KP_MINUS, 9}, {SDL_SCANCODE_PAGEUP, 10}, {SDL_SCANCODE_EQUALS, 10}, {SDL_SCANCODE_KP_PLUS, 10},   /* L1 / R1: map zoom */
                    {SDL_SCANCODE_H, 11}, {SDL_SCANCODE_V, 12}, {SDL_SCANCODE_P, 13} };   /* events: hide / show the selected one, list the hidden ones, pin it */
                for (unsigned i = 0; i < sizeof pk / sizeof pk[0]; i++)
                    if (pk[i].sc == e.key.keysym.scancode) port_panel_key(pk[i].a);
                break;
            }
            {   /* runtime/fuzzy_tracker.c: F2, and its keys while it shows */
                extern int port_tracker_key(int, int);
                if (port_tracker_key((int)e.key.keysym.scancode, e.key.repeat)) break;
            }
            if (e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                port_printf("[port2] escape\n");
                port_quit(0);
            }
            /* --debug-menu */
            if (e.key.keysym.scancode == SDL_SCANCODE_F1 && !e.key.repeat) {
                extern int port_debug_key;
                port_debug_key = 1;
                break;
            }
            if (e.key.keysym.scancode == SDL_SCANCODE_F11 && !e.key.repeat) {
                port_window_fullscreen = !port_window_fullscreen;
                SDL_SetWindowFullscreen(win, port_window_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                break;
            }
            keys_down |= key_mask(e.key.keysym.scancode);
            seen_since |= key_mask(e.key.keysym.scancode);
            if (key_mask(e.key.keysym.scancode) && !kb_last && ctrl) {   /* a game key with a controller in: key caps */
                kb_last = 1;
                if (port_prompt_option == -1) prompts_update();
            }
            break;
        case SDL_KEYUP:
            if (pwin && e.key.windowID == SDL_GetWindowID(pwin)) break;
            keys_down &= ~key_mask(e.key.keysym.scancode);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            ctrl_use(e.cbutton.which);
            ctrl_update();
            break;
        case SDL_CONTROLLERAXISMOTION:
            if (e.caxis.value > 20000 || e.caxis.value < -20000) ctrl_use(e.caxis.which);
            ctrl_update();
            break;
        case SDL_CONTROLLERBUTTONUP: case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP: case SDL_JOYAXISMOTION: case SDL_JOYHATMOTION:
            ctrl_update();
            break;
        case SDL_JOYDEVICEADDED:   /* (every controller is a joystick too) */
            ctrl_add(e.jdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            ctrl_remove(e.cdevice.which);
            break;
        }
    }
}

/* where the logical frame (320 wide whatever the mode, h lines) goes in a W x H output: 4:3 as a PAL TV shows
   256 lines (square pixels with port_window_square), the largest integer vertical scale when the output is within
   1/16 of it (the launcher's own window sizes), else the largest fit that keeps the aspect, centred */
#ifndef PORT2_WASM_HOST   /* (port2/wasm: these live in the wasm module, port2/wasm/sdl_bridge.h) */
int port_window_fit_wide;        /* the frame being shown is a --widescreen one (320 + 2 * pad wide) */
int port_window_fill;            /* --fit: fill the screen with a non-integer scale (keeps the aspect) */
int port_window_fit_w;           /* the frame being shown is h lines of this many square pixels (an HD movie), 0: a game frame */
#endif
/* Place and size of the picture inside the window. */
void port_window_fit(int W, int H, int h, int *x, int *y, int *w, int *hh) {
    extern int port_widescreen;
    /* the 224-line picture (the USA / JP builds, --picture ntsc) fills a 4:3 frame: on a TV the 320 x 224 dots are 1.31:1
       (the console's 320 dots take 48 of the line's 53 us and 224 of its 243 lines are drawn), PAL's 320 x 256 1.39:1;
       both are shown 4:3.  Until 2026-12-31 it took 224 of 240 lines but the whole width, 10:7, the same as square
       pixels (dimx, Steam forum).  The wide frame has the same pixels unless --pixels square (main.c port_ws_pad_for) */
    /* (--zoom-out: the rows above and below the frame are rows of the same picture: the 4:3 shape is the frame's) */
    extern int port_zoom_top, port_zoom_bot;
    int base = port_window_fit_wide ? h - port_zoom_top - port_zoom_bot : h;
    int lw = port_window_square ? 320 : (base * 4 + 1) / 3;
    if (port_window_fit_wide)
        lw = port_window_px_lines ? 320 + 2 * port_widescreen : base * 4 * (320 + 2 * port_widescreen) / (3 * 320);
    if (port_window_fit_w) lw = port_window_fit_w;
    int k = W / lw < H / h ? W / lw : H / h;
    float ow, oh;
    /* (a full screen is always filled: PAL's 256 lines x 4 left black borders on all four sides of a 1080-line one) */
    if (port_window_fill || port_window_fullscreen) k = 0;
    /* an integer scale only while the output is (nearly) that size: the launcher's 1x/2x/3x windows and displays that
       happen to fit. A window the player has dragged bigger, or a display between two multiples, gets the fractional
       fit instead of a picture floating in borders wider than 1/16 of it (keeps the aspect either way) */
    else if (k >= 1 && ((W - lw * k) * 16 > lw * k || (H - h * k) * 16 > h * k)) k = 0;
    if (k >= 1) {
        ow = (float)(lw * k);
        oh = (float)(h * k);
    } else {
        float s = (float)W / lw < (float)H / h ? (float)W / lw : (float)H / h;
        ow = lw * s;
        oh = h * s;
    }
    *w = (int)(ow + 0.5f);
    *hh = (int)(oh + 0.5f);
    /* (the wide frame is a whole number of columns, so its shape misses the screen's by a hair: 2 or 3 black pixels at a
       side of a 1920-wide screen; under 1/200 the picture is stretched over them) */
    if (k < 1 && (W - *w) * 200 <= W) *w = W;
    if (k < 1 && (H - *hh) * 200 <= H) *hh = H;
    *x = (W - *w) / 2;
    *y = (H - *hh) / 2;
}

/* the overlays at window resolution: the --show-fps counter (runtime/fps_overlay.c) over the top-left corner of the
   picture, the movie subtitles (runtime/movie_subs.c) centred at its bottom */
typedef struct {
    SDL_Texture *tex;
    int w, h;
} SoftOverlay;
/* Draws a picture on top of the game, at a given size. */
static void overlay_soft_sized(SoftOverlay *o, const unsigned char *px, int w, int h, int changed, int x, int y, int dw,
                               int dh) {
    if (!o->tex || o->w != w || o->h != h) {
        if (o->tex) SDL_DestroyTexture(o->tex);
        o->tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        if (!o->tex) return;
        SDL_SetTextureBlendMode(o->tex, SDL_BLENDMODE_BLEND);
        o->w = w;
        o->h = h;
        changed = 1;
    }
    if (changed) SDL_UpdateTexture(o->tex, NULL, px, w * 4);
    SDL_Rect r = { x, y, dw, dh };
    SDL_RenderCopy(ren, o->tex, NULL, &r);
}
/* Draws a picture on top of the game. */
static void overlay_soft(SoftOverlay *o, const unsigned char *px, int w, int h, int changed, int x, int y) {
    overlay_soft_sized(o, px, w, h, changed, x, y, w, h);
}
/* Draws the frame counter, the subtitles, the pop-ups and the menus. */
static void overlays_soft(int ix, int iy, int iw, int ih) {
    extern const unsigned char *port_fps_overlay(int, int *, int *, int *);
    extern const unsigned char *port_subs_overlay(int, int, int *, int *, int *);
    extern int port_subs_margin(int);
    static SoftOverlay fps, subs;
    int w, h, changed;
    const unsigned char *px = port_fps_overlay(ih, &w, &h, &changed);
    if (px) overlay_soft(&fps, px, w, h, changed, ix + h / 4, iy + h / 4);
    px = port_subs_overlay(iw, ih, &w, &h, &changed);
    if (px) overlay_soft(&subs, px, w, h, changed, ix + (iw - w) / 2, iy + ih - h - port_subs_margin(ih));
    {   /* the achievements screen (runtime/ach_menu.c), over the whole picture */
        extern const unsigned char *port_am_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        static SoftOverlay am;
        int x, y, dw, dh;
        px = port_am_overlay(iw, ih, &w, &h, &changed, &x, &y, &dw, &dh);
        if (px) overlay_soft_sized(&am, px, w, h, changed, ix + x, iy + y, dw, dh);
    }
    {   /* the Check Tracker (runtime/fuzzy_tracker.c), at the right of the picture */
        extern const unsigned char *port_tracker_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        static SoftOverlay tracker;
        int x, y, dw, dh;
        px = port_tracker_overlay(iw, ih, &w, &h, &changed, &x, &y, &dw, &dh);
        if (px) {
            extern void port_tracker_placed(int, int, int, int);
            overlay_soft_sized(&tracker, px, w, h, changed, ix + x, iy + y, dw, dh);
            port_tracker_placed(ix + x, iy + y, dw, dh);
        }
    }
    {   /* the achievement pop-up (runtime/ach_toast.c; the wasm2c builds: port2/wasm/host_sdl.c bridges it) */
        extern const unsigned char *port_toast_overlay(int, int, int *, int *, int *, int *, int *, int *, int *);
        static SoftOverlay toast;
        int x, y, dw, dh;
        px = port_toast_overlay(iw, ih, &w, &h, &changed, &x, &y, &dw, &dh);
        if (px) overlay_soft_sized(&toast, px, w, h, changed, ix + x, iy + y, dw, dh);
    }
}
typedef struct {
    const unsigned char *px;
    int w, h;
} FrameArgs;
/* Shows a frame, on the main thread. */
static void window_frame_h(void *a) {
    const unsigned char *rgb = ((FrameArgs *)a)->px;
    int w = ((FrameArgs *)a)->w,
        h = ((FrameArgs *)a)->h;
    pump();
    if (!ren) {
        /* (the OpenGL backend presents its own frames, 24-bit ones included, through gpu_gl.c: a renderer made here
           on a window that carries its context would be a second device on the same window, on Windows a Direct3D
           one, and the picture would go to whichever surface the compositor shows last) */
        if (glctx) port_printf("[port2] note: an SDL_Renderer is created on the window that has the OpenGL context\n");
        extern int port_hfr_fps;
        ren = SDL_CreateRenderer(win, -1,
                                 SDL_RENDERER_ACCELERATED | (port_hfr_fps == -2 || port_no_vsync ? 0 : SDL_RENDERER_PRESENTVSYNC));
        if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
        if (!ren) port_fatal("SDL_CreateRenderer: %s", SDL_GetError());
    }
    if (!tex || tex_w != w || tex_h != h) {
        if (tex) SDL_DestroyTexture(tex);
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, w, h);
        tex_w = w;
        tex_h = h;
    }
    SDL_UpdateTexture(tex, NULL, rgb, w * 3);
    SDL_RenderClear(ren);
    {
        int W, H;
        SDL_GetRendererOutputSize(ren, &W, &H);
        extern int port_widescreen;
        port_window_fit_wide = port_widescreen && w == 320 + 2 * port_widescreen;
        SDL_Rect dst;
        port_window_fit_w = h > 512 ? w : 0;   /* (--lrg-videos) */
        port_window_fit(W, H, h, &dst.x, &dst.y, &dst.w, &dst.h);
        port_window_fit_w = 0;
        SDL_RenderCopy(ren, tex, NULL, &dst); /* 512-wide modes show at the same size */
        overlays_soft(dst.x, dst.y, dst.w, dst.h);
    }
    SDL_RenderPresent(ren);
}
/* Shows a frame. */
void port_window_frame(const unsigned char *rgb, int w, int h) {
    if (!win) return;
    FrameArgs a = { rgb, w, h };
    port_host_call(window_frame_h, &a);
}

/* called by pad.c each vblank: every press since the previous vblank counts, so a tap is never lost */
int port_window_poll_pad(unsigned short *out) {
    if (!win) return 0;
    port_host_call(pump_h, 0);
    *out = (unsigned short)(keys_down | ctrl_down | seen_since);
    seen_since &= ~0xFFFFu;
#ifdef __ANDROID__
    *out |= (unsigned short)(java_down | java_seen);
    java_seen &= ~0xFFFFu;
#endif
    return 1;
}
/* called by pad.c each vblank after port_window_poll_pad: the port's actions held now or pressed since the last call
   (A_* >> 16: 1 zoom, 2 turbo, 4 rewind) */
int port_window_poll_actions(void) {
    unsigned m;
    if (!win) return 0;
    m = keys_down | ctrl_down | seen_since;
    seen_since &= 0xFFFFu;
#ifdef __ANDROID__
    m |= java_down | java_seen;
    java_seen &= 0xFFFFu;
#endif
    return (int)(m >> 16);
}

/* --fps auto: the display's refresh rate (Hz), 0 = unknown (no window, or the driver does not say) */
static void refresh_h(void *a) {
    SDL_DisplayMode m;
    *(int *)a = !win || win_hidden || SDL_GetWindowDisplayMode(win, &m) < 0 ? 0
                : m.refresh_rate > 0 && m.refresh_rate <= 360 ? m.refresh_rate : 0;
}
/* Refresh rate of the screen. */
int port_window_refresh(void) {
    int r;
    port_host_call(refresh_h, &r);
    return r;
}

/* --second-screen on the PC: the panel (runtime/panel.c, RGBA) in a window of its own, through the window surface (no
   renderer: the game window may carry the OpenGL context) */
static void panel_window_frame_h(void *a) {
    const unsigned char *rgba = ((FrameArgs *)a)->px;
    int w = ((FrameArgs *)a)->w,
        h = ((FrameArgs *)a)->h;
    if (!pwin) {
        pwin = SDL_CreateWindow("Tombi! - map and status", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, w, h, 0);
        if (!pwin) {
            port_printf("[port2] --second-screen: SDL_CreateWindow: %s\n", SDL_GetError());
            pwin_closed = 1;
            return;
        }
        SDL_RaiseWindow(win);
    }
    {
        int cw, ch;
        SDL_GetWindowSize(pwin, &cw, &ch);
        if (cw != w || ch != h) SDL_SetWindowSize(pwin, w, h);
    }
    SDL_Surface *sf = SDL_GetWindowSurface(pwin);
    if (!sf) return;
    SDL_LockSurface(sf);
    SDL_ConvertPixels(w < sf->w ? w : sf->w, h < sf->h ? h : sf->h, SDL_PIXELFORMAT_ABGR8888, rgba, w * 4,
                      sf->format->format, sf->pixels, sf->pitch);
    SDL_UnlockSurface(sf);
    SDL_UpdateWindowSurface(pwin);
}
/* Shows the panel in its own window or on the second screen. */
void port_panel_window_frame(const unsigned char *rgba, int w, int h) {
#ifdef __3DS__   /* the bottom screen, through the citro3d renderer (n3ds/pica_c3d.c) */
    {
        extern void port_n3ds_panel(const unsigned char *, int, int);
        port_n3ds_panel(rgba, w, h);
        return;
    }
#endif
    if (!win || pwin_closed) return;
    FrameArgs a = { rgba, w, h };
    port_host_call(panel_window_frame_h, &a);
}

#ifdef __ANDROID__
/* TombiActivity.nativePadState(buttons): the PS1 buttons its controller mapping holds (bits as the pad's, P_*); every
   press counts until the next vblank reads it, like the keys */
#include <jni.h>
#include <SDL2/SDL_system.h>
/* Java gives the state of the controller. */
static void JNICALL n_pad_state(JNIEnv *env, jclass c, jint buttons) {
    (void)env;
    (void)c;
    unsigned m = (unsigned)buttons;   /* (PadMap.ps1Bits: the actions over bit 16) */
    java_seen |= m & ~java_down;
    java_down = m;
}
/* TombiActivity.nativePadStick(lx, ly) (--dualshock): the left stick as the pad's analog bytes, 0..255 */
static void JNICALL n_pad_stick(JNIEnv *env, jclass c, jint lx, jint ly) {
    (void)env;
    (void)c;
    port_pad_lx = lx < 0 ? 0 : lx > 255 ? 255 : lx;
    port_pad_ly = ly < 0 ? 0 : ly > 255 ? 255 : ly;
}
/* Gives Java the function of the controller. */
static void android_pad_register_h(void *u) {
    (void)u;
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (!env || !act) {
        port_printf("[port2] nativePadState: no activity\n");
        return;
    }
    jclass cls = (*env)->GetObjectClass(env, act);
    JNINativeMethod m[] = { { "nativePadState", "(I)V", (void *)n_pad_state } };
    if ((*env)->RegisterNatives(env, cls, m, 1) != 0) {
        (*env)->ExceptionClear(env);
        port_printf("[port2] nativePadState: RegisterNatives failed (SDL reads the controller)\n");
    } else {
        java_pad = 1;
        port_printf("[port2] nativePadState ready (TombiActivity maps the controller)\n");
    }
    {
        /* (an older APK has no such method) */
        JNINativeMethod m2[] = { { "nativePadStick", "(II)V", (void *)n_pad_stick } };
        if ((*env)->RegisterNatives(env, cls, m2, 1) != 0) (*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
}
/* TombiActivity.rumble(small, big): the controller's vibrator, or the device's (handhelds) */
static void android_rumble(int small, int big) {
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (!env || !act) return;
    jclass cls = (*env)->GetObjectClass(env, act);
    jmethodID mid = (*env)->GetStaticMethodID(env, cls, "rumble", "(II)V");
    if (mid) (*env)->CallStaticVoidMethod(env, cls, mid, (jint)small, (jint)big);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
}
/* Gives Java the function of the controller, on the main thread. */
static void android_pad_register(void) { port_host_call(android_pad_register_h, 0); }
#endif
