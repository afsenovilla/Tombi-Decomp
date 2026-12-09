/* The Tomba.exe of a Steam "Tomba! Special Edition" install patched by tools/steam_patcher.py (docs/STEAM.md
 * "Patcher").  Steam starts it as it started Limited Run's Tomba.exe (kept as Tomba_LRG.exe); it:
 *
 *   - runs Tomba_LRG.exe instead (same command line) when Shift is held at start or TombiPort\use_original exists,
 *     so the Carbon Engine's menu, museum and extras stay one key away;
 *   - otherwise opens Steam's API from the game's own steam_api64.dll (Tomba.exe is 64-bit, the port i386: the port
 *     cannot load it itself), starts the port's launcher TombiPort\tombi-port.exe (--add-game for each
 *     assets\data\*.car, so its library has the Steam discs; --steam: the patcher's "start the game directly";
 *     --steam-lang: the game's language set in Steam, which picks the disc and language as Limited Run's menu does) with
 *     TOMBI_STEAM_ACH naming
 *     TombiPort\steam_achievements.txt, and while the launcher or anything it started runs (a job object), passes
 *     every id the port writes there (port2/runtime/achievements.c) to Steam with Limited Run's achievement names.
 *
 * Steam keeps the achievements in the player's account: the bridge only ever sets one, never clears one.  Log:
 * TombiPort\steam_bridge.log.  Build (64-bit, no Steamworks SDK needed: the flat API is looked up at run time):
 *
 *   x86_64-w64-mingw32-gcc -O2 -municode -mwindows -o Tomba.exe port2/steam/tomba_bridge.c
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

/* the patcher recognises a bridge by this string (tools/steam_patcher.py BRIDGE_MARK) */
const char tombi_bridge_mark[] = "TOMBI_STEAM_BRIDGE 1";

/* the port's ids (runtime/achievements.c list[]) -> the names in Limited Run's Tomba.exe; "all" (the port's
   platinum) has no Steam entry */
static const char *const MAP[][2] = {
    {"fog", "ACH_BLOW_AWAY_THE_THICK_FOG"},
    {"wise_man", "ACH_THE_100_YEAR_OLD_WISE_MAN"},
    {"dwarf_language", "ACH_BEGINNERS_DWARF_LANGUAGE"},
    {"frog", "ACH_FROG_FRIEND"},
    {"seven_dwarves", "ACH_SEVEN_MISSING_DWARFS"},
    {"laugh", "ACH_LAUGH"},
    {"pout", "ACH_POUT"},
    {"power", "ACH_CIVILIZED_WORLD"},
    {"race", "ACH_READY_SET_GO"},
    {"phoenix", "ACH_RISE_AND_SHINE_OF_THE_PHOENIX"},
    {"animal_dash", "ACH_ANIMAL_DASH"},
    {"swim", "ACH_BE_LIKE_WATER"},
    {"dive", "ACH_DEEP_BLUE"},
    {"gold_medal", "ACH_GOLD_MEDAL_CHAMP"},
    {"golden_items", "ACH_5_GOLDEN_ITEMS"},
    {"pants", "ACH_SHRED_THREADS"},
    {"math_beads", "ACH_MATH_LESSONS"},
    {"pump_rocks", "ACH_GREEN_THUMB"},
    {"exp_red", "ACH_FIRE_FIGHTER"},
    {"exp_green", "ACH_WIND_WALKER"},
    {"exp_blue", "ACH_WATER_DANCER"},
    {"vitality", "ACH_CATS_NINE_LIVES"},
    {"all_events", "ACH_EVENTFUL_EVENING"},
    {"pig_fire", "ACH_CAPTURE_FIRE_PIG"},
    {"pig_ghost", "ACH_CAPTURE_GHOST_PIG"},
    {"pig_mouse", "ACH_CAPTURE_MOUSE_PIG"},
    {"pig_storm", "ACH_CAPTURE_STORM_PIG"},
    {"pig_water", "ACH_CAPTURE_WATER_PIG"},
    {"pig_forest", "ACH_CAPTURE_FOREST_PIG"},
    {"pig_jungle", "ACH_CAPTURE_JUNGLE_PIG"},
    {"pig_real", "ACH_CAPTURE_REAL_EVIL_PIG"},
};
#define NMAP ((int)(sizeof MAP / sizeof MAP[0]))
static int done[NMAP];   /* 1: Steam has it (set by us or before) */

/* Steamworks flat API (steam_api_flat.h, SDK 1.4x / ISteamUserStats v012); bool is one byte (_Bool) */
typedef _Bool (*FnInit)(void);
typedef void (*FnVoid)(void);
typedef _Bool (*FnRestart)(unsigned);
typedef void *(*FnUserStats)(void);
typedef _Bool (*FnStats0)(void *);
typedef _Bool (*FnGetAch)(void *, const char *, _Bool *);
typedef _Bool (*FnSetAch)(void *, const char *);
typedef void *(*FnApps)(void);
typedef const char *(*FnLang)(void *);
#define PROC(m, name) ((void *)GetProcAddress(m, name))   /* FARPROC -> the typed pointer, through void * */
static FnInit sInit;
static FnVoid sShutdown, sRunCallbacks;
static FnRestart sRestart;
static FnUserStats sUserStats;
static FnStats0 sRequest, sStore;
static FnGetAch sGetAch;
static FnSetAch sSetAch;
static void *stats;
static char game_lang[32];   /* Steam's language for the game (Properties > General > Language): "english", "spanish"... */

static wchar_t base[MAX_PATH], port_dir[MAX_PATH];
static FILE *logf;

static void logmsg(const char *fmt, ...) {
    va_list ap;
    SYSTEMTIME t;
    if (!logf) return;
    GetLocalTime(&t);
    fprintf(logf, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    va_start(ap, fmt);
    vfprintf(logf, fmt, ap);
    va_end(ap);
    fputc('\n', logf);
    fflush(logf);
}

static int exists(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }

/* the command line after argv[0] */
static const wchar_t *args_tail(void) {
    const wchar_t *c = GetCommandLineW();
    int q = 0;
    for (; *c; c++) {
        if (*c == L'"') q = !q;
        else if (!q && (*c == L' ' || *c == L'\t')) break;
    }
    while (*c == L' ' || *c == L'\t') c++;
    return c;
}

static HANDLE spawn(const wchar_t *exe, const wchar_t *extra, const wchar_t *dir, int suspended) {
    static wchar_t cmd[32768];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    _snwprintf(cmd, 32767, L"\"%ls\" %ls %ls", exe, extra, args_tail());
    cmd[32767] = 0;
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, suspended ? CREATE_SUSPENDED : 0, NULL, dir, &si, &pi)) {
        logmsg("cannot start %ls (error %lu)", exe, GetLastError());
        return NULL;
    }
    if (suspended) {
        HANDLE job = CreateJobObjectW(NULL, NULL);
        if (job && AssignProcessToJobObject(job, pi.hProcess)) {
            ResumeThread(pi.hThread);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return job;
        }
        logmsg("job object refused (error %lu): following the launcher only", GetLastError());
        ResumeThread(pi.hThread);
    }
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

/* processes still running: in the job, or the one process when the job was refused */
static int running(HANDLE h) {
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION ji;
    if (QueryInformationJobObject(h, JobObjectBasicAccountingInformation, &ji, sizeof ji, NULL))
        return ji.ActiveProcesses > 0;
    return WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
}

static int steam_open(void) {
    wchar_t p[MAX_PATH];
    HMODULE m;
    _snwprintf(p, MAX_PATH, L"%ls\\steam_api64.dll", base);
    if (!(m = LoadLibraryW(p))) {
        logmsg("no steam_api64.dll (error %lu): achievements off", GetLastError());
        return 0;
    }
    sInit = (FnInit)PROC(m, "SteamAPI_Init");
    sShutdown = (FnVoid)PROC(m, "SteamAPI_Shutdown");
    sRunCallbacks = (FnVoid)PROC(m, "SteamAPI_RunCallbacks");
    sRestart = (FnRestart)PROC(m, "SteamAPI_RestartAppIfNecessary");
    sUserStats = (FnUserStats)PROC(m, "SteamAPI_SteamUserStats_v012");
    sRequest = (FnStats0)PROC(m, "SteamAPI_ISteamUserStats_RequestCurrentStats");
    sStore = (FnStats0)PROC(m, "SteamAPI_ISteamUserStats_StoreStats");
    sGetAch = (FnGetAch)PROC(m, "SteamAPI_ISteamUserStats_GetAchievement");
    sSetAch = (FnSetAch)PROC(m, "SteamAPI_ISteamUserStats_SetAchievement");
    if (!sInit || !sShutdown || !sRunCallbacks || !sUserStats || !sRequest || !sStore || !sGetAch || !sSetAch) {
        logmsg("steam_api64.dll lacks the flat API v012: achievements off");
        return 0;
    }
    if (!sInit()) {
        logmsg("SteamAPI_Init failed (Steam not running, or not started from Steam): achievements off");
        return 0;
    }
    if (!(stats = sUserStats())) {
        logmsg("no ISteamUserStats: achievements off");
        sShutdown();
        return 0;
    }
    sRequest(stats);
    {
        FnApps apps = (FnApps)PROC(m, "SteamAPI_SteamApps_v008");
        FnLang lang = (FnLang)PROC(m, "SteamAPI_ISteamApps_GetCurrentGameLanguage");
        void *a = apps ? apps() : NULL;
        const char *l = a && lang ? lang(a) : NULL;
        for (int i = 0; l && l[i] && i < (int)sizeof game_lang - 1; i++)   /* a plain word, nothing else */
            game_lang[i] = (l[i] >= 'a' && l[i] <= 'z') ? l[i] : '_';
    }
    logmsg("Steam API open, game language %s", game_lang[0] ? game_lang : "(unknown)");
    return 1;
}

/* Outside Steam (Tomba.exe opened by hand) Steam is asked to start the game itself, as Limited Run's exe does. */
static int restart_through_steam(void) {
    wchar_t p[MAX_PATH];
    FILE *f;
    unsigned appid = 0;
    HMODULE m;
    if (GetEnvironmentVariableW(L"SteamAppId", NULL, 0)) return 0;   /* started by Steam */
    _snwprintf(p, MAX_PATH, L"%ls\\steam_appid.txt", port_dir);       /* written by the patcher */
    if (!(f = _wfopen(p, L"r"))) return 0;
    if (fscanf(f, "%u", &appid) != 1) appid = 0;
    fclose(f);
    _snwprintf(p, MAX_PATH, L"%ls\\steam_api64.dll", base);
    if (!appid || !(m = LoadLibraryW(p))) return 0;
    sRestart = (FnRestart)PROC(m, "SteamAPI_RestartAppIfNecessary");
    if (sRestart && sRestart(appid)) {
        logmsg("not started from Steam: asked Steam to start app %u", appid);
        return 1;
    }
    return 0;
}

static FILETIME last_write;
static unsigned long long last_size = ~0ull;

/* pass the ids of steam_achievements.txt to Steam; returns how many are still to pass */
static int sync_file(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    char line[256], id[64];
    int set = 0, left = 0;
    FILE *f;
    if (!stats) return 0;
    if (GetFileAttributesExW(path, GetFileExInfoStandard, &a)) {
        unsigned long long sz = ((unsigned long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
        if (sz == last_size && !CompareFileTime(&a.ftLastWriteTime, &last_write)) {
            for (int i = 0; i < NMAP; i++) left += done[i] == 2;
            if (!left) return 0;   /* nothing new, nothing waiting for Steam's stats */
        }
        last_size = sz;
        last_write = a.ftLastWriteTime;
    } else
        return 0;
    if (!(f = _wfopen(path, L"r"))) return 1;
    left = 0;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%63s", id) != 1) continue;
        for (int i = 0; i < NMAP; i++) {
            _Bool have = 0;
            if (strcmp(id, MAP[i][0]) || done[i] == 1) continue;
            if (!sGetAch(stats, MAP[i][1], &have)) {   /* Steam's stats not received yet: later */
                done[i] = 2;
                left++;
                continue;
            }
            if (!have) {
                if (!sSetAch(stats, MAP[i][1])) {
                    done[i] = 2;
                    left++;
                    continue;
                }
                logmsg("unlocked %s (%s)", MAP[i][1], id);
                set++;
            }
            done[i] = 1;
        }
    }
    fclose(f);
    if (set) sStore(stats);
    return left;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmdline, int show) {
    (void)inst, (void)prev, (void)cmdline, (void)show;
    static wchar_t extra[4 * MAX_PATH];
    wchar_t exe[MAX_PATH], p[MAX_PATH], ach[MAX_PATH];
    HANDLE h;
    wchar_t *slash;
    GetModuleFileNameW(NULL, base, MAX_PATH);
    if ((slash = wcsrchr(base, L'\\'))) *slash = 0;
    _snwprintf(port_dir, MAX_PATH, L"%ls\\TombiPort", base);
    _snwprintf(p, MAX_PATH, L"%ls\\steam_bridge.log", port_dir);
    logf = _wfopen(p, L"w");
    logmsg("%s, folder %ls", tombi_bridge_mark, base);

    _snwprintf(p, MAX_PATH, L"%ls\\use_original", port_dir);
    _snwprintf(exe, MAX_PATH, L"%ls\\tombi-port.exe", port_dir);
    if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) || exists(p) || !exists(exe)) {
        DWORD code = 0;
        _snwprintf(exe, MAX_PATH, L"%ls\\Tomba_LRG.exe", base);
        logmsg("starting the original %ls", exe);
        if (!(h = spawn(exe, L"", base, 0))) return 1;
        WaitForSingleObject(h, INFINITE);
        GetExitCodeProcess(h, &code);
        return (int)code;
    }
    if (restart_through_steam()) return 0;

    steam_open();
    _snwprintf(ach, MAX_PATH, L"%ls\\steam_achievements.txt", port_dir);
    SetEnvironmentVariableW(L"TOMBI_STEAM_ACH", ach);
    {   /* the Steam discs, for the launcher's library (added once; one it cannot play yet is skipped) */
        static const wchar_t *const cars[] = {L"t_data_u.car", L"t_data_e.car", L"t_data_j.car"};
        size_t n = (size_t)_snwprintf(extra, sizeof extra / sizeof extra[0], L"--steam ");
        if (game_lang[0])   /* the launcher picks the disc and language from it (port_launcher.py apply_steam_lang) */
            n += (size_t)_snwprintf(extra + n, sizeof extra / sizeof extra[0] - n, L"--steam-lang %hs ", game_lang);
        for (int i = 0; i < 3; i++) {
            _snwprintf(p, MAX_PATH, L"%ls\\assets\\data\\%ls", base, cars[i]);
            if (exists(p) && n + wcslen(p) + 20 < sizeof extra / sizeof extra[0])
                n += (size_t)_snwprintf(extra + n, sizeof extra / sizeof extra[0] - n, L"--add-game \"%ls\" ", p);
        }
    }
    if (!(h = spawn(exe, extra, port_dir, 1))) {
        MessageBoxW(NULL, L"TombiPort\\tombi-port.exe could not be started. Run the patcher again, or hold Shift "
                          L"while starting the game for the original.", L"Tomba!", MB_ICONERROR);
        if (stats) sShutdown();
        return 1;
    }
    logmsg("port started");
    while (running(h)) {
        Sleep(250);
        if (stats) {
            sRunCallbacks();
            sync_file(ach);
        }
    }
    logmsg("port closed");
    if (stats) {   /* a last unlock written as the game closed; give StoreStats time to reach Steam */
        for (int i = 0; i < 20; i++) {
            sRunCallbacks();
            if (!sync_file(ach) && i >= 4) break;
            Sleep(100);
        }
        sShutdown();
    }
    return 0;
}
