#ifndef SODIUM_COMMON_H
#define SODIUM_COMMON_H

#include <SDL3/SDL.h>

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

typedef void (*SodiumCommonAssetUnload)(void* entry);
typedef void (*SodiumCommonAssetFree)(void* pointer);

static inline int sodium_common_release_asset(void* entries, int* count, size_t stride, int index,
                                              int* references, char** path,
                                              SodiumCommonAssetUnload unload,
                                              SodiumCommonAssetFree freePath) {
    (*references)--;
    if (*references > 0) {
        return 1;
    }
    unsigned char* entry = (unsigned char*)entries + (size_t)index * stride;
    unload(entry);
    freePath(*path);
    memcpy(entry, (unsigned char*)entries + (size_t)(*count - 1) * stride, stride);
    (*count)--;
    return 1;
}

static inline int sodium_common_reload_assets(void* entries, int count, size_t stride,
                                              int (*reload)(void* entry)) {
    int reloaded = 0;
    for (int index = 0; index < count; index++) {
        if (reload((unsigned char*)entries + (size_t)index * stride)) {
            reloaded++;
        }
    }
    return reloaded;
}

static inline int sodium_common_path_stat(const char* path, Sint64* modified, Sint64* size) {
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info)) {
        *modified = -1;
        *size = -1;
        return 0;
    }
    *modified = (Sint64)info.modify_time;
    *size = (Sint64)info.size;
    return 1;
}

static inline int sodium_common_asset_find(const void* entries, int count, size_t stride,
                                           size_t pathOffset, size_t kindOffset,
                                           size_t pixelSizeOffset, const char* path, int kind,
                                           int pixelSize) {
    for (int index = 0; index < count; index++) {
        const unsigned char* entry = (const unsigned char*)entries + (size_t)index * stride;
        const char* entryPath = *(const char* const*)(entry + pathOffset);
        const int entryKind = *(const int*)(entry + kindOffset);
        int entryPixelSize = 0;
        if (pixelSizeOffset != SIZE_MAX) {
            entryPixelSize = *(const int*)(entry + pixelSizeOffset);
        }
        if (entryKind == kind && strcmp(entryPath, path) == 0 &&
            (pixelSizeOffset == SIZE_MAX || entryPixelSize == pixelSize)) {
            return index;
        }
    }
    return -1;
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
