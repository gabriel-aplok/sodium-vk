#include <sodium.h>

#include "sodium_text.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SODIUM_ATLAS_LINE 1024

typedef struct SodiumAtlasFrame {
    char* name;
    SodiumRectangle rectangle;
} SodiumAtlasFrame;

struct SodiumAtlas {
    SodiumTexture texture;
    char* imagePath;
    SodiumAtlasFrame* frames;
    int count;
    int capacity;
};

typedef enum SodiumAssetKind {
    SODIUM_ASSET_TEXTURE = 0,
    SODIUM_ASSET_FONT,
    SODIUM_ASSET_ATLAS
} SodiumAssetKind;

typedef struct SodiumAssetEntry {
    char* path;
    SodiumAssetKind kind;
    int pixelSize;
    int references;
    Sint64 modified;
    Sint64 size;
    Sint64 imageModified;
    Sint64 imageSize;
    SodiumTexture texture;
    SodiumFont font;
    SodiumAtlas* atlas;
} SodiumAssetEntry;

struct SodiumAssetManager {
    SodiumAssetEntry* entries;
    int count;
    int capacity;
};

static char* sodium_asset_dup(const char* text) {
    const size_t length = strlen(text);
    char* copy = malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }
    return copy;
}

static int sodium_atlas_read_line(SodiumTextFile* file, char* line, size_t capacity,
                                  int* complete) {
    if (sodium_text_gets(line, (int)capacity, file) == NULL) {
        return 0;
    }
    *complete = 1;
    const size_t length = strlen(line);
    if (length == capacity - 1 && line[length - 1] != '\n') {
        int character;
        while ((character = sodium_text_getc(file)) != EOF && character != '\n') {
        }
        *complete = 0;
    }
    return 1;
}

static void sodium_asset_trim(char* text) {
    char* start = text;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == '\r' || text[length - 1] == '\n' ||
                          text[length - 1] == ' ' || text[length - 1] == '\t')) {
        text[--length] = '\0';
    }
}

static int sodium_atlas_reserve(SodiumAtlas* atlas, int needed) {
    if (needed <= atlas->capacity) {
        return 1;
    }
    int capacity = atlas->capacity > 0 ? atlas->capacity : 8;
    while (capacity < needed) {
        if (capacity > INT_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    if ((size_t)capacity > SIZE_MAX / sizeof(SodiumAtlasFrame)) {
        return 0;
    }
    SodiumAtlasFrame* frames =
        realloc(atlas->frames, (size_t)capacity * sizeof(SodiumAtlasFrame));
    if (frames == NULL) {
        return 0;
    }
    atlas->frames = frames;
    atlas->capacity = capacity;
    return 1;
}

static int sodium_atlas_add_frame(SodiumAtlas* atlas, const char* name,
                                  SodiumRectangle rectangle) {
    if (!sodium_atlas_reserve(atlas, atlas->count + 1)) {
        return 0;
    }
    char* copy = sodium_asset_dup(name);
    if (copy == NULL) {
        return 0;
    }
    atlas->frames[atlas->count].name = copy;
    atlas->frames[atlas->count].rectangle = rectangle;
    atlas->count++;
    return 1;
}

static int sodium_atlas_read_pair(const char* text, int* first, int* second) {
    char* end = NULL;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (end == text || errno != 0 || value < INT_MIN || value > INT_MAX) {
        return 0;
    }
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != ',') {
        return 0;
    }
    const char* cursor = end + 1;
    errno = 0;
    long other = strtol(cursor, &end, 10);
    if (end == cursor || errno != 0 || other < INT_MIN || other > INT_MAX) {
        return 0;
    }
    *first = (int)value;
    *second = (int)other;
    return 1;
}

static int sodium_atlas_page_property(const char* line) {
    static const char* keys[] = {"size:", "format:", "filter:", "repeat:", "pma:", "scale:"};
    for (size_t index = 0; index < sizeof keys / sizeof keys[0]; index++) {
        if (strncmp(line, keys[index], strlen(keys[index])) == 0) {
            return 1;
        }
    }
    return 0;
}

static int sodium_asset_separator(char character) {
    return character == '/' || character == '\\';
}

static int sodium_asset_absolute(const char* path) {
    if (sodium_asset_separator(path[0])) {
        return 1;
    }
    return isalpha((unsigned char)path[0]) && path[1] == ':';
}

static char* sodium_atlas_image_path(const char* fileName, const char* image) {
    if (sodium_asset_absolute(image)) {
        return sodium_asset_dup(image);
    }
    const char* separator = NULL;
    for (const char* cursor = fileName; *cursor != '\0'; cursor++) {
        if (sodium_asset_separator(*cursor)) {
            separator = cursor;
        }
    }
    if (separator == NULL) {
        return sodium_asset_dup(image);
    }
    const size_t directory = (size_t)(separator - fileName) + 1;
    const size_t length = directory + strlen(image);
    char* path = malloc(length + 1);
    if (path != NULL) {
        memcpy(path, fileName, directory);
        memcpy(path + directory, image, strlen(image) + 1);
    }
    return path;
}

SodiumAtlas* SodiumLoadAtlas(const char* fileName) {
    if (fileName == NULL) {
        return NULL;
    }
    SodiumTextFile* file = sodium_text_open(fileName);
    if (file == NULL) {
        return NULL;
    }
    char line[SODIUM_ATLAS_LINE];
    int haveImage = 0;
    char image[SODIUM_ATLAS_LINE];
    int complete = 1;
    while (sodium_atlas_read_line(file, line, sizeof line, &complete)) {
        if (!complete) {
            continue;
        }
        sodium_asset_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        snprintf(image, sizeof image, "%s", line);
        haveImage = 1;
        break;
    }
    if (!haveImage) {
        sodium_text_close(file);
        return NULL;
    }
    char* imagePath = sodium_atlas_image_path(fileName, image);
    if (imagePath == NULL) {
        sodium_text_close(file);
        return NULL;
    }
    const SodiumTexture texture = SodiumLoadTexture(imagePath);
    if (texture.id == 0) {
        free(imagePath);
        sodium_text_close(file);
        return NULL;
    }

    SodiumAtlas* atlas = calloc(1, sizeof *atlas);
    if (atlas == NULL) {
        free(imagePath);
        SodiumUnloadTexture(texture);
        sodium_text_close(file);
        return NULL;
    }
    atlas->texture = texture;
    atlas->imagePath = imagePath;

    char name[SODIUM_ATLAS_LINE] = "";
    SodiumRectangle rectangle;
    memset(&rectangle, 0, sizeof rectangle);
    int haveName = 0;
    int haveXY = 0;
    int haveSize = 0;
    int rotate = 0;
    while (sodium_atlas_read_line(file, line, sizeof line, &complete)) {
        if (!complete) {
            continue;
        }
        const int indented = line[0] == ' ' || line[0] == '\t';
        sodium_asset_trim(line);
        if (line[0] == '\0') {
            continue;
        }
        if (!indented && !sodium_atlas_page_property(line)) {
            if (haveName && haveXY && haveSize && !rotate) {
                sodium_atlas_add_frame(atlas, name, rectangle);
            }
            snprintf(name, sizeof name, "%s", line);
            haveName = 1;
            haveXY = 0;
            haveSize = 0;
            rotate = 0;
            continue;
        }
        int x = 0;
        int y = 0;
        if (strncmp(line, "xy:", 3) == 0) {
            if (sodium_atlas_read_pair(line + 3, &x, &y)) {
                rectangle.x = (float)x;
                rectangle.y = (float)y;
                haveXY = 1;
            }
        } else if (strncmp(line, "size:", 5) == 0) {
            int width = 0;
            int height = 0;
            if (sodium_atlas_read_pair(line + 5, &width, &height) && width > 0 && height > 0) {
                rectangle.width = (float)width;
                rectangle.height = (float)height;
                haveSize = 1;
            }
        } else if (strncmp(line, "rotate:", 7) == 0) {
            rotate = strstr(line + 7, "true") != NULL;
        }
    }
    if (haveName && haveXY && haveSize && !rotate) {
        sodium_atlas_add_frame(atlas, name, rectangle);
    }
    sodium_text_close(file);
    if (atlas->count == 0) {
        SodiumUnloadAtlas(atlas);
        return NULL;
    }
    return atlas;
}

static void sodium_atlas_dispose(SodiumAtlas* atlas) {
    for (int index = 0; index < atlas->count; index++) {
        free(atlas->frames[index].name);
    }
    free(atlas->frames);
    free(atlas->imagePath);
    if (atlas->texture.id != 0) {
        SodiumUnloadTexture(atlas->texture);
    }
    memset(atlas, 0, sizeof *atlas);
}

void SodiumUnloadAtlas(SodiumAtlas* atlas) {
    if (atlas == NULL) {
        return;
    }
    sodium_atlas_dispose(atlas);
    free(atlas);
}

SodiumTexture SodiumAtlasTexture(const SodiumAtlas* atlas) {
    if (atlas == NULL) {
        SodiumTexture empty;
        empty.id = 0;
        return empty;
    }
    return atlas->texture;
}

int SodiumGetAtlasFrame(const SodiumAtlas* atlas, const char* name, SodiumRectangle* rectangle) {
    if (atlas == NULL || name == NULL) {
        return 0;
    }
    for (int index = 0; index < atlas->count; index++) {
        if (strcmp(atlas->frames[index].name, name) == 0) {
            if (rectangle != NULL) {
                *rectangle = atlas->frames[index].rectangle;
            }
            return 1;
        }
    }
    return 0;
}

int SodiumGetAtlasFrameCount(const SodiumAtlas* atlas) {
    return atlas != NULL ? atlas->count : 0;
}

const char* SodiumGetAtlasFrameName(const SodiumAtlas* atlas, int index) {
    if (atlas == NULL || index < 0 || index >= atlas->count) {
        return NULL;
    }
    return atlas->frames[index].name;
}

void SodiumDrawAtlasFrame(const SodiumAtlas* atlas, const char* name, SodiumRectangle dest,
                          SodiumVec2 origin, float rotation, int flipX, int flipY,
                          SodiumColor tint) {
    SodiumRectangle source;
    if (!SodiumGetAtlasFrame(atlas, name, &source)) {
        return;
    }
    SodiumDrawTextureEx(atlas->texture, source, dest, origin, rotation, flipX, flipY, tint);
}

static int sodium_asset_stat(const char* path, Sint64* modified, Sint64* size) {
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

static int sodium_assets_find(const SodiumAssetManager* manager, const char* path,
                              SodiumAssetKind kind, int pixelSize) {
    for (int index = 0; index < manager->count; index++) {
        const SodiumAssetEntry* entry = &manager->entries[index];
        if (entry->kind == kind && entry->pixelSize == pixelSize &&
            strcmp(entry->path, path) == 0) {
            return index;
        }
    }
    return -1;
}

static int sodium_assets_reserve(SodiumAssetManager* manager, int needed) {
    if (needed <= manager->capacity) {
        return 1;
    }
    int capacity = manager->capacity > 0 ? manager->capacity : 8;
    while (capacity < needed) {
        if (capacity > INT_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    if ((size_t)capacity > SIZE_MAX / sizeof(SodiumAssetEntry)) {
        return 0;
    }
    SodiumAssetEntry* entries =
        realloc(manager->entries, (size_t)capacity * sizeof(SodiumAssetEntry));
    if (entries == NULL) {
        return 0;
    }
    manager->entries = entries;
    manager->capacity = capacity;
    return 1;
}

static int sodium_asset_load(SodiumAssetEntry* entry) {
    switch (entry->kind) {
        case SODIUM_ASSET_TEXTURE:
            entry->texture = SodiumLoadTexture(entry->path);
            return entry->texture.id != 0;
        case SODIUM_ASSET_FONT:
            entry->font = SodiumLoadFont(entry->path, entry->pixelSize);
            return entry->font.id != 0;
        case SODIUM_ASSET_ATLAS:
            entry->atlas = SodiumLoadAtlas(entry->path);
            return entry->atlas != NULL;
    }
    return 0;
}

static void sodium_asset_unload(SodiumAssetEntry* entry) {
    switch (entry->kind) {
        case SODIUM_ASSET_TEXTURE:
            if (entry->texture.id != 0) {
                SodiumUnloadTexture(entry->texture);
            }
            entry->texture.id = 0;
            break;
        case SODIUM_ASSET_FONT:
            if (entry->font.id != 0) {
                SodiumUnloadFont(entry->font);
            }
            entry->font.id = 0;
            break;
        case SODIUM_ASSET_ATLAS:
            SodiumUnloadAtlas(entry->atlas);
            entry->atlas = NULL;
            break;
    }
}

static int sodium_asset_acquire(SodiumAssetManager* manager, const char* path,
                                SodiumAssetKind kind, int pixelSize) {
    const int existing = sodium_assets_find(manager, path, kind, pixelSize);
    if (existing >= 0) {
        manager->entries[existing].references++;
        return existing;
    }
    if (!sodium_assets_reserve(manager, manager->count + 1)) {
        return -1;
    }
    char* copy = sodium_asset_dup(path);
    if (copy == NULL) {
        return -1;
    }
    SodiumAssetEntry* entry = &manager->entries[manager->count];
    memset(entry, 0, sizeof *entry);
    entry->path = copy;
    entry->kind = kind;
    entry->pixelSize = pixelSize;
    if (!sodium_asset_load(entry)) {
        free(copy);
        memset(entry, 0, sizeof *entry);
        return -1;
    }
    entry->references = 1;
    sodium_asset_stat(path, &entry->modified, &entry->size);
    if (entry->kind == SODIUM_ASSET_ATLAS && entry->atlas != NULL) {
        sodium_asset_stat(entry->atlas->imagePath, &entry->imageModified, &entry->imageSize);
    } else {
        entry->imageModified = -1;
        entry->imageSize = -1;
    }
    manager->count++;
    return manager->count - 1;
}

static int sodium_asset_release(SodiumAssetManager* manager, const char* path,
                                SodiumAssetKind kind, int pixelSize) {
    const int index = sodium_assets_find(manager, path, kind, pixelSize);
    if (index < 0) {
        return 0;
    }
    SodiumAssetEntry* entry = &manager->entries[index];
    entry->references--;
    if (entry->references > 0) {
        return 1;
    }
    sodium_asset_unload(entry);
    free(entry->path);
    manager->entries[index] = manager->entries[manager->count - 1];
    manager->count--;
    return 1;
}

SodiumAssetManager* SodiumCreateAssetManager(void) {
    return calloc(1, sizeof(SodiumAssetManager));
}

void SodiumDestroyAssetManager(SodiumAssetManager* manager) {
    if (manager == NULL) {
        return;
    }
    for (int index = 0; index < manager->count; index++) {
        sodium_asset_unload(&manager->entries[index]);
        free(manager->entries[index].path);
    }
    free(manager->entries);
    free(manager);
}

static int sodium_atlas_reload_contents(SodiumAtlas* target, SodiumAtlas* source) {
    if (target->texture.id != 0) {
        if (!SodiumReloadTexture(target->texture, source->imagePath)) {
            return 0;
        }
        SodiumUnloadTexture(source->texture);
        source->texture.id = 0;
    } else {
        target->texture = source->texture;
        source->texture.id = 0;
    }
    for (int index = 0; index < target->count; index++) {
        free(target->frames[index].name);
    }
    free(target->frames);
    free(target->imagePath);
    target->frames = source->frames;
    target->count = source->count;
    target->capacity = source->capacity;
    target->imagePath = source->imagePath;
    source->frames = NULL;
    source->count = 0;
    source->capacity = 0;
    source->imagePath = NULL;
    return 1;
}

static int sodium_asset_reload(SodiumAssetEntry* entry) {
    switch (entry->kind) {
        case SODIUM_ASSET_TEXTURE:
            if (!SodiumReloadTexture(entry->texture, entry->path)) {
                return 0;
            }
            break;
        case SODIUM_ASSET_FONT:
            if (!SodiumReloadFont(entry->font, entry->path, entry->pixelSize)) {
                return 0;
            }
            break;
        case SODIUM_ASSET_ATLAS: {
            SodiumAtlas* atlas = SodiumLoadAtlas(entry->path);
            if (atlas == NULL) {
                return 0;
            }
            if (entry->atlas == NULL) {
                entry->atlas = atlas;
            } else if (!sodium_atlas_reload_contents(entry->atlas, atlas)) {
                SodiumUnloadAtlas(atlas);
                return 0;
            } else {
                SodiumUnloadAtlas(atlas);
            }
            break;
        }
    }
    sodium_asset_stat(entry->path, &entry->modified, &entry->size);
    if (entry->kind == SODIUM_ASSET_ATLAS && entry->atlas != NULL) {
        sodium_asset_stat(entry->atlas->imagePath, &entry->imageModified, &entry->imageSize);
    } else {
        entry->imageModified = -1;
        entry->imageSize = -1;
    }
    return 1;
}

int SodiumReloadAssets(SodiumAssetManager* manager) {
    if (manager == NULL) {
        return 0;
    }
    int reloaded = 0;
    for (int index = 0; index < manager->count; index++) {
        if (sodium_asset_reload(&manager->entries[index])) {
            reloaded++;
        }
    }
    return reloaded;
}

int SodiumUpdateAssets(SodiumAssetManager* manager) {
    if (manager == NULL) {
        return 0;
    }
    int reloaded = 0;
    for (int index = 0; index < manager->count; index++) {
        SodiumAssetEntry* entry = &manager->entries[index];
        Sint64 modified = -1;
        Sint64 size = -1;
        sodium_asset_stat(entry->path, &modified, &size);
        Sint64 imageModified = -1;
        Sint64 imageSize = -1;
        if (entry->kind == SODIUM_ASSET_ATLAS && entry->atlas != NULL) {
            sodium_asset_stat(entry->atlas->imagePath, &imageModified, &imageSize);
        }
        const int changed =
            (modified >= 0 && (modified != entry->modified || size != entry->size)) ||
            (imageModified >= 0 &&
             (imageModified != entry->imageModified || imageSize != entry->imageSize));
        if (!changed) {
            continue;
        }
        if (sodium_asset_reload(entry)) {
            reloaded++;
            continue;
        }
        /* keep the failed stat so a broken file is not reloaded every frame */
        entry->modified = modified;
        entry->size = size;
        entry->imageModified = imageModified;
        entry->imageSize = imageSize;
    }
    return reloaded;
}

SodiumTexture SodiumGetTextureAsset(SodiumAssetManager* manager, const char* fileName) {
    SodiumTexture empty;
    empty.id = 0;
    if (manager == NULL || fileName == NULL) {
        return empty;
    }
    const int index = sodium_asset_acquire(manager, fileName, SODIUM_ASSET_TEXTURE, 0);
    return index >= 0 ? manager->entries[index].texture : empty;
}

SodiumFont SodiumGetFontAsset(SodiumAssetManager* manager, const char* fileName,
                              int pixelSize) {
    SodiumFont empty;
    empty.id = 0;
    if (manager == NULL || fileName == NULL || pixelSize <= 0) {
        return empty;
    }
    const int index = sodium_asset_acquire(manager, fileName, SODIUM_ASSET_FONT, pixelSize);
    return index >= 0 ? manager->entries[index].font : empty;
}

SodiumAtlas* SodiumGetAtlasAsset(SodiumAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return NULL;
    }
    const int index = sodium_asset_acquire(manager, fileName, SODIUM_ASSET_ATLAS, 0);
    return index >= 0 ? manager->entries[index].atlas : NULL;
}

int SodiumReleaseTextureAsset(SodiumAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return 0;
    }
    return sodium_asset_release(manager, fileName, SODIUM_ASSET_TEXTURE, 0);
}

int SodiumReleaseFontAsset(SodiumAssetManager* manager, const char* fileName, int pixelSize) {
    if (manager == NULL || fileName == NULL || pixelSize <= 0) {
        return 0;
    }
    return sodium_asset_release(manager, fileName, SODIUM_ASSET_FONT, pixelSize);
}

int SodiumReleaseAtlasAsset(SodiumAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return 0;
    }
    return sodium_asset_release(manager, fileName, SODIUM_ASSET_ATLAS, 0);
}
