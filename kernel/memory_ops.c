#include <stddef.h>

/* Compiler-generated structure copies may call memcpy in freestanding code. */
void *memcpy(void *destination, const void *source, size_t count) {
    volatile unsigned char *out = destination;
    const unsigned char *in = source;
    for (size_t i = 0; i < count; ++i) out[i] = in[i];
    return destination;
}
