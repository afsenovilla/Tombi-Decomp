/* A stand-in port binary (TombiPort\tombi-pc-*.exe) for port2/steam/test_hook.sh: logs its arguments, its folder and
   TOMBI_STEAM_ACH to MOCK_LOG_DIR\port.log and whether Limited Run's window is hidden, then writes two unlock lists
   1.5 s apart, as the port does while it plays. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    char p[600], cwd[MAX_PATH];
    const char *ach = getenv("TOMBI_STEAM_ACH");
    FILE *l, *f;
    HWND w = FindWindowW(L"STATIC", L"LRG");
    snprintf(p, sizeof p, "%s\\port.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if (!(l = fopen(p, "a"))) return 1;
    GetCurrentDirectoryA(MAX_PATH, cwd);
    fprintf(l, "started ach=%s\ncwd %s\nlrg window visible %d\n", ach ? ach : "(none)", cwd, w && IsWindowVisible(w));
    for (int i = 0; i < argc; i++) fprintf(l, "arg %s\n", argv[i]);
    fclose(l);
    printf("port stdout line\n");
    if (ach) {
        Sleep(1500);
        if ((f = fopen(ach, "w"))) { fputs("fog 1\nfrog 2\npants 3\nall 4\n", f); fclose(f); }
        Sleep(1500);
        if ((f = fopen(ach, "w"))) { fputs("fog 1\nfrog 2\npants 3\nall 4\npig_real 5\n", f); fclose(f); }
    }
    return 7;
}
