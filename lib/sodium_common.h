#ifndef SODIUM_COMMON_H
#define SODIUM_COMMON_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef void* (*SodiumAllocate)(size_t size);
typedef void* (*SodiumReallocate)(void* pointer, size_t size);

static inline char* sodium_common_dup(const char* text, SodiumAllocate allocate) {
    const size_t length = strlen(text);
    char* copy = allocate(length + 1);
    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }
    return copy;
}

static inline int sodium_common_reserve(void** data, int* capacity, int needed,
                                        size_t elementSize, int initialCapacity,
                                        SodiumReallocate reallocate) {
    if (needed <= *capacity) {
        return 1;
    }
    int next = *capacity > 0 ? *capacity : initialCapacity;
    while (next < needed) {
        if (next > INT_MAX / 2) {
            next = needed;
            break;
        }
        next *= 2;
    }
    if (elementSize == 0 || (size_t)next > SIZE_MAX / elementSize) {
        return 0;
    }
    void* resized = reallocate(*data, (size_t)next * elementSize);
    if (resized == NULL) {
        return 0;
    }
    *data = resized;
    *capacity = next;
    return 1;
}

#endif
