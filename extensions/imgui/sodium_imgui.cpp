#include "sodium_imgui.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {

ImGuiContext* gContext = nullptr;
SodiumImGuiFontsCallback gFontsCallback = nullptr;
ImGuiMouseCursor gLastCursor = ImGuiMouseCursor_COUNT;
bool gLastFocused = false;
bool gLastCtrl = false;
bool gLastShift = false;
bool gLastAlt = false;
bool gLastSuper = false;
bool gOwnsTextInput = false;
bool gLastMouseDown[SODIUM_MOUSE_COUNT] = {};
bool gLastGamepadDown[SODIUM_GAMEPAD_BUTTON_COUNT] = {};

ImGuiKey gKeyMap[SODIUM_KEY_COUNT] = {};
SodiumMouseCursor gCursorMap[ImGuiMouseCursor_COUNT] = {};

const SodiumColor kWhite = {255, 255, 255, 255};

const char* clipboard_get(ImGuiContext*) {
    return SodiumGetClipboardText();
}

void clipboard_set(ImGuiContext*, const char* text) {
    SodiumSetClipboardText(text);
}

void setup_keymap() {
    gKeyMap[SODIUM_KEY_A] = ImGuiKey_A;
    gKeyMap[SODIUM_KEY_B] = ImGuiKey_B;
    gKeyMap[SODIUM_KEY_C] = ImGuiKey_C;
    gKeyMap[SODIUM_KEY_D] = ImGuiKey_D;
    gKeyMap[SODIUM_KEY_E] = ImGuiKey_E;
    gKeyMap[SODIUM_KEY_F] = ImGuiKey_F;
    gKeyMap[SODIUM_KEY_G] = ImGuiKey_G;
    gKeyMap[SODIUM_KEY_H] = ImGuiKey_H;
    gKeyMap[SODIUM_KEY_I] = ImGuiKey_I;
    gKeyMap[SODIUM_KEY_J] = ImGuiKey_J;
    gKeyMap[SODIUM_KEY_K] = ImGuiKey_K;
    gKeyMap[SODIUM_KEY_L] = ImGuiKey_L;
    gKeyMap[SODIUM_KEY_M] = ImGuiKey_M;
    gKeyMap[SODIUM_KEY_N] = ImGuiKey_N;
    gKeyMap[SODIUM_KEY_O] = ImGuiKey_O;
    gKeyMap[SODIUM_KEY_P] = ImGuiKey_P;
    gKeyMap[SODIUM_KEY_Q] = ImGuiKey_Q;
    gKeyMap[SODIUM_KEY_R] = ImGuiKey_R;
    gKeyMap[SODIUM_KEY_S] = ImGuiKey_S;
    gKeyMap[SODIUM_KEY_T] = ImGuiKey_T;
    gKeyMap[SODIUM_KEY_U] = ImGuiKey_U;
    gKeyMap[SODIUM_KEY_V] = ImGuiKey_V;
    gKeyMap[SODIUM_KEY_W] = ImGuiKey_W;
    gKeyMap[SODIUM_KEY_X] = ImGuiKey_X;
    gKeyMap[SODIUM_KEY_Y] = ImGuiKey_Y;
    gKeyMap[SODIUM_KEY_Z] = ImGuiKey_Z;
    gKeyMap[SODIUM_KEY_0] = ImGuiKey_0;
    gKeyMap[SODIUM_KEY_1] = ImGuiKey_1;
    gKeyMap[SODIUM_KEY_2] = ImGuiKey_2;
    gKeyMap[SODIUM_KEY_3] = ImGuiKey_3;
    gKeyMap[SODIUM_KEY_4] = ImGuiKey_4;
    gKeyMap[SODIUM_KEY_5] = ImGuiKey_5;
    gKeyMap[SODIUM_KEY_6] = ImGuiKey_6;
    gKeyMap[SODIUM_KEY_7] = ImGuiKey_7;
    gKeyMap[SODIUM_KEY_8] = ImGuiKey_8;
    gKeyMap[SODIUM_KEY_9] = ImGuiKey_9;
    gKeyMap[SODIUM_KEY_ESCAPE] = ImGuiKey_Escape;
    gKeyMap[SODIUM_KEY_SPACE] = ImGuiKey_Space;
    gKeyMap[SODIUM_KEY_ENTER] = ImGuiKey_Enter;
    gKeyMap[SODIUM_KEY_TAB] = ImGuiKey_Tab;
    gKeyMap[SODIUM_KEY_BACKSPACE] = ImGuiKey_Backspace;
    gKeyMap[SODIUM_KEY_LEFT] = ImGuiKey_LeftArrow;
    gKeyMap[SODIUM_KEY_RIGHT] = ImGuiKey_RightArrow;
    gKeyMap[SODIUM_KEY_UP] = ImGuiKey_UpArrow;
    gKeyMap[SODIUM_KEY_DOWN] = ImGuiKey_DownArrow;
    gKeyMap[SODIUM_KEY_LEFT_SHIFT] = ImGuiKey_LeftShift;
    gKeyMap[SODIUM_KEY_LEFT_CONTROL] = ImGuiKey_LeftCtrl;
    gKeyMap[SODIUM_KEY_LEFT_ALT] = ImGuiKey_LeftAlt;
    gKeyMap[SODIUM_KEY_DELETE] = ImGuiKey_Delete;
    gKeyMap[SODIUM_KEY_HOME] = ImGuiKey_Home;
    gKeyMap[SODIUM_KEY_END] = ImGuiKey_End;
    gKeyMap[SODIUM_KEY_APOSTROPHE] = ImGuiKey_Apostrophe;
    gKeyMap[SODIUM_KEY_COMMA] = ImGuiKey_Comma;
    gKeyMap[SODIUM_KEY_MINUS] = ImGuiKey_Minus;
    gKeyMap[SODIUM_KEY_PERIOD] = ImGuiKey_Period;
    gKeyMap[SODIUM_KEY_SLASH] = ImGuiKey_Slash;
    gKeyMap[SODIUM_KEY_SEMICOLON] = ImGuiKey_Semicolon;
    gKeyMap[SODIUM_KEY_EQUAL] = ImGuiKey_Equal;
    gKeyMap[SODIUM_KEY_LEFT_BRACKET] = ImGuiKey_LeftBracket;
    gKeyMap[SODIUM_KEY_BACKSLASH] = ImGuiKey_Backslash;
    gKeyMap[SODIUM_KEY_RIGHT_BRACKET] = ImGuiKey_RightBracket;
    gKeyMap[SODIUM_KEY_GRAVE] = ImGuiKey_GraveAccent;
    gKeyMap[SODIUM_KEY_CAPS_LOCK] = ImGuiKey_CapsLock;
    gKeyMap[SODIUM_KEY_SCROLL_LOCK] = ImGuiKey_ScrollLock;
    gKeyMap[SODIUM_KEY_NUM_LOCK] = ImGuiKey_NumLock;
    gKeyMap[SODIUM_KEY_PRINT_SCREEN] = ImGuiKey_PrintScreen;
    gKeyMap[SODIUM_KEY_PAUSE] = ImGuiKey_Pause;
    gKeyMap[SODIUM_KEY_INSERT] = ImGuiKey_Insert;
    gKeyMap[SODIUM_KEY_PAGE_UP] = ImGuiKey_PageUp;
    gKeyMap[SODIUM_KEY_PAGE_DOWN] = ImGuiKey_PageDown;
    gKeyMap[SODIUM_KEY_LEFT_SUPER] = ImGuiKey_LeftSuper;
    gKeyMap[SODIUM_KEY_RIGHT_SHIFT] = ImGuiKey_RightShift;
    gKeyMap[SODIUM_KEY_RIGHT_CONTROL] = ImGuiKey_RightCtrl;
    gKeyMap[SODIUM_KEY_RIGHT_ALT] = ImGuiKey_RightAlt;
    gKeyMap[SODIUM_KEY_RIGHT_SUPER] = ImGuiKey_RightSuper;
    gKeyMap[SODIUM_KEY_MENU] = ImGuiKey_Menu;
    gKeyMap[SODIUM_KEY_F1] = ImGuiKey_F1;
    gKeyMap[SODIUM_KEY_F2] = ImGuiKey_F2;
    gKeyMap[SODIUM_KEY_F3] = ImGuiKey_F3;
    gKeyMap[SODIUM_KEY_F4] = ImGuiKey_F4;
    gKeyMap[SODIUM_KEY_F5] = ImGuiKey_F5;
    gKeyMap[SODIUM_KEY_F6] = ImGuiKey_F6;
    gKeyMap[SODIUM_KEY_F7] = ImGuiKey_F7;
    gKeyMap[SODIUM_KEY_F8] = ImGuiKey_F8;
    gKeyMap[SODIUM_KEY_F9] = ImGuiKey_F9;
    gKeyMap[SODIUM_KEY_F10] = ImGuiKey_F10;
    gKeyMap[SODIUM_KEY_F11] = ImGuiKey_F11;
    gKeyMap[SODIUM_KEY_F12] = ImGuiKey_F12;
    gKeyMap[SODIUM_KEY_KP_0] = ImGuiKey_Keypad0;
    gKeyMap[SODIUM_KEY_KP_1] = ImGuiKey_Keypad1;
    gKeyMap[SODIUM_KEY_KP_2] = ImGuiKey_Keypad2;
    gKeyMap[SODIUM_KEY_KP_3] = ImGuiKey_Keypad3;
    gKeyMap[SODIUM_KEY_KP_4] = ImGuiKey_Keypad4;
    gKeyMap[SODIUM_KEY_KP_5] = ImGuiKey_Keypad5;
    gKeyMap[SODIUM_KEY_KP_6] = ImGuiKey_Keypad6;
    gKeyMap[SODIUM_KEY_KP_7] = ImGuiKey_Keypad7;
    gKeyMap[SODIUM_KEY_KP_8] = ImGuiKey_Keypad8;
    gKeyMap[SODIUM_KEY_KP_9] = ImGuiKey_Keypad9;
    gKeyMap[SODIUM_KEY_KP_DECIMAL] = ImGuiKey_KeypadDecimal;
    gKeyMap[SODIUM_KEY_KP_DIVIDE] = ImGuiKey_KeypadDivide;
    gKeyMap[SODIUM_KEY_KP_MULTIPLY] = ImGuiKey_KeypadMultiply;
    gKeyMap[SODIUM_KEY_KP_SUBTRACT] = ImGuiKey_KeypadSubtract;
    gKeyMap[SODIUM_KEY_KP_ADD] = ImGuiKey_KeypadAdd;
    gKeyMap[SODIUM_KEY_KP_ENTER] = ImGuiKey_KeypadEnter;
    gKeyMap[SODIUM_KEY_KP_EQUAL] = ImGuiKey_KeypadEqual;
}

void setup_cursor_map() {
    gCursorMap[ImGuiMouseCursor_Arrow] = SODIUM_MOUSE_CURSOR_ARROW;
    gCursorMap[ImGuiMouseCursor_TextInput] = SODIUM_MOUSE_CURSOR_IBEAM;
    gCursorMap[ImGuiMouseCursor_Hand] = SODIUM_MOUSE_CURSOR_HAND;
    gCursorMap[ImGuiMouseCursor_ResizeAll] = SODIUM_MOUSE_CURSOR_RESIZE_ALL;
    gCursorMap[ImGuiMouseCursor_ResizeEW] = SODIUM_MOUSE_CURSOR_RESIZE_EW;
    gCursorMap[ImGuiMouseCursor_ResizeNS] = SODIUM_MOUSE_CURSOR_RESIZE_NS;
    gCursorMap[ImGuiMouseCursor_ResizeNESW] = SODIUM_MOUSE_CURSOR_RESIZE_ALL;
    gCursorMap[ImGuiMouseCursor_ResizeNWSE] = SODIUM_MOUSE_CURSOR_RESIZE_ALL;
    gCursorMap[ImGuiMouseCursor_NotAllowed] = SODIUM_MOUSE_CURSOR_NOT_ALLOWED;
}

void send_gamepad_button(ImGuiIO& io, SodiumGamepadButton button, ImGuiKey key) {
    const bool down = SodiumIsGamepadButtonDown(button) != 0;
    if (down != gLastGamepadDown[button]) {
        io.AddKeyEvent(key, down);
        gLastGamepadDown[button] = down;
    }
}

void send_gamepad_axis(ImGuiIO& io, SodiumGamepadAxis axis, ImGuiKey negative, ImGuiKey positive) {
    const float value = SodiumGetGamepadAxis(axis);
    constexpr float deadZone = 0.20f;
    io.AddKeyAnalogEvent(negative, value < -deadZone,
                         value < -deadZone ? -value : 0.0f);
    io.AddKeyAnalogEvent(positive, value > deadZone,
                         value > deadZone ? value : 0.0f);
}

void process_events(ImGuiIO& io) {
    const bool focused = SodiumIsWindowFocused() != 0;
    if (focused != gLastFocused) {
        io.AddFocusEvent(focused);
        gLastFocused = focused;
    }

    const bool ctrl = SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) ||
                      SodiumIsKeyDown(SODIUM_KEY_RIGHT_CONTROL);
    const bool shift = SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT) ||
                       SodiumIsKeyDown(SODIUM_KEY_RIGHT_SHIFT);
    const bool alt = SodiumIsKeyDown(SODIUM_KEY_LEFT_ALT) ||
                     SodiumIsKeyDown(SODIUM_KEY_RIGHT_ALT);
    const bool super = SodiumIsKeyDown(SODIUM_KEY_LEFT_SUPER) ||
                       SodiumIsKeyDown(SODIUM_KEY_RIGHT_SUPER);
    if (ctrl != gLastCtrl) {
        io.AddKeyEvent(ImGuiMod_Ctrl, ctrl);
        gLastCtrl = ctrl;
    }
    if (shift != gLastShift) {
        io.AddKeyEvent(ImGuiMod_Shift, shift);
        gLastShift = shift;
    }
    if (alt != gLastAlt) {
        io.AddKeyEvent(ImGuiMod_Alt, alt);
        gLastAlt = alt;
    }
    if (super != gLastSuper) {
        io.AddKeyEvent(ImGuiMod_Super, super);
        gLastSuper = super;
    }

    for (int key = 1; key < SODIUM_KEY_COUNT; key++) {
        const ImGuiKey mapped = gKeyMap[key];
        if (mapped == ImGuiKey_None) {
            continue;
        }
        if (SodiumIsKeyPressed((SodiumKey)key)) {
            io.AddKeyEvent(mapped, true);
        }
        if (SodiumIsKeyReleased((SodiumKey)key)) {
            io.AddKeyEvent(mapped, false);
        }
    }

    int codepoint = SodiumGetCharPressed();
    while (codepoint != 0) {
        io.AddInputCharacter((unsigned int)codepoint);
        codepoint = SodiumGetCharPressed();
    }

    if (focused) {
        const SodiumVec2 position = SodiumGetMousePosition();
        io.AddMousePosEvent(position.x, position.y);
        const ImGuiMouseButton buttons[] = {ImGuiMouseButton_Left, ImGuiMouseButton_Middle,
                                            ImGuiMouseButton_Right};
        for (int button = 0; button < SODIUM_MOUSE_COUNT; button++) {
            const bool down = SodiumIsMouseButtonDown((SodiumMouseButton)button) != 0;
            if (down != gLastMouseDown[button]) {
                io.AddMouseButtonEvent(buttons[button], down);
                gLastMouseDown[button] = down;
            }
        }
        io.AddMouseWheelEvent(0.0f, SodiumGetMouseWheel());
    } else {
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    }

    if ((io.ConfigFlags & ImGuiConfigFlags_NavEnableGamepad) != 0 &&
        SodiumIsGamepadAvailable()) {
        send_gamepad_button(io, SODIUM_GAMEPAD_A, ImGuiKey_GamepadFaceDown);
        send_gamepad_button(io, SODIUM_GAMEPAD_B, ImGuiKey_GamepadFaceRight);
        send_gamepad_button(io, SODIUM_GAMEPAD_X, ImGuiKey_GamepadFaceLeft);
        send_gamepad_button(io, SODIUM_GAMEPAD_Y, ImGuiKey_GamepadFaceUp);
        send_gamepad_button(io, SODIUM_GAMEPAD_BACK, ImGuiKey_GamepadBack);
        send_gamepad_button(io, SODIUM_GAMEPAD_START, ImGuiKey_GamepadStart);
        send_gamepad_button(io, SODIUM_GAMEPAD_LEFT_STICK, ImGuiKey_GamepadL3);
        send_gamepad_button(io, SODIUM_GAMEPAD_RIGHT_STICK, ImGuiKey_GamepadR3);
        send_gamepad_button(io, SODIUM_GAMEPAD_LEFT_SHOULDER, ImGuiKey_GamepadL1);
        send_gamepad_button(io, SODIUM_GAMEPAD_RIGHT_SHOULDER, ImGuiKey_GamepadR1);
        send_gamepad_button(io, SODIUM_GAMEPAD_DPAD_UP, ImGuiKey_GamepadDpadUp);
        send_gamepad_button(io, SODIUM_GAMEPAD_DPAD_DOWN, ImGuiKey_GamepadDpadDown);
        send_gamepad_button(io, SODIUM_GAMEPAD_DPAD_LEFT, ImGuiKey_GamepadDpadLeft);
        send_gamepad_button(io, SODIUM_GAMEPAD_DPAD_RIGHT, ImGuiKey_GamepadDpadRight);
        send_gamepad_axis(io, SODIUM_GAMEPAD_LEFT_X, ImGuiKey_GamepadLStickLeft,
                          ImGuiKey_GamepadLStickRight);
        send_gamepad_axis(io, SODIUM_GAMEPAD_LEFT_Y, ImGuiKey_GamepadLStickUp,
                          ImGuiKey_GamepadLStickDown);
        send_gamepad_axis(io, SODIUM_GAMEPAD_RIGHT_X, ImGuiKey_GamepadRStickLeft,
                          ImGuiKey_GamepadRStickRight);
        send_gamepad_axis(io, SODIUM_GAMEPAD_RIGHT_Y, ImGuiKey_GamepadRStickUp,
                          ImGuiKey_GamepadRStickDown);
        send_gamepad_axis(io, SODIUM_GAMEPAD_LEFT_TRIGGER, ImGuiKey_GamepadL2,
                          ImGuiKey_None);
        send_gamepad_axis(io, SODIUM_GAMEPAD_RIGHT_TRIGGER, ImGuiKey_GamepadR2,
                          ImGuiKey_None);
    }
}

void update_cursor(ImGuiIO& io) {
    if ((io.BackendFlags & ImGuiBackendFlags_HasMouseCursors) == 0 ||
        (io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange) != 0) {
        return;
    }
    const ImGuiMouseCursor cursor =
        io.MouseDrawCursor ? ImGuiMouseCursor_None : ImGui::GetMouseCursor();
    if (cursor == gLastCursor) {
        return;
    }
    gLastCursor = cursor;
    if (cursor == ImGuiMouseCursor_None) {
        SodiumHideCursor();
        return;
    }
    SodiumShowCursor();
    const int index = (int)cursor;
    SodiumSetMouseCursor(index >= 0 && index < ImGuiMouseCursor_COUNT
                             ? gCursorMap[index]
                             : SODIUM_MOUSE_CURSOR_ARROW);
}

void update_text_input(ImGuiIO& io) {
    if (io.WantTextInput && !gOwnsTextInput && !SodiumIsTextInputActive()) {
        SodiumStartTextInput();
        gOwnsTextInput = true;
    } else if (!io.WantTextInput && gOwnsTextInput) {
        SodiumStopTextInput();
        gOwnsTextInput = false;
    }
}

std::vector<unsigned char> expand_alpha8(int width, int height, const unsigned char* src,
                                         int pitch) {
    std::vector<unsigned char> rgba((size_t)width * height * 4);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const unsigned char alpha = src[(size_t)y * pitch + x];
            unsigned char* out = &rgba[((size_t)y * width + x) * 4];
            out[0] = 255;
            out[1] = 255;
            out[2] = 255;
            out[3] = alpha;
        }
    }
    return rgba;
}

bool upload_rect(ImTextureData* texture, const ImTextureRect& rect) {
    const int x = rect.x;
    const int y = rect.y;
    const int width = rect.w;
    const int height = rect.h;
    if (width <= 0 || height <= 0 || x < 0 || y < 0 ||
        x + width > texture->Width || y + height > texture->Height) {
        return true;
    }
    const unsigned char* src = (const unsigned char*)texture->GetPixelsAt(x, y);
    if (texture->Format == ImTextureFormat_Alpha8) {
        const std::vector<unsigned char> rgba =
            expand_alpha8(width, height, src, texture->Width);
        return SodiumUpdateTexture(*(SodiumTexture*)texture->BackendUserData, rgba.data(),
                                   x, y, width, height) != 0;
    }
    return SodiumUpdateTexture(*(SodiumTexture*)texture->BackendUserData, src, x, y,
                               width, height) != 0;
}

void update_texture(ImTextureData* texture) {
    switch (texture->Status) {
        case ImTextureStatus_WantCreate: {
            const int width = texture->Width;
            const int height = texture->Height;
            if (width <= 0 || height <= 0) {
                return;
            }
            const unsigned char* pixels = (const unsigned char*)texture->GetPixels();
            std::vector<unsigned char> rgba;
            if (texture->Format == ImTextureFormat_Alpha8) {
                rgba = expand_alpha8(width, height, pixels, width);
                pixels = rgba.data();
            }
            const SodiumTexture created = SodiumLoadTextureFromMemory(pixels, width, height);
            if (created.id == 0) {
                return;
            }
            texture->BackendUserData = new SodiumTexture(created);
            texture->SetTexID((ImTextureID)created.id);
            texture->SetStatus(ImTextureStatus_OK);
            break;
        }
        case ImTextureStatus_WantUpdates: {
            if (texture->BackendUserData == nullptr) {
                texture->SetStatus(ImTextureStatus_OK);
                break;
            }
            bool ok = true;
            for (const ImTextureRect& rect : texture->Updates) {
                if (!upload_rect(texture, rect)) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                texture->SetStatus(ImTextureStatus_OK);
            }
            break;
        }
        case ImTextureStatus_WantDestroy: {
            if (texture->BackendUserData != nullptr) {
                SodiumUnloadTexture(*(SodiumTexture*)texture->BackendUserData);
                delete (SodiumTexture*)texture->BackendUserData;
                texture->BackendUserData = nullptr;
            }
            texture->SetTexID(ImTextureID_Invalid);
            texture->SetStatus(ImTextureStatus_Destroyed);
            break;
        }
        case ImTextureStatus_OK:
        case ImTextureStatus_Destroyed:
        default:
            break;
    }
}

/* ImGui packs ABGR with premultiplied colors; sodium takes RGBA with straight alpha. */
SodiumColor unpremultiply(ImU32 packed) {
    SodiumColor color = {0, 0, 0, (unsigned char)(packed >> 24)};
    const unsigned int alpha = color.a;
    if (alpha == 0) {
        return color;
    }
    const auto channel = [alpha](unsigned int value) {
        return (unsigned char)std::min(255u, value * 255u / alpha);
    };
    color.r = channel(packed & 0xffu);
    color.g = channel((packed >> 8) & 0xffu);
    color.b = channel((packed >> 16) & 0xffu);
    return color;
}

void render_draw_data(ImDrawData* drawData) {
    if (drawData == nullptr || !drawData->Valid) {
        return;
    }
    if (drawData->Textures != nullptr) {
        for (ImTextureData* texture : *drawData->Textures) {
            if (texture->Status != ImTextureStatus_OK &&
                texture->Status != ImTextureStatus_Destroyed) {
                update_texture(texture);
            }
        }
    }

    SodiumSetBlendMode(SODIUM_BLEND_ALPHA);

    const ImVec2 displayPos = drawData->DisplayPos;
    const ImVec2 scale = drawData->FramebufferScale;
    std::vector<SodiumMeshVertex> vertices;
    for (int listIndex = 0; listIndex < drawData->CmdLists.Size; listIndex++) {
        const ImDrawList* list = drawData->CmdLists[listIndex];
        for (const ImDrawCmd& cmd : list->CmdBuffer) {
            const float x = (cmd.ClipRect.x - displayPos.x) * scale.x;
            const float y = (cmd.ClipRect.y - displayPos.y) * scale.y;
            const float width = (cmd.ClipRect.z - cmd.ClipRect.x) * scale.x;
            const float height = (cmd.ClipRect.w - cmd.ClipRect.y) * scale.y;
            if (width <= 0.0f || height <= 0.0f) {
                continue;
            }
            SodiumBeginScissor(x, y, width, height);
            if (cmd.UserCallback != nullptr) {
                cmd.UserCallback(list, &cmd);
            } else if (cmd.ElemCount >= 3) {
                vertices.clear();
                vertices.reserve(cmd.ElemCount);
                for (unsigned int index = 0; index < cmd.ElemCount; index++) {
                    const ImDrawIdx vertexIndex = list->IdxBuffer[cmd.IdxOffset + index];
                    const ImDrawVert& source = list->VtxBuffer[cmd.VtxOffset + vertexIndex];
                    SodiumMeshVertex target;
                    target.x = source.pos.x * scale.x;
                    target.y = source.pos.y * scale.y;
                    target.u = source.uv.x;
                    target.v = source.uv.y;
                    target.color = unpremultiply(source.col);
                    vertices.push_back(target);
                }
                const uint64_t textureId = (uint64_t)cmd.GetTexID();
                SodiumTexture texture;
                texture.id = textureId <= UINT32_MAX ? (unsigned int)textureId : 0u;
                SodiumDrawMesh(vertices.data(), (int)vertices.size(), texture, kWhite);
            }
            SodiumEndScissor();
        }
    }
}

}  // namespace

extern "C" {

void SodiumImGuiInit(int darkTheme) {
    if (gContext != nullptr) {
        return;
    }
    gContext = ImGui::CreateContext();
    ImGui::SetCurrentContext(gContext);

    setup_keymap();
    setup_cursor_map();

    ImGuiIO& io = ImGui::GetIO();
    io.BackendPlatformName = "sodium";
    io.BackendRendererName = "sodium_drawmesh";
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad | ImGuiBackendFlags_HasSetMousePos |
                       ImGuiBackendFlags_HasMouseCursors |
                       ImGuiBackendFlags_RendererHasTextures;
    io.MousePos = ImVec2(0.0f, 0.0f);

    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.Platform_GetClipboardTextFn = clipboard_get;
    platform.Platform_SetClipboardTextFn = clipboard_set;

    if (gFontsCallback != nullptr) {
        gFontsCallback();
    } else {
        io.Fonts->AddFontDefault();
    }
    if (darkTheme) {
        ImGui::StyleColorsDark();
    } else {
        ImGui::StyleColorsLight();
    }

    gLastFocused = SodiumIsWindowFocused() != 0;
    gLastCtrl = SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL) ||
                SodiumIsKeyDown(SODIUM_KEY_RIGHT_CONTROL);
    gLastShift = SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT) ||
                 SodiumIsKeyDown(SODIUM_KEY_RIGHT_SHIFT);
    gLastAlt = SodiumIsKeyDown(SODIUM_KEY_LEFT_ALT) ||
               SodiumIsKeyDown(SODIUM_KEY_RIGHT_ALT);
    gLastSuper = SodiumIsKeyDown(SODIUM_KEY_LEFT_SUPER) ||
                 SodiumIsKeyDown(SODIUM_KEY_RIGHT_SUPER);
    gLastCursor = ImGuiMouseCursor_COUNT;
    std::memset(gLastMouseDown, 0, sizeof gLastMouseDown);
    std::memset(gLastGamepadDown, 0, sizeof gLastGamepadDown);
}

void SodiumImGuiShutdown(void) {
    if (gContext == nullptr) {
        return;
    }
    ImGui::SetCurrentContext(gContext);
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    for (ImTextureData* texture : platform.Textures) {
        if (texture->BackendUserData != nullptr) {
            SodiumUnloadTexture(*(SodiumTexture*)texture->BackendUserData);
            delete (SodiumTexture*)texture->BackendUserData;
            texture->BackendUserData = nullptr;
        }
    }
    if (gOwnsTextInput) {
        SodiumStopTextInput();
        gOwnsTextInput = false;
    }
    ImGui::DestroyContext(gContext);
    gContext = nullptr;
}

void SodiumImGuiSetFontsCallback(SodiumImGuiFontsCallback callback) {
    gFontsCallback = callback;
}

void SodiumImGuiNewFrame(float deltaTime) {
    if (gContext == nullptr) {
        return;
    }
    ImGui::SetCurrentContext(gContext);
    ImGuiIO& io = ImGui::GetIO();

    const float scale = SodiumGetWindowScale();
    const float safeScale = scale > 0.0f ? scale : 1.0f;
    io.DisplaySize = ImVec2((float)SodiumGetScreenWidth() / safeScale,
                            (float)SodiumGetScreenHeight() / safeScale);
    io.DisplayFramebufferScale = ImVec2(safeScale, safeScale);

    float frameTime = deltaTime > 0.0f ? deltaTime : (float)SodiumGetFrameTime();
    if (!(frameTime > 0.0f)) {
        frameTime = 1.0f / 60.0f;
    }
    io.DeltaTime = frameTime;

    process_events(io);
    update_cursor(io);
    ImGui::NewFrame();
    update_text_input(io);
}

void SodiumImGuiRender(void) {
    if (gContext == nullptr) {
        return;
    }
    ImGui::SetCurrentContext(gContext);
    ImGui::Render();
    render_draw_data(ImGui::GetDrawData());
}

int SodiumImGuiWantCaptureKeyboard(void) {
    if (gContext == nullptr) {
        return 0;
    }
    ImGui::SetCurrentContext(gContext);
    return ImGui::GetIO().WantCaptureKeyboard ? 1 : 0;
}

int SodiumImGuiWantCaptureMouse(void) {
    if (gContext == nullptr) {
        return 0;
    }
    ImGui::SetCurrentContext(gContext);
    return ImGui::GetIO().WantCaptureMouse ? 1 : 0;
}

void SodiumImGuiImage(SodiumTexture texture, float width, float height) {
    if (gContext == nullptr) {
        return;
    }
    ImGui::SetCurrentContext(gContext);
    ImGui::Image((ImTextureID)(uint64_t)texture.id, ImVec2(width, height));
}

int SodiumImGuiImageButton(const char* id, SodiumTexture texture, float width, float height) {
    if (gContext == nullptr) {
        return 0;
    }
    ImGui::SetCurrentContext(gContext);
    return ImGui::ImageButton(id, (ImTextureID)(uint64_t)texture.id,
                              ImVec2(width, height)) ? 1 : 0;
}

}  // extern "C"
