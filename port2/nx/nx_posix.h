/* Nintendo Switch: the POSIX calls of port2/wasm/host.c that newlib / libnx do not have.
 *
 * The module sees one file tree, "/" (WASI's preopen).  Here "/" is the SD card ("sdmc:/") and "/romfs" the files
 * inside the .nro ("romfs:/"): a path relative to the preopen, "switch/tombi/log.txt", becomes
 * "sdmc:/switch/tombi/log.txt".  The *at() calls below take only that preopen (NX_ROOT_FD). */
#ifndef PORT_NX_POSIX_H
#define PORT_NX_POSIX_H
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#define NX_ROOT_FD 0x7000   /* the preopen: no descriptor of newlib's */

/* Turns a path into one that the console understands. */
static inline const char *nx_path(const char *p) {
    static char buf[4][1100];
    static int k;
    char *b = buf[k++ & 3];
    while (*p == '/' || (p[0] == '.' && p[1] == '/')) p++;
    if (!strncmp(p, "romfs/", 6)) snprintf(b, sizeof buf[0], "romfs:/%s", p + 6);
    else snprintf(b, sizeof buf[0], "sdmc:/%s", strcmp(p, ".") ? p : "");
    return b;
}
/* Reads into several buffers, one after the other. */
static inline ssize_t nx_readv(int fd, const struct iovec *v, int n) {
    ssize_t t = 0;
    for (int i = 0; i < n; i++) {
        size_t done = 0;
        while (done < v[i].iov_len) {
            ssize_t r = read(fd, (char *)v[i].iov_base + done, v[i].iov_len - done);
            if (r < 0) return t ? t : -1;
            if (r == 0) return t;
            done += (size_t)r;
            t += r;
        }
    }
    return t;
}
/* Writes several buffers, one after the other. */
static inline ssize_t nx_writev(int fd, const struct iovec *v, int n) {
    ssize_t t = 0;
    for (int i = 0; i < n; i++) {
        size_t done = 0;
        while (done < v[i].iov_len) {
            ssize_t r = write(fd, (const char *)v[i].iov_base + done, v[i].iov_len - done);
            if (r <= 0) return t ? t : -1;
            done += (size_t)r;
            t += r;
        }
    }
    return t;
}
/* rename() replaces an existing file on POSIX; the SD card's file system refuses (the saves are written to a
   temporary file and renamed) */
static inline int nx_rename(const char *from, const char *to) {
    char a[1100], b[1100];
    struct stat st;
    snprintf(a, sizeof a, "%s", nx_path(from));
    snprintf(b, sizeof b, "%s", nx_path(to));
    if (stat(a, &st)) return -1;
    if (strcmp(a, b) && stat(b, &st) == 0 && S_ISREG(st.st_mode)) unlink(b);
    return rename(a, b);
}
#define readv nx_readv
#define writev nx_writev
#define openat(fd, p, fl, mode) open(nx_path(p), (fl) & ~(O_CLOEXEC | O_DIRECTORY), mode)
#define fstatat(fd, p, st, fl) stat(nx_path(p), st)
#define mkdirat(fd, p, mode) mkdir(nx_path(p), mode)
#define unlinkat(fd, p, fl) ((fl) ? rmdir(nx_path(p)) : unlink(nx_path(p)))
#define renameat(fd, p, fd2, p2) nx_rename(p, p2)
#ifndef AT_SYMLINK_NOFOLLOW
#define AT_SYMLINK_NOFOLLOW 2
#endif
#ifndef AT_REMOVEDIR
#define AT_REMOVEDIR 8
#endif

/* sleep to a moment of the monotonic clock, or for a time */
static inline int nx_nanosleep(clockid_t id, int abs, const struct timespec *ts) {
    struct timespec d = *ts, now;
    if (abs) {
        clock_gettime(id, &now);
        d.tv_sec -= now.tv_sec;
        d.tv_nsec -= now.tv_nsec;
        if (d.tv_nsec < 0) {
            d.tv_nsec += 1000000000;
            d.tv_sec--;
        }
        if (d.tv_sec < 0) return 0;
    }
    return nanosleep(&d, 0);
}
#ifndef TIMER_ABSTIME
#define TIMER_ABSTIME 4
#endif
#define clock_nanosleep(id, fl, ts, rem) nx_nanosleep(id, (fl) != 0, ts)

/* memory for a native stack */
static inline void *port_nx_pages(size_t size) { return memalign(0x1000, size); }
#endif
