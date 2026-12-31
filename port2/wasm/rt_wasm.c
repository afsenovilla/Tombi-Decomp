/* wasm32 build (port2/wasm): the host-only parts of the runtime, and the module's side of the bridge to the native host.
 *  - runtime/lowmem.c (signal handlers): not needed; null-page accesses are linear-memory accesses redirected by
 *    patch_w2c.py, division by zero gets the R3000 result there too.  runtime/watchdog.c: no watchdog thread.
 *  - runtime/sdl.c is compiled for the HOST (natively, with sdl_bridge.h): its entry points are imports of module
 *    "port" (wasm_compat.h), the variables it shares with the game are defined here (they live in linear memory)
 *    and the host reaches them through port_wasm_var().
 *  - shims/gpu_gl.c is compiled into the module; its GL calls are imports (gl_wasm.h, served by host_gl.c).
 *  - exports for the host: the mixer pull of the audio callback (run on a second instance with its own shadow stack,
 *    host.c), log / fatal / quit, the panel's input, the fps overlay. */
#include <stdio.h>
#include <string.h>
#include "port_runtime.h"
#include "../shims/gpu_backend.h"
#include "bridge_vars.h"

#define EXPORT(name) __attribute__((export_name(#name), used))

/* lowmem.c */
volatile unsigned long port_low_count, port_low_writes;
/* Not needed here: the game has its own memory. */
void port_low_second(char *buf, int size) { if (size) buf[0] = 0; }
/* Not needed here. */
void port_low_report(void) {}
/* Not needed here. */
int port_exec_from_ram_calls(void) { return 0; }
/* Not needed here. */
void port_dump_stack(unsigned long esp) { (void)esp; }
/* Not needed here. */
void port_lowmem_install(void) {}
/* watchdog.c */
static const char *trace_what; static int trace_arg, trace_frame;
/* Notes the last thing that the game was doing. */
void port_trace(const char *what, int arg) { trace_what = what; trace_arg = arg; trace_frame = port_frame; }
/* Gives the last thing that the game was doing. */
const char *port_trace_last(int *arg, int *frame) { *arg = trace_arg; *frame = trace_frame; return trace_what; }
int port_watchdog_seconds = 3;
/* Not needed here: the host watches the game. */
void port_watchdog_start(void) {}

/* sdl.c's variables (the host's sdl.c uses them through port_wasm_var) */
int port_window, port_window_scale = 2, port_window_square, port_window_px_lines, port_window_fullscreen, port_window_fit_wide, port_window_fill, port_window_fit_w, port_no_vsync;
int port_rumble_pct = 100;

extern int port_hfr_fps, port_prompt_option, port_prompt_style, port_prompt_map_fixed, port_prompt_src[4], port_prompt_key[9],
    port_dualshock, port_pad_lx, port_pad_ly, port_debug_key, port_exit_status, port_clean_exit, port_renderer, port_widescreen;
extern int port_zoom_top, port_zoom_bot, port_zoom_user_off, port_zoom_base_pad;   /* (shims/gpu.c: --zoom-out) */
EXPORT(port_wasm_var) int *port_wasm_var(int i) {
#define PORT_WASM_VAR_CASE(name) case PORT_WASM_VAR_##name: return &name;
    switch (i) {
    PORT_WASM_BRIDGE_VARS(PORT_WASM_VAR_CASE)
    case PORT_WASM_VAR_port_prompt_src: return port_prompt_src;
    case PORT_WASM_VAR_port_prompt_key: return port_prompt_key;
    }
    return 0;
}

/* a scratch area the host writes call arguments into (game thread only) and the audio callback's buffers */
static char scratch[8192] __attribute__((aligned(16)));
/* Memory that the host uses to pass texts to the game. */
EXPORT(port_wasm_scratch) char *port_wasm_scratch(void) { return scratch; }
static short audio_buf[4096 * 2] __attribute__((aligned(16)));
static char audio_stack[256 * 1024] __attribute__((aligned(16)));
/* Memory and stack for the sound, and the functions that give the samples to the host. */
EXPORT(port_wasm_audio_buf) short *port_wasm_audio_buf(void) { return audio_buf; }
EXPORT(port_wasm_audio_stack_top) char *port_wasm_audio_stack_top(void) { return audio_stack + sizeof audio_stack; }
EXPORT(port_wasm_sound_pull) int port_wasm_sound_pull(int frames) { return port_sound_pull(audio_buf, frames > 4096 ? 4096 : frames); }
EXPORT(port_wasm_sound_pulled) void port_wasm_sound_pulled(int on) { port_sound_pulled(on); }

/* Calls from the host: log, error and exit. */
EXPORT(port_wasm_log) void port_wasm_log(const char *s) { port_printf("%s", s); }
EXPORT(port_wasm_fatal) void port_wasm_fatal(const char *s) { port_fatal("%s", s); }
EXPORT(port_wasm_quit) void port_wasm_quit(int code) { port_quit(code); }

void port_panel_touch(int x, int y, int action), port_panel_key(int a), port_panel_pinch(float f, int x, int y), port_panel_size(int w, int h);
/* Calls from the host: what the player does on the panel. */
EXPORT(port_wasm_panel_touch) void port_wasm_panel_touch(int x, int y, int action) { port_panel_touch(x, y, action); }
EXPORT(port_wasm_panel_key) void port_wasm_panel_key(int a) { port_panel_key(a); }
EXPORT(port_wasm_panel_pinch) void port_wasm_panel_pinch(float f, int x, int y) { port_panel_pinch(f, x, y); }
EXPORT(port_wasm_panel_size) void port_wasm_panel_size(int w, int h) { port_panel_size(w, h); }
extern int port_panel_canvas_out;
/* Tells the panel that its picture is shown outside. */
EXPORT(port_wasm_panel_canvas_out) void port_wasm_panel_canvas_out(int on) { port_panel_canvas_out = on; }
extern const unsigned char *port_fps_overlay(int img_h, int *w, int *h, int *changed);
/* out[0..2] = w, h, changed; returns the RGBA8 pixels (linear address) or 0 */
EXPORT(port_wasm_fps_overlay) const unsigned char *port_wasm_fps_overlay(int img_h, int *out) { return port_fps_overlay(img_h, &out[0], &out[1], &out[2]); }
extern const unsigned char *port_subs_overlay(int img_w, int img_h, int *w, int *h, int *changed);
extern int port_subs_margin(int img_h);
/* the movie subtitles (runtime/movie_subs.c): the same, out[3] = the margin under them */
EXPORT(port_wasm_subs_overlay) const unsigned char *port_wasm_subs_overlay(int img_w, int img_h, int *out) {
    out[3] = port_subs_margin(img_h);
    return port_subs_overlay(img_w, img_h, &out[0], &out[1], &out[2]);
}

extern const unsigned char *port_toast_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y,
                                              int *dw, int *dh);
/* the achievement pop-up (runtime/ach_toast.c): out[0..6] = w, h, changed, x, y, drawn w, drawn h */
EXPORT(port_wasm_toast_overlay) const unsigned char *port_wasm_toast_overlay(int pic_w, int pic_h, int *out) {
    return port_toast_overlay(pic_w, pic_h, &out[0], &out[1], &out[2], &out[3], &out[4], &out[5], &out[6]);
}

extern const unsigned char *port_am_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y,
                                           int *dw, int *dh);
/* the achievements screen (runtime/ach_menu.c): the same out[0..6] */
EXPORT(port_wasm_am_overlay) const unsigned char *port_wasm_am_overlay(int pic_w, int pic_h, int *out) {
    return port_am_overlay(pic_w, pic_h, &out[0], &out[1], &out[2], &out[3], &out[4], &out[5], &out[6]);
}

/* the host passes its working directory as PWD (port2/wasm/host.c): relative paths as on the PC build */
#include <stdlib.h>
#include <unistd.h>
/* Starts in the folder that the program was run from. */
__attribute__((constructor)) static void port_wasm_cwd(void) { const char *p = getenv("PWD"); if (p && *p) chdir(p); }
