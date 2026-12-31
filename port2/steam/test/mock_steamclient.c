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
/* Writes a call to the test's log. */
static void lg(const char *s, const char *a) {
    char p[600];
    FILE *f;
    snprintf(p, sizeof p, "%s\\steamclient.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((f = fopen(p, "a"))) {
        fprintf(f, "%s %s\n", s, a ? a : "");
        fclose(f);
    }
}
/* Test version: opens the connection to Steam. */
static int TC pipe_(void *t) { (void)t; lg("Pipe", getenv("SteamAppId")); return 1; }
/* Test version: connects to the player. */
static int TC user_(void *t, int p) { (void)t; (void)p; lg("Connect", 0); return 1; }
static void *TC stats_(void *, int, int, const char *);
/* Test version: asks for the achievements. */
static _Bool TC req_(void *t) { (void)t; lg("Request", 0); return 1; }
/* Test version: only one achievement is already given. */
static _Bool TC get_(void *t, const char *n, _Bool *b) { (void)t; *b = !strcmp(n, "ACH_FROG_FRIEND"); return 1; }
/* Test version: gives an achievement. */
static _Bool TC set_(void *t, const char *n) { (void)t; lg("Set", n); return 1; }
/* Test version: saves the achievements. */
static _Bool TC store_(void *t) { (void)t; lg("Store", 0); return 1; }
/* Test version: takes an achievement away. The port must never do it. */
static _Bool TC clear_(void *t, const char *n) { (void)t; lg("CLEAR", n); return 1; }
/* Test version: gives the picture of an achievement. */
static int TC icon_(void *t, const char *n) { (void)t; lg("Icon", n); return 7; }
/* Test version: gives the name or the text of an achievement. */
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
/* Test version: the game is always in Spanish. */
static const char *TC lang_(void *t) { (void)t; return "spanish"; }
/* Test version: size of a picture. */
static _Bool TC isize_(void *t, int img, unsigned *w, unsigned *h) { (void)t; *w = *h = img == 7 ? 64 : 0; return img == 7; }
/* Test version: pixels of a picture. */
static _Bool TC irgba_(void *t, int img, unsigned char *p, int n) {
    (void)t;
    if (img != 7 || n != 64 * 64 * 4) return 0;
    memset(p, 0x7F, (size_t)n);
    return 1;
}
/* Called when the port uses a wrong place of the table: notes the error. */
static void *nope(void) { lg("WRONG SLOT", 0); return 0; }
static void *client_vt[40], *stats_vt[40], *utils_vt[40], *apps_vt[40];
static void *client_obj = client_vt, *stats_obj = stats_vt, *utils_obj = utils_vt, *apps_obj = apps_vt;
/* Test version: gives the tools interface. */
static void *TC utils_(void *t, int p, const char *v) { (void)t; (void)p; lg("Utils", v); return &utils_obj; }
/* Test version: gives the interface of the apps. */
static void *TC apps_(void *t, int u, int p, const char *v) { (void)t; (void)u; (void)p; lg("Apps", v); return &apps_obj; }
/* Test version: gives the achievement interface. */
static void *TC stats_(void *t, int u, int p, const char *v) { (void)t; (void)u; (void)p; lg("UserStats", v); return &stats_obj; }
/* Test version: builds the tables of functions and gives the client. */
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
/* Test version: gives the messages of Steam. */
__declspec(dllexport) _Bool Steam_BGetCallback(int pipe, void *msg, int *call) { (void)pipe; (void)msg; (void)call; return 0; }
/* Test version: nothing to free. */
__declspec(dllexport) _Bool Steam_FreeLastCallback(int pipe) { (void)pipe; return 1; }
