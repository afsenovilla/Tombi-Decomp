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
 * port2/runtime/achievements.c) and sets them in Steam itself (runtime/steam_win32.c) through the steamclient.dll this
 * DLL names (TOMBI_STEAM_CLIENT), so Steam's pop-up shows over the port.  hook_achievements=1 in the ini: this DLL
 * passes them too, through the steam_api64.dll Limited Run already opened (the only way before 2026-12-12; their
 * pop-up then shows nowhere).  Only ever sets one, never clears one.
 *
 * Japanese image: one load list size is corrected in what Limited Run's emulator reads (jp_opened / k_fread).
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
float __cdecl sinf(float);   /* <math.h> would clash with this file's logf */

/* the patcher recognises the DLL by this string (tools/steam_patcher.py HOOK_MARK) */
const char tombi_hook_mark[] = "TOMBI_STEAM_HOOK 1";

/* ---- version.dll: every export goes to the system's version.dll (all take integers / pointers: eight
   register-sized arguments cover them on x64) ---- */
typedef INT_PTR (*Fwd)(INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR, INT_PTR);
static HMODULE real_version;
/* Finds a function of Windows' own version.dll. */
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
/* Writes a line to the log. */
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
/* Checks if a file is there. */
static int exists(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }

/* ---- the patcher's options: TombiPort\steam_hook.ini, key=value lines ---- */
static char opt_mode[16] = "port", opt_aspect[16] = "auto", opt_prompts[16] = "auto", opt_language[16] = "auto",
            opt_videos[16] = "hd", opt_crt[16] = "off", opt_aa[16] = "off", opt_tf[16] = "off",
            opt_fps[16] = "auto";
/* the RetroArch shader (the patcher's Shaders tab, tools/shader_presets.py): the preset file relative to TombiPort and
   its parameter values, NAME=VALUE;... (docs/PORT.md "RetroArch shaders") */
static char opt_shader[512], opt_shparams[2048];
static int opt_res = 4, opt_spanish = 1, opt_gfx = 1, opt_fixvid = 0, opt_overlay = 1, opt_hook_ach = 0,
           opt_popup = 1, opt_fast = 0, opt_jp_list = 1, opt_vsync = 1, opt_sqpix = 0;
/* Reads the patcher's options. */
static void read_ini(void) {
    wchar_t p[MAX_PATH];
    char line[2560], k[32], v[32];
    FILE *f;
    _snwprintf(p, MAX_PATH, L"%ls\\steam_hook.ini", port_dir);
    if (!(f = _wfopen(p, L"r"))) return;
    while (fgets(line, sizeof line, f)) {
        /* the two long values: the whole rest of the line (a path may hold spaces) */
        char *e = strchr(line, '='), *r;
        if (e && (!strncmp(line, "shader_preset=", 14) || !strncmp(line, "shader_params=", 14))) {
            int preset = line[7] == 'p' && line[8] == 'r';   /* (shader_[pr]eset, shader_[pa]rams) */
            for (r = e + 1; *r == ' '; r++) ;
            r[strcspn(r, "\r\n")] = 0;
            if (preset) snprintf(opt_shader, sizeof opt_shader, "%s", r);
            else snprintf(opt_shparams, sizeof opt_shparams, "%s", r);
            continue;
        }
        if (sscanf(line, " %31[^= ] = %31s", k, v) != 2) continue;
        if (!strcmp(k, "mode")) snprintf(opt_mode, sizeof opt_mode, "%s", v);
        else if (!strcmp(k, "aspect")) snprintf(opt_aspect, sizeof opt_aspect, "%s", v);
        else if (!strcmp(k, "prompts")) snprintf(opt_prompts, sizeof opt_prompts, "%s", v);
        else if (!strcmp(k, "language")) snprintf(opt_language, sizeof opt_language, "%s", v);
        else if (!strcmp(k, "internal_res")) opt_res = atoi(v);
        else if (!strcmp(k, "crt")) snprintf(opt_crt, sizeof opt_crt, "%s", v);   /* docs/PORT.md "Graphics options" */
        else if (!strcmp(k, "aa")) snprintf(opt_aa, sizeof opt_aa, "%s", v);
        else if (!strcmp(k, "texture_filter")) snprintf(opt_tf, sizeof opt_tf, "%s", v);
        else if (!strcmp(k, "fps")) snprintf(opt_fps, sizeof opt_fps, "%s", v);   /* docs/PORT.md "High frame rates" */
        else if (!strcmp(k, "square_pixels")) opt_sqpix = atoi(v);
        else if (!strcmp(k, "vsync")) opt_vsync = atoi(v);
        else if (!strcmp(k, "spanish")) opt_spanish = atoi(v);
        else if (!strcmp(k, "gfx")) opt_gfx = atoi(v);
        else if (!strcmp(k, "videos")) snprintf(opt_videos, sizeof opt_videos, "%s", v);
        else if (!strcmp(k, "fix_videos")) opt_fixvid = atoi(v);
        else if (!strcmp(k, "steam_overlay")) opt_overlay = atoi(v);
        else if (!strcmp(k, "achievement_popup")) opt_popup = atoi(v);   /* the port's own pop-up (runtime/ach_toast.c) */
        else if (!strcmp(k, "hook_achievements")) opt_hook_ach = atoi(v);
        else if (!strcmp(k, "fast_load")) opt_fast = atoi(v);
        else if (!strcmp(k, "fix_jp_lists")) opt_jp_list = atoi(v);   /* Limited Run's emulator, Japanese image (below) */   /* --fast-load (shims/psyq.c); off by default (the user, 2026-12-18) */
        else if (!strcmp(k, "subtitles") && !atoi(v)) snprintf(opt_videos, sizeof opt_videos, "disc");   /* older patchers */
    }
    fclose(f);
}

/* ---- Steam achievements, through Limited Run's steam_api64.dll (flat API, ISteamUserStats v012) ---- */
#include "ach_names.h"   /* MAP: the port's ids -> Limited Run's names */
static int done[NMAP];   /* 1: Steam has it; 2: Steam's stats not there yet, try again */
/* The port unlocks them itself through Steam's 32-bit steamclient.dll (TOMBI_STEAM_CLIENT, runtime/steam_win32.c), so
   that Steam's pop-up shows in the port's overlay: one unlocked from this hidden Tomba.exe reaches Steam but its
   pop-up shows nowhere.  The user (2026-12-12): only the port unlocks them, so a pop-up that does not show is seen
   and not hidden by an unlock from here.  Nothing is lost when the port cannot: it hands its whole list over again
   at every start.  hook_achievements=1 in steam_hook.ini: this DLL sets them too, as before. */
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

/* Finds the achievement functions of Steam. */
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
/* Stops LRG's sound and picture while the port runs, and lets them go on after. */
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

/* Russian's files (patches/ru_test_rev0.*: the text patch and the recipe of its letters) are both there */
static int russian_files(wchar_t *text, wchar_t *recipe) {
    _snwprintf(text, MAX_PATH, L"%ls\\patches\\ru_test_rev0.tpatch", port_dir);
    _snwprintf(recipe, MAX_PATH, L"%ls\\patches\\ru_test_rev0.tbtr", port_dir);
    return exists(text) && exists(recipe);
}

/* the patcher's "Force language" (ini language=, not auto): it decides the game whatever Limited Run's menu started,
   the Japanese start too.  us: the USA disc (Limited Run's English); the others the European disc, which holds nine
   languages (MAIN0-8.EXE) where Limited Run's menu offers five. */
static int forced_for(const char *name, const wchar_t **bin, const wchar_t **car, int *lang) {
    static const char *const EU[] = {"en", "fr", "de", "it", "nl", "es", "pt", "sv", "da"};   /* --lang 0-8 */
    wchar_t text[MAX_PATH], recipe[MAX_PATH];
    if (!strcmp(name, "us")) {
        *bin = L"tombi-pc-usa.exe", *car = L"t_data_u.car", *lang = -1;
        return 1;
    }
    for (int i = 0; i < 9; i++)
        if (!strcmp(name, EU[i])) {
            *bin = L"tombi-pc-rev0.exe", *car = L"t_data_e.car", *lang = i;
            return 1;
        }
    if (!strcmp(name, "ru")) {   /* the 2011 fan translation: the European English game + the files of run_port */
        *bin = L"tombi-pc-rev0.exe", *car = L"t_data_e.car", *lang = 0;
        return russian_files(text, recipe);
    }
    return 0;
}

/* The port's memory card and achievement list go where Steam Cloud keeps this game's saves: Steam syncs
   <Saved Games>\Limited Run Games\Tomba\ (Steam's ufs settings of app 2851150: root WinSavedGames, every file, sub
   folders too, at most 50 files), so TombiPort\<game>\ there travels with the player's Steam account and survives an
   uninstall.  The widescreen cache (27 files per disc) stays in the game folder (--cache-dir), out of the 50.
   Before 2026-12-10 the cards were in the game folder (TombiPort\saves\<game>): moved over once, when the cloud
   folder has none yet.  0 when Windows gives no Saved Games folder (the game folder is used, as before). */
/* Limited Run's own music switch (its Options menu: "Original music" / "Remastered music"): 1 remastered, 0 original.
   Read live from Tomba.exe 1.0.x, so a choice made in this session counts: the menu shows "$m_remasteredmusic" when
   the byte at +0x2F8 of the settings object (pointer at 0x143A63A48) is not 0 (0x140a7326d: mov rax, [settings];
   cmp byte [rax+0x2f8], 0), and saves that byte as carbon.cfg's currentOSTOverride.  Another exe: carbon.cfg in
   <Saved Games>\Limited Run Games\Tomba (written when the menu closes), then original. */
static int lrg_music_remastered(const wchar_t *cloud) {
    static const BYTE code[14] = {0x48, 0x8b, 0x05, 0xd4, 0x07, 0xff, 0x02, 0x80, 0xb8, 0xf8, 0x02, 0x00, 0x00, 0x00};
    BYTE *b = (BYTE *)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    MEMORY_BASIC_INFORMATION mi;
    wchar_t p[MAX_PATH];
    char line[512];
    FILE *f;
    int r = -1;
    if (b == (BYTE *)(ULONG_PTR)0x140000000ULL && nt->OptionalHeader.SizeOfImage > 0x3a64000 &&
        !memcmp((BYTE *)(ULONG_PTR)0x140a7326dULL, code, sizeof code)) {
        BYTE *o = *(BYTE **)(ULONG_PTR)0x143a63a48ULL;
        if (o && VirtualQuery(o + 0x2f8, &mi, sizeof mi) && mi.State == MEM_COMMIT &&
            (mi.Protect & (PAGE_READWRITE | PAGE_READONLY | PAGE_EXECUTE_READWRITE)) && !(mi.Protect & PAGE_GUARD)) {
            logmsg("Limited Run's music switch: %s (live)", o[0x2f8] ? "remastered" : "original");
            return o[0x2f8] != 0;
        }
    }
    /* cloud: <Saved Games>\Limited Run Games\Tomba\TombiPort\<game> */
    if (cloud && cloud[0]) {
        wchar_t *e;
        _snwprintf(p, MAX_PATH, L"%ls", cloud);
        for (int i = 0; i < 2 && (e = wcsrchr(p, L'\\')); i++) *e = 0;
        wcsncat(p, L"\\carbon.cfg", MAX_PATH - wcslen(p) - 1);
        if ((f = _wfopen(p, L"r"))) {
            while (r < 0 && fgets(line, sizeof line, f)) {
                char *q = strstr(line, "currentOSTOverride=\"");
                if (q) r = !strncmp(q + 20, "true", 4);
            }
            fclose(f);
        }
    }
    logmsg("Limited Run's music switch: %s (carbon.cfg)", r < 0 ? "not found, original" : r ? "remastered" : "original");
    return r > 0;
}

/* Folder of the saves that Steam Cloud keeps. */
static int cloud_saves(const wchar_t *sub, wchar_t *out) {
    static const GUID saved_games = {0x4C5C32FF, 0xBB9D, 0x43B0, {0xB5, 0xB4, 0x2D, 0x72, 0xE5, 0x4E, 0xAA, 0xA4}};
    typedef HRESULT(WINAPI * KnownFolder)(const GUID *, DWORD, HANDLE, wchar_t **);
    typedef void(WINAPI * TaskFree)(void *);
    HMODULE sh = LoadLibraryW(L"shell32.dll"), ole = LoadLibraryW(L"ole32.dll");
    KnownFolder get = sh ? (KnownFolder)(void *)GetProcAddress(sh, "SHGetKnownFolderPath") : NULL;
    TaskFree task_free = ole ? (TaskFree)(void *)GetProcAddress(ole, "CoTaskMemFree") : NULL;
    wchar_t *sg = NULL, old[MAX_PATH], from[MAX_PATH], to[MAX_PATH];
    static const wchar_t *const parts[] = {L"Limited Run Games", L"Tomba", L"TombiPort"};
    static const wchar_t *const files[] = {L"tombi_mc0.mcd", L"achievements.txt"};
    int n;
    if (!get || get(&saved_games, 0x00008000 /* KF_FLAG_CREATE */, NULL, &sg) != S_OK || !sg) {
        logmsg("no Saved Games folder: the port's saves stay in the game folder");
        return 0;
    }
    n = _snwprintf(out, MAX_PATH, L"%ls", sg);
    if (task_free) task_free(sg);
    for (int i = 0; i < 3 && n > 0 && n < MAX_PATH - 40; i++) {
        n += _snwprintf(out + n, MAX_PATH - n, L"\\%ls", parts[i]);
        CreateDirectoryW(out, NULL);
    }
    if (n <= 0 || n >= MAX_PATH - 40) return 0;
    _snwprintf(out + n, MAX_PATH - n, L"\\%ls", sub);
    CreateDirectoryW(out, NULL);
    if (!exists(out)) {
        logmsg("cannot make %ls: the port's saves stay in the game folder", out);
        return 0;
    }
    _snwprintf(old, MAX_PATH, L"%ls\\saves\\%ls", port_dir, sub);
    /* copied first, the originals deleted only when every copy is there: never a card split between two folders, never
       an empty card while the player's one is still in the game folder */
    int copied[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        _snwprintf(from, MAX_PATH, L"%ls\\%ls", old, files[i]);
        _snwprintf(to, MAX_PATH, L"%ls\\%ls", out, files[i]);
        if (!exists(from) || exists(to)) continue;
        if (!CopyFileW(from, to, TRUE)) {
            logmsg("cannot copy %ls to %ls (error %lu): the port's saves stay in the game folder", from, to,
                   GetLastError());
            for (int k = 0; k < i; k++)
                if (copied[k]) {
                    _snwprintf(to, MAX_PATH, L"%ls\\%ls", out, files[k]);
                    DeleteFileW(to);
                }
            return 0;
        }
        copied[i] = 1;
    }
    for (int i = 0; i < 2; i++)
        if (copied[i]) {
            _snwprintf(from, MAX_PATH, L"%ls\\%ls", old, files[i]);
            logmsg("moved %ls to %ls (%s)", files[i], out, DeleteFileW(from) ? "old copy removed" : "old copy kept");
        }
    return 1;
}

static int clean(const char *s) {   /* option words go on a command line: letters, digits, ':' only */
    for (; *s; s++)
        if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == ':')) return 0;
    return 1;
}

/* --shader "<TombiPort>\PRESET" and a --shader-param NAME=VALUE for each of shader_params (the patcher's Shaders tab):
   a preset path inside TombiPort (no "..", no quote, no drive) that is there, parameters of word characters and
   numbers only; anything else is left out (logged) */
static int shader_args(wchar_t *cmd, int room) {
    wchar_t p[MAX_PATH + 600];
    char *s, *tok, buf[sizeof opt_shparams];
    int n = 0;
    if (!*opt_shader) return 0;
    for (s = opt_shader; *s; s++)
        if (*s == '"' || *s == ':' || *s == '%' || (unsigned char)*s < 32) break;
    if (*s || strstr(opt_shader, "..") || opt_shader[0] == '\\' || opt_shader[0] == '/') {
        logmsg("shader_preset=%s: not a path inside TombiPort, left out", opt_shader);
        return 0;
    }
    _snwprintf(p, MAX_PATH + 600, L"%ls\\%hs", port_dir, opt_shader);
    p[MAX_PATH + 599] = 0;
    if (!exists(p)) {
        logmsg("shader_preset=%s: not there (the pack removed?), left out", opt_shader);
        return 0;
    }
    n += _snwprintf(cmd + n, room - n, L" --shader \"%ls\"", p);
    snprintf(buf, sizeof buf, "%s", opt_shparams);
    for (tok = strtok(buf, ";"); tok && n < room - 80; tok = strtok(NULL, ";")) {
        char *eq = strchr(tok, '=');
        for (s = tok; *s; s++)
            if (!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '_' ||
                  *s == '=' || *s == '.' || *s == '-' || *s == '+')) break;
        if (*s || !eq || eq == tok || !eq[1] || strlen(tok) > 64) {
            logmsg("shader_params: %s left out", tok);
            continue;
        }
        n += _snwprintf(cmd + n, room - n, L" --shader-param %hs", tok);
    }
    return n;
}

/* Steam's in-game overlay for the port: Steam put GameOverlayRenderer64.dll into this Tomba.exe (only when the player
   has the overlay on), not into the 32-bit port, which never draws Steam's pop-ups (achievements unlocked, Shift+Tab)
   otherwise.  The port loads the 32-bit GameOverlayRenderer.dll of the same Steam folder at start
   (TOMBI_STEAM_OVERLAY, runtime/host_win32.c), with Steam's SteamGameId / SteamAppId of this process.
   steam_overlay=0 in the ini: not passed. */
static void steam_overlay_env(void) {
    wchar_t p[MAX_PATH], *e;
    char id[32];
    HMODULE m = GetModuleHandleW(L"GameOverlayRenderer64.dll");
    SetEnvironmentVariableW(L"TOMBI_STEAM_OVERLAY", NULL);
    /* the port's own line to Steam for its unlocks: the 32-bit steamclient.dll beside the steamclient64.dll that
       Limited Run's steam_api64.dll loaded (Steam's folder) */
    SetEnvironmentVariableW(L"TOMBI_STEAM_CLIENT", NULL);
    if ((m = GetModuleHandleW(L"steamclient64.dll")) && GetModuleFileNameW(m, p, MAX_PATH) && (e = wcsrchr(p, L'\\'))) {
        wcscpy(e + 1, L"steamclient.dll");
        if (exists(p)) {
            SetEnvironmentVariableW(L"TOMBI_STEAM_CLIENT", p);
            logmsg("Steam achievements: the port unlocks them through %ls%s", p, opt_hook_ach ? " (this DLL too)" : "");
        } else
            logmsg("Steam achievements: no %ls, the port cannot unlock them%s", p, opt_hook_ach ? " (this DLL does)" : "");
    } else
        logmsg("Steam achievements: steamclient64.dll not in Tomba.exe, the port cannot unlock them%s",
               opt_hook_ach ? " (this DLL does)" : "");
    m = GetModuleHandleW(L"GameOverlayRenderer64.dll");
    if (!opt_overlay) {
        logmsg("Steam overlay: off in steam_hook.ini");
        return;
    }
    if (!m || !GetModuleFileNameW(m, p, MAX_PATH) || !(e = wcsrchr(p, L'\\'))) {
        logmsg("Steam overlay: GameOverlayRenderer64.dll not in Tomba.exe (overlay off in Steam?): none for the port");
        return;
    }
    wcscpy(e + 1, L"GameOverlayRenderer.dll");
    if (!exists(p)) {
        logmsg("Steam overlay: no %ls: none for the port", p);
        return;
    }
    SetEnvironmentVariableW(L"TOMBI_STEAM_OVERLAY", p);
    if (!GetEnvironmentVariableA("SteamGameId", id, sizeof id)) strcpy(id, "(none)");
    logmsg("Steam overlay: the port loads %ls (SteamGameId %s)", p, id);
}

/* returns 1 when the port ran (Tomba.exe then closes), 0 to let Limited Run's emulator go on */
static int run_port(const char *code) {
    static wchar_t cmd[8192];
    const wchar_t *bin, *car;
    wchar_t exe[MAX_PATH], disc[MAX_PATH], p[MAX_PATH], ach[MAX_PATH], saves[MAX_PATH], cache[MAX_PATH], logp[MAX_PATH],
        recipe[MAX_PATH];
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
    _snwprintf(cache, MAX_PATH, L"%ls\\saves", port_dir);
    CreateDirectoryW(cache, NULL);
    _snwprintf(cache, MAX_PATH, L"%ls\\saves\\%ls", port_dir, lang < 0 ? L"usa" : L"rev0");
    CreateDirectoryW(cache, NULL);
    int cloud = cloud_saves(lang < 0 ? L"usa" : L"rev0", saves);
    if (!cloud) wcscpy(saves, cache);
    n = _snwprintf(cmd, 8191, L"\"%ls\" --disc \"%ls\" --window --fullscreen --renderer gl --skip-intro --save-dir \"%ls\""
                   L" --cache-dir \"%ls\"", exe, disc, saves, cache);
    if (opt_res >= 1 && opt_res <= 8) n += _snwprintf(cmd + n, 8191 - n, L" --internal-res %d", opt_res);
    if (clean(opt_aspect)) n += _snwprintf(cmd + n, 8191 - n, L" --aspect %hs", opt_aspect);
    if (clean(opt_crt) && strcmp(opt_crt, "off")) n += _snwprintf(cmd + n, 8191 - n, L" --crt %hs", opt_crt);
    if (clean(opt_aa) && strcmp(opt_aa, "off")) n += _snwprintf(cmd + n, 8191 - n, L" --aa %hs", opt_aa);
    if (clean(opt_tf) && strcmp(opt_tf, "off")) n += _snwprintf(cmd + n, 8191 - n, L" --texture-filter %hs", opt_tf);
    n += shader_args(cmd + n, 8191 - n);
    /* the screen's rate, the in-between pictures interpolated: the PAL game's 50 steps a second shown on a 60 Hz screen
       one by one hold every fifth picture twice, a jerk five times a second (the Steam forum's "stuttering"); the
       default, also for an ini of an older patcher (no fps= line) */
    if (clean(opt_fps) && strcmp(opt_fps, "off")) n += _snwprintf(cmd + n, 8191 - n, L" --fps %hs", opt_fps);
    if (opt_sqpix) n += _snwprintf(cmd + n, 8191 - n, L" --pixels square");
    if (!opt_vsync) n += _snwprintf(cmd + n, 8191 - n, L" --vsync off");
    if (clean(opt_prompts) && strcmp(opt_prompts, "auto")) n += _snwprintf(cmd + n, 8191 - n, L" --prompts %hs", opt_prompts);
    if (lang >= 0) n += _snwprintf(cmd + n, 8191 - n, L" --lang %d", lang);
    if (lang > 0 && !opt_gfx) n += _snwprintf(cmd + n, 8191 - n, L" --no-gfx-es");
    /* the patcher's movies option: hd = Limited Run's HD movies (runtime/lrg_video.c; their subtitles are burnt in,
       "Kuma" mended at run time) and our own subtitles for the movies they leave to the disc (the 100 year old man in
       Dutch, Swedish, Danish); subs = the disc's movies with our subtitles; disc = the disc's movies as they are */
    _snwprintf(p, MAX_PATH, L"%ls\\assets\\videos\\tomba_intro.ogv", base);
    if (!strcmp(opt_videos, "hd") && exists(p)) {
        n += _snwprintf(cmd + n, 8191 - n, L" --lrg-videos \"%ls\\assets\\videos\" --lrg-no-fix", base);
        if (opt_fixvid) n += _snwprintf(cmd + n, 8191 - n, L" --lrg-fixed \"%ls\\videos\"", port_dir);
    }
    if (strcmp(opt_videos, "disc")) n += _snwprintf(cmd + n, 8191 - n, L" --subtitles");
    if (!opt_popup) n += _snwprintf(cmd + n, 8191 - n, L" --no-achievement-popup");
    if (opt_fast) n += _snwprintf(cmd + n, 8191 - n, L" --fast-load");
    _snwprintf(p, MAX_PATH, L"%ls\\patches\\es_mejorada.tombipatch.json", port_dir);
    if (lang == 5 && opt_spanish && exists(p)) n += _snwprintf(cmd + n, 8191 - n, L" --text-patch \"%ls\"", p);
    if (lang == 0 && !strcmp(opt_language, "ru") && russian_files(p, recipe))
        n += _snwprintf(cmd + n, 8191 - n, L" --text-patch \"%ls\" --gfx-recipe \"%ls\" --gfx-loc", p, recipe);
    /* Limited Run's music switch on "Remastered": its soundtrack, read by the port (shims/sound_remaster.inc) */
    _snwprintf(p, MAX_PATH, L"%ls\\assets\\ost.pak", base);
    if (exists(p) && lrg_music_remastered(cloud ? saves : NULL)) n += _snwprintf(cmd + n, 8191 - n, L" --music-pak \"%ls\"", p);
    cmd[8191] = 0;
    _snwprintf(ach, MAX_PATH, L"%ls\\steam_achievements.txt", port_dir);
    SetEnvironmentVariableW(L"TOMBI_STEAM_ACH", ach);
    steam_overlay_env();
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
        if (opt_hook_ach) sync_file(ach);
    }
    {
        DWORD code_ = 0;
        GetExitCodeProcess(pi.hProcess, &code_);
        logmsg("port closed (exit code %lu)", code_);
    }
    CloseHandle(pi.hProcess);
    for (int i = 0; i < 20 && stats && opt_hook_ach; i++) {   /* a last unlock written as the game closed */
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
typedef size_t(__cdecl *FnFread)(void *, size_t, size_t, FILE *);
typedef __int64(__cdecl *FnFtelli64)(FILE *);
static FnWfopen o_wfopen;
static FnFopen o_fopen;
static FnWfopenS o_wfopen_s;
static FnFopenS o_fopen_s;
static FnCreateFileW o_CreateFileW;
static FnRWFromFile o_RWFromFile;
static FnFread o_fread;
static FnFtelli64 o_ftelli64;   /* Tomba.exe's own (its FILEs are the UCRT's, not this DLL's CRT) */

/* Limited Run's Japanese image (t_data_j.car, played by their emulator; docs/STEAM.md "The Japanese image's load
   list"): its subscreen overlay SYSTEM/DSPSUB.BIN grew from 167836 to 248000 bytes (a Japanese font at its end), and
   the disc's file table and the first list that loads it say so, but the Map page's list in SYS/LDSYS.BIN (word 216:
   DSPSUB, then SUBMAP.WMD) kept the old size, and queueLoadList places the next file at the overlay base + that size:
   the map model lands on the Japanese font.  The emulator reads the image with fread (cdriso.c): the size is
   corrected in what it reads, the file is not changed.  Only these 16 bytes at that place, as Limited Run made them. */
#define JP_LIST_AT 0xD79EB78LL   /* LDSYS.BIN (LBA 96128) + 24 + word 216 */
static const BYTE jp_list_old[16] = {0x27, 0x00, 0xff, 0xf0, 0, 0, 0, 0, 0x9c, 0x8f, 0x02, 0x00, 0, 0, 0, 0};
static const BYTE jp_list_size[4] = {0xc0, 0xc8, 0x03, 0x00};   /* 248000 */
static FILE *volatile jp_car[4];
static volatile LONG jp_fixed;
/* Notes when LRG's program opens the Japanese data file. */
static void jp_opened(const wchar_t *wp, const char *ap, FILE *f) {
    static const char want[] = "t_data_j.car";
    char name[MAX_PATH];
    size_t n;
    if (!f || !opt_jp_list || !o_fread) return;
    if (!o_ftelli64) {   /* not imported: the one of the CRT whose fread it is */
        HMODULE crt;
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCWSTR)(void *)o_fread, &crt))
            o_ftelli64 = (FnFtelli64)(void *)GetProcAddress(crt, "_ftelli64");
        if (!o_ftelli64) return;
    }
    if (wp) WideCharToMultiByte(CP_UTF8, 0, wp, -1, name, sizeof name, NULL, NULL);
    else snprintf(name, sizeof name, "%s", ap ? ap : "");
    name[sizeof name - 1] = 0;
    n = strlen(name);
    if (n < sizeof want - 1 || _stricmp(name + n - (sizeof want - 1), want)) return;
    if (n > sizeof want - 1 && name[n - sizeof want] != '\\' && name[n - sizeof want] != '/') return;
    for (int i = 0; i < 4; i++)
        if (!jp_car[i]) {
            jp_car[i] = f;
            logmsg("Japanese image open: the Map page's load list will be corrected in what is read");
            return;
        }
}
/* Replaces fread: changes the data that LRG's program reads when it is needed. */
static size_t __cdecl k_fread(void *buf, size_t size, size_t count, FILE *f) {
    __int64 at = -1;
    size_t got;
    int ours = 0;
    for (int i = 0; i < 4; i++)
        if (f && jp_car[i] == f) ours = 1;
    if (ours) at = o_ftelli64(f);
    got = o_fread(buf, size, count, f);
    if (ours && at >= 0 && size && got) {
        __int64 end = at + (__int64)(got * size);
        if (at <= JP_LIST_AT && end >= JP_LIST_AT + 16) {
            BYTE *p = (BYTE *)buf + (JP_LIST_AT - at);
            if (!memcmp(p, jp_list_old, 16)) {
                memcpy(p + 8, jp_list_size, 4);
                if (InterlockedIncrement(&jp_fixed) <= 3) logmsg("Japanese image: Map page load list size corrected");
            }
        }
    }
    return got;
}
/* the patcher's fixed copies of Limited Run's movies (fix_videos=1: TombiPort\videos\<name>.ogv, made by the port's
   --fix-lrg-video): Limited Run's player opens them in place of assets\videos\<name>.ogv, which stays as it is */
static int fixed_video(const wchar_t *wp, const char *ap, wchar_t *out) {
    wchar_t name[MAX_PATH];
    const wchar_t *b, *d;
    if (!opt_fixvid) return 0;
    if (wp) _snwprintf(name, MAX_PATH, L"%ls", wp);
    else if (!ap || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, ap, -1, name, MAX_PATH)) return 0;
    name[MAX_PATH - 1] = 0;
    b = name + wcslen(name);
    while (b > name && b[-1] != L'\\' && b[-1] != L'/') b--;
    if (b == name || wcslen(b) < 5 || _wcsicmp(b + wcslen(b) - 4, L".ogv")) return 0;
    for (d = b - 1; d > name && d[-1] != L'\\' && d[-1] != L'/'; d--) {}
    if (b - d != 7 || _wcsnicmp(d, L"videos", 6)) return 0;
    _snwprintf(out, MAX_PATH, L"%ls\\videos\\%ls", port_dir, b);
    out[MAX_PATH - 1] = 0;
    if (!exists(out)) return 0;
    logmsg("video %ls: the fixed copy %ls", b, out);
    return 1;
}
/* Same as fixed_video, for plain text paths. */
static int fixed_video_a(const char *ap, char *out, UINT cp) {
    wchar_t w[MAX_PATH];
    return fixed_video(NULL, ap, w) && WideCharToMultiByte(cp, 0, w, -1, out, MAX_PATH, NULL, NULL) > 0;
}
/* Replaces _wfopen: notes the file and changes the path of the videos. */
static FILE *__cdecl k_wfopen(const wchar_t *p, const wchar_t *m) {
    wchar_t f[MAX_PATH];
    FILE *r;
    seen(p, NULL);
    r = o_wfopen(fixed_video(p, NULL, f) ? f : p, m);
    jp_opened(p, NULL, r);
    return r;
}
/* Replaces fopen: notes the file and changes the path of the videos. */
static FILE *__cdecl k_fopen(const char *p, const char *m) {
    char f[MAX_PATH];
    FILE *r;
    seen(NULL, p);
    r = o_fopen(fixed_video_a(p, f, CP_ACP) ? f : p, m);
    jp_opened(NULL, p, r);
    return r;
}
/* Replaces _wfopen_s: notes the file and changes the path of the videos. */
static errno_t __cdecl k_wfopen_s(FILE **o, const wchar_t *p, const wchar_t *m) {
    wchar_t f[MAX_PATH];
    errno_t r;
    seen(p, NULL);
    r = o_wfopen_s(o, fixed_video(p, NULL, f) ? f : p, m);
    if (!r && o) jp_opened(p, NULL, *o);
    return r;
}
/* Replaces fopen_s: notes the file and changes the path of the videos. */
static errno_t __cdecl k_fopen_s(FILE **o, const char *p, const char *m) {
    char f[MAX_PATH];
    errno_t r;
    seen(NULL, p);
    r = o_fopen_s(o, fixed_video_a(p, f, CP_ACP) ? f : p, m);
    if (!r && o) jp_opened(NULL, p, *o);
    return r;
}
/* Replaces CreateFileW: notes the file and changes the path of the videos. */
static HANDLE WINAPI k_CreateFileW(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD fl, HANDLE t) {
    wchar_t f[MAX_PATH];
    seen(p, NULL);
    return o_CreateFileW(c == OPEN_EXISTING && fixed_video(p, NULL, f) ? f : p, a, s, sa, c, fl, t);
}
static void *__cdecl k_RWFromFile(const char *p, const char *m) {   /* (SDL: UTF-8 names) */
    char f[MAX_PATH];
    seen(NULL, p);
    return o_RWFromFile(fixed_video_a(p, f, CP_UTF8) ? f : p, m);
}

/* ---- Limited Run's language menu: five more entries (in memory only; docs/STEAM.md section 7) ----
   The European disc holds nine languages, Limited Run's menu offers seven (English = the USA disc, Japanese).  The
   menu's list (Tomba.exe 1.0.x: drawn by 0x1409ff0a0, moved by 0x140a014a0, opened at 0x140a62fc6) gets English
   (Europe), Dutch, Swedish, Danish and Russian (the fan translation) after Japanese, in their own colour: the
   list stays seven rows high and scrolls, with Limited Run's title-menu arrows beside it when there is more above or
   below.
   Picking one writes language=<code> to steam_hook.ini (the patcher's "Force language", read by run_port); Limited
   Run's menus stay in their language (English for English (Europe)).  Picking one of Limited Run's own writes
   language=auto.
   Every byte is checked first: any other build of Tomba.exe is left alone. */
#define VA(a) ((BYTE *)(ULONG_PTR)(a##ULL))
#define EXT_N 5
#define EXT_ROWS (7 + EXT_N)
static const char *const EXT_CODE[EXT_N] = {"en", "nl", "sv", "da", "ru"};
static const char *const EXT_NAME[7][EXT_N] = {   /* in Limited Run's menu language: its order, as loc_*.txt */
    {"English (Europe)", "Dutch", "Swedish", "Danish", "Russian"},
    {"Anglais (Europe)", "N\xc3\xa9" "erlandais", "Su\xc3\xa9" "dois", "Danois", "Russe"},
    {"Inglese (Europa)", "Olandese", "Svedese", "Danese", "Russo"},
    {"Englisch (Europa)", "Niederl\xc3\xa4" "ndisch", "Schwedisch", "D\xc3\xa4" "nisch", "Russisch"},
    {"Ingl\xc3\xa9" "s (Europa)", "Neerland\xc3\xa9" "s", "Sueco", "Dan\xc3\xa9" "s", "Ruso"},
    {"Ingl\xc3\xaa" "s (Europa)", "Holand\xc3\xaa" "s", "Sueco", "Dinamarqu\xc3\xaa" "s", "Russo"},
    {"\xe8\x8b\xb1\xe8\xaa\x9e\xef\xbc\x88\xe3\x83\xa8\xe3\x83\xbc\xe3\x83\xad\xe3\x83\x83\xe3\x83\x91\xef\xbc\x89",
     "\xe3\x82\xaa\xe3\x83\xa9\xe3\x83\xb3\xe3\x83\x80\xe8\xaa\x9e",
     "\xe3\x82\xb9\xe3\x82\xa6\xe3\x82\xa7\xe3\x83\xbc\xe3\x83\x87\xe3\x83\xb3\xe8\xaa\x9e",
     "\xe3\x83\x87\xe3\x83\xb3\xe3\x83\x9e\xe3\x83\xbc\xe3\x82\xaf\xe8\xaa\x9e",
     "\xe3\x83\xad\xe3\x82\xb7\xe3\x82\xa2\xe8\xaa\x9e"},
};
static const ULONG_PTR KEY_VA[7] = {   /* "$m_english" ... "$m_japanese": the rows' loc keys, top to bottom */
    0x140c46f4a, 0x140c47081, 0x140c46265, 0x140c4623e, 0x140c46f3f, 0x140c47ff3, 0x140c48001};
static const char *const KEY_STR[7] = {"$m_english", "$m_french", "$m_italian", "$m_german", "$m_spanish",
                                       "$m_portuguese", "$m_japanese"};
static const float EXT_COLOUR[2][4] = {{0.36f, 0.50f, 0.74f, 1.0f}, {0.62f, 0.86f, 1.0f, 1.0f}};   /* off, selected */
typedef const char *(*FnLoc)(void *, const char *);
typedef void (*FnText)(void *, int, void *, float, float, float, const float *, int, const void *);
typedef void (*FnDraw)(BYTE *, void *);
typedef void (*FnOpen)(BYTE *, char);
#define CURSOR(d) (*(int *)((d) + 0xc))
static int menu_ui, menu_scroll, menu_in_draw, menu_ext_text;
static const float menu_arrow_dx = 470, menu_arrow_scale = 0.3f;   /* right of the list, the title menu's size */

static void set_ini_language(const char *code) {   /* rewrites steam_hook.ini's language= line, the rest kept */
    wchar_t p[MAX_PATH], t[MAX_PATH];
    char line[256];
    FILE *in, *out;
    _snwprintf(p, MAX_PATH, L"%ls\\steam_hook.ini", port_dir);
    _snwprintf(t, MAX_PATH, L"%ls\\steam_hook.ini.new", port_dir);
    if (!(out = _wfopen(t, L"w"))) return;
    if ((in = _wfopen(p, L"r"))) {
        while (fgets(line, sizeof line, in)) {
            const char *k = line;
            while (*k == ' ' || *k == '\t') k++;
            if (strncmp(k, "language", 8) || (k[8] != '=' && k[8] != ' ' && k[8] != '\t')) fputs(line, out);
        }
        fclose(in);
    }
    fprintf(out, "language=%s\n", code);
    fclose(out);
    if (!MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING)) DeleteFileW(t);
    snprintf(opt_language, sizeof opt_language, "%s", code);
    logmsg("language menu: language=%s", code);
}
/* Index of a language that the patcher adds, or -1. */
static int ext_index(const char *code) {
    for (int i = 0; i < EXT_N; i++)
        if (!strcmp(code, EXT_CODE[i])) return i;
    return -1;
}
static void menu_scroll_to(int c) {   /* seven rows of twelve; one row of margin below the cursor */
    if (c - menu_scroll > 5) menu_scroll = c - 5;
    if (c - menu_scroll < 1) menu_scroll = c - 1;
    if (menu_scroll > EXT_N) menu_scroll = EXT_N;
    if (menu_scroll < 0) menu_scroll = 0;
}
/* Enter on the list (replaces "mov eax,[rsi+0xc]; mov [rsi+0x64],eax; mov [rsi+0x10],eax") */
static void menu_apply(BYTE *dlg) {
    int c = CURSOR(dlg), lrg = c;
    if (c >= 7 && c < EXT_ROWS) {
        set_ini_language(EXT_CODE[c - 7]);
        lrg = c == 7 ? 0 : menu_ui;   /* English (Europe): Limited Run's menus in English; the others keep theirs */
    } else if (strcmp(opt_language, "auto"))
        set_ini_language("auto");
    *(int *)(dlg + 0x64) = lrg;
    *(int *)(dlg + 0x10) = lrg;
}
/* Opens LRG's language menu, with the added languages. */
static void menu_open(BYTE *dlg, char open) {
    ((FnOpen)VA(0x140a01a10))(dlg, open);   /* sets the list's "Esc" language to Limited Run's current one */
    if (!open) return;
    menu_ui = CURSOR(dlg);
    if (menu_ui < 0 || menu_ui > 6) menu_ui = 0;
    read_ini();
    if (ext_index(opt_language) >= 0) CURSOR(dlg) = 7 + ext_index(opt_language);
    menu_scroll = 0;
    menu_scroll_to(CURSOR(dlg));
}
/* Limited Run's own up / down arrows (the title menu's, assets/menu/t_arrow_*.png in tex.pak), bobbing as there,
   right of the list when there are more entries above / below */
typedef void *(*FnTexGet)(BYTE *, void *);
typedef void (*FnStrAssign)(void *, size_t, void *, const char *);
typedef void (*FnSprite)(void *, const BYTE *, ULONG64, ULONG64, float, const float *, char);
static int menu_rows;
static float menu_row_x[7], menu_row_y[7];
/* Gets a texture of LRG's menu by its name. */
static int menu_texture(const char *name, BYTE out[0x28]) {
    struct { char buf[16]; size_t size, cap; } str;   /* MSVC std::string, handed over (the getter frees it) */
    size_t n = strlen(name);
    memset(&str, 0, sizeof str);
    str.cap = 15;
    if (n < 16) memcpy(str.buf, name, n + 1), str.size = n;
    else ((FnStrAssign)VA(0x140009660))(&str, n, NULL, name);
    memset(out, 0, 0x28);
    ((FnTexGet)VA(0x140a31720))(out, &str);
    return *(int *)(out + 4) > 0 && *(int *)(out + 8) > 0;
}
/* Packs two numbers as LRG's program passes a point. */
static ULONG64 two_floats(float a, float b) {
    ULONG64 r;
    float f[2] = {a, b};
    memcpy(&r, f, 8);
    return r;
}
/* Draws the arrows that show there are more languages. */
static void menu_arrows(void) {
    static const float white[4] = {1, 1, 1, 1};
    BYTE up[0x28], down[0x28];
    void *renderer = *(void **)VA(0x14376b918);
    float bob = 4.0f * sinf((float)(GetTickCount() % 100000) * 0.006f), x, hw, hh;
    if (menu_rows != 7 || !renderer || !menu_texture("title-arrow_up", up) || !menu_texture("title-arrow_down", down))
        return;
    /* the sprite call takes a corner and the full size, in the menu's 1280x720 units (placed by eye in Wine) */
    x = menu_arrow_dx;
    hw = *(int *)(up + 4) * menu_arrow_scale, hh = *(int *)(up + 8) * menu_arrow_scale;
    if (menu_scroll > 0)
        ((FnSprite)VA(0x140a4da50))(renderer, up, two_floats(x, menu_row_y[0] - 30 - bob), two_floats(hw, hh), 0, white, 0);
    hw = *(int *)(down + 4) * menu_arrow_scale, hh = *(int *)(down + 8) * menu_arrow_scale;
    if (menu_scroll < EXT_N)
        ((FnSprite)VA(0x140a4da50))(renderer, down, two_floats(x, menu_row_y[6] + 12 - hh + bob), two_floats(hw, hh), 0,
                                    white, 0);
}
/* Draws LRG's language menu, scrolled. */
static void menu_draw(BYTE *dlg, void *arg) {
    int c = CURSOR(dlg);
    menu_scroll_to(c);
    CURSOR(dlg) = c - menu_scroll;
    menu_in_draw = 1;
    menu_rows = 0;
    ((FnDraw)VA(0x1409ff0a0))(dlg, arg);
    menu_in_draw = 0;
    CURSOR(dlg) = c;
    menu_arrows();
}
/* Gives the text of a row of the language menu, by the scroll. */
static const char *menu_loc(void *loc, const char *key) {
    menu_ext_text = 0;
    if (menu_in_draw && menu_scroll)
        for (int i = 0; i < 7; i++)
            if ((ULONG_PTR)key == KEY_VA[i]) {
                int e = i + menu_scroll;
                if (e < 7) {
                    key = (const char *)KEY_VA[e];
                    break;
                }
                menu_ext_text = 1;
                return EXT_NAME[menu_ui][e - 7];
            }
    return ((FnLoc)VA(0x1409d1ce0))(loc, key);
}
/* Draws a text of the menu, also those of the added languages. */
static void menu_text(void *font, int e, void *str, float size, float x, float y, const float *c1, int one,
                      const void *c2) {
    if (menu_ext_text) c1 = EXT_COLOUR[c1 && c1[0] > 0.7f];
    menu_ext_text = 0;
    if (menu_in_draw && menu_rows < 7) menu_row_x[menu_rows] = x, menu_row_y[menu_rows++] = y;
    ((FnText)VA(0x140a6edb0))(font, e, str, size, x, y, c1, one, c2);
}

static BYTE *near_page(void) {   /* within a rel32 of Tomba.exe's code */
    for (ULONG_PTR a = 0x13ff00000ULL; a > 0x0c0000000ULL; a -= 0x10000) {
        BYTE *p = VirtualAlloc((void *)a, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (p) return p;
    }
    return NULL;
}
static int rel_ok(BYTE *site, BYTE *target) {   /* an E8 call at site to target */
    return site[0] == 0xe8 && *(INT32 *)(site + 1) == (INT32)(target - (site + 5));
}
/* Changes LRG's language menu in memory so that it holds more languages. */
static void menu_extend(void) {
    static const ULONG_PTR LOC_SITES[] = {
        0x1409ff58c, 0x1409ff878, 0x1409ff8f3, 0x1409ffb0d, 0x1409ffb8e, 0x1409ffda8, 0x1409ffe29, 0x140a00043,
        0x140a000c4, 0x140a002de, 0x140a0035f, 0x140a00579, 0x140a005fa, 0x140a00810, 0x140a0088d, 0x140a00c81,
        0x140a00cf5, 0x140a00d69, 0x140a00ddd, 0x140a00e51, 0x140a00ec5};
    static const ULONG_PTR TEXT_SITES[] = {0x1409ff9b9, 0x1409ffa39, 0x1409ffc54, 0x1409ffcd4, 0x1409ffeef,
                                           0x1409fff6f, 0x140a0018a, 0x140a0020a, 0x140a00425, 0x140a004a5,
                                           0x140a006c0, 0x140a00740, 0x140a00951, 0x140a009cf};
    static const BYTE APPLY[9] = {0x8b, 0x46, 0x0c, 0x89, 0x46, 0x64, 0x89, 0x46, 0x10};
    static const struct { ULONG_PTR va; BYTE old[7], new_[7]; int n; } LIMITS[] = {
        {0x140a01913, {0x83, 0xf8, 0x06}, {0x83, 0xf8, EXT_ROWS - 1}, 3},                         /* Down: last row */
        {0x140a0191c, {0xc7, 0x46, 0x0c, 0x06, 0, 0, 0}, {0xc7, 0x46, 0x0c, EXT_ROWS - 1, 0, 0, 0}, 7},
        {0x140a018bb, {0x83, 0x7e, 0x0c, 0x07}, {0x83, 0x7e, 0x0c, EXT_ROWS}, 4},
    };
    BYTE *page, *t;
    DWORD old;
    unsigned i;
    wchar_t p[MAX_PATH];
    int ok = 1;
    {
        HMODULE exe = GetModuleHandleW(NULL);
        BYTE *b = (BYTE *)exe;
        IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
        ok = b == VA(0x140000000) && nt->OptionalHeader.SizeOfImage > 0xc49000;   /* reads below stay in the image */
    }
    if (ok) {
        for (i = 0; i < 7; i++) ok &= !strcmp((const char *)KEY_VA[i], KEY_STR[i]);
        for (i = 0; i < sizeof LOC_SITES / sizeof *LOC_SITES; i++) ok &= rel_ok(VA(0) + LOC_SITES[i], VA(0x1409d1ce0));
        for (i = 0; i < sizeof TEXT_SITES / sizeof *TEXT_SITES; i++) ok &= rel_ok(VA(0) + TEXT_SITES[i], VA(0x140a6edb0));
        ok &= rel_ok(VA(0x140a62fc6), VA(0x140a01a10)) && rel_ok(VA(0x140a69966), VA(0x1409ff0a0));
        ok &= !memcmp(VA(0x140a016ba), APPLY, 9) && !memcmp(VA(0x140a016f7), APPLY, 9);
        ok &= !memcmp(VA(0x140a01a10), "\x88\x51\x68\xc7\x41\x64\xff\xff\xff\xff", 10);
        for (i = 0; i < 3; i++) ok &= !memcmp(VA(0) + LIMITS[i].va, LIMITS[i].old, LIMITS[i].n);
    }
    if (!ok) {
        logmsg("language menu: not the Tomba.exe this DLL knows, left as it is");
        return;
    }
    _snwprintf(p, MAX_PATH, L"%ls\\tombi-pc-rev0.exe", port_dir);
    if (strcmp(opt_mode, "port") || !exists(p)) return;
    if (!(page = near_page())) {
        logmsg("language menu: no memory near the exe");
        return;
    }
    /* thunks: mov rax, imm64; jmp rax (12 bytes each) */
    {
        static void *const FN[4] = {(void *)menu_draw, (void *)menu_open, (void *)menu_loc, (void *)menu_text};
        for (i = 0; i < 4; i++) {
            t = page + 16 * i;
            t[0] = 0x48, t[1] = 0xb8, memcpy(t + 2, &FN[i], 8), t[10] = 0xff, t[11] = 0xe0;
        }
        /* Enter: mov rcx, rsi; sub rsp, 0x28; mov rax, menu_apply; call rax; add rsp, 0x28; ret */
        t = page + 64;
        void *fa = (void *)menu_apply;
        memcpy(t, "\x48\x89\xf1\x48\x83\xec\x28\x48\xb8", 9), memcpy(t + 9, &fa, 8);
        memcpy(t + 17, "\xff\xd0\x48\x83\xc4\x28\xc3", 7);
    }
    FlushInstructionCache(GetCurrentProcess(), page, 4096);
#define CALL_TO(site, target) (*(INT32 *)((site) + 1) = (INT32)((target) - ((site) + 5)))
    if (!VirtualProtect(VA(0x1409ff000), 0x6b000, PAGE_EXECUTE_READWRITE, &old)) return;
    CALL_TO(VA(0x140a69966), page);
    CALL_TO(VA(0x140a62fc6), page + 16);
    for (i = 0; i < sizeof LOC_SITES / sizeof *LOC_SITES; i++) CALL_TO(VA(0) + LOC_SITES[i], page + 32);
    for (i = 0; i < sizeof TEXT_SITES / sizeof *TEXT_SITES; i++) CALL_TO(VA(0) + TEXT_SITES[i], page + 48);
    for (ULONG_PTR a = 0x140a016ba; a; a = a == 0x140a016ba ? 0x140a016f7 : 0) {
        BYTE *s = VA(0) + a;
        s[0] = 0xe8, CALL_TO(s, page + 64), memset(s + 5, 0x90, 4);
    }
    for (i = 0; i < 3; i++) memcpy(VA(0) + LIMITS[i].va, LIMITS[i].new_, LIMITS[i].n);
    VirtualProtect(VA(0x1409ff000), 0x6b000, old, &old);
    FlushInstructionCache(GetCurrentProcess(), VA(0x1409ff000), 0x6b000);
    logmsg("language menu: English (Europe), Dutch, Swedish, Danish and Russian added");
}

/* Replaces some functions that LRG's program imports. */
static void hook_imports(HMODULE exe) {
    static const struct { const char *name; void *hook; void **orig; } H[] = {
        {"_wfopen", (void *)k_wfopen, (void **)&o_wfopen},           {"fopen", (void *)k_fopen, (void **)&o_fopen},
        {"_wfopen_s", (void *)k_wfopen_s, (void **)&o_wfopen_s},     {"fopen_s", (void *)k_fopen_s, (void **)&o_fopen_s},
        {"CreateFileW", (void *)k_CreateFileW, (void **)&o_CreateFileW},
        {"SDL_RWFromFile", (void *)k_RWFromFile, (void **)&o_RWFromFile},
        {"fread", (void *)k_fread, (void **)&o_fread},
        {"_ftelli64", NULL, (void **)&o_ftelli64},   /* only looked up */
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
                if (!H[i].hook) {
                    if (!*H[i].orig) *H[i].orig = (void *)iat->u1.Function;
                    break;
                }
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

/* Start of the library: reads the options and puts the hooks in place. */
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
    read_ini();
    menu_extend();
    return TRUE;
}
