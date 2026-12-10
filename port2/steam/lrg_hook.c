/* version.dll for a Steam "Tomba! Special Edition" install (docs/STEAM.md section 7, tools/steam_patcher.py).
 *
 * Limited Run's Tomba.exe (its menu, its PCSX-ReARMed core, its Steam achievements) is left as it is: this DLL sits in
 * the game folder, where Windows looks first for the version.dll that SDL2.dll imports, and passes every version.dll
 * call to the system's one.  Inside Tomba.exe it watches the files the exe opens (its import table, in memory only):
 * when the menu loads a language's start state (assets\game\t_start_<lang>.stt), the game is starting, and instead of
 * Limited Run's emulator the native port starts on the same disc image (assets\data\t_data_u.car or t_data_e.car),
 * full screen, with the options the patcher wrote to TombiPort\steam_hook.ini.  Limited Run's window and sound are
 * put away meanwhile; when the port closes, Tomba.exe closes with it.
 *
 * Achievements: the port writes the ids it unlocks to TombiPort\steam_achievements.txt (TOMBI_STEAM_ACH,
 * port2/runtime/achievements.c); this DLL passes them to Steam through the steam_api64.dll Limited Run already
 * opened, with Limited Run's achievement names.  It only ever sets one, never clears one.
 *
 * Shift held when the game starts, TombiPort\use_original, "mode=log" in the ini, the Japanese start state or a
 * missing port binary: Limited Run's emulator runs as usual.  Log: TombiPort\steam_hook.log (every file the exe
 * opens, so a new Limited Run build can be read from it).
 *
 *   x86_64-w64-mingw32-gcc -O2 -s -shared -o version.dll port2/steam/lrg_hook.c port2/steam/version.def
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* the patcher recognises the DLL by this string (tools/steam_patcher.py HOOK_MARK) */
const char tombi_hook_mark[] = "TOMBI_STEAM_HOOK 1";

/* ---- version.dll: every export goes to the system's version.dll (all take integers / pointers: eight
   register-sized arguments cover them on x64) ---- */
typedef INT_PTR (*Fwd)(INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR);
static HMODULE real_version;
static Fwd real_fn(const char *name) {
    if (!real_version) {
        wchar_t p[MAX_PATH];
        UINT n = GetSystemDirectoryW(p, MAX_PATH);
        if (!n || n > MAX_PATH - 20) return NULL;
        wcscat(p, L"\\version.dll");
        real_version = LoadLibraryW(p);
    }
    return real_version ? (Fwd)(void *)GetProcAddress(real_version, name) : NULL;
}
#define FWD(name)                                                                                               \
    INT_PTR h_##name(INT_PTR a, INT_PTR b, INT_PTR c, INT_PTR d, INT_PTR e, INT_PTR f, INT_PTR g, INT_PTR h) { \
        static Fwd fn;                                                                                          \
        if (!fn) fn = real_fn(#name);                                                                           \
        if (!fn) {                                                                                              \
            SetLastError(ERROR_PROC_NOT_FOUND);                                                                 \
            return 0;                                                                                           \
        }                                                                                                       \
        return fn(a, b, c, d, e, f, g, h);                                                                      \
    }
FWD(GetFileVersionInfoA)
FWD(GetFileVersionInfoByHandle)
FWD(GetFileVersionInfoExA)
FWD(GetFileVersionInfoExW)
FWD(GetFileVersionInfoSizeA)
FWD(GetFileVersionInfoSizeExA)
FWD(GetFileVersionInfoSizeExW)
FWD(GetFileVersionInfoSizeW)
FWD(GetFileVersionInfoW)
FWD(VerFindFileA)
FWD(VerFindFileW)
FWD(VerInstallFileA)
FWD(VerInstallFileW)
FWD(VerLanguageNameA)
FWD(VerLanguageNameW)
FWD(VerQueryValueA)
FWD(VerQueryValueW)

/* ---- log ---- */
static wchar_t base[MAX_PATH], port_dir[MAX_PATH];
static FILE *logf;
static CRITICAL_SECTION log_lock;
static void logmsg(const char *fmt, ...) {
    va_list ap;
    SYSTEMTIME t;
    if (!logf) return;
    EnterCriticalSection(&log_lock);
    GetLocalTime(&t);
    fprintf(logf, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_start(ap, fmt);
    vfprintf(logf, fmt, ap);
    va_end(ap);
    fputc('\n', logf);
    fflush(logf);
    LeaveCriticalSection(&log_lock);
}
static int exists(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }

/* ---- the patcher's options: TombiPort\steam_hook.ini, key=value lines ---- */
static char opt_mode[16] = "port", opt_aspect[16] = "auto", opt_prompts[16] = "auto", opt_language[16] = "auto";
static int opt_res = 4, opt_spanish = 1, opt_gfx = 1;
static void read_ini(void) {
    wchar_t p[MAX_PATH];
    char line[128], k[32], v[32];
    FILE *f;
    _snwprintf(p, MAX_PATH, L"%ls\\steam_hook.ini", port_dir);
    if (!(f = _wfopen(p, L"r"))) return;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, " %31[^= ] = %31s", k, v) != 2) continue;
        if (!strcmp(k, "mode")) snprintf(opt_mode, sizeof opt_mode, "%s", v);
        else if (!strcmp(k, "aspect")) snprintf(opt_aspect, sizeof opt_aspect, "%s", v);
        else if (!strcmp(k, "prompts")) snprintf(opt_prompts, sizeof opt_prompts, "%s", v);
        else if (!strcmp(k, "language")) snprintf(opt_language, sizeof opt_language, "%s", v);
        else if (!strcmp(k, "internal_res")) opt_res = atoi(v);
        else if (!strcmp(k, "spanish")) opt_spanish = atoi(v);
        else if (!strcmp(k, "gfx")) opt_gfx = atoi(v);
    }
    fclose(f);
}

/* ---- Steam achievements, through Limited Run's steam_api64.dll (flat API, ISteamUserStats v012) ---- */
static const char *const MAP[][2] = {   /* the port's ids (runtime/achievements.c) -> Limited Run's names */
    {"fog", "ACH_BLOW_AWAY_THE_THICK_FOG"}, {"wise_man", "ACH_THE_100_YEAR_OLD_WISE_MAN"},
    {"dwarf_language", "ACH_BEGINNERS_DWARF_LANGUAGE"}, {"frog", "ACH_FROG_FRIEND"},
    {"seven_dwarves", "ACH_SEVEN_MISSING_DWARFS"}, {"laugh", "ACH_LAUGH"}, {"pout", "ACH_POUT"},
    {"power", "ACH_CIVILIZED_WORLD"}, {"race", "ACH_READY_SET_GO"}, {"phoenix", "ACH_RISE_AND_SHINE_OF_THE_PHOENIX"},
    {"animal_dash", "ACH_ANIMAL_DASH"}, {"swim", "ACH_BE_LIKE_WATER"}, {"dive", "ACH_DEEP_BLUE"},
    {"gold_medal", "ACH_GOLD_MEDAL_CHAMP"}, {"golden_items", "ACH_5_GOLDEN_ITEMS"}, {"pants", "ACH_SHRED_THREADS"},
    {"math_beads", "ACH_MATH_LESSONS"}, {"pump_rocks", "ACH_GREEN_THUMB"}, {"exp_red", "ACH_FIRE_FIGHTER"},
    {"exp_green", "ACH_WIND_WALKER"}, {"exp_blue", "ACH_WATER_DANCER"}, {"vitality", "ACH_CATS_NINE_LIVES"},
    {"all_events", "ACH_EVENTFUL_EVENING"}, {"pig_fire", "ACH_CAPTURE_FIRE_PIG"},
    {"pig_ghost", "ACH_CAPTURE_GHOST_PIG"}, {"pig_mouse", "ACH_CAPTURE_MOUSE_PIG"},
    {"pig_storm", "ACH_CAPTURE_STORM_PIG"}, {"pig_water", "ACH_CAPTURE_WATER_PIG"},
    {"pig_forest", "ACH_CAPTURE_FOREST_PIG"}, {"pig_jungle", "ACH_CAPTURE_JUNGLE_PIG"},
    {"pig_real", "ACH_CAPTURE_REAL_EVIL_PIG"},
};
#define NMAP ((int)(sizeof MAP / sizeof MAP[0]))
static int done[NMAP];   /* 1: Steam has it; 2: Steam's stats not there yet, try again */
typedef void (*FnVoid)(void);
typedef void *(*FnUserStats)(void);
typedef _Bool (*FnStats0)(void *);
typedef _Bool (*FnGetAch)(void *, const char *, _Bool *);
typedef _Bool (*FnSetAch)(void *, const char *);
#define PROC(m, name) ((void *)GetProcAddress(m, name))
static FnVoid sRunCallbacks;
static FnStats0 sStore;
static FnGetAch sGetAch;
static FnSetAch sSetAch;
static void *stats;

static void steam_open(void) {
    HMODULE m = GetModuleHandleW(L"steam_api64.dll");   /* opened (and SteamAPI_Init'ed) by Tomba.exe */
    FnUserStats us;
    FnStats0 req;
    if (!m) {
        logmsg("steam_api64.dll not loaded: achievements off");
        return;
    }
    sRunCallbacks = (FnVoid)PROC(m, "SteamAPI_RunCallbacks");
    us = (FnUserStats)PROC(m, "SteamAPI_SteamUserStats_v012");
    req = (FnStats0)PROC(m, "SteamAPI_ISteamUserStats_RequestCurrentStats");
    sStore = (FnStats0)PROC(m, "SteamAPI_ISteamUserStats_StoreStats");
    sGetAch = (FnGetAch)PROC(m, "SteamAPI_ISteamUserStats_GetAchievement");
    sSetAch = (FnSetAch)PROC(m, "SteamAPI_ISteamUserStats_SetAchievement");
    if (!sRunCallbacks || !us || !req || !sStore || !sGetAch || !sSetAch) {
        logmsg("steam_api64.dll lacks the flat API v012: achievements off");
        return;
    }
    if (!(stats = us())) {
        logmsg("no ISteamUserStats (Steam API not initialised by Tomba.exe?): achievements off");
        return;
    }
    req(stats);
    logmsg("Steam achievements on");
}

static FILETIME last_write;
static unsigned long long last_size = ~0ull;
/* pass the ids of steam_achievements.txt to Steam; returns how many still wait for Steam */
static int sync_file(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    char line[256], id[64];
    int set = 0, left = 0;
    FILE *f;
    if (!stats || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) return 0;
    {
        unsigned long long sz = ((unsigned long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
        if (sz == last_size && !CompareFileTime(&a.ftLastWriteTime, &last_write)) {
            for (int i = 0; i < NMAP; i++) left += done[i] == 2;
            if (!left) return 0;
        }
        last_size = sz;
        last_write = a.ftLastWriteTime;
    }
    if (!(f = _wfopen(path, L"r"))) return 1;
    left = 0;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%63s", id) != 1) continue;
        for (int i = 0; i < NMAP; i++) {
            _Bool have = 0;
            if (strcmp(id, MAP[i][0]) || done[i] == 1) continue;
            if (!sGetAch(stats, MAP[i][1], &have) || (!have && !sSetAch(stats, MAP[i][1]))) {
                done[i] = 2;
                left++;
                continue;
            }
            if (!have) {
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

/* ---- Limited Run's window and sound, put away while the port runs ---- */
static BOOL CALLBACK hide_one(HWND w, LPARAM show) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid == GetCurrentProcessId() && (show ? 1 : IsWindowVisible(w))) ShowWindow(w, show ? SW_SHOW : SW_HIDE);
    return TRUE;
}
static void lrg_away(int away) {
    HMODULE sdl = GetModuleHandleW(L"SDL2.dll");
    typedef void (*FnPause)(int);
    typedef void (*FnPauseDev)(unsigned, int);
    FnPause pa = sdl ? (FnPause)PROC(sdl, "SDL_PauseAudio") : NULL;
    FnPauseDev pd = sdl ? (FnPauseDev)PROC(sdl, "SDL_PauseAudioDevice") : NULL;
    if (pa) pa(away);
    for (unsigned id = 2; pd && id < 16; id++) pd(id, away);   /* device ids start at 2 (1 is SDL_OpenAudio's) */
    EnumWindows(hide_one, away ? 0 : 1);
}

/* ---- the port ---- */
static DWORD main_thread;
static volatile LONG triggered;

/* start state name -> what the port runs: binary, disc, --lang (-1: none) */
static int port_for(const char *code, const wchar_t **bin, const wchar_t **car, int *lang) {
    static const struct { const char *code; const wchar_t *bin, *car; int lang; } T[] = {
        {"u", L"tombi-pc-usa.exe", L"t_data_u.car", -1}, {"fr", L"tombi-pc-rev0.exe", L"t_data_e.car", 1},
        {"de", L"tombi-pc-rev0.exe", L"t_data_e.car", 2}, {"it", L"tombi-pc-rev0.exe", L"t_data_e.car", 3},
        {"es", L"tombi-pc-rev0.exe", L"t_data_e.car", 5}, {"po", L"tombi-pc-rev0.exe", L"t_data_e.car", 6},
    };
    for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
        if (!strcmp(code, T[i].code)) {
            *bin = T[i].bin, *car = T[i].car, *lang = T[i].lang;
            return 1;
        }
    return 0;   /* "jp" (the port has no Japanese Steam build): Limited Run's emulator */
}

/* the patcher's "Force language" (ini language=, not auto): it decides the game whatever Limited Run's menu started,
   the Japanese start too.  us: the USA disc (Limited Run's English); the others the European disc, which holds nine
   languages (MAIN0-8.EXE) where Limited Run's menu offers five. */
static int forced_for(const char *name, const wchar_t **bin, const wchar_t **car, int *lang) {
    static const char *const EU[] = {"en", "fr", "de", "it", "nl", "es", "pt", "sv", "da"};   /* --lang 0-8 */
    if (!strcmp(name, "us")) {
        *bin = L"tombi-pc-usa.exe", *car = L"t_data_u.car", *lang = -1;
        return 1;
    }
    for (int i = 0; i < 9; i++)
        if (!strcmp(name, EU[i])) {
            *bin = L"tombi-pc-rev0.exe", *car = L"t_data_e.car", *lang = i;
            return 1;
        }
    return 0;
}

static int clean(const char *s) {   /* option words go on a command line: letters, digits, ':' only */
    for (; *s; s++)
        if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == ':')) return 0;
    return 1;
}

/* returns 1 when the port ran (Tomba.exe then closes), 0 to let Limited Run's emulator go on */
static int run_port(const char *code) {
    static wchar_t cmd[8192];
    const wchar_t *bin, *car;
    wchar_t exe[MAX_PATH], disc[MAX_PATH], p[MAX_PATH], ach[MAX_PATH], saves[MAX_PATH], logp[MAX_PATH];
    int lang, n;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE job, out;
    read_ini();
    _snwprintf(p, MAX_PATH, L"%ls\\use_original", port_dir);
    if (strcmp(opt_mode, "port") || exists(p) || (GetAsyncKeyState(VK_SHIFT) & 0x8000)) {
        logmsg("start state %s: Limited Run's emulator (mode %s, use_original %d, Shift %d)", code, opt_mode, exists(p),
               !!(GetAsyncKeyState(VK_SHIFT) & 0x8000));
        return 0;
    }
    if (strcmp(opt_language, "auto") && forced_for(opt_language, &bin, &car, &lang))
        logmsg("start state %s: language forced to %s", code, opt_language);
    else if (!port_for(code, &bin, &car, &lang)) {
        logmsg("start state %s: no port build for it, Limited Run's emulator", code);
        return 0;
    }
    _snwprintf(exe, MAX_PATH, L"%ls\\%ls", port_dir, bin);
    _snwprintf(disc, MAX_PATH, L"%ls\\assets\\data\\%ls", base, car);
    if (!exists(exe) || !exists(disc)) {
        logmsg("missing %ls or %ls: Limited Run's emulator", exe, disc);
        return 0;
    }
    _snwprintf(saves, MAX_PATH, L"%ls\\saves", port_dir);
    CreateDirectoryW(saves, NULL);
    _snwprintf(saves, MAX_PATH, L"%ls\\saves\\%ls", port_dir, lang < 0 ? L"usa" : L"rev0");
    CreateDirectoryW(saves, NULL);
    n = _snwprintf(cmd, 8191, L"\"%ls\" --disc \"%ls\" --window --fullscreen --renderer gl --skip-intro --save-dir \"%ls\"",
                   exe, disc, saves);
    if (opt_res >= 1 && opt_res <= 4) n += _snwprintf(cmd + n, 8191 - n, L" --internal-res %d", opt_res);
    if (clean(opt_aspect)) n += _snwprintf(cmd + n, 8191 - n, L" --aspect %hs", opt_aspect);
    if (clean(opt_prompts) && strcmp(opt_prompts, "auto")) n += _snwprintf(cmd + n, 8191 - n, L" --prompts %hs", opt_prompts);
    if (lang >= 0) n += _snwprintf(cmd + n, 8191 - n, L" --lang %d", lang);
    if (lang > 0 && !opt_gfx) n += _snwprintf(cmd + n, 8191 - n, L" --no-gfx-es");
    _snwprintf(p, MAX_PATH, L"%ls\\patches\\es_mejorada.tombipatch.json", port_dir);
    if (lang == 5 && opt_spanish && exists(p)) n += _snwprintf(cmd + n, 8191 - n, L" --text-patch \"%ls\"", p);
    cmd[8191] = 0;
    _snwprintf(ach, MAX_PATH, L"%ls\\steam_achievements.txt", port_dir);
    SetEnvironmentVariableW(L"TOMBI_STEAM_ACH", ach);
    _snwprintf(logp, MAX_PATH, L"%ls\\tombi-port.log", port_dir);
    out = CreateFileW(logp, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, NULL);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (out != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = si.hStdError = out;
    }
    logmsg("start state %s: %ls", code, cmd);
    steam_open();
    lrg_away(1);
    if (!CreateProcessW(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, port_dir, &si, &pi)) {
        logmsg("cannot start the port (error %lu): Limited Run's emulator", GetLastError());
        if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
        lrg_away(0);
        return 0;
    }
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    job = CreateJobObjectW(NULL, NULL);   /* the port dies with Tomba.exe */
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
        memset(&li, 0, sizeof li);
        li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
        AssignProcessToJobObject(job, pi.hProcess);
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    while (WaitForSingleObject(pi.hProcess, 250) == WAIT_TIMEOUT) {
        if (sRunCallbacks && GetCurrentThreadId() == main_thread) sRunCallbacks();   /* Tomba.exe's loop is ours now */
        sync_file(ach);
    }
    {
        DWORD code_ = 0;
        GetExitCodeProcess(pi.hProcess, &code_);
        logmsg("port closed (exit code %lu)", code_);
    }
    CloseHandle(pi.hProcess);
    for (int i = 0; i < 20 && stats; i++) {   /* a last unlock written as the game closed */
        if (sRunCallbacks && GetCurrentThreadId() == main_thread) sRunCallbacks();
        if (!sync_file(ach) && i >= 4) break;
        Sleep(100);
    }
    return 1;
}

/* a file Tomba.exe opens: t_start_<code>.stt = the menu is starting the game */
static void seen(const wchar_t *wp, const char *ap) {
    char name[MAX_PATH], code[8];
    const char *b;
    int i = 0;
    if (wp) WideCharToMultiByte(CP_UTF8, 0, wp, -1, name, sizeof name, NULL, NULL);
    else snprintf(name, sizeof name, "%s", ap ? ap : "");
    name[sizeof name - 1] = 0;
    logmsg("open %s", name);
    b = name + strlen(name);
    while (b > name && b[-1] != '\\' && b[-1] != '/') b--;
    if (_strnicmp(b, "t_start_", 8)) return;
    for (b += 8; *b && *b != '.' && i < 7; b++) code[i++] = (char)(*b | 0x20);
    code[i] = 0;
    if (_stricmp(b, ".stt") || InterlockedExchange(&triggered, 1)) return;
    if (run_port(code)) {
        logmsg("closing Tomba.exe");
        if (logf) fclose(logf), logf = NULL;
        TerminateProcess(GetCurrentProcess(), 0);
    }
    lrg_away(0);
    InterlockedExchange(&triggered, 0);
}

/* ---- Tomba.exe's imports, redirected in memory ---- */
typedef FILE *(__cdecl *FnWfopen)(const wchar_t *, const wchar_t *);
typedef FILE *(__cdecl *FnFopen)(const char *, const char *);
typedef errno_t(__cdecl *FnWfopenS)(FILE **, const wchar_t *, const wchar_t *);
typedef errno_t(__cdecl *FnFopenS)(FILE **, const char *, const char *);
typedef HANDLE(WINAPI *FnCreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef void *(__cdecl *FnRWFromFile)(const char *, const char *);
static FnWfopen o_wfopen;
static FnFopen o_fopen;
static FnWfopenS o_wfopen_s;
static FnFopenS o_fopen_s;
static FnCreateFileW o_CreateFileW;
static FnRWFromFile o_RWFromFile;
static FILE *__cdecl k_wfopen(const wchar_t *p, const wchar_t *m) { seen(p, NULL); return o_wfopen(p, m); }
static FILE *__cdecl k_fopen(const char *p, const char *m) { seen(NULL, p); return o_fopen(p, m); }
static errno_t __cdecl k_wfopen_s(FILE **f, const wchar_t *p, const wchar_t *m) { seen(p, NULL); return o_wfopen_s(f, p, m); }
static errno_t __cdecl k_fopen_s(FILE **f, const char *p, const char *m) { seen(NULL, p); return o_fopen_s(f, p, m); }
static HANDLE WINAPI k_CreateFileW(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD fl, HANDLE t) {
    seen(p, NULL);
    return o_CreateFileW(p, a, s, sa, c, fl, t);
}
static void *__cdecl k_RWFromFile(const char *p, const char *m) { seen(NULL, p); return o_RWFromFile(p, m); }

static void hook_imports(HMODULE exe) {
    static const struct { const char *name; void *hook; void **orig; } H[] = {
        {"_wfopen", (void *)k_wfopen, (void **)&o_wfopen},           {"fopen", (void *)k_fopen, (void **)&o_fopen},
        {"_wfopen_s", (void *)k_wfopen_s, (void **)&o_wfopen_s},     {"fopen_s", (void *)k_fopen_s, (void **)&o_fopen_s},
        {"CreateFileW", (void *)k_CreateFileW, (void **)&o_CreateFileW},
        {"SDL_RWFromFile", (void *)k_RWFromFile, (void **)&o_RWFromFile},
    };
    BYTE *b = (BYTE *)exe;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int hooked = 0;
    if (!dd.VirtualAddress) return;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress); d->Name; d++) {
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(b + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA *iat = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; names->u1.AddressOfData; names++, iat++) {
            const char *fn;
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            fn = (const char *)((IMAGE_IMPORT_BY_NAME *)(b + names->u1.AddressOfData))->Name;
            for (unsigned i = 0; i < sizeof H / sizeof H[0]; i++) {
                DWORD old;
                if (strcmp(fn, H[i].name)) continue;
                if (!VirtualProtect(&iat->u1.Function, sizeof iat->u1.Function, PAGE_READWRITE, &old)) break;
                if (!*H[i].orig) *H[i].orig = (void *)iat->u1.Function;   /* the first module's (all are the CRT's) */
                iat->u1.Function = (ULONG_PTR)H[i].hook;
                VirtualProtect(&iat->u1.Function, sizeof iat->u1.Function, old, &old);
                hooked++;
                break;
            }
        }
    }
    logmsg("%d imports watched", hooked);
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD why, LPVOID reserved) {
    wchar_t p[MAX_PATH], *slash;
    (void)inst, (void)reserved;
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(inst);
    GetModuleFileNameW(NULL, base, MAX_PATH);
    slash = wcsrchr(base, L'\\');
    if (!slash || _wcsicmp(slash + 1, L"Tomba.exe")) return TRUE;   /* another program loading it: version.dll only */
    *slash = 0;
    _snwprintf(port_dir, MAX_PATH, L"%ls\\TombiPort", base);
    if (!exists(port_dir)) return TRUE;
    InitializeCriticalSection(&log_lock);
    _snwprintf(p, MAX_PATH, L"%ls\\steam_hook.log", port_dir);
    logf = _wfopen(p, L"w");
    logmsg("%s, folder %ls", tombi_hook_mark, base);
    main_thread = GetCurrentThreadId();
    hook_imports(GetModuleHandleW(NULL));
    return TRUE;
}
