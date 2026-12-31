// FUNC 80016b50 344 MAIN0
// MATCHING 80016b50 344
// VERSION SLPS_01144 slps01144 800160EC 344
// VERSION SLPM_80165 slpm80165 800157BC 344
// VERSION BETA_980203 beta980203 8001674C 344
// VERSION SCUS_94236 scus94236 80016AF4 344
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 80016B50 (initGraphics.c): 128 -> 112.
#include "globals.h"
typedef struct { short x, y, w, h; } R;
extern short BASE_MATRIX, A0fa, A0fc, A0fe, A100, A102, A104, A106, A108;
extern int A114, A110, A10c;
extern short B0e2, VIEW_CAMERA_ROT_Y, B0ea, VIEW_CAMERA_X, VIEW_CAMERA_Y, B0f6;
extern char VIEW_CAMERA[], LIGHTING[];
extern short FRAME_BUFFER_INDEX;
extern void *CURRENT_OT;
extern void FUN_80063fdc(int, int), FUN_80063ffc(int), getBaseMatrix(char *), initLighting(char *);
extern void initDisplay(int, int, int), FUN_8005f290(R *, int, int, int), FUN_8005f604(char *, int);

/* Sets up the projection, the camera, the lights and the display, and clears video memory. */
void initGraphics(void)
{
    R r;
    FUN_80063fdc(0xa0, 0x70);
    FUN_80063ffc(0x220);
    BASE_MATRIX = 0x1000;
    A0fa = 0;
    A0fc = 0;
    A0fe = 0;
    A100 = 0x1000;
    A102 = 0;
    A104 = 0;
    A106 = 0;
    A108 = 0x1000;
    A114 = 0;
    A110 = 0;
    A10c = 0;
    getBaseMatrix(VIEW_CAMERA);
    B0e2 = 0;
    VIEW_CAMERA_ROT_Y = 0;
    B0ea = -0x220;
    VIEW_CAMERA_X = 0;
    VIEW_CAMERA_Y = 0;
    B0f6 = 0;
    initLighting(LIGHTING);
    initDisplay(0x60, 0x97, 0xff);
    r.w = 0x400;
    r.x = 0;
    r.y = 0;
    r.h = 0x200;
    FUN_8005f290(&r, 0, 0, 0);
    FUN_8005f604(OT_FRAMEBUFFER, 0x328);
    FUN_8005f604(OT_FRAMEBUFFER + 0xd10, 0x328);
    FRAME_BUFFER_INDEX = 0;
    CURRENT_OT = OT_FRAMEBUFFER;
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80016B50 (initGraphics.c): geometry offset y 0x70 and 0x808-entry ordering tables (PAL
// 0x80, 0x328).
#include "globals.h"
typedef struct { short x, y, w, h; } R;
extern short BASE_MATRIX, A0fa, A0fc, A0fe, A100, A102, A104, A106, A108;
extern int A114, A110, A10c;
extern short B0e2, VIEW_CAMERA_ROT_Y, B0ea, VIEW_CAMERA_X, VIEW_CAMERA_Y, B0f6;
extern char VIEW_CAMERA[], LIGHTING[];
extern short FRAME_BUFFER_INDEX;
extern void *CURRENT_OT;
extern void FUN_80063fdc(int, int), FUN_80063ffc(int), getBaseMatrix(char *), initLighting(char *);
extern void initDisplay(int, int, int), FUN_8005f290(R *, int, int, int), FUN_8005f604(char *, int);

/* Sets up the projection, the camera, the lights and the display, and clears video memory. */
void initGraphics(void)
{
    R r;
    FUN_80063fdc(0xa0, 0x70);
    FUN_80063ffc(0x220);
    BASE_MATRIX = 0x1000;
    A0fa = 0;
    A0fc = 0;
    A0fe = 0;
    A100 = 0x1000;
    A102 = 0;
    A104 = 0;
    A106 = 0;
    A108 = 0x1000;
    A114 = 0;
    A110 = 0;
    A10c = 0;
    getBaseMatrix(VIEW_CAMERA);
    B0e2 = 0;
    VIEW_CAMERA_ROT_Y = 0;
    B0ea = -0x220;
    VIEW_CAMERA_X = 0;
    VIEW_CAMERA_Y = 0;
    B0f6 = 0;
    initLighting(LIGHTING);
    initDisplay(0x60, 0x97, 0xff);
    r.w = 0x400;
    r.x = 0;
    r.y = 0;
    r.h = 0x200;
    FUN_8005f290(&r, 0, 0, 0);
    FUN_8005f604(OT_FRAMEBUFFER, 0x808);
    FUN_8005f604(OT_FRAMEBUFFER + 0x2090, 0x808);
    FRAME_BUFFER_INDEX = 0;
    CURRENT_OT = OT_FRAMEBUFFER;
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 80016B50 (initGraphics.c): SLPS_01144 branch of src/initGraphics.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL main0 80016B50 (initGraphics.c): 128 -> 112.
#include "globals.h"
typedef struct { short x, y, w, h; } R;
extern short BASE_MATRIX, A0fa, A0fc, A0fe, A100, A102, A104, A106, A108;
extern int A114, A110, A10c;
extern short B0e2, VIEW_CAMERA_ROT_Y, B0ea, VIEW_CAMERA_X, VIEW_CAMERA_Y, B0f6;
extern char VIEW_CAMERA[], LIGHTING[];
extern short FRAME_BUFFER_INDEX;
extern void *CURRENT_OT;
extern void FUN_80063fdc(int, int), FUN_80063ffc(int), getBaseMatrix(char *), initLighting(char *);
extern void initDisplay(int, int, int), FUN_8005f290(R *, int, int, int), FUN_8005f604(char *, int);

/* Sets up the projection, the camera, the lights and the display, and clears video memory. */
void initGraphics(void)
{
    R r;
    FUN_80063fdc(0xa0, 0x70);
    FUN_80063ffc(0x220);
    BASE_MATRIX = 0x1000;
    A0fa = 0;
    A0fc = 0;
    A0fe = 0;
    A100 = 0x1000;
    A102 = 0;
    A104 = 0;
    A106 = 0;
    A108 = 0x1000;
    A114 = 0;
    A110 = 0;
    A10c = 0;
    getBaseMatrix(VIEW_CAMERA);
    B0e2 = 0;
    VIEW_CAMERA_ROT_Y = 0;
    B0ea = -0x220;
    VIEW_CAMERA_X = 0;
    VIEW_CAMERA_Y = 0;
    B0f6 = 0;
    initLighting(LIGHTING);
    initDisplay(0x60, 0x97, 0xff);
    r.w = 0x400;
    r.x = 0;
    r.y = 0;
    r.h = 0x200;
    FUN_8005f290(&r, 0, 0, 0);
    FUN_8005f604(OT_FRAMEBUFFER, 0x328);
    FUN_8005f604(OT_FRAMEBUFFER + 0xd10, 0x328);
    FRAME_BUFFER_INDEX = 0;
    CURRENT_OT = OT_FRAMEBUFFER;
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL main0 80016B50 (initGraphics.c): SLPS_01144 branch of src/initGraphics.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL main0 80016B50 (initGraphics.c): 128 -> 112.
#include "globals.h"
typedef struct { short x, y, w, h; } R;
extern short BASE_MATRIX, A0fa, A0fc, A0fe, A100, A102, A104, A106, A108;
extern int A114, A110, A10c;
extern short B0e2, VIEW_CAMERA_ROT_Y, B0ea, VIEW_CAMERA_X, VIEW_CAMERA_Y, B0f6;
extern char VIEW_CAMERA[], LIGHTING[];
extern short FRAME_BUFFER_INDEX;
extern void *CURRENT_OT;
extern void FUN_80063fdc(int, int), FUN_80063ffc(int), getBaseMatrix(char *), initLighting(char *);
extern void initDisplay(int, int, int), FUN_8005f290(R *, int, int, int), FUN_8005f604(char *, int);

/* Sets up the projection, the camera, the lights and the display, and clears video memory. */
void initGraphics(void)
{
    R r;
    FUN_80063fdc(0xa0, 0x70);
    FUN_80063ffc(0x220);
    BASE_MATRIX = 0x1000;
    A0fa = 0;
    A0fc = 0;
    A0fe = 0;
    A100 = 0x1000;
    A102 = 0;
    A104 = 0;
    A106 = 0;
    A108 = 0x1000;
    A114 = 0;
    A110 = 0;
    A10c = 0;
    getBaseMatrix(VIEW_CAMERA);
    B0e2 = 0;
    VIEW_CAMERA_ROT_Y = 0;
    B0ea = -0x220;
    VIEW_CAMERA_X = 0;
    VIEW_CAMERA_Y = 0;
    B0f6 = 0;
    initLighting(LIGHTING);
    initDisplay(0x60, 0x97, 0xff);
    r.w = 0x400;
    r.x = 0;
    r.y = 0;
    r.h = 0x200;
    FUN_8005f290(&r, 0, 0, 0);
    FUN_8005f604(OT_FRAMEBUFFER, 0x328);
    FUN_8005f604(OT_FRAMEBUFFER + 0xd10, 0x328);
    FRAME_BUFFER_INDEX = 0;
    CURRENT_OT = OT_FRAMEBUFFER;
}
#else
#include "globals.h"
typedef struct { short x, y, w, h; } R;
extern short BASE_MATRIX, A0fa, A0fc, A0fe, A100, A102, A104, A106, A108;
extern int A114, A110, A10c;
extern short B0e2, VIEW_CAMERA_ROT_Y, B0ea, VIEW_CAMERA_X, VIEW_CAMERA_Y, B0f6;
extern char VIEW_CAMERA[], LIGHTING[];
extern short FRAME_BUFFER_INDEX;
extern void *CURRENT_OT;
extern void FUN_80063fdc(int, int), FUN_80063ffc(int), getBaseMatrix(char *), initLighting(char *);
extern void initDisplay(int, int, int), FUN_8005f290(R *, int, int, int), FUN_8005f604(char *, int);

/* Sets up the projection, the camera, the lights and the display, and clears video memory. */
void initGraphics(void)
{
    R r;
    FUN_80063fdc(0xa0, 0x80);
    FUN_80063ffc(0x220);
    BASE_MATRIX = 0x1000;
    A0fa = 0;
    A0fc = 0;
    A0fe = 0;
    A100 = 0x1000;
    A102 = 0;
    A104 = 0;
    A106 = 0;
    A108 = 0x1000;
    A114 = 0;
    A110 = 0;
    A10c = 0;
    getBaseMatrix(VIEW_CAMERA);
    B0e2 = 0;
    VIEW_CAMERA_ROT_Y = 0;
    B0ea = -0x220;
    VIEW_CAMERA_X = 0;
    VIEW_CAMERA_Y = 0;
    B0f6 = 0;
    initLighting(LIGHTING);
    initDisplay(0x60, 0x97, 0xff);
    r.w = 0x400;
    r.x = 0;
    r.y = 0;
    r.h = 0x200;
    FUN_8005f290(&r, 0, 0, 0);
    FUN_8005f604(OT_FRAMEBUFFER, 0x328);
    FUN_8005f604(OT_FRAMEBUFFER + 0xd10, 0x328);
    FRAME_BUFFER_INDEX = 0;
    CURRENT_OT = OT_FRAMEBUFFER;
}
#endif
