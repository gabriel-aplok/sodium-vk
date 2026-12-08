#ifndef SODIUM_EXAMPLE_COMMON_H
#define SODIUM_EXAMPLE_COMMON_H

#include <stdio.h>

#define SODIUM_EXAMPLE_PATH_CAPACITY 512
#define SODIUM_EXAMPLE_PREFIX_COUNT 4

static inline const char* find_asset(const char* name) {
    static char path[SODIUM_EXAMPLE_PATH_CAPACITY];
    static const char* const prefixes[SODIUM_EXAMPLE_PREFIX_COUNT] = {
        "examples/assets/", "../examples/assets/", "../../../../examples/assets/", "assets/"};
    for (int index = 0; index < SODIUM_EXAMPLE_PREFIX_COUNT; index++) {
        snprintf(path, sizeof path, "%s%s", prefixes[index], name);
        FILE* file = fopen(path, "rb");
        if (file != NULL) {
            fclose(file);
            return path;
        }
    }
    return NULL;
}

#endif
