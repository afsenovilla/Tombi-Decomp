/* Nintendo Switch build: newlib has no <sys/mman.h>.  wasm2c's runtime includes it but maps nothing there
 * (nx_mem.c is its memory); host.c takes its stacks from nx_posix.h's port_nx_pages. */
#ifndef PORT_NX_SYS_MMAN_H
#define PORT_NX_SYS_MMAN_H
#endif
