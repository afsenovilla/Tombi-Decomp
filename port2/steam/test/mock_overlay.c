/* A stand-in for Steam's GameOverlayRenderer64.dll / GameOverlayRenderer.dll (port2/steam/test_hook.sh): logs to
   MOCK_LOG_DIR\overlay.log the name of the program that loaded it, with its SteamGameId. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
/* Stand-in for Steam's overlay, for the tests. */
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    char p[600], exe[MAX_PATH], *b;
    FILE *f;
    (void)h, (void)r;
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    b = strrchr(exe, '\\');
    snprintf(p, sizeof p, "%s\\overlay.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((f = fopen(p, "a"))) {
        fprintf(f, "overlay in %s game %s\n", b ? b + 1 : exe, getenv("SteamGameId") ? getenv("SteamGameId") : "(none)");
        fclose(f);
    }
    return TRUE;
}
