#include "test.h"

#include "../examples/particles.h"

#include <sodium.h>

static unsigned int seed = 123456789u;
static float rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return (float)(seed >> 8) / 16777216.0f;
}
static float range(float lo, float hi) { return lo + rnd() * (hi - lo); }
static float weird(void) {
    switch ((int)(rnd() * 12.0f)) {
        case 0: return NAN;
        case 1: return INFINITY;
        case 2: return -INFINITY;
        case 3: return 1.0e30f;
        case 4: return -1.0e30f;
        default: return range(-50.0f, 400.0f);
    }
}

static void fuzz_model_text(const char* text) {
    FILE* file = fopen("sodium_fuzz_model.gltf", "wb");
    if (file == NULL) {
        return;
    }
    fputs(text, file);
    fclose(file);
    const SodiumModel model = SodiumLoadModel("sodium_fuzz_model.gltf");
    if (model.id != 0) {
        SodiumUnloadModel(model);
    }
    remove("sodium_fuzz_model.gltf");
}

static void fuzz_model_files(void) {
    static const char* cases[] = {
        "",
        "{",
        "{\"asset\":",
        "{\"asset\":{\"version\":\"2.0\"}}",
        "null",
        "[]",
        "{\"buffers\":[{}],\"accessors\":[{}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"scenes\":[{\"nodes\":[0]}],\"nodes\":["
        "{\"children\":[1]},{\"children\":[0]}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"samplers\":[{\"wrapS\":1}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"samplers\":[{\"magFilter\":1234}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"textures\":[{\"sampler\":3,\"source\":0}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"nodes\":[{\"matrix\":[1,0,0,0]}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"nodes\":[{\"translation\":[1e999,0,0]}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"meshes\":[{\"primitives\":[{\"attributes\":"
        "{\"POSITION\":0}}]}],\"accessors\":[{\"bufferView\":0,\"componentType\":5126,"
        "\"count\":3,\"type\":\"VEC3\"}],\"bufferViews\":[{\"buffer\":0,\"byteOffset\":"
        "0,\"byteLength\":36}],\"buffers\":[{\"uri\":\"data:application/octet-stream;"
        "base64,AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\",\"byteLength\":36}],\"scenes\":["
        "{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"scenes\":[{\"nodes\":[0]}],"
        "\"nodes\":[{\"mesh\":0}],\"meshes\":[{\"primitives\":[{\"attributes\":"
        "{\"POSITION\":0,\"TANGENT\":9}}]}],\"accessors\":[{\"bufferView\":0,"
        "\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"}],\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36}],\"buffers\":["
        "{\"uri\":\"data:application/octet-stream;base64,"
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\",\"byteLength\":36}]}",
        "{\"asset\":{\"version\":\"2.0\"},\"materials\":[{\"normalTexture\":"
        "{\"index\":5}}]}",
    };
    for (int index = 0; index < (int)(sizeof cases / sizeof cases[0]); index++) {
        fuzz_model_text(cases[index]);
    }
}

static void fuzz_animation_files(void) {
    static const char* document =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"SCALAR\","
        "\"min\":[0],\"max\":[1]},"
        "{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":12},"
        "{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48}],"
        "\"buffers\":[{\"uri\":\"%s\",\"byteLength\":96}],"
        "\"animations\":[%s]}";
    static const char* animations[] = {
        "{\"samplers\":[{\"input\":1,\"output\":2}],\"channels\":[]}",
        "{\"samplers\":[{\"input\":0,\"output\":2}],\"channels\":[]}",
        "{\"samplers\":[{\"input\":1,\"output\":2,\"interpolation\":\"CUBICSPLINE\"}],"
        "\"channels\":[]}",
        "{\"samplers\":[{\"input\":1,\"output\":2}],\"channels\":[{\"sampler\":0,"
        "\"target\":{\"node\":0,\"path\":\"weights\"}}]}",
        "{\"samplers\":[{\"input\":1,\"output\":2}],\"channels\":[{\"sampler\":0,"
        "\"target\":{\"node\":7,\"path\":\"rotation\"}}]}",
        "{\"samplers\":[{\"input\":1,\"output\":2}],\"channels\":[{\"sampler\":0,"
        "\"target\":{\"node\":0,\"path\":\"rotation\"}}]}",
    };
    enum { FUZZ_BUFFER_BYTES = 96, FUZZ_BASE64_CHARS = FUZZ_BUFFER_BYTES / 3 * 4 };
    static const char fuzzUriPrefix[] = "data:application/octet-stream;base64,";
    char uri[sizeof fuzzUriPrefix + FUZZ_BASE64_CHARS];
    char text[1200];
    const size_t prefixLength = sizeof fuzzUriPrefix - 1;
    memcpy(uri, fuzzUriPrefix, prefixLength);
    memset(uri + prefixLength, 'A', FUZZ_BASE64_CHARS);
    uri[prefixLength + FUZZ_BASE64_CHARS] = '\0';
    for (int index = 0; index < (int)(sizeof animations / sizeof animations[0]); index++) {
        snprintf(text, sizeof text, document, uri, animations[index]);
        fuzz_model_text(text);
    }
}

static void fuzz_sparse_files(void) {
    static const char* document =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"accessors\":[{\"componentType\":5126,\"count\":3,\"type\":\"VEC3\","
        "\"sparse\":%s}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":6},"
        "{\"buffer\":0,\"byteOffset\":8,\"byteLength\":36}],"
        "\"buffers\":[{\"uri\":\"%s\",\"byteLength\":44}]}";
    static const char* sparses[] = {
        "{\"count\":3,\"indices\":{\"bufferView\":0,\"componentType\":5123},"
        "\"values\":{\"bufferView\":1}}",
        "{\"count\":4,\"indices\":{\"bufferView\":0,\"componentType\":5123},"
        "\"values\":{\"bufferView\":1}}",
        "{\"count\":3,\"indices\":{\"bufferView\":0,\"componentType\":5126},"
        "\"values\":{\"bufferView\":1}}",
        "{\"count\":3,\"indices\":{\"bufferView\":9,\"componentType\":5123},"
        "\"values\":{\"bufferView\":1}}",
        "{\"count\":3,\"indices\":{\"bufferView\":0,\"componentType\":5123}}",
        "{\"count\":3,\"indices\":{\"bufferView\":0,\"componentType\":5123},"
        "\"values\":{}}",
    };
    enum {
        FUZZ_SPARSE_BYTES = 44,
        FUZZ_SPARSE_CHARS = (FUZZ_SPARSE_BYTES + 2) / 3 * 4
    };
    static const char fuzzUriPrefix[] = "data:application/octet-stream;base64,";
    char uri[sizeof fuzzUriPrefix + FUZZ_SPARSE_CHARS];
    char text[900];
    const size_t prefixLength = sizeof fuzzUriPrefix - 1;
    memcpy(uri, fuzzUriPrefix, prefixLength);
    memset(uri + prefixLength, 'A', FUZZ_SPARSE_CHARS);
    uri[prefixLength + FUZZ_SPARSE_CHARS] = '\0';
    for (int index = 0; index < (int)(sizeof sparses / sizeof sparses[0]); index++) {
        snprintf(text, sizeof text, document, sparses[index], uri);
        fuzz_model_text(text);
    }
}

int main(void) {
    test_capture_stderr("sodium_fuzz_stderr.log");
    if (!SodiumInitWindow(320, 240, "sodium fuzz")) {
        return test_finish("fuzz");
    }
    fuzz_model_files();
    fuzz_animation_files();
    fuzz_sparse_files();
    unsigned char pixels[8 * 8 * 4];
    for (int i = 0; i < 8 * 8; i++) {
        pixels[i * 4 + 0] = (unsigned char)(i * 3);
        pixels[i * 4 + 1] = (unsigned char)(i * 5);
        pixels[i * 4 + 2] = (unsigned char)(i * 7);
        pixels[i * 4 + 3] = 255;
    }
    SodiumTexture texture = SodiumLoadTextureFromMemory(pixels, 8, 8);
    ExampleParticleSystem* system = example_create_particles(16);
    char fuzzText[64];
    SodiumTextInput fuzzInput;
    SodiumInitTextInput(&fuzzInput, fuzzText, (int)sizeof fuzzText, 1);
    SodiumSpatialGrid* grid =
        SodiumCreateSpatialGrid((SodiumRectangle){0.0f, 0.0f, 100.0f, 100.0f}, 4, 4);
    for (int index = 0; index < 200; index++) {
        SodiumSetTextInputText(&fuzzInput, "hello\nworld");
        SodiumMoveTextInputCaret(&fuzzInput, (int)range(-80.0f, 80.0f),
                                 (int)range(0.0f, 2.0f));
        (void)SodiumMoveTextInputCaretLine(&fuzzInput, (int)range(-2.0f, 3.0f),
                                           (int)range(0.0f, 2.0f));
        SodiumInsertTextInput(&fuzzInput, weird() > 0.0f ? "x" : "");
        if (grid != NULL) {
            (void)SodiumInsertSpatialItem(
                grid, (SodiumRectangle){weird(), weird(), weird(), weird()}, index);
            int items[8];
            (void)SodiumQuerySpatialGrid(grid, (SodiumRectangle){weird(), weird(), weird(), weird()},
                                         items, 8);
            (void)SodiumQuerySpatialCircle(grid, (SodiumVec2){weird(), weird()}, weird(), items,
                                           8);
        }
    }
    SodiumDestroySpatialGrid(grid);
    SodiumSpritePlayer player = {0, 0, 0};
    SodiumRectangle frames[4] = {{0, 0, 4, 4}, {4, 0, 4, 4}, {0, 4, 4, 4}, {4, 4, 4, 4}};
    SodiumSpriteClip clip = {frames, 4, 0.1f, 1};

    for (int frame = 0; frame < 60; frame++) {
        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){(unsigned char)rnd(), (unsigned char)rnd(),
                                            (unsigned char)rnd(), 255});

        SodiumBeginScissor(weird(), weird(), weird(), weird());
        SodiumDrawRectangle(weird(), weird(), weird(), weird(),
                            (SodiumColor){200, 50, 50, 200});
        SodiumEndScissor();

        SodiumCamera camera = {{range(-100, 400), range(-100, 300)},
                               {range(-100, 100), range(-100, 100)},
                               range(-720, 720), range(0.1f, 4.0f)};
        SodiumBeginCamera(camera);
        SodiumDrawCircle(weird(), weird(), weird(), (SodiumColor){50, 200, 50, 200});
        SodiumDrawPolygon((SodiumVec2){weird(), weird()}, (int)range(-5, 5000), weird(),
                          weird(), (SodiumColor){50, 50, 200, 200});
        SodiumDrawArc(weird(), weird(), weird(), weird(), weird(), weird(),
                      (SodiumColor){200, 200, 50, 200});
        SodiumDrawEllipse(weird(), weird(), weird(), weird(), (SodiumColor){200, 50, 200, 200});
        SodiumDrawRectangleRounded(weird(), weird(), weird(), weird(), weird(),
                                   (SodiumColor){50, 200, 200, 200});
        SodiumDrawRectangleLines(weird(), weird(), weird(), weird(), weird(),
                                 (SodiumColor){200, 200, 200, 200});
        SodiumDrawCircleLines(weird(), weird(), weird(), weird(),
                              (SodiumColor){200, 200, 200, 200});
        SodiumDrawTriangleLines((SodiumVec2){weird(), weird()}, (SodiumVec2){weird(), weird()},
                                (SodiumVec2){weird(), weird()}, weird(),
                                (SodiumColor){200, 200, 200, 200});
        SodiumEndCamera();

        SodiumSetBlendMode((SodiumBlendMode)(int)range(-1, 6));
        SodiumDrawTexture(texture, weird(), weird(), (SodiumColor){255, 255, 255, 255});
        SodiumDrawTextureEx(texture, (SodiumRectangle){0, 0, 8, 8},
                            (SodiumRectangle){weird(), weird(), weird(), weird()},
                            (SodiumVec2){weird(), weird()}, weird(), (int)range(-1, 2),
                            (int)range(-1, 2), (SodiumColor){255, 255, 255, 255});
        SodiumDrawSprite(texture, (SodiumSpriteSheet){(int)range(-2, 8), (int)range(-2, 8)},
                         (int)range(-3, 70), (SodiumRectangle){weird(), weird(), weird(), weird()},
                         (SodiumVec2){weird(), weird()}, weird(), 0, 0,
                         (SodiumColor){255, 255, 255, 255});
        SodiumUpdateSpriteClip(&player, &clip, weird());
        SodiumDrawSpriteClip(texture, &clip, &player,
                             (SodiumRectangle){weird(), weird(), weird(), weird()},
                             (SodiumVec2){weird(), weird()}, weird(), 0, 0,
                             (SodiumColor){255, 255, 255, 255});
        SodiumDrawNineSlice(texture, (SodiumRectangle){weird(), weird(), weird(), weird()},
                            weird(), (SodiumColor){255, 255, 255, 255});
        SodiumDrawNineSliceEx(texture, (SodiumRectangle){0, 0, 8, 8},
                              (SodiumRectangle){weird(), weird(), weird(), weird()},
                              weird(), weird(), weird(), weird(),
                              (SodiumVec2){weird(), weird()}, weird(),
                              (SodiumColor){255, 255, 255, 255});

        SodiumMeshVertex mesh[6];
        for (int i = 0; i < 6; i++) {
            mesh[i].x = weird();
            mesh[i].y = weird();
            mesh[i].u = weird();
            mesh[i].v = weird();
            mesh[i].color = (SodiumColor){10, 20, 30, 255};
        }
        static const int meshCounts[] = {-6, -3, 0, 3, 6};
        SodiumDrawMesh(mesh, meshCounts[(int)range(0, 5)], texture,
                       (SodiumColor){255, 255, 255, 255});
        SodiumInstance2D instances[4];
        for (int i = 0; i < 4; i++) {
            instances[i].position = (SodiumVec2){weird(), weird()};
            instances[i].rotation = weird();
            instances[i].scale = (SodiumVec2){weird(), weird()};
            instances[i].tint = (SodiumColor){200, 100, 50, 200};
        }
        SodiumDrawMeshInstanced(mesh, 3, instances, (int)range(-2, 4), texture,
                                (SodiumColor){255, 255, 255, 255});
        SodiumDrawMeshInstanced(NULL, 3, instances, 1, texture,
                                (SodiumColor){255, 255, 255, 255});
        SodiumDrawMeshInstanced(mesh, 4, instances, 1, texture,
                                (SodiumColor){255, 255, 255, 255});

        char text[96];
        int length = (int)range(0, 90);
        for (int i = 0; i < length; i++) text[i] = (char)(int)range(0, 256);
        text[length] = '\0';
        SodiumDrawText(text, weird(), weird(), range(-20, 80),
                       (SodiumColor){230, 230, 230, 255});
        SodiumTextStyle style = {range(-10, 60), weird(), weird(),
                                 (SodiumTextAlign)(int)range(-1, 4)};
        SodiumDrawTextStyle(text, weird(), weird(), style, (SodiumColor){230, 230, 230, 255});

        ExampleParticleEmitter emitter;
        emitter.position = (SodiumVec2){weird(), weird()};
        emitter.velocity = (SodiumVec2){weird(), weird()};
        emitter.spread = (SodiumVec2){weird(), weird()};
        emitter.rate = weird();
        emitter.lifeMin = weird();
        emitter.lifeMax = weird();
        emitter.sizeMin = weird();
        emitter.sizeMax = weird();
        emitter.color = (SodiumColor){200, 100, 50, 200};
        example_set_particle_emitter(system, emitter);
        example_set_particle_physics(system, (SodiumVec2){weird(), weird()}, weird());
        example_emit_particles(system, (int)range(-2, 20));
        example_update_particles(system, weird());
        SodiumSetBlendMode(SODIUM_BLEND_ADDITIVE);
        example_draw_particles(system);
        SodiumSetBlendMode(SODIUM_BLEND_ALPHA);

        SodiumEndDrawing();
    }

    SodiumSetMSAA(0);
    SodiumSetMSAA(3);
    SodiumSetMSAA(999);
    SodiumSetMSAA(1);
    SodiumDrawPolygon((SodiumVec2){0, 0}, 10, 1, 0, (SodiumColor){1, 2, 3, 4});
    SodiumDrawCircle(0, 0, 1, (SodiumColor){1, 2, 3, 4});
    SodiumDrawText("outside", 0, 0, 10, (SodiumColor){1, 2, 3, 4});
    SodiumTakeScreenshot("");
    SodiumTakeScreenshot(NULL);
    SodiumBeginScissor(0, 0, 10, 10);
    SodiumEndScissor();
    SodiumEndScissor();
    SodiumEndCamera();
    SodiumEndRenderTarget();
    SodiumEndShaderMode();
    SodiumUnloadTexture((SodiumTexture){999});
    SodiumUnloadTexture((SodiumTexture){0});
    SodiumUnloadFont((SodiumFont){999});
    SodiumUnloadShader((SodiumShader){999});
    SodiumUnloadRenderTarget((SodiumRenderTarget){999});
    SodiumSaveImage("sodium_fuzz_invalid.png", 2, 2, (SodiumPixelFormat)999, pixels);
    SodiumSaveImage(NULL, 2, 2, SODIUM_PIXEL_BGRA8, pixels);
    example_destroy_particles(NULL);
    example_draw_particles(NULL);
    example_particle_count(NULL);

    example_destroy_particles(system);
    if (texture.id != 0) SodiumUnloadTexture(texture);
    SodiumCloseWindow();
    return test_finish("fuzz");
}
