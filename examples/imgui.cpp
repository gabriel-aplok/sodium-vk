#include "sodium_imgui.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#define WINDOW_WIDTH 1100
#define WINDOW_HEIGHT 720
#define GRID_STEP 48.0f
#define SCREENSHOT_DELAY 12
#define PLOT_SAMPLES 96
#define PLOT_AMPLITUDE 0.35f
#define PLOT_FREQUENCY 9.0f
#define PLOT_PHASE_STEP 0.04f

static const SodiumColor kBackground = {16, 18, 24, 255};
static const SodiumColor kGrid = {34, 39, 51, 255};
static const SodiumColor kAxis = {58, 66, 84, 255};

static bool gShowDemoInitially = false;

static const char* find_asset(const char* name) {
    static char path[512];
    static const char* const prefixes[] = {"examples/assets/", "../examples/assets/",
                                           "../../../../examples/assets/", "assets/"};
    for (int index = 0; index < 4; index++) {
        snprintf(path, sizeof path, "%s%s", prefixes[index], name);
        FILE* file = fopen(path, "rb");
        if (file != NULL) {
            fclose(file);
            return path;
        }
    }
    return NULL;
}

static void draw_grid(void) {
    const int width = SodiumGetScreenWidth();
    const int height = SodiumGetScreenHeight();
    for (float x = 0.0f; x < (float)width; x += GRID_STEP) {
        SodiumDrawLine(x, 0.0f, x, (float)height, 1.0f, kGrid);
    }
    for (float y = 0.0f; y < (float)height; y += GRID_STEP) {
        SodiumDrawLine(0.0f, y, (float)width, y, 1.0f, kGrid);
    }
    SodiumDrawLine(0.0f, (float)height / 2.0f, (float)width, (float)height / 2.0f,
                   2.0f, kAxis);
}

static void draw_controls(SodiumTexture panel, int panelWidth, int panelHeight) {
    static bool showDemo = gShowDemoInitially;
    static int mode = 0;
    static float speed = 1.5f;
    static float color[3] = {0.32f, 0.62f, 0.95f};
    static char name[64] = "sodium";
    static const char* const modes[] = {"smooth", "stepped", "linear"};
    static float plot[PLOT_SAMPLES];
    static float phase = 0.0f;
    static bool plotReady = false;
    if (!plotReady) {
        for (int i = 0; i < PLOT_SAMPLES; i++) {
            plot[i] = 0.0f;
        }
        plotReady = true;
    }

    phase += PLOT_PHASE_STEP * speed;
    for (int i = 0; i < PLOT_SAMPLES; i++) {
        const float x = (float)i / (float)(PLOT_SAMPLES - 1);
        const float amplitude = mode == 1 ? PLOT_AMPLITUDE * 0.6f : PLOT_AMPLITUDE;
        plot[i] = 0.5f + amplitude * sinf(x * PLOT_FREQUENCY + phase);
    }

    ImGui::SetNextWindowPos(ImVec2(24.0f, 24.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(430.0f, 560.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("sodium controls")) {
        ImGui::Text("Dear ImGui %s on sodium", IMGUI_VERSION);
        ImGui::Separator();
        ImGui::Checkbox("demo window", &showDemo);
        ImGui::SliderFloat("speed", &speed, 0.0f, 4.0f, "%.2f");
        ImGui::Combo("mode", &mode, modes, 3);
        ImGui::ColorEdit3("accent", color);
        ImGui::InputText("name", name, sizeof name);
        if (ImGui::Button("reset")) {
            speed = 1.5f;
            mode = 0;
            color[0] = 0.32f;
            color[1] = 0.62f;
            color[2] = 0.95f;
            snprintf(name, sizeof name, "sodium");
        }
        ImGui::SameLine();
        ImGui::Text("fps %.1f", ImGui::GetIO().Framerate);
        ImGui::Separator();
        ImGui::TextUnformatted("mouse and keyboard go through sodium input");
        ImGui::TextUnformatted("tick demo window for the full widget gallery");
        ImGui::Separator();
        ImGui::PlotLines("signal", plot, PLOT_SAMPLES, 0, NULL, -0.5f, 1.5f,
                         ImVec2(0.0f, 120.0f));
        if (panel.id != 0) {
            ImGui::TextUnformatted("texture from examples/assets/panel.png");
            SodiumImGuiImage(panel, (float)panelWidth, (float)panelHeight);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("shared with the renderer");
            }
        } else {
            ImGui::TextUnformatted("panel.png was not found");
        }
    }
    ImGui::End();

    if (showDemo) {
        ImGui::ShowDemoWindow(&showDemo);
    }
}

int main(int argc, char** argv) {
    const char* screenshotPath = argc > 1 ? argv[1] : NULL;
    if (argc > 2 && std::strcmp(argv[2], "demo") == 0) {
        gShowDemoInitially = true;
    }
    if (screenshotPath != NULL) {
        remove(screenshotPath);
    }

    if (!SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium imgui")) {
        fprintf(stderr, "init failed: %s\n", SodiumGetLastError());
        return 1;
    }

    SodiumImGuiInit(1);

    SodiumTexture panel = {0};
    int panelWidth = 0;
    int panelHeight = 0;
    const char* panelPath = find_asset("panel.png");
    if (panelPath != NULL) {
        SodiumImage image = SodiumLoadImage(panelPath);
        if (image.pixels != NULL) {
            panelWidth = image.width;
            panelHeight = image.height;
            panel = SodiumLoadTextureFromImage(image);
            SodiumUnloadImage(&image);
        }
    }

    int frame = 0;
    while (!SodiumWindowShouldClose()) {
        if (!SodiumImGuiWantCaptureKeyboard() && SodiumIsKeyPressed(SODIUM_KEY_ESCAPE)) {
            break;
        }

        SodiumImGuiNewFrame(0.0f);
        draw_controls(panel, panelWidth, panelHeight);

        SodiumBeginDrawing();
        SodiumClearBackground(kBackground);
        draw_grid();
        SodiumImGuiRender();
        if (screenshotPath != NULL && frame == SCREENSHOT_DELAY &&
            !SodiumTakeScreenshot(screenshotPath)) {
            fprintf(stderr, "screenshot failed: %s\n", SodiumGetLastError());
            SodiumEndDrawing();
            break;
        }
        SodiumEndDrawing();

        frame++;
        if (screenshotPath != NULL && SodiumFileExists(screenshotPath)) {
            break;
        }
    }

    if (panel.id != 0) {
        SodiumUnloadTexture(panel);
    }
    SodiumImGuiShutdown();
    SodiumCloseWindow();
    return 0;
}
