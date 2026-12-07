#include <sodium.h>

#include "sodium_text.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct SodiumSettingEntry {
    char* key;
    char* value;
} SodiumSettingEntry;

struct SodiumSettings {
    SodiumSettingEntry* entries;
    int count;
    int capacity;
};

static char* sodium_setting_dup(const char* text) {
    const size_t length = strlen(text);
    char* copy = malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }
    return copy;
}

static int sodium_setting_reserve(SodiumSettings* settings, int needed) {
    if (needed <= settings->capacity) {
        return 1;
    }
    int newCapacity = settings->capacity > 0 ? settings->capacity : 8;
    while (newCapacity < needed) {
        if (newCapacity > INT_MAX / 2) {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2;
    }
    if ((size_t)newCapacity > SIZE_MAX / sizeof(SodiumSettingEntry)) {
        return 0;
    }
    SodiumSettingEntry* resized =
        realloc(settings->entries, (size_t)newCapacity * sizeof(SodiumSettingEntry));
    if (resized == NULL) {
        return 0;
    }
    settings->entries = resized;
    settings->capacity = newCapacity;
    return 1;
}

static int sodium_setting_find(const SodiumSettings* settings, const char* key) {
    for (int index = 0; index < settings->count; index++) {
        if (strcmp(settings->entries[index].key, key) == 0) {
            return index;
        }
    }
    return -1;
}

SodiumSettings* SodiumCreateSettings(void) {
    return calloc(1, sizeof(SodiumSettings));
}

void SodiumDestroySettings(SodiumSettings* settings) {
    if (settings == NULL) {
        return;
    }
    for (int index = 0; index < settings->count; index++) {
        free(settings->entries[index].key);
        free(settings->entries[index].value);
    }
    free(settings->entries);
    free(settings);
}

static void sodium_settings_clear(SodiumSettings* settings) {
    for (int index = 0; index < settings->count; index++) {
        free(settings->entries[index].key);
        free(settings->entries[index].value);
    }
    settings->count = 0;
}

void SodiumSetSettingString(SodiumSettings* settings, const char* key, const char* value) {
    if (settings == NULL || key == NULL || key[0] == '\0' || value == NULL) {
        return;
    }
    char* copy = sodium_setting_dup(value);
    if (copy == NULL) {
        return;
    }
    const int index = sodium_setting_find(settings, key);
    if (index >= 0) {
        free(settings->entries[index].value);
        settings->entries[index].value = copy;
        return;
    }
    if (!sodium_setting_reserve(settings, settings->count + 1)) {
        free(copy);
        return;
    }
    char* keyCopy = sodium_setting_dup(key);
    if (keyCopy == NULL) {
        free(copy);
        return;
    }
    settings->entries[settings->count].key = keyCopy;
    settings->entries[settings->count].value = copy;
    settings->count++;
}

void SodiumSetSettingInt(SodiumSettings* settings, const char* key, int value) {
    char text[32];
    snprintf(text, sizeof text, "%d", value);
    SodiumSetSettingString(settings, key, text);
}

void SodiumSetSettingFloat(SodiumSettings* settings, const char* key, float value) {
    char text[64];
    snprintf(text, sizeof text, "%.9g", (double)value);
    SodiumSetSettingString(settings, key, text);
}

const char* SodiumGetSettingString(const SodiumSettings* settings, const char* key,
                                   const char* fallback) {
    if (settings == NULL || key == NULL) {
        return fallback;
    }
    const int index = sodium_setting_find(settings, key);
    return index >= 0 ? settings->entries[index].value : fallback;
}

int SodiumGetSettingInt(const SodiumSettings* settings, const char* key, int fallback) {
    const char* text = SodiumGetSettingString(settings, key, NULL);
    if (text == NULL) {
        return fallback;
    }
    errno = 0;
    char* end = NULL;
    const long value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value < INT_MIN || value > INT_MAX) {
        return fallback;
    }
    return (int)value;
}

float SodiumGetSettingFloat(const SodiumSettings* settings, const char* key, float fallback) {
    const char* text = SodiumGetSettingString(settings, key, NULL);
    if (text == NULL) {
        return fallback;
    }
    errno = 0;
    char* end = NULL;
    const float value = strtof(text, &end);
    if (errno != 0 || end == text || *end != '\0' || !isfinite(value)) {
        return fallback;
    }
    return value;
}

static void sodium_settings_unescape(const char* text, char* output, size_t capacity) {
    size_t written = 0;
    for (size_t index = 0; text[index] != '\0' && written + 1 < capacity; index++) {
        char value = text[index];
        if (value == '\\' && text[index + 1] != '\0') {
            index++;
            switch (text[index]) {
                case 'n':
                    value = '\n';
                    break;
                case 'r':
                    value = '\r';
                    break;
                default:
                    value = text[index];
                    break;
            }
        }
        output[written++] = value;
    }
    output[written] = '\0';
}

static int sodium_settings_putc(SDL_IOStream* file, char character) {
    return SDL_WriteIO(file, &character, 1) == 1;
}

static int sodium_settings_puts(SDL_IOStream* file, const char* text) {
    const size_t length = strlen(text);
    return length == 0 || SDL_WriteIO(file, text, length) == length;
}

static int sodium_settings_write_escaped(SDL_IOStream* file, const char* text, int escapeKey) {
    for (size_t index = 0; text[index] != '\0'; index++) {
        const char character = text[index];
        if (character == '\\') {
            if (!sodium_settings_puts(file, "\\\\")) {
                return 0;
            }
        } else if (character == '\n') {
            if (!sodium_settings_puts(file, "\\n")) {
                return 0;
            }
        } else if (character == '\r') {
            if (!sodium_settings_puts(file, "\\r")) {
                return 0;
            }
        } else if (escapeKey && (character == '=' || character == '#')) {
            if (!sodium_settings_putc(file, '\\') || !sodium_settings_putc(file, character)) {
                return 0;
            }
        } else if (!sodium_settings_putc(file, character)) {
            return 0;
        }
    }
    return 1;
}

static const char* sodium_settings_separator(const char* line) {
    for (const char* cursor = line; *cursor != '\0'; cursor++) {
        if (*cursor == '\\' && cursor[1] != '\0') {
            cursor++;
            continue;
        }
        if (*cursor == '=') {
            return cursor;
        }
    }
    return NULL;
}

int SodiumLoadSettings(SodiumSettings* settings, const char* fileName) {
    if (settings == NULL || fileName == NULL) {
        return 0;
    }
    sodium_settings_clear(settings);
    SodiumTextFile* file = sodium_text_open(fileName);
    if (file == NULL) {
        return 0;
    }
    char line[1024] = {0};
    while (sodium_text_gets(line, sizeof line, file) != NULL) {
        size_t length = strlen(line);
        if (length == sizeof line - 1 && line[length - 1] != '\n') {
            while (sodium_text_gets(line, sizeof line, file) != NULL) {
                const size_t tail = strlen(line);
                if (tail > 0 && line[tail - 1] == '\n') {
                    break;
                }
            }
            if (sodium_text_eof(file)) {
                break;
            }
            continue;
        }
        while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        const char* separator = sodium_settings_separator(line);
        if (separator == NULL || separator == line) {
            continue;
        }
        const size_t keyLength = (size_t)(separator - line);
        char rawKey[1024];
        memcpy(rawKey, line, keyLength);
        rawKey[keyLength] = '\0';
        char key[1024];
        char value[1024];
        sodium_settings_unescape(rawKey, key, sizeof key);
        sodium_settings_unescape(separator + 1, value, sizeof value);
        if (key[0] != '\0') {
            SodiumSetSettingString(settings, key, value);
        }
    }
    sodium_text_close(file);
    return 1;
}

int SodiumSaveSettings(const SodiumSettings* settings, const char* fileName) {
    if (settings == NULL || fileName == NULL) {
        return 0;
    }
    const size_t length = strlen(fileName);
    if (length > SIZE_MAX - 5) {
        return 0;
    }
    char* temporary = malloc(length + 5);
    if (temporary == NULL) {
        return 0;
    }
    memcpy(temporary, fileName, length);
    memcpy(temporary + length, ".tmp", 5);
    SDL_IOStream* file = SDL_IOFromFile(temporary, "wb");
    if (file == NULL) {
        free(temporary);
        return 0;
    }
    int ok = 1;
    for (int index = 0; index < settings->count && ok; index++) {
        if (!sodium_settings_write_escaped(file, settings->entries[index].key, 1) ||
            !sodium_settings_putc(file, '=') ||
            !sodium_settings_write_escaped(file, settings->entries[index].value, 0) ||
            !sodium_settings_putc(file, '\n')) {
            ok = 0;
        }
    }
    if (!SDL_CloseIO(file)) {
        ok = 0;
    }
    if (ok && !SDL_RenamePath(temporary, fileName)) {
        ok = 0;
    }
    if (!ok) {
        SDL_RemovePath(temporary);
    }
    free(temporary);
    return ok;
}
