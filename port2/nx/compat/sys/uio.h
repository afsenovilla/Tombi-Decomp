/* Nintendo Switch build: newlib has no <sys/uio.h>; readv / writev as loops (port2/nx/nx_posix.h). */
#ifndef PORT_NX_SYS_UIO_H
#define PORT_NX_SYS_UIO_H
#include <stddef.h>
struct iovec {
    void *iov_base;
    size_t iov_len;
};
#endif
