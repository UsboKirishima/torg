#ifndef XMALLOC_H
#define XMALLOC_H

#include <stddef.h>

void *xmalloc(size_t size);
void *xcalloc(size_t nmemb, size_t size);
void xfree(void *ptr);
size_t safe_memory_used(void);

void safe_set_oom_handler(void (*oom_handler)(size_t));

#endif /* X_MALLOC_H */
