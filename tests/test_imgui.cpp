#include "test.h"

#include "sodium_imgui.h"

#include <cstring>

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480
#define FRAME_COUNT 10
#define BUTTON_X 30.0f
#define BUTTON_Y 18.0f
#define INPUT_X 30.0f
#define INPUT_Y 44.0f

static SodiumAutomationEvent mouse_event(SodiumAutomationEventType type, float x, float y) {
    SodiumAutomationEvent event = {};
    event.type = type;
    event.x = x;
    event.y = y;
    event.button = SODIUM_MOUSE_LEFT;
    return event;
}

int main(void) {
    test_capture_stderr("test_imgui.stderr");

    CHECK(SodiumInitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "sodium imgui test"));
    if (!SodiumIsWindowReady()) {
        return test_finish("test_imgui");
    }
    SodiumSetWindowFocused();

    SodiumImGuiInit(1);
    CHECK(ImGui::GetCurrentContext() != nullptr);

    char text[32] = "";
    int presses = 0;
    for (int frame = 0; frame < FRAME_COUNT; frame++) {
        (void)SodiumWindowShouldClose();

        if (frame == 0) {
            SodiumSetMousePosition(BUTTON_X, BUTTON_Y);
        }
        if (frame == 1) {
            const SodiumAutomationEvent event =
                mouse_event(SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN, BUTTON_X, BUTTON_Y);
            CHECK(SodiumReplayAutomationEvent(&event));
        }
        if (frame == 2) {
            const SodiumAutomationEvent event =
                mouse_event(SODIUM_AUTOMATION_MOUSE_BUTTON_UP, BUTTON_X, BUTTON_Y);
            CHECK(SodiumReplayAutomationEvent(&event));
        }
        if (frame == 3) {
            SodiumSetMousePosition(INPUT_X, INPUT_Y);
        }
        if (frame == 4) {
            const SodiumAutomationEvent event =
                mouse_event(SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN, INPUT_X, INPUT_Y);
            CHECK(SodiumReplayAutomationEvent(&event));
        }
        if (frame == 5) {
            const SodiumAutomationEvent event =
                mouse_event(SODIUM_AUTOMATION_MOUSE_BUTTON_UP, INPUT_X, INPUT_Y);
            CHECK(SodiumReplayAutomationEvent(&event));
        }
        if (frame == 6) {
            SodiumAutomationEvent event = {};
            event.type = SODIUM_AUTOMATION_TEXT_INPUT;
            snprintf(event.text, sizeof event.text, "abc");
            CHECK(SodiumReplayAutomationEvent(&event));
        }

        SodiumImGuiNewFrame(0.0f);
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(320.0f, 160.0f));
        ImGui::Begin("test", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoTitleBar);
        if (ImGui::Button("press")) {
            presses++;
        }
        ImGui::InputText("text", text, sizeof text);
        ImGui::End();

        SodiumBeginDrawing();
        SodiumClearBackground((SodiumColor){12, 14, 20, 255});
        SodiumImGuiRender();
        SodiumEndDrawing();
        CHECK(SodiumGetDrawCallCount() > 0);
    }

    CHECK(presses == 1);
    CHECK(std::strcmp(text, "abc") == 0);
    CHECK(SodiumImGuiWantCaptureMouse() == 1);
    CHECK(ImGui::GetPlatformIO().Textures.Size >= 1);
    CHECK(ImGui::GetPlatformIO().Textures[0]->Status == ImTextureStatus_OK);
    CHECK(ImGui::GetPlatformIO().Textures[0]->TexID != ImTextureID_Invalid);

    SodiumImGuiShutdown();
    CHECK(ImGui::GetCurrentContext() == nullptr);
    SodiumCloseWindow();
    return test_finish("test_imgui");
}
