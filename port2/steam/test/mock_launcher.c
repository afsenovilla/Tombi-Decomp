/* A stand-in TombiPort\tombi-port.exe (and Tomba_LRG.exe) for port2/steam/test_bridge.sh: logs its arguments and
   TOMBI_STEAM_ACH to MOCK_LOG_DIR\launcher.log, then starts itself as "child" and exits at once; the child (the
   "game", which outlives the launcher as the real game can) writes two unlock lists 1.5 s apart. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    char p[600], cmd[700];
    const char *ach = getenv("TOMBI_STEAM_ACH");
    FILE *l, *f;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    snprintf(p, sizeof p, "%s\\launcher.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if (!(l = fopen(p, "a"))) return 1;
    if (argc > 1 && !strcmp(argv[1], "child")) {
        if (ach) {
            Sleep(1500);
            if ((f = fopen(ach, "w"))) { fputs("fog 1\nfrog 2\npants 3\nall 4\n", f); fclose(f); }
            Sleep(1500);
            if ((f = fopen(ach, "w"))) { fputs("fog 1\nfrog 2\npants 3\nall 4\npig_real 5\n", f); fclose(f); }
        }
        fprintf(l, "child done\n");
        fclose(l);
        return 0;
    }
    fprintf(l, "started ach=%s\n", ach ? ach : "(none)");
    for (int i = 1; i < argc; i++) fprintf(l, "arg %s\n", argv[i]);
    fclose(l);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    snprintf(cmd, sizeof cmd, "\"%s\" child", argv[0]);
    if (CreateProcessA(argv[0], cmd, 0, 0, 0, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
    return 0;
}
