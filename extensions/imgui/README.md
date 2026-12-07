# sodium imgui backend

A Dear ImGui 1.93.1 backend that renders through sodium's 2D mesh path and
takes mouse, keyboard, gamepad, clipboard, and text input from sodium. The
backend and the vendored ImGui core live here, outside the core library.

## Build

Both build systems create a `sodium_imgui` library and an `imgui_example`
target. CMake also builds `test_imgui` when tests are enabled.

## Use

```cpp
#include "sodium_imgui.h"

if (!SodiumInitWindow(1100, 720, "imgui")) return 1;
SodiumImGuiInit(1);

while (!SodiumWindowShouldClose()) {
    SodiumImGuiNewFrame(0.0f);
    ImGui::Begin("window");
    ImGui::Text("hello");
    ImGui::End();

    SodiumBeginDrawing();
    SodiumClearBackground((SodiumColor){16, 18, 24, 255});
    SodiumImGuiRender();
    SodiumEndDrawing();
}

SodiumImGuiShutdown();
SodiumCloseWindow();
```

Call `SodiumImGuiNewFrame` before building the UI and `SodiumImGuiRender`
inside a drawing frame, after the application's own draws. Check
`SodiumImGuiWantCaptureMouse` and `SodiumImGuiWantCaptureKeyboard` before
passing input to the game.

`SodiumImGuiImage` and `SodiumImGuiImageButton` take a `SodiumTexture`. Font
atlas textures and incremental font updates are created
through ImGui's texture API. `SodiumImGuiSetFontsCallback` lets an application
add its own fonts before the first frame.

The key map covers the keys in `SodiumKey`. Printable characters arrive through
sodium's text input queue. Sodium exposes three mouse buttons, so X1 and X2 are
not mapped. The backend starts text input only when a widget asks for it.

## Run

```sh
xmake -y imgui_example
./build/linux/x86_64/debug/imgui_example            # interactive
./build/linux/x86_64/debug/imgui_example out.png    # screenshot after 12 frames
./build/linux/x86_64/debug/imgui_example out.png demo # include the demo window

xmake -y test_imgui
xvfb-run -a ./build/linux/x86_64/debug/test_imgui
```

The ImGui core under `imgui/` is MIT licensed. Its license is in
`imgui/LICENSE.txt`.
