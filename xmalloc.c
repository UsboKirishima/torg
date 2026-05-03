/* xmalloc.c - Safe memory management wrapper
 *
 * This implementation is inspired by Redis's zmalloc.c.
 * It provides an abstraction layer over standard malloc/free to:
 * 1. Centralize and safely handle allocation failures (OOM).
 * 2. Transparently track global memory usage in a thread-safe manner.
 * 3. Ensure proper memory alignment via prefix headers.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdatomic.h>
#include "xmalloc.h"

/* The prefix size is used to store the size of the allocation.
 * We use sizeof(size_t) to ensure that the memory returned to the 
 * caller is correctly aligned (typically 8 bytes on 64-bit systems). */
#define PREFIX_SIZE sizeof(size_t)

/* Global counter for allocated memory. We use C11 atomic types to 
 * guarantee thread-safety without the overhead of mutex contention. */
static atomic_size_t total_allocated_memory = 0;

/* ========================= OOM Handling ========================= */

/* Default Out Of Memory (OOM) handler.
 * In complex in-memory systems, failing silently on allocation leads 
 * to unpredictable NULL pointer dereferences. It is safer to log the 
 * incident and abort immediately, letting a supervisor process 
 * (like systemd) handle the restart. */
static void safe_default_oom_handler(size_t size) {
    fprintf(stderr, "\n[FATAL] Out of memory: Cannot allocate %zu bytes!\n", size);
    fflush(stderr);
    abort();
}

static void (*safe_oom_handler)(size_t) = safe_default_oom_handler;

void safe_set_oom_handler(void (*oom_handler)(size_t)) {
    safe_oom_handler = oom_handler;
}

/* ========================= Allocation API ======================== */

/* xmalloc() 
 *
 * Allocates requested memory plus a hidden prefix that stores 
 * the size of the allocation itself. */
void *xmalloc(size_t size) {
    /* Allocate the requested size plus room for our header. */
    void *ptr = malloc(size + PREFIX_SIZE);

    if (!ptr) {
        safe_oom_handler(size);
        return NULL; /* Only reachable if a custom handler does not abort */
    }

    /* Store the size at the beginning of the block. */
    *((size_t*)ptr) = size;

    /* Update global stats. memory_order_relaxed is sufficient as we 
     * only care about the count, not the ordering of other data. */
    atomic_fetch_add_explicit(&total_allocated_memory,
                              size + PREFIX_SIZE,
                              memory_order_relaxed);

    /* Return the pointer offset by the prefix size so the caller 
     * is unaware of the header. */
    return (char*)ptr + PREFIX_SIZE;
}

/* xcalloc()
 *
 * Standard calloc wrapper. Ensures memory is zeroed out and 
 * checks for multiplication overflow. */
void *xcalloc(size_t nmemb, size_t size) {
    /* Basic overflow check for nmemb * size. */
    if (size != 0 && nmemb > SIZE_MAX / size) {
        safe_oom_handler(SIZE_MAX); 
        return NULL;
    }

    size_t total_size = nmemb * size;
    void *ptr = xmalloc(total_size);
    
    if (ptr) {
        memset(ptr, 0, total_size);
    }
    return ptr;
}

/* xfree()
 *
 * Frees the memory block. It reads the hidden prefix to update 
 * the global memory counter accurately. */
void xfree(void *ptr) {
    if (ptr == NULL) return; /* Standard-compliant no-op */

    /* Move the pointer back to the actual start of the allocation 
     * to retrieve the stored size header. */
    void *realptr = (char*)ptr - PREFIX_SIZE;
    size_t size = *((size_t*)realptr);

    /* Deduct the size from global statistics. */
    atomic_fetch_sub_explicit(&total_allocated_memory,
                              size + PREFIX_SIZE,
                              memory_order_relaxed);

    /* Pass the ORIGINAL pointer back to the system free(). */
    free(realptr);
}

/* ========================= Statistics ========================= */

/* Returns the total number of bytes currently managed by this allocator.
 * Useful for real-time metrics (similar to Redis's INFO memory command). */
size_t safe_memory_used(void) {
    return atomic_load_explicit(&total_allocated_memory, memory_order_relaxed);
}
