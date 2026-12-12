/* A stand-in for Steam's steamclient.dll / steamclient64.dll (port2/steam/test_hook.sh): CreateInterface gives an
   ISteamClient ("SteamClient018") and an ISteamUserStats v012 with the vtable slots runtime/steam_win32.c uses; calls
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
static void *nope(void) { lg("WRONG SLOT", 0); return 0; }
static void *client_vt[40], *stats_vt[40];
static void *client_obj = client_vt, *stats_obj = stats_vt;
static void *TC stats_(void *t, int u, int p, const char *v) { (void)t; (void)u; (void)p; lg("UserStats", v); return &stats_obj; }
__declspec(dllexport) void *CreateInterface(const char *v, int *rc) {
    (void)rc;
    for (int i = 0; i < 40; i++) client_vt[i] = stats_vt[i] = (void *)nope;
    client_vt[0] = (void *)pipe_, client_vt[2] = (void *)user_, client_vt[13] = (void *)stats_;
    stats_vt[0] = (void *)req_, stats_vt[6] = (void *)get_, stats_vt[7] = (void *)set_, stats_vt[8] = (void *)clear_;
    stats_vt[10] = (void *)store_;
    lg("CreateInterface", v);
    return strcmp(v, "SteamClient018") ? NULL : &client_obj;
}
__declspec(dllexport) _Bool Steam_BGetCallback(int pipe, void *msg, int *call) { (void)pipe; (void)msg; (void)call; return 0; }
__declspec(dllexport) _Bool Steam_FreeLastCallback(int pipe) { (void)pipe; return 1; }
