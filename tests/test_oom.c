#if defined(__APPLE__)
#include <malloc/malloc.h>
#endif

#include "test.h"

#include <sodium.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

static int g_failCountdown = -1;

static int test_should_fail(void) {
    if (g_failCountdown < 0) {
        return 0;
    }
    if (g_failCountdown == 0) {
        g_failCountdown = -1;
        return 1;
    }
    g_failCountdown--;
    return 0;
}

#if defined(__APPLE__)

void* malloc(size_t size) {
    return test_should_fail() ? NULL : malloc_zone_malloc(malloc_default_zone(), size);
}

void* calloc(size_t count, size_t size) {
    return test_should_fail() ? NULL : malloc_zone_calloc(malloc_default_zone(), count, size);
}

void* realloc(void* pointer, size_t size) {
    return test_should_fail() ? NULL : malloc_zone_realloc(malloc_default_zone(), pointer, size);
}

#else


void* __real_malloc(size_t size);
void* __real_calloc(size_t count, size_t size);
void* __real_realloc(void* pointer, size_t size);

void* __wrap_malloc(size_t size) {
    return test_should_fail() ? NULL : __real_malloc(size);
}

void* __wrap_calloc(size_t count, size_t size) {
    return test_should_fail() ? NULL : __real_calloc(count, size);
}

void* __wrap_realloc(void* pointer, size_t size) {
    return test_should_fail() ? NULL : __real_realloc(pointer, size);
}

#endif

static SDL_malloc_func g_sdlMalloc;
static SDL_calloc_func g_sdlCalloc;
static SDL_realloc_func g_sdlRealloc;
static SDL_free_func g_sdlFree;

static void* SDLCALL test_sdl_malloc(size_t size) {
    return test_should_fail() ? NULL : g_sdlMalloc(size);
}

static void* SDLCALL test_sdl_calloc(size_t count, size_t size) {
    return test_should_fail() ? NULL : g_sdlCalloc(count, size);
}

static void* SDLCALL test_sdl_realloc(void* pointer, size_t size) {
    return test_should_fail() ? NULL : g_sdlRealloc(pointer, size);
}

static void install_sdl_allocators(void) {
    SDL_GetOriginalMemoryFunctions(&g_sdlMalloc, &g_sdlCalloc, &g_sdlRealloc, &g_sdlFree);
    CHECK(SDL_SetMemoryFunctions(test_sdl_malloc, test_sdl_calloc, test_sdl_realloc, g_sdlFree));
}

static void test_mesh_oom(void) {
    int failed = 0;
    int succeeded = 0;
    for (int failAt = 0; failAt < 8; failAt++) {
        g_failCountdown = failAt;
        SodiumMesh mesh = SodiumGenMeshSphere(1.0f, 8, 12);
        g_failCountdown = -1;
        if (mesh.vertexCount > 0) {
            succeeded++;
            SodiumUnloadMesh(&mesh);
        } else {
            failed++;
            CHECK(mesh.positions == NULL);
            CHECK(mesh.normals == NULL);
            CHECK(mesh.texcoords == NULL);
            CHECK(mesh.indices == NULL);
        }
    }
    CHECK(failed > 0);
    CHECK(succeeded > 0);
}

static void test_image_oom(void) {
    int failed = 0;
    int succeeded = 0;
    for (int failAt = 0; failAt < 3; failAt++) {
        g_failCountdown = failAt;
        SodiumImage image = SodiumGenImageColor(8, 8, (SodiumColor){1, 2, 3, 255});
        g_failCountdown = -1;
        if (image.pixels != NULL) {
            succeeded++;
            SodiumUnloadImage(&image);
        } else {
            failed++;
            CHECK(image.width == 0);
            CHECK(image.height == 0);
        }
    }
    CHECK(failed > 0);
    CHECK(succeeded > 0);
}

static void test_random_oom(void) {
    for (int failAt = 0; failAt < 3; failAt++) {
        g_failCountdown = failAt;
        int* sequence = SodiumLoadRandomSequence(8, 1, 100);
        g_failCountdown = -1;
        CHECK(sequence == NULL);
    }

    g_failCountdown = 3;
    int* sequence = SodiumLoadRandomSequence(8, 1, 100);
    g_failCountdown = -1;
    CHECK(sequence != NULL);
    SodiumUnloadRandomSequence(sequence);
}

static void test_context_oom(void) {
    g_failCountdown = 0;
    SodiumSettings* settings = SodiumCreateSettings();
    g_failCountdown = -1;
    CHECK(settings == NULL);

    g_failCountdown = 0;
    SodiumInputMap* map = SodiumCreateInputMap(4);
    g_failCountdown = -1;
    CHECK(map == NULL);

    map = SodiumCreateInputMap(4);
    CHECK(map != NULL);
    g_failCountdown = 0;
    CHECK(!SodiumBindActionKey(map, 0, SODIUM_KEY_W));
    g_failCountdown = -1;
    SodiumDestroyInputMap(map);
}

static void test_sdl_path_oom(void) {
    install_sdl_allocators();

    FILE* file = fopen("sodium_oom_probe.txt", "wb");
    if (file == NULL) {
        CHECK(0);
        return;
    }
    fputs("probe", file);
    fclose(file);

    int failed = 0;
    int succeeded = 0;
    for (int failAt = 0; failAt < 6; failAt++) {
        g_failCountdown = failAt;
        char* text = SodiumLoadFileText("sodium_oom_probe.txt");
        g_failCountdown = -1;
        if (text != NULL) {
            succeeded++;
            SodiumFree(text);
        } else {
            failed++;
        }
    }
    CHECK(failed > 0);
    CHECK(succeeded > 0);

    g_failCountdown = 0;
    CHECK(!SodiumSaveFileText("sodium_oom_out.txt", "probe"));
    g_failCountdown = -1;
    remove("sodium_oom_out.txt");
    remove("sodium_oom_probe.txt");
}

int main(void) {
    test_sdl_path_oom();
    test_capture_stderr("sodium_oom_stderr.log");
    test_mesh_oom();
    test_image_oom();
    test_random_oom();
    test_context_oom();
    return test_finish("oom");
}
