/* A stand-in port binary (TombiPort\tombi-pc-*.exe) for port2/steam/test_hook.sh: logs its arguments, its folder and
   TOMBI_STEAM_ACH to MOCK_LOG_DIR\port.log and whether Limited Run's window is hidden, then writes two unlock lists
   1.5 s apart, as the port does while it plays.  Linked with the port's runtime/host_win32.c, whose start-up call
   loads Steam's overlay when the hook passes TOMBI_STEAM_OVERLAY, and with runtime/steam_win32.c, which unlocks the
   achievements through Steam's steamclient.dll when it passes TOMBI_STEAM_CLIENT. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
volatile int port_log_direct;   /* runtime/host_win32.c's needs */
unsigned long port_log_direct_tid;
void port_steam_overlay(void), port_steam_client(void);
/* runtime/ach_toast.c's entry points that runtime/steam_win32.c calls: logged */
static void plog(const char *fmt, const char *a, const char *b, int w, int h) {
    char p[600];
    FILE *l;
    snprintf(p, sizeof p, "%s\\port.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if ((l = fopen(p, "a"))) {
        fprintf(l, fmt, a, b, w, h);
        fclose(l);
    }
}
/* Writes the achievement pop-up to the log instead of showing it. */
void port_toast_push(const char *title, const char *name, const unsigned char *icon, int iw, int ih) {
    plog("toast %s|%s|%dx%d\n", title, name, icon ? iw : 0, icon ? ih : 0);
}
/* Gives a test title for the pop-up. */
const char *port_toast_title(const char *lang) {
    static char b[64];
    snprintf(b, sizeof b, "title(%s)", lang);
    return b;
}
/* Writes the achievement's picture to the log. */
void port_ach_art_steam(const char *id, const unsigned char *rgba, unsigned w, unsigned h) {
    plog("art %s%s%dx%d\n", id, "", rgba ? (int)w : 0, rgba ? (int)h : 0);
}
/* Writes the pop-up's sound to the log. */
int port_toast_sound_wav(const unsigned char *d, long n) {
    (void)d;
    plog("sound %s%s%d bytes (%d)\n", "", "", (int)n, 0);
    return 1;
}
/* Stand-in for the port, for the tests. */
int main(int argc, char **argv) {
    char p[600], cwd[MAX_PATH];
    const char *ach = getenv("TOMBI_STEAM_ACH");
    FILE *l, *f;
    HWND w = FindWindowW(L"STATIC", L"LRG");
    port_steam_overlay();   /* as the port's main() does first */
    port_steam_client();
    snprintf(p, sizeof p, "%s\\port.log", getenv("MOCK_LOG_DIR") ? getenv("MOCK_LOG_DIR") : ".");
    if (!(l = fopen(p, "a"))) return 1;
    GetCurrentDirectoryA(MAX_PATH, cwd);
    fprintf(l, "overlay %s\n", getenv("TOMBI_STEAM_OVERLAY") ? getenv("TOMBI_STEAM_OVERLAY") : "(none)");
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
    if (getenv("TOMBI_STEAM_CLIENT")) Sleep(1000);   /* (the real port goes on playing: its Steam line catches up) */
    return 7;
}
