#ifndef SODIUM_IMGUI_H
#define SODIUM_IMGUI_H

#include <sodium.h>

#include "imgui/imgui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*SodiumImGuiFontsCallback)(void);

void SodiumImGuiInit(int darkTheme);
void SodiumImGuiShutdown(void);
void SodiumImGuiNewFrame(float deltaTime);
void SodiumImGuiRender(void);
void SodiumImGuiSetFontsCallback(SodiumImGuiFontsCallback callback);
int SodiumImGuiWantCaptureKeyboard(void);
int SodiumImGuiWantCaptureMouse(void);
void SodiumImGuiImage(SodiumTexture texture, float width, float height);
int SodiumImGuiImageButton(const char* id, SodiumTexture texture, float width, float height);

#ifdef __cplusplus
}
#endif

#endif
