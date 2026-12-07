#include <sodium.h>

#include <stdio.h>

static const char* kWaveShader =
    "#version 450\n"
    "layout(location = 0) in vec2 fragTexCoord;\n"
    "layout(location = 1) in vec4 fragColor;\n"
    "layout(location = 0) out vec4 outColor;\n"
    "layout(set = 0, binding = 0) uniform sampler2D texture0;\n"
    "layout(push_constant) uniform Params {\n"
    "    vec2 screen;\n"
    "    vec4 values[6];\n"
    "} params;\n"
    "void main() {\n"
    "    vec4 color = texture(texture0, fragTexCoord) * fragColor;\n"
    "    float band = 0.55 + 0.45 * sin((gl_FragCoord.x + gl_FragCoord.y) * 0.04 + params.values[0].x);\n"
    "    outColor = vec4(color.rgb * band, color.a);\n"
    "}\n";

int main(int argc, char** argv) {
    if (!SodiumInitWindow(1280, 720, "sodium")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumTexture texture;
    texture.id = 0;
    if (argc > 1) {
        texture = SodiumLoadTexture(argv[1]);
        if (texture.id == 0) {
            fprintf(stderr, "texture failed: %s\n", SodiumGetLastError());
        }
    }

    SodiumRenderTarget renderTarget = SodiumLoadRenderTarget(240, 135);
    if (renderTarget.id == 0) {
        fprintf(stderr, "render target failed: %s\n", SodiumGetLastError());
    }

    SodiumShader waveShader = SodiumLoadShader(kWaveShader, NULL);
    if (waveShader.id == 0) {
        fprintf(stderr, "shader failed: %s\n", SodiumGetLastError());
    }

    SodiumFont font;
    font.id = 0;
    if (argc > 2) {
        font = SodiumLoadFont(argv[2], 32);
        if (font.id == 0) {
            fprintf(stderr, "font failed: %s\n", SodiumGetLastError());
        }
    }

    float circleX = (float)SodiumGetScreenWidth() * 0.5f;
    float circleY = (float)SodiumGetScreenHeight() * 0.5f;
    float circleRadius = 90.0f;
    int colorIndex = 0;
    int showText = 1;
    char typed[64] = {0};
    int typedCount = 0;
    static const SodiumColor circleColors[3] = {
        {240, 200, 60, 200}, {120, 200, 240, 200}, {230, 140, 220, 200}};
    double previousTime = SodiumGetTime();

    while (!SodiumWindowShouldClose()) {
        const double now = SodiumGetTime();
        const float delta = (float)(now - previousTime);
        previousTime = now;

        const float width = (float)SodiumGetScreenWidth();
        const float height = (float)SodiumGetScreenHeight();
        const float speed = 400.0f;
        if (SodiumIsKeyDown(SODIUM_KEY_LEFT)) {
            circleX -= speed * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_RIGHT)) {
            circleX += speed * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_UP)) {
            circleY -= speed * delta;
        }
        if (SodiumIsKeyDown(SODIUM_KEY_DOWN)) {
            circleY += speed * delta;
        }

        const float wheel = SodiumGetMouseWheel();
        if (wheel != 0.0f) {
            circleRadius += wheel * 24.0f;
            if (circleRadius < 30.0f) {
                circleRadius = 30.0f;
            }
            if (circleRadius > 220.0f) {
                circleRadius = 220.0f;
            }
        }
        if (SodiumIsMouseButtonPressed(SODIUM_MOUSE_LEFT)) {
            colorIndex = (colorIndex + 1) % 3;
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_SPACE)) {
            showText = !showText;
        }
        int codepoint = 0;
        while ((codepoint = SodiumGetCharPressed()) != 0) {
            if (codepoint >= 32 && codepoint < 127 && typedCount < 63) {
                typed[typedCount++] = (char)codepoint;
                typed[typedCount] = '\0';
            }
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_BACKSPACE) && typedCount > 0) {
            typed[--typedCount] = '\0';
        }

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){18, 18, 22, 255});

        const float spin = (float)now * 40.0f;
        SodiumDrawRectanglePro(80.0f, 80.0f, 280.0f, 180.0f, (SodiumVec2){140.0f, 90.0f}, spin,
                               (SodiumColor){230, 80, 70, 255});
        if (waveShader.id != 0) {
            SodiumSetShaderValue(waveShader, 0, (float)now * 4.0f, 0.0f, 0.0f, 0.0f);
            SodiumBeginShaderMode(waveShader);
        }
        SodiumDrawRectangle(width - 360.0f, 80.0f, 280.0f, 180.0f, (SodiumColor){70, 150, 230, 255});
        if (waveShader.id != 0) {
            SodiumEndShaderMode();
        }

        if (renderTarget.id != 0) {
            SodiumBeginRenderTarget(renderTarget);
            SodiumClearBackground((SodiumColor){30, 40, 70, 255});
            SodiumDrawCircle(120.0f, 68.0f, 46.0f, (SodiumColor){240, 140, 60, 255});
            SodiumDrawRectangle(24.0f, 24.0f, 60.0f, 90.0f, (SodiumColor){90, 200, 120, 255});
            SodiumDrawText("RT 240X135", 24.0f, 116.0f, 10.0f, (SodiumColor){220, 220, 240, 255});
            SodiumEndRenderTarget();
        }

        SodiumDrawCircle(circleX, circleY, circleRadius, circleColors[colorIndex]);
        SodiumDrawLine(60.0f, height - 60.0f, width - 60.0f, height - 60.0f, 6.0f,
                       (SodiumColor){200, 200, 210, 255});

        const SodiumVec2 mouse = SodiumGetMousePosition();
        SodiumDrawRectangle(mouse.x - 12.0f, mouse.y - 12.0f, 24.0f, 24.0f,
                            (SodiumColor){255, 255, 255, 255});
        if (SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT)) {
            SodiumDrawCircle(mouse.x, mouse.y, 18.0f, (SodiumColor){255, 120, 120, 220});
        }

        const float centerX = width * 0.5f;
        const float centerY = height * 0.75f;
        const float radius = 80.0f;
        const SodiumVec2 a = {centerX, centerY - radius};
        const SodiumVec2 b = {centerX + radius * 0.866f, centerY + radius * 0.5f};
        const SodiumVec2 c = {centerX - radius * 0.866f, centerY + radius * 0.5f};
        SodiumDrawTrianglePro(a, b, c, (SodiumVec2){centerX, centerY}, (float)now * 90.0f,
                              (SodiumColor){120, 220, 130, 255});

        SodiumDrawRectangleLines(270.0f, 300.0f, 200.0f, 120.0f, 5.0f,
                                 (SodiumColor){200, 200, 210, 255});
        SodiumDrawCircleLines(width - 260.0f, 590.0f, 60.0f, 5.0f,
                              (SodiumColor){200, 200, 210, 255});
        SodiumDrawPolygon((SodiumVec2){430.0f, 610.0f}, 5, 50.0f, (float)now * 30.0f,
                          (SodiumColor){150, 130, 230, 255});
        SodiumDrawRectangleRounded(270.0f, 440.0f, 220.0f, 100.0f, 24.0f,
                                   (SodiumColor){90, 180, 200, 255});
        SodiumDrawEllipse(width - 400.0f, 500.0f, 90.0f, 50.0f,
                          (SodiumColor){200, 120, 200, 255});
        SodiumDrawArc(150.0f, 450.0f, 55.0f, 0.0f, 300.0f, 10.0f,
                      (SodiumColor){240, 200, 90, 255});
        SodiumDrawTriangleLines((SodiumVec2){500.0f, 220.0f}, (SodiumVec2){532.0f, 276.0f},
                                (SodiumVec2){468.0f, 276.0f}, 4.0f,
                                (SodiumColor){200, 200, 210, 255});

        SodiumBeginScissor(width - 320.0f, 320.0f, 240.0f, 120.0f);
        for (int index = 0; index < 8; index++) {
            const unsigned char red = (unsigned char)(60 + index * 22);
            const unsigned char blue = (unsigned char)(220 - index * 18);
            SodiumDrawRectangle(width - 330.0f + (float)index * 40.0f, 280.0f, 30.0f, 220.0f,
                                (SodiumColor){red, 90, blue, 255});
        }
        SodiumEndScissor();

        if (texture.id != 0) {
            SodiumDrawTexturePro(texture, 40.0f, 520.0f, 200.0f, 140.0f,
                                 (SodiumColor){255, 255, 255, 255});
            SodiumDrawTextureEx(texture, (SodiumRectangle){32.0f, 32.0f, 64.0f, 64.0f},
                                (SodiumRectangle){500.0f, 60.0f, 120.0f, 120.0f},
                                (SodiumVec2){60.0f, 60.0f}, (float)now * 45.0f, 0, 0,
                                (SodiumColor){255, 255, 255, 255});
            SodiumDrawTextureEx(texture, (SodiumRectangle){0.0f, 0.0f, 128.0f, 128.0f},
                                (SodiumRectangle){640.0f, 60.0f, 120.0f, 120.0f},
                                (SodiumVec2){0.0f, 0.0f}, 0.0f, 1, 0,
                                (SodiumColor){255, 255, 255, 255});
        }
        if (renderTarget.id != 0) {
            SodiumDrawTexture(SodiumRenderTargetTexture(renderTarget), 600.0f, 560.0f,
                              (SodiumColor){255, 255, 255, 255});
        }

        if (showText) {
            SodiumDrawText("SODIUM 0.1", 40.0f, 300.0f, 24.0f, (SodiumColor){235, 235, 245, 255});
            const SodiumVec2 titleSize = SodiumMeasureText("SODIUM 0.1", 24.0f);
            SodiumDrawText("arrows move, wheel sizes, click colors, space hides this",
                           40.0f, 300.0f + titleSize.y + 8.0f, 12.0f,
                           (SodiumColor){150, 155, 170, 255});
            SodiumDrawText("built-in font: lowercase works", 40.0f,
                           300.0f + titleSize.y + 26.0f, 10.0f,
                           (SodiumColor){120, 125, 140, 255});
        }

        if (font.id != 0) {
            SodiumDrawTextFont(font, "Sodium TTF", 700.0f, 280.0f,
                               (SodiumColor){240, 240, 250, 255});
            const SodiumVec2 textSize = SodiumMeasureTextFont(font, "Sodium TTF");
            SodiumDrawTextFont(font, "lowercase works", 700.0f, 280.0f + textSize.y + 4.0f,
                               (SodiumColor){150, 155, 170, 255});
        }
        SodiumDrawText("TYPE:", 700.0f, 200.0f, 10.0f, (SodiumColor){150, 155, 170, 255});
        SodiumDrawText(typed, 700.0f, 216.0f, 12.0f, (SodiumColor){220, 225, 235, 255});

        SodiumEndDrawing();
    }

    if (texture.id != 0) {
        SodiumUnloadTexture(texture);
    }
    if (renderTarget.id != 0) {
        SodiumUnloadRenderTarget(renderTarget);
    }
    if (font.id != 0) {
        SodiumUnloadFont(font);
    }
    if (waveShader.id != 0) {
        SodiumUnloadShader(waveShader);
    }
    SodiumCloseWindow();
    return 0;
}
