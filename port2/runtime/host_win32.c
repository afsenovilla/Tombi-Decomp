/* Windows host helpers: the clock and sleeps (runtime/main.c has the POSIX ones).  Kept apart from main.c because
 * windows.h claims the Psy-Q names EnterCriticalSection / OpenEvent the game's main() calls. */
#ifdef _WIN32
#include <windows.h>
#include "port_runtime.h"
#include <stdio.h>
#include <string.h>

/* QueryPerformanceCounter for the clock; Sleep() wakes within about 1 ms once timeBeginPeriod(1) is set, so a
   wait sleeps until 2 ms before the deadline and yields the rest (the vblank schedule is absolute, shims/psyq.c) */
static LARGE_INTEGER qpc_freq;
/* Time in microseconds. */
unsigned long long port_time_us(void) {
    LARGE_INTEGER c;
    if (!qpc_freq.QuadPart) {
        QueryPerformanceFrequency(&qpc_freq);
        timeBeginPeriod(1);
    }
    QueryPerformanceCounter(&c);
    return (unsigned long long)((double)c.QuadPart * 1000000.0 / (double)qpc_freq.QuadPart);
}
/* the watchdog's log path (runtime/main.c port_printf): no CRT stream, so a game thread suspended inside fprintf
   cannot block it */
int port_log_is_direct(void) {
    return port_log_direct > 0 || (port_log_direct_tid && GetCurrentThreadId() == port_log_direct_tid);
}
/* Writes straight to the log, without buffers. */
void port_log_write_raw(const char *s, int n) {
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    DWORD w;
    if (h && h != INVALID_HANDLE_VALUE) WriteFile(h, s, (DWORD)n, &w, 0);
}
/* Waits some microseconds. */
void port_sleep_us(unsigned long long us) {
    unsigned long long t0 = port_time_us();
    if (us > 2000) Sleep((DWORD)((us - 2000) / 1000));
    while (port_time_us() - t0 < us) Sleep(0);
}
#endif

#ifdef _WIN32
/* Steam's in-game overlay (and with it the pop-ups of the achievements Tomba.exe unlocks for the port) for the port
   started by the Steam hook (port2/steam/lrg_hook.c): Steam puts its overlay into the 64-bit Tomba.exe it starts, not
   into this 32-bit child, so the hook passes the path of Steam's 32-bit GameOverlayRenderer.dll (the folder of the
   GameOverlayRenderer64.dll in Tomba.exe: only set when the player has the overlay on) and it is loaded here, before
   SDL makes the window and the GL context it hooks.  Steam's SteamGameId / SteamAppId come with Tomba.exe's
   environment.  Nothing happens without TOMBI_STEAM_OVERLAY.  Called first thing in main() (runtime/main.c): not a
   constructor, the port's own __main (shims/psyq.c, the game calls it) replaces the one that runs them. */
void port_steam_overlay(void) {
    char msg[MAX_PATH + 96];
    wchar_t p[MAX_PATH];
    HMODULE m;
    DWORD n = GetEnvironmentVariableW(L"TOMBI_STEAM_OVERLAY", p, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    if ((m = GetModuleHandleW(L"GameOverlayRenderer.dll")))
        snprintf(msg, sizeof msg, "[port] Steam overlay: already loaded by Steam\n");
    else if ((m = LoadLibraryW(p)))
        snprintf(msg, sizeof msg, "[port] Steam overlay: loaded %ls\n", p);
    else
        snprintf(msg, sizeof msg, "[port] Steam overlay: cannot load %ls (error %lu)\n", p, GetLastError());
    port_log_write_raw(msg, (int)strlen(msg));
}
#endif
