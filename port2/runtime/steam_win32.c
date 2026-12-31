/* Steam achievements unlocked by the port itself (Windows, started by the Steam hook, port2/steam/lrg_hook.c).
 *
 * The hook can unlock them through Limited Run's steam_api64.dll in Tomba.exe, but Steam then shows its pop-up in
 * Tomba.exe's overlay, whose window is hidden while the port plays: the achievement was in Steam, the pop-up nowhere
 * (the user, 2026-12-12).  So the port talks to Steam too, as a Steam game's process does: the hook passes the 32-bit
 * steamclient.dll of the player's Steam folder (TOMBI_STEAM_CLIENT); this file loads it, opens a pipe to the running
 * Steam with the SteamAppId / SteamGameId inherited from Tomba.exe, and sets every id that the port writes to
 * TOMBI_STEAM_ACH (runtime/achievements.c) with Limited Run's name (port2/steam/ach_names.h).  The hook sets an id
 * itself only if it is still locked a few seconds later.  Only ever sets one, never clears one.
 *
 * steamclient.dll's interfaces are C++ objects (MSVC, __thiscall): ISteamClient "SteamClient018" and ISteamUserStats
 * "STEAMUSERSTATS_INTERFACE_VERSION012" (the one Limited Run's exe uses), vtable slots as in the Steamworks headers
 * (overloads in MSVC's order, as Steam Achievement Manager declares them).  Log lines: "[steam] ...". */
#ifdef _WIN32
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "../steam/ach_names.h"
void port_log_write_raw(const char *s, int n);   /* runtime/host_win32.c */

#if defined(__i386__)
#define THISCALL __attribute__((thiscall))
#else
#define THISCALL
#endif
typedef void *(__cdecl *FnCreateInterface)(const char *, int *);
typedef BOOLEAN(__cdecl *FnGetCallback)(int, void *, int *);
typedef BOOLEAN(__cdecl *FnFreeLastCallback)(int);
typedef int(THISCALL *FnCreatePipe)(void *);
typedef int(THISCALL *FnConnectUser)(void *, int);
typedef void *(THISCALL *FnGetUserStats)(void *, int, int, const char *);
typedef BOOLEAN(THISCALL *FnStats0)(void *);
typedef BOOLEAN(THISCALL *FnGetAch)(void *, const char *, BOOLEAN *);
typedef BOOLEAN(THISCALL *FnSetAch)(void *, const char *);
typedef int(THISCALL *FnAchIcon)(void *, const char *);
typedef const char *(THISCALL *FnAchAttr)(void *, const char *, const char *);
typedef void *(THISCALL *FnGetUtils)(void *, int, const char *);
typedef void *(THISCALL *FnGetApps)(void *, int, int, const char *);
typedef const char *(THISCALL *FnLanguage)(void *);
typedef BOOLEAN(THISCALL *FnImageSize)(void *, int, unsigned *, unsigned *);
typedef BOOLEAN(THISCALL *FnImageRGBA)(void *, int, unsigned char *, int);
#define SLOT(obj, n) ((*(void ***)(obj))[n])
enum { CLIENT_CREATE_PIPE = 0, CLIENT_CONNECT_USER = 2, CLIENT_UTILS = 9, CLIENT_USER_STATS = 13, CLIENT_APPS = 15 };
enum { STATS_REQUEST = 0, STATS_GET_ACH = 6, STATS_SET_ACH = 7, STATS_STORE = 10, STATS_ACH_ICON = 11, STATS_ACH_ATTR = 12 };
enum { APPS_LANGUAGE = 4 };                          /* ISteamApps "STEAMAPPS_INTERFACE_VERSION008" */
enum { UTILS_IMAGE_SIZE = 5, UTILS_IMAGE_RGBA = 6 }; /* ISteamUtils "SteamUtils009" */

/* runtime/ach_toast.c: the port's own pop-up (Steam shows its own in Tomba.exe's hidden window) */
void port_toast_push(const char *title, const char *name, const unsigned char *icon, int iw, int ih);
const char *port_toast_title(const char *steam_lang);
int port_toast_sound_wav(const unsigned char *d, long n);

/* Writes a line to the log. */
static void say(const char *fmt, ...) {
    char b[700];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    port_log_write_raw(b, (int)strlen(b));
}

static wchar_t ach_path[MAX_PATH], client_path[MAX_PATH];

/* Steam's achievement sound, <Steam>\steamui\sounds\deck_ui_achievement_toast.wav (steamclient.dll is in <Steam>) */
static void load_sound(const wchar_t *steam_dir) {
    wchar_t p[MAX_PATH];
    FILE *f;
    long n;
    unsigned char *d;
    _snwprintf(p, MAX_PATH, L"%ls\\steamui\\sounds\\deck_ui_achievement_toast.wav", steam_dir);
    p[MAX_PATH - 1] = 0;
    if (!(f = _wfopen(p, L"rb"))) {
        say("[steam] no achievement sound (%ls)\n", p);
        return;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n > 0 && n < (16 << 20) && (d = malloc((size_t)n))) {
        if (fread(d, 1, (size_t)n, f) == (size_t)n && port_toast_sound_wav(d, n)) say("[steam] achievement sound: %ls\n", p);
        else say("[steam] achievement sound not a 16-bit WAV: %ls\n", p);
        free(d);
    }
    fclose(f);
}

/* runtime/ach_icons.c: Steam's own picture of an achievement, for the achievements screen and the pop-up */
void port_ach_art_steam(const char *id, const unsigned char *rgba, unsigned w, unsigned h);
/* Our name for an achievement of Steam. */
static const char *port_id(const char *api) {
    for (int i = 0; i < NMAP; i++)
        if (!strcmp(MAP[i][1], api)) return MAP[i][0];
    return NULL;
}
/* the icon of an achievement as Steam has it now (the earned one or the locked one), RGBA; NULL when Steam has not
   got it yet (it fetches it and tells with UserAchievementIconFetched: ask again later) */
static unsigned char *steam_icon(void *stats, void *utils, const char *api, unsigned *w, unsigned *h) {
    unsigned char *rgba;
    int icon = ((FnAchIcon)SLOT(stats, STATS_ACH_ICON))(stats, api);
    *w = *h = 0;
    if (!icon || !utils || !((FnImageSize)SLOT(utils, UTILS_IMAGE_SIZE))(utils, icon, w, h) || !*w || !*h ||
        *w > 1024 || *h > 1024 || !(rgba = malloc((size_t)*w * *h * 4)))
        return NULL;
    if (!((FnImageRGBA)SLOT(utils, UTILS_IMAGE_RGBA))(utils, icon, rgba, (int)(*w * *h * 4))) {
        free(rgba);
        return NULL;
    }
    return rgba;
}

/* the pop-up for an achievement just set: its name in Steam's language for the game and its icon, from Steam (the icon
   may come a moment later: UserAchievementIconFetched) */
static void toast(void *stats, void *utils, FnGetCallback get_cb, FnFreeLastCallback free_cb, int pipe, const char *api,
                  const char *title) {
    unsigned char msg[64], *rgba = NULL;
    unsigned w = 0, h = 0;
    const char *name = ((FnAchAttr)SLOT(stats, STATS_ACH_ATTR))(stats, api, "name");
    char nm[192];
    int icon = 0;
    snprintf(nm, sizeof nm, "%s", name && *name ? name : api);
    for (int i = 0; i < 40 && !(icon = ((FnAchIcon)SLOT(stats, STATS_ACH_ICON))(stats, api)); i++) {   /* up to 2 s */
        int call;
        while (get_cb(pipe, msg, &call)) free_cb(pipe);
        Sleep(50);
    }
    if (icon && utils && ((FnImageSize)SLOT(utils, UTILS_IMAGE_SIZE))(utils, icon, &w, &h) && w && h && w <= 1024 &&
        h <= 1024 && (rgba = malloc((size_t)w * h * 4)) &&
        !((FnImageRGBA)SLOT(utils, UTILS_IMAGE_RGBA))(utils, icon, rgba, (int)(w * h * 4))) {
        free(rgba);
        rgba = NULL;
    }
    say("[steam] pop-up: %s (icon %d, %ux%u)\n", nm, icon, rgba ? w : 0, rgba ? h : 0);
    if (rgba && port_id(api)) port_ach_art_steam(port_id(api), rgba, w, h);   /* (now the earned one) */
    /* under the name Steam's description (the user, 2026-12-17: instead of "Achievement unlocked!") */
    const char *desc = ((FnAchAttr)SLOT(stats, STATS_ACH_ATTR))(stats, api, "desc");
    (void)title;
    port_toast_push(desc ? desc : "", nm, rgba, rgba ? (int)w : 0, rgba ? (int)h : 0);
    free(rgba);
}

static char steam_lang[32] = "english";
static void *steam_utils;

/* Thread that gives the achievements on Steam. */
static DWORD WINAPI steam_thread(LPVOID unused) {
    FnCreateInterface create;
    FnGetCallback get_cb;
    FnFreeLastCallback free_cb;
    HMODULE m;
    void *client, *stats;
    int pipe, user, done[NMAP], store = 0, npending = 0;
    const char *pending[NMAP];
    unsigned char msg[64];   /* CallbackMsg_t (16 bytes on 32-bit) */
    DWORD last_try = 0;
    wchar_t dir[MAX_PATH], *e;
    (void)unused;
    memset(done, 0, sizeof done);
    /* steamclient.dll's own DLLs are in its folder */
    wcscpy(dir, client_path);
    if ((e = wcsrchr(dir, L'\\'))) *e = 0;
    SetDllDirectoryW(dir);
    m = LoadLibraryExW(client_path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    SetDllDirectoryW(NULL);
    if (!m) {
        say("[steam] cannot load %ls (error %lu): the hook unlocks them\n", client_path, GetLastError());
        return 0;
    }
    create = (FnCreateInterface)(void *)GetProcAddress(m, "CreateInterface");
    get_cb = (FnGetCallback)(void *)GetProcAddress(m, "Steam_BGetCallback");
    free_cb = (FnFreeLastCallback)(void *)GetProcAddress(m, "Steam_FreeLastCallback");
    if (!create || !get_cb || !free_cb || !(client = create("SteamClient018", NULL))) {
        say("[steam] no SteamClient018 in %ls: the hook unlocks them\n", client_path);
        return 0;
    }
    if (!(pipe = ((FnCreatePipe)SLOT(client, CLIENT_CREATE_PIPE))(client)) ||
        !(user = ((FnConnectUser)SLOT(client, CLIENT_CONNECT_USER))(client, pipe))) {
        say("[steam] Steam not running or not logged in: the hook unlocks them\n");
        return 0;
    }
    stats = ((FnGetUserStats)SLOT(client, CLIENT_USER_STATS))(client, user, pipe, "STEAMUSERSTATS_INTERFACE_VERSION012");
    if (!stats) {
        say("[steam] no ISteamUserStats v012: the hook unlocks them\n");
        return 0;
    }
    ((FnStats0)SLOT(stats, STATS_REQUEST))(stats);
    say("[steam] connected (pipe %d, user %d)\n", pipe, user);
    {
        void *utils = ((FnGetUtils)SLOT(client, CLIENT_UTILS))(client, pipe, "SteamUtils009"),
             *apps = ((FnGetApps)SLOT(client, CLIENT_APPS))(client, user, pipe, "STEAMAPPS_INTERFACE_VERSION008");
        const char *lang = apps ? ((FnLanguage)SLOT(apps, APPS_LANGUAGE))(apps) : NULL;
        snprintf(steam_lang, sizeof steam_lang, "%s", lang ? lang : "english");
        steam_utils = utils;
        say("[steam] language %s%s\n", steam_lang, utils ? "" : ", no ISteamUtils (pop-ups without icons)");
        load_sound(dir);
    }
    /* nothing before the game is on screen: an unlock in the first second (the ones earned before, handed over at
       start) came before the window and Steam's overlay in it, and its pop-up showed nowhere (the user, 2026-12-12) */
    {
        char w[16];
        int ms = GetEnvironmentVariableA("TOMBI_STEAM_WAIT_MS", w, sizeof w) ? atoi(w) : 15000;   /* (tests: 0) */
        say("[steam] first unlock in %d s\n", ms / 1000);
        for (int i = 0; i < ms / 50; i++) {   /* Steam's callbacks taken meanwhile */
            int call;
            while (get_cb(pipe, msg, &call)) free_cb(pipe);
            Sleep(50);
        }
    }
    int have_icon[NMAP], icon_tries = 0;
    memset(have_icon, 0, sizeof have_icon);
    for (;;) {
        int call;
        while (get_cb(pipe, msg, &call)) free_cb(pipe);   /* nothing to read: they only have to be taken */
        /* every 250 ms for the first minute: Steam's pictures of every achievement, for the achievements screen */
        if (steam_utils && icon_tries < 240 && GetTickCount() - last_try >= 250) {
            int missing = 0;
            icon_tries++;
            for (int i = 0; i < NMAP; i++) {
                unsigned w, h;
                unsigned char *rgba;
                if (have_icon[i]) continue;
                if ((rgba = steam_icon(stats, steam_utils, MAP[i][1], &w, &h))) {
                    port_ach_art_steam(MAP[i][0], rgba, w, h);
                    free(rgba);
                    have_icon[i] = 1;
                } else missing++;
            }
            if (!missing) icon_tries = 240;
        }
        /* every 250 ms: the list the port writes (all its unlocks, the earlier ones too) */
        if (GetTickCount() - last_try >= 250) {
            char line[256], id[64];
            FILE *f;
            last_try = GetTickCount();
            if ((f = _wfopen(ach_path, L"r"))) {
                while (fgets(line, sizeof line, f)) {
                    if (sscanf(line, "%63s", id) != 1) continue;
                    for (int i = 0; i < NMAP; i++) {
                        BOOLEAN have = 0;
                        if (done[i] || strcmp(id, MAP[i][0])) continue;
                        if (!((FnGetAch)SLOT(stats, STATS_GET_ACH))(stats, MAP[i][1], &have)) continue;   /* stats not in yet */
                        if (!have) {
                            if (!((FnSetAch)SLOT(stats, STATS_SET_ACH))(stats, MAP[i][1])) continue;
                            say("[steam] unlocked %s (%s)\n", MAP[i][1], id);
                            store = 1;
                            if (npending < NMAP) pending[npending++] = MAP[i][1];
                        }
                        done[i] = 1;
                    }
                }
                fclose(f);
            }
            if (store) {
                ((FnStats0)SLOT(stats, STATS_STORE))(stats);
                store = 0;
            }
            for (int i = 0; i < npending; i++)
                toast(stats, steam_utils, get_cb, free_cb, pipe, pending[i], port_toast_title(steam_lang));
            npending = 0;
        }
        Sleep(50);
    }
}

/* first thing in main() (runtime/main.c; not a constructor: the port's own __main, shims/psyq.c, runs none); Steam's
   pipe is opened on a thread of its own */
void port_steam_client(void) {
    DWORD n = GetEnvironmentVariableW(L"TOMBI_STEAM_CLIENT", client_path, MAX_PATH),
          k = GetEnvironmentVariableW(L"TOMBI_STEAM_ACH", ach_path, MAX_PATH);
    HANDLE t;
    if (!n || n >= MAX_PATH || !k || k >= MAX_PATH) return;
    if ((t = CreateThread(NULL, 0, steam_thread, NULL, 0, NULL))) CloseHandle(t);
}
#endif
