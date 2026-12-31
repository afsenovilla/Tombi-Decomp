/* Watchdog: a host thread that, when the vblank counter has not advanced for 3 s, prints a "main thread stuck for
 * N s" line on its own (the coroutine, the last shim call, the yield sites, the null-page count: nothing of it needs
 * the game thread), then where the game thread is (EIP with its symbol, ESP, the return addresses found on its
 * stack) and the last shim calls (port_trace ring), and lets it run on.  A silent hang on a user's machine then
 * leaves a conclusive log.  Win32: SuspendThread + GetThreadContext on the game thread.  POSIX: SIGUSR1 to the
 * game thread, whose handler reads the ucontext.  The watchdog's lines go to stderr without the CRT stream
 * (port_log_direct, runtime/main.c), so a game thread stopped inside its own fprintf cannot block the report.
 * --stall FRAME:MS (shims/psyq.c) is the test: a stall longer than 3 s fires it. */
#define _GNU_SOURCE
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#elif defined(__3DS__)
/* (no watchdog on the 3DS: no signals to interrupt the game thread with) */
#else
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <ucontext.h>
#endif
#include "port_runtime.h"

/* ---- the trace ring: the last shim calls, newest last */
#define TRACE_N 16
static struct {
    const char *what;
    int arg;
    int frame;
} trace[TRACE_N];
static volatile unsigned trace_n;
/* Notes the last thing that the game was doing. */
void port_trace(const char *what, int arg) {
    unsigned i = trace_n % TRACE_N;
    trace[i].what = what;
    trace[i].arg = arg;
    trace[i].frame = port_frame;
    __sync_synchronize();
    trace_n++;
}
/* Gives the last thing that the game was doing. */
const char *port_trace_last(int *arg, int *frame) {
    unsigned n = trace_n;
    if (!n) return 0;
    unsigned i = (n - 1) % TRACE_N;
    if (arg) *arg = trace[i].arg;
    if (frame) *frame = trace[i].frame;
    return trace[i].what;
}
/* Writes the last things that the game was doing. */
static void trace_print(void) {
    unsigned n = trace_n,
             from = n > TRACE_N ? n - TRACE_N : 0;
    port_printf("[port2] watchdog: last shim calls (oldest first):");
    for (unsigned k = from; k < n; k++) {
        unsigned i = k % TRACE_N;
        port_printf(" %s(%d)@%d", trace[i].what, trace[i].arg, trace[i].frame);
    }
    port_printf("\n");
}

/* Writes where each task is waiting. */
static void yield_sites_print(void) {
    for (int n = 1; n <= 8; n++) {
        if (!port_thread_used(n)) continue;
        port_printf(" task %d yields from", n);
        for (int k = 0; k < 4 && port_thread_yield_site[n][k]; k++) {
            unsigned long off;
            const char *sym = port_sym_near((void *)port_thread_yield_site[n][k], &off);
            port_printf(" %08lx(%s+0x%lx)", port_thread_yield_site[n][k], sym, off);
        }
        port_printf(";");
    }
}
/* The first line of a stall report, printed by the watchdog thread itself before it touches the game thread
   (SuspendThread / pthread_kill): it does not depend on the game thread's state or on the CRT's stream lock
   (port_log_direct*, runtime/main.c).  Names the stall length, which coroutine runs, the last shim call and
   where every task last yielded, and the null-page emulation count (a count that still grows = the game thread
   is alive but spinning through the fault handler). */
static void report_stuck(int secs) {
    int arg = 0, call_frame = 0;
    const char *last = port_trace_last(&arg, &call_frame);
    port_printf("[port2] watchdog: main thread stuck for %d s (no vblank since frame %d): thread %d, "
                "last shim call %s(%d)@%d, lowmem %lu (%lu writes);",
                secs, port_frame, port_thread_current(), last ? last : "-", arg, call_frame,
                port_low_count, port_low_writes);
    yield_sites_print();
    port_printf("\n");
    port_flush_log();
}
/* Writes where the game has stopped. */
static void report(unsigned long eip, unsigned long esp, unsigned long ebp) {
    unsigned long off;
    const char *sym = port_sym_near((void *)eip, &off);
    if (off > 0x100000ul) {
        sym = "outside the game code: libc/SDL/OS";
        off = 0;
    }
    port_printf("[port2] watchdog: no vblank for %d s at frame %d: "
                "eip=%08lx (%s+0x%lx) esp=%08lx ebp=%08lx thread %d; stack:",
                port_watchdog_seconds, port_frame, eip, sym, off, esp, ebp, port_thread_current());
    port_dump_stack(esp);
    port_printf("\n");
    trace_print();
    port_low_report();
    port_flush_log();
}

static volatile int wd_fired;   /* reports: at most 3 per run, so a long stall does not flood the log */
int port_watchdog_seconds = 3;

/* ---- the second test: vblanks advance but the game does not.  Every task yields from the same call sites, the
   coroutines are switched, and every DrawOTag draws the same packets (the real-Windows freeze of build 810e31e:
   fps 47.6, 700 packets per frame for thousands of frames, no watchdog line because port_frame moved).  The
   signature is read from the host thread without stopping the game: it is the yield sites of the coroutines
   (threads.c) and the hash of the last ordering table (gpu.c). */
static unsigned progress_sig(void) {
    unsigned h = port_ot_signature;
    for (int n = 1; n <= 8; n++) {
        if (!port_thread_used(n)) continue;
        for (int k = 0; k < 4; k++) h = h * 1000003u ^ (unsigned)port_thread_yield_site[n][k] ^ (unsigned)n;
    }
    return h;
}
/* Writes that the game runs but does not go on. */
static void report_progress(int frames, unsigned switches) {
    port_printf("[port2] watchdog: no game progress for %d s (frame %d: %d vblanks ran, %u task switches, every task "
                "yields from the same place and every DrawOTag draws the same list, signature %08x); thread %d;",
                port_watchdog_seconds, port_frame, frames, switches, port_ot_signature, port_thread_current());
    yield_sites_print();
    port_printf(" scratch: vbl %u/%u drawsync %u pause %04x mode %d; pad %04x (game reads %04x); lowmem %lu\n",
                SPAD16(0x1E8), SPAD16(0x1EA), SPAD16(0x1EC), SPAD16(0x1F0), (signed char)SPAD8(0x1CC),
                port_pad_buttons[0], SPAD16(0x1FC), port_low_count);
    trace_print();
    port_flush_log();
}
/* once a second from the host thread: 1 = the vblank counter stalled (the first line is printed here, then the
   caller stops the game thread for the eip report), 0 = nothing to do (the "no progress" report, if due, was
   printed here) */
static int wd_tick(void) {
    static int last_frame = -1,
               still_secs = 0,
               stuck_secs = 0,
               progress_still = 0,
               progress_frame = -1;
    static unsigned last_sig, progress_switches;
    int f = port_frame;
    if (f == last_frame) {
        progress_still = 0;
        still_secs++;
        stuck_secs++;
        if (still_secs < port_watchdog_seconds || wd_fired >= 3) return 0;
        still_secs = 0;
        wd_fired++;
        report_stuck(stuck_secs);
        return 1;
    }
    last_frame = f;
    still_secs = 0;
    stuck_secs = 0;
    unsigned sig = progress_sig();
    if (sig == last_sig && progress_frame >= 0) {
        if (++progress_still >= port_watchdog_seconds && wd_fired < 3) {
            wd_fired++;
            progress_still = 0;
            report_progress(f - progress_frame, port_thread_switches - progress_switches);
        }
    } else {
        progress_still = 0;
        last_sig = sig;
        progress_frame = f;
        progress_switches = port_thread_switches;
    }
    return 0;
}

#ifdef _WIN32
static HANDLE game_thread;
/* Windows: thread that notices when the game stops. */
static DWORD WINAPI wd_main(void *arg) {
    (void)arg;
    /* this thread's log lines bypass the CRT stream: no lock to wait for */
    port_log_direct_tid = GetCurrentThreadId();
    for (;;) {
        Sleep(1000);
        if (!wd_tick()) continue;
        CONTEXT c;
        memset(&c, 0, sizeof c);
        c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        if (SuspendThread(game_thread) == (DWORD)-1) {
            port_printf("[port2] watchdog: SuspendThread failed (%lu)\n", GetLastError());
            continue;
        }
        if (GetThreadContext(game_thread, &c)) report(c.Eip, c.Esp, c.Ebp);
        else port_printf("[port2] watchdog: GetThreadContext failed (%lu)\n", GetLastError());
        ResumeThread(game_thread);
    }
    return 0;
}
/* Windows: starts the thread that watches the game. */
void port_watchdog_start(void) {
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &game_thread, 0, FALSE,
                    DUPLICATE_SAME_ACCESS);
    HANDLE h = CreateThread(0, 65536, wd_main, 0, 0, 0);
    if (h)
        CloseHandle(h);
    else
        port_printf("[port2] watchdog: CreateThread failed (%lu)\n", GetLastError());
}
#elif defined(__3DS__)
/* 3DS: not used. */
void port_watchdog_start(void) { (void)wd_tick; }
#else
static pthread_t game_thread;
/* runs on the game thread, wherever it was interrupted (inside a lock or an fprintf too: hence the direct log path) */
static void on_usr1(int sig, siginfo_t *info, void *ucv) {
    ucontext_t *uc = ucv;
    (void)sig;
    (void)info;
    port_log_direct++;
#if defined(__arm__)
    report(uc->uc_mcontext.arm_pc, uc->uc_mcontext.arm_sp, uc->uc_mcontext.arm_fp);
#else
    report(uc->uc_mcontext.gregs[REG_EIP], uc->uc_mcontext.gregs[REG_ESP], uc->uc_mcontext.gregs[REG_EBP]);
#endif
    port_log_direct--;
}
/* Linux: thread that notices when the game stops. */
static void *wd_main(void *arg) {
    (void)arg;
    for (;;) {
        sleep(1);
        /* the host thread's own lines never wait for the stream lock the game thread may hold */
        port_log_direct++;
        int stalled = wd_tick();
        port_log_direct--;
        if (stalled) pthread_kill(game_thread, SIGUSR1);
    }
    return 0;
}
/* Linux: starts the thread that watches the game. */
void port_watchdog_start(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_usr1;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGUSR1, &sa, 0);
    game_thread = pthread_self();
    pthread_t t;
    if (pthread_create(&t, 0, wd_main, 0) == 0) pthread_detach(t);
    else port_printf("[port2] watchdog: pthread_create failed\n");
}
#endif
