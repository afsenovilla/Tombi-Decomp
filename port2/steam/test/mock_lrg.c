/* A stand-in for Limited Run's Tomba.exe (port2/steam/test_hook.sh): uses version.dll (the hook in the game folder),
   initialises the Steam API as Tomba.exe does, shows a window, then opens the start state named by argv[1] the way its
   menu does when the game starts. Logs to MOCK_LOG_DIR\lrg.log; "lrg emulator" is written only when the hook let
   Limited Run's emulator go on.  MOCK_OVERLAY (a path): loaded first, as Steam puts its overlay into the game. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
__declspec(dllimport) _Bool SteamAPI_Init(void);
/* Writes a line to the test's log. */
static void lg(const char *s) {
    char p[600];
    FILE *f;
    snprintf(p, sizeof p, "%s\\lrg.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((f = fopen(p, "a"))) { fprintf(f, "%s\n", s); fclose(f); }
}
/* Stand-in for LRG's program, for the tests. */
int main(int argc, char **argv) {
    wchar_t self[MAX_PATH + 16], st[64];
    char b[64];
    HWND w;
    FILE *f;
    if (getenv("MOCK_OVERLAY")) LoadLibraryA(getenv("MOCK_OVERLAY"));
    GetSystemDirectoryW(self, MAX_PATH);
    wcscat(self, L"\\kernel32.dll");
    snprintf(b, sizeof b, "version info size %lu", GetFileVersionInfoSizeW(self, NULL));
    lg(b);
    SteamAPI_Init();
    w = CreateWindowW(L"STATIC", L"LRG", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 200, 100, NULL, NULL, NULL, NULL);
    snprintf(b, sizeof b, "window %d", w && IsWindowVisible(w));
    lg(b);
    _snwprintf(st, 64, L"assets\\game\\t_start_%hs.stt", argc > 1 ? argv[1] : "es");
    f = _wfopen(st, L"rb");
    if (f) fclose(f);
    lg("lrg emulator");
    /* the emulator's CD reads (cdriso.c: fseek + fread of a 2352-byte sector): the sector of SYS/LDSYS.BIN that holds
       the Map page's load list, and the next one (must come back as it is on the disc) */
    if ((f = fopen("assets\\data\\t_data_j.car", "rb"))) {
        unsigned char sec[2352];
        for (int k = 0; k < 2; k++) {
            if (_fseeki64(f, (96128LL + k) * 2352, SEEK_SET) || _ftelli64(f) != (96128LL + k) * 2352 ||
                fread(sec, 1, sizeof sec, f) != sizeof sec) break;
            snprintf(b, sizeof b, "car sector %d: %02x%02x%02x%02x", k, sec[24 + 872], sec[25 + 872], sec[26 + 872],
                     sec[27 + 872]);
            lg(b);
        }
        fclose(f);
    }
    return 0;
}
