/* Nintendo Switch: the program's heap, and the linear memory of the wasm2c module at its end (instead of wasm2c's
 * wasm-rt-mem-impl.c).
 *
 * There is no mmap to reserve 8 GB of addresses, and the memory must not move when the module grows it
 * (port2/wasm/host_sdl.c and the sound thread keep pointers into it).  So __libnx_initheap below keeps the last part of
 * the console's heap, as large as the module may ever get, and gives newlib the rest; growing only moves the limit.
 * What follows the heap in the address space is not mapped: a wild access of the module (its addresses are 32 bits
 * from the start of this block) stops the program (main_nx.c logs where) as the guard pages do in the other 64-bit
 * builds, so the module is compiled without a check on every access (WASM_RT_MEMCHECK_GUARD_PAGES). */
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wasm-rt.h"

#define PAGE 65536ull
#define MB (1ull << 20)
unsigned port_nx_heap_mb;          /* what the console gave (main_nx.c: over a game ~3 GB, over the album ~400 MB) */
static u8 *block;
static u64 block_size;

/* Sets the heap at the start, leaving memory for the game. */
void __libnx_initheap(void) {
    extern char *fake_heap_start, *fake_heap_end;
    void *addr = NULL;
    u64 size = 0;
    if (envHasHeapOverride()) {
        addr = envGetHeapOverrideAddr();
        size = envGetHeapOverrideSize();
    } else {                       /* (as libnx's own) */
        u64 total = 0, used = 0;
        svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
        svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
        size = total > used + 2 * MB ? (total - used - 2 * MB) & ~(2 * MB - 1) : 512 * MB;
        Result r = svcSetHeapSize(&addr, size);
        if (R_FAILED(r)) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
    }
    port_nx_heap_mb = (unsigned)(size / MB);
    block_size = size >= 1536 * MB ? 768 * MB : 144 * MB;   /* (it starts with 128) */
    block = (u8 *)(((u64)addr + size - block_size) & ~(PAGE - 1));
    fake_heap_start = (char *)addr;
    fake_heap_end = (char *)block;
}

/* Gives the game its memory. */
void wasm_rt_allocate_memory(wasm_rt_memory_t *m, uint64_t initial_pages, uint64_t max_pages, bool is64) {
    uint64_t cap = block_size / PAGE;
    if (cap > max_pages) cap = max_pages;
    if (cap < initial_pages) {
        fprintf(stderr, "[nx] FATAL: no memory for the game: %u MB of heap\n", port_nx_heap_mb);
        exit(1);
    }
    fprintf(stderr, "[nx] game memory: %u MB, up to %u MB\n", (unsigned)(initial_pages / 16), (unsigned)(cap / 16));
    m->data = block;
    memset(m->data, 0, initial_pages * PAGE);
    m->pages = initial_pages;
    m->size = initial_pages * PAGE;
    m->max_pages = cap;
    m->is64 = is64;
}
/* Makes the game's memory larger, inside what is reserved. */
uint64_t wasm_rt_grow_memory(wasm_rt_memory_t *m, uint64_t delta) {
    uint64_t old = m->pages, now = old + delta;
    if (now < old || now > m->max_pages) {
        fprintf(stderr, "[nx] the game asked for %u MB more than its %u MB: refused\n", (unsigned)(delta / 16),
                (unsigned)(old / 16));
        return (uint64_t)-1;
    }
    memset(m->data + old * PAGE, 0, delta * PAGE);
    m->pages = now;
    m->size = now * PAGE;
    return old;
}
/* Lets go of the game's memory. */
void wasm_rt_free_memory(wasm_rt_memory_t *m) { m->data = NULL; }
