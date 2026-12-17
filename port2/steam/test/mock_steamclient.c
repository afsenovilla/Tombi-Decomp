/* A stand-in for Steam's steamclient.dll / steamclient64.dll (port2/steam/test_hook.sh): CreateInterface gives an
   ISteamClient ("SteamClient018"), an ISteamUserStats v012, an ISteamUtils and an ISteamApps (language "spanish") with
   the vtable slots runtime/steam_win32.c uses (every achievement's icon is image 7, 64x64); calls
   go to MOCK_LOG_DIR\steamclient.log ("Set NAME" lines are what the stand-in steam_api64.dll reads as unlocked).
   ACH_FROG_FRIEND is already unlocked.  Built for x64 (test_hook.sh) or i686 (the real 32-bit port under Wine):
   the interface methods are __thiscall on i686, as in Steam's MSVC build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__i386__)
#define TC __attribute__((thiscall))
#else
#define TC
#endif
static void lg(const char *s, const char *a) {
    char p[600];
    FILE *f;
    snprintf(p, sizeof p, "%s\\steamclient.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((f = fopen(p, "a"))) {
        fprintf(f, "%s %s\n", s, a ? a : "");
        fclose(f);
    }
}
static int TC pipe_(void *t) { (void)t; lg("Pipe", getenv("SteamAppId")); return 1; }
static int TC user_(void *t, int p) { (void)t; (void)p; lg("Connect", 0); return 1; }
static void *TC stats_(void *, int, int, const char *);
static _Bool TC req_(void *t) { (void)t; lg("Request", 0); return 1; }
static _Bool TC get_(void *t, const char *n, _Bool *b) { (void)t; *b = !strcmp(n, "ACH_FROG_FRIEND"); return 1; }
static _Bool TC set_(void *t, const char *n) { (void)t; lg("Set", n); return 1; }
static _Bool TC store_(void *t) { (void)t; lg("Store", 0); return 1; }
static _Bool TC clear_(void *t, const char *n) { (void)t; lg("CLEAR", n); return 1; }
static int TC icon_(void *t, const char *n) { (void)t; lg("Icon", n); return 7; }
static const char *TC attr_(void *t, const char *n, const char *k) {
    static char b[128];
    (void)t;
    lg("Attr", k);
    if (!strcmp(k, "desc")) {   /* (the pop-up shows it under the name) */
        snprintf(b, sizeof b, "Desc of %s", n);
        return b;
    }
    if (!strcmp(n, "ACH_BLOW_AWAY_THE_THICK_FOG")) return "Despejar la Niebla";
    snprintf(b, sizeof b, "Name of %s", n);
    return b;
}
static void *TC utils_(void *, int, const char *);
static void *TC apps_(void *, int, int, const char *);
static const char *TC lang_(void *t) { (void)t; return "spanish"; }
static _Bool TC isize_(void *t, int img, unsigned *w, unsigned *h) { (void)t; *w = *h = img == 7 ? 64 : 0; return img == 7; }
static _Bool TC irgba_(void *t, int img, unsigned char *p, int n) {
    (void)t;
    if (img != 7 || n != 64 * 64 * 4) return 0;
    memset(p, 0x7F, (size_t)n);
    return 1;
}
static void *nope(void) { lg("WRONG SLOT", 0); return 0; }
static void *client_vt[40], *stats_vt[40], *utils_vt[40], *apps_vt[40];
static void *client_obj = client_vt, *stats_obj = stats_vt, *utils_obj = utils_vt, *apps_obj = apps_vt;
static void *TC utils_(void *t, int p, const char *v) { (void)t; (void)p; lg("Utils", v); return &utils_obj; }
static void *TC apps_(void *t, int u, int p, const char *v) { (void)t; (void)u; (void)p; lg("Apps", v); return &apps_obj; }
static void *TC stats_(void *t, int u, int p, const char *v) { (void)t; (void)u; (void)p; lg("UserStats", v); return &stats_obj; }
__declspec(dllexport) void *CreateInterface(const char *v, int *rc) {
    (void)rc;
    for (int i = 0; i < 40; i++) client_vt[i] = stats_vt[i] = utils_vt[i] = apps_vt[i] = (void *)nope;
    client_vt[0] = (void *)pipe_, client_vt[2] = (void *)user_, client_vt[13] = (void *)stats_;
    client_vt[9] = (void *)utils_, client_vt[15] = (void *)apps_;
    stats_vt[11] = (void *)icon_, stats_vt[12] = (void *)attr_;
    utils_vt[5] = (void *)isize_, utils_vt[6] = (void *)irgba_;
    apps_vt[4] = (void *)lang_;
    stats_vt[0] = (void *)req_, stats_vt[6] = (void *)get_, stats_vt[7] = (void *)set_, stats_vt[8] = (void *)clear_;
    stats_vt[10] = (void *)store_;
    lg("CreateInterface", v);
    return strcmp(v, "SteamClient018") ? NULL : &client_obj;
}
__declspec(dllexport) _Bool Steam_BGetCallback(int pipe, void *msg, int *call) { (void)pipe; (void)msg; (void)call; return 0; }
__declspec(dllexport) _Bool Steam_FreeLastCallback(int pipe) { (void)pipe; return 1; }
