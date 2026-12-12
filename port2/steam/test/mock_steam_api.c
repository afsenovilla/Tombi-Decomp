/* A stand-in steam_api64.dll for port2/steam/test_bridge.sh: logs the calls the bridge makes to MOCK_LOG_DIR\steam.log.
   GetAchievement answers "stats not received" for the first callbacks (as Steam does until UserStatsReceived), and
   reports ACH_FROG_FRIEND as already unlocked, and those the port set through the stand-in steamclient.dll (its log).
   MOCK_STEAMCLIENT64 (a path): loaded by SteamAPI_Init, as the real one loads Steam's steamclient64.dll. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int obj, calls;
static void lg(const char *s, const char *a) {
    char p[600];
    FILE *f;
    snprintf(p, sizeof p, "%s\\steam.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((f = fopen(p, "a"))) {
        fprintf(f, "%s %s\n", s, a ? a : "");
        fclose(f);
    }
}
__declspec(dllexport) _Bool SteamAPI_Init(void) {
    if (getenv("MOCK_STEAMCLIENT64")) LoadLibraryA(getenv("MOCK_STEAMCLIENT64"));
    lg("Init", getenv("SteamAppId"));
    return 1;
}
static int set_by_port(const char *n) {
    char p[600], line[256], want[256];
    int r = 0;
    FILE *f;
    snprintf(p, sizeof p, "%s\\steamclient.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    snprintf(want, sizeof want, "Set %s\n", n);
    if ((f = fopen(p, "r"))) {
        while (!r && fgets(line, sizeof line, f)) r = !strcmp(line, want);
        fclose(f);
    }
    return r;
}
__declspec(dllexport) void SteamAPI_Shutdown(void) { lg("Shutdown", 0); }
__declspec(dllexport) void SteamAPI_RunCallbacks(void) { calls++; }
__declspec(dllexport) _Bool SteamAPI_RestartAppIfNecessary(unsigned a) {
    char b[32];
    snprintf(b, sizeof b, "%u", a);
    lg("Restart", b);
    return 0;
}
__declspec(dllexport) void *SteamAPI_SteamUserStats_v012(void) { return &obj; }
__declspec(dllexport) _Bool SteamAPI_ISteamUserStats_RequestCurrentStats(void *s) { (void)s; lg("Request", 0); return 1; }
__declspec(dllexport) _Bool SteamAPI_ISteamUserStats_StoreStats(void *s) { (void)s; lg("Store", 0); return 1; }
__declspec(dllexport) _Bool SteamAPI_ISteamUserStats_GetAchievement(void *s, const char *n, _Bool *b) {
    (void)s;
    if (calls < 3) return 0;
    *b = !strcmp(n, "ACH_FROG_FRIEND") || set_by_port(n);
    return 1;
}
__declspec(dllexport) void *SteamAPI_SteamApps_v008(void) { return &obj; }
__declspec(dllexport) const char *SteamAPI_ISteamApps_GetCurrentGameLanguage(void *s) { (void)s; return "spanish"; }
__declspec(dllexport) _Bool SteamAPI_ISteamUserStats_SetAchievement(void *s, const char *n) { (void)s; lg("Set", n); return 1; }
