#pragma once

#include <sodium.h>

namespace sodium {

using Color = SodiumColor;
using Vec2 = SodiumVec2;
using Vec3 = SodiumVec3;
using Vec4 = SodiumVec4;
using Quaternion = SodiumQuaternion;
using Matrix = SodiumMatrix;
using Float16 = SodiumFloat16;
using Texture = SodiumTexture;
using Model = SodiumModel;
using Mesh = SodiumMesh;
using Material = SodiumMaterial;
using ModelAnimation = SodiumModelAnimation;
using Image = SodiumImage;
using Atlas = SodiumAtlas;
using AssetManager = SodiumAssetManager;
using RenderTarget = SodiumRenderTarget;
using RenderTargetDesc = SodiumRenderTargetDesc;
using RenderTargetFormat = SodiumRenderTargetFormat;
using Instance3D = SodiumInstance3D;
using PassOptions = SodiumPassOptions;
using CullMode3D = SodiumCullMode3D;
using Font = SodiumFont;
using Key = SodiumKey;
using Gesture = SodiumGesture;
using AutomationEventType = SodiumAutomationEventType;
using AutomationEvent = SodiumAutomationEvent;
using AutomationEventList = SodiumAutomationEventList;
using MouseButton = SodiumMouseButton;
using MouseCursor = SodiumMouseCursor;
using WindowState = SodiumWindowState;
using LogLevel = SodiumLogLevel;
using Dir = SodiumDir;
using GamepadButton = SodiumGamepadButton;
using GamepadAxis = SodiumGamepadAxis;
using Shader = SodiumShader;
using ComputeShader = SodiumComputeShader;
using StorageBuffer = SodiumStorageBuffer;
using Rectangle = SodiumRectangle;
using Context = SodiumContext;
using Camera = SodiumCamera;
using Camera3D = SodiumCamera3D;
using Camera3DInput = SodiumCamera3DInput;
using Projection = SodiumProjection;
using Ray = SodiumRay;
using Ray3D = SodiumRay3D;
using BoundingBox = SodiumBoundingBox;
using Ease = SodiumEase;
using Tween = SodiumTween;
using Vec2Tween = SodiumVec2Tween;
using Timer = SodiumTimer;
using CollisionLayer = SodiumCollisionLayer;
using CollisionBody = SodiumCollisionBody;
using SpatialGrid = SodiumSpatialGrid;
using AnimationState = SodiumAnimationState;
using AnimationStateMachine = SodiumAnimationStateMachine;
using TextInput = SodiumTextInput;
using TextInputStyle = SodiumTextInputStyle;
using InputMap = SodiumInputMap;
using Settings = SodiumSettings;
using TextStyle = SodiumTextStyle;
using TextAlign = SodiumTextAlign;
using BlendMode = SodiumBlendMode;
using TextureFilter = SodiumTextureFilter;
using TextureWrap = SodiumTextureWrap;
using MeshVertex = SodiumMeshVertex;
using PixelFormat = SodiumPixelFormat;
using SpriteSheet = SodiumSpriteSheet;
using SpriteAnimation = SodiumSpriteAnimation;
using SpritePlayer = SodiumSpritePlayer;
using SpriteClip = SodiumSpriteClip;
using Particle = SodiumParticle;
using ParticleEmitter = SodiumParticleEmitter;
using ParticleSystem = SodiumParticleSystem;

inline constexpr TextAlign TextLeft = SODIUM_TEXT_LEFT;
inline constexpr TextAlign TextCenter = SODIUM_TEXT_CENTER;
inline constexpr TextAlign TextRight = SODIUM_TEXT_RIGHT;
inline constexpr BlendMode BlendAlpha = SODIUM_BLEND_ALPHA;
inline constexpr BlendMode BlendAdditive = SODIUM_BLEND_ADDITIVE;
inline constexpr BlendMode BlendMultiply = SODIUM_BLEND_MULTIPLY;
inline constexpr BlendMode BlendNone = SODIUM_BLEND_NONE;
inline constexpr TextureFilter FilterPoint = SODIUM_TEXTURE_FILTER_POINT;
inline constexpr TextureFilter FilterLinear = SODIUM_TEXTURE_FILTER_LINEAR;
inline constexpr TextureWrap WrapClamp = SODIUM_TEXTURE_WRAP_CLAMP;
inline constexpr TextureWrap WrapRepeat = SODIUM_TEXTURE_WRAP_REPEAT;
inline constexpr TextureWrap WrapMirror = SODIUM_TEXTURE_WRAP_MIRROR;
inline constexpr PixelFormat PixelBGRA8 = SODIUM_PIXEL_BGRA8;
inline constexpr PixelFormat PixelRGBA8 = SODIUM_PIXEL_RGBA8;
inline constexpr PixelFormat PixelA2B10G10R10 = SODIUM_PIXEL_A2B10G10R10;
inline constexpr PixelFormat PixelA2R10G10B10 = SODIUM_PIXEL_A2R10G10B10;
inline constexpr PixelFormat PixelRGBA16 = SODIUM_PIXEL_RGBA16;
inline constexpr PixelFormat PixelRGBA16F = SODIUM_PIXEL_RGBA16F;
inline constexpr MouseCursor CursorArrow = SODIUM_MOUSE_CURSOR_ARROW;
inline constexpr MouseCursor CursorIBeam = SODIUM_MOUSE_CURSOR_IBEAM;
inline constexpr MouseCursor CursorCrosshair = SODIUM_MOUSE_CURSOR_CROSSHAIR;
inline constexpr MouseCursor CursorHand = SODIUM_MOUSE_CURSOR_HAND;
inline constexpr MouseCursor CursorResizeEW = SODIUM_MOUSE_CURSOR_RESIZE_EW;
inline constexpr MouseCursor CursorResizeNS = SODIUM_MOUSE_CURSOR_RESIZE_NS;
inline constexpr MouseCursor CursorResizeAll = SODIUM_MOUSE_CURSOR_RESIZE_ALL;
inline constexpr MouseCursor CursorNotAllowed = SODIUM_MOUSE_CURSOR_NOT_ALLOWED;
inline constexpr WindowState WindowResizable = SODIUM_WINDOW_STATE_RESIZABLE;
inline constexpr WindowState WindowFullscreen = SODIUM_WINDOW_STATE_FULLSCREEN;
inline constexpr WindowState WindowBorderless = SODIUM_WINDOW_STATE_BORDERLESS;
inline constexpr WindowState WindowAlwaysOnTop = SODIUM_WINDOW_STATE_ALWAYS_ON_TOP;
inline constexpr Projection ProjectionPerspective = SODIUM_PROJECTION_PERSPECTIVE;
inline constexpr Projection ProjectionOrthographic = SODIUM_PROJECTION_ORTHOGRAPHIC;
inline constexpr LogLevel LogInfo = SODIUM_LOG_INFO;
inline constexpr LogLevel LogWarning = SODIUM_LOG_WARNING;
inline constexpr LogLevel LogError = SODIUM_LOG_ERROR;
inline constexpr Ease EaseLinear = SODIUM_EASE_LINEAR;
inline constexpr Ease EaseInQuad = SODIUM_EASE_IN_QUAD;
inline constexpr Ease EaseOutQuad = SODIUM_EASE_OUT_QUAD;
inline constexpr Ease EaseInOutQuad = SODIUM_EASE_IN_OUT_QUAD;
inline constexpr Ease EaseInCubic = SODIUM_EASE_IN_CUBIC;
inline constexpr Ease EaseOutCubic = SODIUM_EASE_OUT_CUBIC;
inline constexpr Ease EaseInOutCubic = SODIUM_EASE_IN_OUT_CUBIC;
inline constexpr Ease EaseInSine = SODIUM_EASE_IN_SINE;
inline constexpr Ease EaseOutSine = SODIUM_EASE_OUT_SINE;
inline constexpr Ease EaseInOutSine = SODIUM_EASE_IN_OUT_SINE;
inline constexpr Ease EaseInBack = SODIUM_EASE_IN_BACK;
inline constexpr Ease EaseOutBack = SODIUM_EASE_OUT_BACK;
inline constexpr Ease EaseInOutBack = SODIUM_EASE_IN_OUT_BACK;

inline Context* createContext() {
    return SodiumCreateContext();
}
inline void destroyContext(Context* context) {
    SodiumDestroyContext(context);
}
inline Context* currentContext() {
    return SodiumGetCurrentContext();
}
inline void setCurrentContext(Context* context) {
    SodiumSetCurrentContext(context);
}
inline void setLogLevel(LogLevel level) {
    SodiumSetLogLevel(level);
}
inline void traceLog(LogLevel level, const char* message, ...) {
    va_list args;
    va_start(args, message);
    SodiumTraceLogV(level, message, args);
    va_end(args);
}

inline bool initWindow(int width, int height, const char* title) {
    return SodiumInitWindow(width, height, title) != 0;
}
inline void closeWindow() {
    SodiumCloseWindow();
}
inline bool windowShouldClose() {
    return SodiumWindowShouldClose() != 0;
}
inline const char* lastError() {
    return SodiumGetLastError();
}
inline void setWindowTitle(const char* title) {
    SodiumSetWindowTitle(title);
}
inline bool setWindowSize(int width, int height) {
    return SodiumSetWindowSize(width, height) != 0;
}
inline bool setWindowPosition(int x, int y) {
    return SodiumSetWindowPosition(x, y) != 0;
}
inline bool setWindowFullscreen(bool fullscreen) {
    return SodiumSetWindowFullscreen(fullscreen ? 1 : 0) != 0;
}
inline void toggleFullscreen() {
    SodiumToggleFullscreen();
}
inline bool isWindowFullscreen() {
    return SodiumIsWindowFullscreen() != 0;
}
inline void minimizeWindow() {
    SodiumMinimizeWindow();
}
inline void maximizeWindow() {
    SodiumMaximizeWindow();
}
inline void restoreWindow() {
    SodiumRestoreWindow();
}
inline bool isWindowFocused() {
    return SodiumIsWindowFocused() != 0;
}
inline bool isWindowMinimized() {
    return SodiumIsWindowMinimized() != 0;
}
inline bool isWindowMaximized() {
    return SodiumIsWindowMaximized() != 0;
}
inline bool isWindowReady() {
    return SodiumIsWindowReady() != 0;
}
inline bool isWindowResized() {
    return SodiumIsWindowResized() != 0;
}
inline Vec2 windowPosition() {
    return SodiumGetWindowPosition();
}
inline bool setWindowMonitor(int monitor) {
    return SodiumSetWindowMonitor(monitor) != 0;
}
inline bool setWindowIcon(const char* fileName) {
    return SodiumSetWindowIcon(fileName) != 0;
}
inline bool setWindowResizable(bool resizable) {
    return SodiumSetWindowResizable(resizable ? 1 : 0) != 0;
}
inline bool isWindowResizable() {
    return SodiumIsWindowResizable() != 0;
}
inline bool setWindowBorderless(bool borderless) {
    return SodiumSetWindowBorderless(borderless ? 1 : 0) != 0;
}
inline bool isWindowBorderless() {
    return SodiumIsWindowBorderless() != 0;
}
inline bool setWindowAlwaysOnTop(bool onTop) {
    return SodiumSetWindowAlwaysOnTop(onTop ? 1 : 0) != 0;
}
inline bool isWindowAlwaysOnTop() {
    return SodiumIsWindowAlwaysOnTop() != 0;
}
inline bool setWindowState(unsigned int state) {
    return SodiumSetWindowState(state) != 0;
}
inline bool clearWindowState(unsigned int state) {
    return SodiumClearWindowState(state) != 0;
}
inline unsigned int windowState() {
    return SodiumGetWindowState();
}
inline bool setWindowOpacity(float opacity) {
    return SodiumSetWindowOpacity(opacity) != 0;
}
inline float windowOpacity() {
    return SodiumGetWindowOpacity();
}
inline bool setWindowMinimumSize(int width, int height) {
    return SodiumSetWindowMinimumSize(width, height) != 0;
}
inline void windowMinimumSize(int* width, int* height) {
    SodiumGetWindowMinimumSize(width, height);
}
inline bool setWindowMaximumSize(int width, int height) {
    return SodiumSetWindowMaximumSize(width, height) != 0;
}
inline void setWindowFocused() {
    SodiumSetWindowFocused();
}
inline void showCursor() {
    SodiumShowCursor();
}
inline void hideCursor() {
    SodiumHideCursor();
}
inline bool isCursorHidden() {
    return SodiumIsCursorHidden() != 0;
}
inline void disableCursor() {
    SodiumDisableCursor();
}
inline bool isCursorOnScreen() {
    return SodiumIsCursorOnScreen() != 0;
}
inline bool setMouseCursor(MouseCursor cursor) {
    return SodiumSetMouseCursor(cursor) != 0;
}
inline MouseCursor mouseCursor() {
    return SodiumGetMouseCursor();
}
inline void setMousePosition(float x, float y) {
    SodiumSetMousePosition(x, y);
}
inline int monitorCount() {
    return SodiumGetMonitorCount();
}
inline Rectangle monitorBounds(int monitor) {
    return SodiumGetMonitorBounds(monitor);
}
inline float monitorScale(int monitor) {
    return SodiumGetMonitorScale(monitor);
}
inline int monitorRefreshRate(int monitor) {
    return SodiumGetMonitorRefreshRate(monitor);
}
inline const char* monitorName(int monitor) {
    return SodiumGetMonitorName(monitor);
}
inline int currentMonitor() {
    return SodiumGetCurrentMonitor();
}
inline float windowScale() {
    return SodiumGetWindowScale();
}
inline Rectangle windowSafeArea() {
    return SodiumGetWindowSafeArea();
}
inline bool setClipboardText(const char* text) {
    return SodiumSetClipboardText(text) != 0;
}
inline const char* clipboardText() {
    return SodiumGetClipboardText();
}
inline char* loadFileText(const char* fileName) {
    return SodiumLoadFileText(fileName);
}
inline bool saveFileText(const char* fileName, const char* text) {
    return SodiumSaveFileText(fileName, text) != 0;
}
inline void freeMemory(void* pointer) {
    SodiumFree(pointer);
}
inline const char* basePath() {
    return SodiumGetBasePath();
}
inline char* prefPath(const char* organization, const char* application) {
    return SodiumGetPrefPath(organization, application);
}
inline Dir* openDirectory(const char* directory) {
    return SodiumOpenDirectory(directory);
}
inline const char* readDirectory(Dir* dir) {
    return SodiumReadDirectory(dir);
}
inline void closeDirectory(Dir* dir) {
    SodiumCloseDirectory(dir);
}
inline bool fileExists(const char* fileName) {
    return SodiumFileExists(fileName) != 0;
}
inline bool directoryExists(const char* directory) {
    return SodiumDirectoryExists(directory) != 0;
}
inline bool isFileExtension(const char* fileName, const char* extension) {
    return SodiumIsFileExtension(fileName, extension) != 0;
}
inline const char* fileExtension(const char* fileName) {
    return SodiumGetFileExtension(fileName);
}
inline const char* fileName(const char* filePath) {
    return SodiumGetFileName(filePath);
}
inline char* fileNameWithoutExt(const char* filePath) {
    return SodiumGetFileNameWithoutExt(filePath);
}
inline char* directoryPath(const char* filePath) {
    return SodiumGetDirectoryPath(filePath);
}
inline char* workingDirectory() {
    return SodiumGetWorkingDirectory();
}
inline bool makeDirectory(const char* directory) {
    return SodiumMakeDirectory(directory) != 0;
}
inline int fileLength(const char* fileName) {
    return SodiumGetFileLength(fileName);
}
inline int64_t fileModTime(const char* fileName) {
    return SodiumGetFileModTime(fileName);
}
inline bool openURL(const char* url) {
    return SodiumOpenURL(url) != 0;
}
inline char* openFileDialog(const char* title, const char* filterName,
                            const char* filterPattern, const char* defaultPath = nullptr) {
    return SodiumOpenFileDialog(title, filterName, filterPattern, defaultPath);
}
inline char* saveFileDialog(const char* title, const char* filterName,
                            const char* filterPattern, const char* defaultPath = nullptr) {
    return SodiumSaveFileDialog(title, filterName, filterPattern, defaultPath);
}
inline void setRandomSeed(unsigned int seed) {
    SodiumSetRandomSeed(seed);
}
inline int randomValue(int min, int max) {
    return SodiumGetRandomValue(min, max);
}
inline float randomFloat(float min, float max) {
    return SodiumGetRandomFloat(min, max);
}
inline int* loadRandomSequence(int count, int min, int max) {
    return SodiumLoadRandomSequence(count, min, max);
}
inline void unloadRandomSequence(int* sequence) {
    SodiumUnloadRandomSequence(sequence);
}
inline int screenWidth() {
    return SodiumGetScreenWidth();
}
inline int screenHeight() {
    return SodiumGetScreenHeight();
}
inline int renderWidth() {
    return SodiumGetRenderWidth();
}
inline int renderHeight() {
    return SodiumGetRenderHeight();
}
inline Color getColor(unsigned int value) {
    return SodiumGetColor(value);
}
inline unsigned int colorToInt(Color color) {
    return SodiumColorToInt(color);
}
inline Vec4 colorNormalize(Color color) {
    return SodiumColorNormalize(color);
}
inline Color colorFromNormalized(Vec4 normalized) {
    return SodiumColorFromNormalized(normalized);
}
inline Vec3 colorToHSV(Color color) {
    return SodiumColorToHSV(color);
}
inline Color colorFromHSV(float hue, float saturation, float value) {
    return SodiumColorFromHSV(hue, saturation, value);
}
inline Color colorTint(Color color, Color tint) {
    return SodiumColorTint(color, tint);
}
inline Color colorAlpha(Color color, float alpha) {
    return SodiumColorAlpha(color, alpha);
}
inline Color colorAlphaBlend(Color destination, Color source, Color tint) {
    return SodiumColorAlphaBlend(destination, source, tint);
}
inline Color colorBrightness(Color color, float factor) {
    return SodiumColorBrightness(color, factor);
}
inline Color colorContrast(Color color, float amount) {
    return SodiumColorContrast(color, amount);
}
inline Color colorLerp(Color from, Color to, float amount) {
    return SodiumColorLerp(from, to, amount);
}
inline double time() {
    return SodiumGetTime();
}
inline void setTargetFPS(int fps) {
    SodiumSetTargetFPS(fps);
}
inline int fps() {
    return SodiumGetFPS();
}
inline int drawCallCount() {
    return SodiumGetDrawCallCount();
}
inline double frameTime() {
    return SodiumGetFrameTime();
}

inline void beginDrawing() {
    SodiumBeginDrawing();
}
inline void endDrawing() {
    SodiumEndDrawing();
}
inline void clearBackground(Color color) {
    SodiumClearBackground(color);
}

inline void drawTriangle(Vec2 a, Vec2 b, Vec2 c, Color color) {
    SodiumDrawTriangle(a, b, c, color);
}
inline void drawTrianglePro(Vec2 a, Vec2 b, Vec2 c, Vec2 origin, float rotation, Color color) {
    SodiumDrawTrianglePro(a, b, c, origin, rotation, color);
}
inline void drawRectangle(float x, float y, float width, float height, Color color) {
    SodiumDrawRectangle(x, y, width, height, color);
}
inline void drawRectanglePro(float x, float y, float width, float height, Vec2 origin,
                             float rotation, Color color) {
    SodiumDrawRectanglePro(x, y, width, height, origin, rotation, color);
}
inline void drawRectangleLines(float x, float y, float width, float height, float thickness,
                               Color color) {
    SodiumDrawRectangleLines(x, y, width, height, thickness, color);
}
inline void drawCircle(float centerX, float centerY, float radius, Color color) {
    SodiumDrawCircle(centerX, centerY, radius, color);
}
inline void drawCircleLines(float centerX, float centerY, float radius, float thickness,
                            Color color) {
    SodiumDrawCircleLines(centerX, centerY, radius, thickness, color);
}
inline void drawLine(float x1, float y1, float x2, float y2, float thickness, Color color) {
    SodiumDrawLine(x1, y1, x2, y2, thickness, color);
}
inline void drawPolygon(Vec2 center, int sides, float radius, float rotation, Color color) {
    SodiumDrawPolygon(center, sides, radius, rotation, color);
}
inline void drawMesh(const MeshVertex* vertices, int count, Texture texture, Color tint) {
    SodiumDrawMesh(vertices, count, texture, tint);
}
inline Rectangle spriteFrameRect(SpriteSheet sheet, int frame, Texture texture) {
    return SodiumSpriteFrameRect(sheet, frame, texture);
}
inline void drawSprite(Texture texture, SpriteSheet sheet, int frame, Rectangle dest,
                       Vec2 origin, float rotation, bool flipX, bool flipY, Color tint) {
    SodiumDrawSprite(texture, sheet, frame, dest, origin, rotation, flipX ? 1 : 0,
                     flipY ? 1 : 0, tint);
}
inline void playSpriteAnimation(SpritePlayer* player, const SpriteAnimation* animation) {
    SodiumPlaySpriteAnimation(player, animation);
}
inline void updateSpriteAnimation(SpritePlayer* player, const SpriteAnimation* animation,
                                  float deltaTime) {
    SodiumUpdateSpriteAnimation(player, animation, deltaTime);
}
inline void playSpriteClip(SpritePlayer* player, const SpriteClip* clip) {
    SodiumPlaySpriteClip(player, clip);
}
inline void updateSpriteClip(SpritePlayer* player, const SpriteClip* clip, float deltaTime) {
    SodiumUpdateSpriteClip(player, clip, deltaTime);
}
inline void drawSpriteClip(Texture texture, const SpriteClip* clip, const SpritePlayer* player,
                           Rectangle dest, Vec2 origin, float rotation, bool flipX,
                           bool flipY, Color tint) {
    SodiumDrawSpriteClip(texture, clip, player, dest, origin, rotation, flipX ? 1 : 0,
                         flipY ? 1 : 0, tint);
}
inline void drawSpriteAnimation(Texture texture, const SpriteAnimation* animation,
                                const SpritePlayer* player, Rectangle dest, Vec2 origin,
                                float rotation, bool flipX, bool flipY, Color tint) {
    SodiumDrawSpriteAnimation(texture, animation, player, dest, origin, rotation,
                              flipX ? 1 : 0, flipY ? 1 : 0, tint);
}
inline void initAnimationStateMachine(AnimationStateMachine* machine,
                                      const AnimationState* states, int count) {
    SodiumInitAnimationStateMachine(machine, states, count);
}
inline bool playAnimationState(AnimationStateMachine* machine, const char* name) {
    return SodiumPlayAnimationState(machine, name) != 0;
}
inline void updateAnimationStateMachine(AnimationStateMachine* machine, float deltaTime) {
    SodiumUpdateAnimationStateMachine(machine, deltaTime);
}
inline const char* animationStateName(const AnimationStateMachine* machine, int index) {
    return SodiumGetAnimationStateName(machine, index);
}
inline bool isAnimationStateFinished(const AnimationStateMachine* machine) {
    return SodiumIsAnimationStateFinished(machine) != 0;
}
inline void updateParticles(Particle* particles, int count, Vec2 gravity, float drag,
                            float deltaTime) {
    SodiumUpdateParticles(particles, count, gravity, drag, deltaTime);
}
inline void drawParticles(const Particle* particles, int count) {
    SodiumDrawParticles(particles, count);
}
inline ParticleSystem* createParticleSystem(int capacity) {
    return SodiumCreateParticleSystem(capacity);
}
inline void destroyParticleSystem(ParticleSystem* system) {
    SodiumDestroyParticleSystem(system);
}
inline void setParticleEmitter(ParticleSystem* system, ParticleEmitter emitter) {
    SodiumSetParticleEmitter(system, emitter);
}
inline void setParticlePhysics(ParticleSystem* system, Vec2 gravity, float drag) {
    SodiumSetParticlePhysics(system, gravity, drag);
}
inline void emitParticles(ParticleSystem* system, int count) {
    SodiumEmitParticles(system, count);
}
inline void updateParticleSystem(ParticleSystem* system, float deltaTime) {
    SodiumUpdateParticleSystem(system, deltaTime);
}
inline void drawParticleSystem(const ParticleSystem* system) {
    SodiumDrawParticleSystem(system);
}
inline int particleCount(const ParticleSystem* system) {
    return SodiumGetParticleCount(system);
}
inline void drawNineSlice(Texture texture, Rectangle dest, float border, Color tint) {
    SodiumDrawNineSlice(texture, dest, border, tint);
}
inline void drawNineSliceEx(Texture texture, Rectangle source, Rectangle dest, float left,
                            float top, float right, float bottom, Vec2 origin, float rotation,
                            Color tint) {
    SodiumDrawNineSliceEx(texture, source, dest, left, top, right, bottom, origin, rotation,
                          tint);
}
inline void drawRectangleRounded(float x, float y, float width, float height, float radius,
                                 Color color) {
    SodiumDrawRectangleRounded(x, y, width, height, radius, color);
}
inline void drawEllipse(float centerX, float centerY, float radiusX, float radiusY,
                        Color color) {
    SodiumDrawEllipse(centerX, centerY, radiusX, radiusY, color);
}
inline void drawArc(float centerX, float centerY, float radius, float startAngle, float endAngle,
                    float thickness, Color color) {
    SodiumDrawArc(centerX, centerY, radius, startAngle, endAngle, thickness, color);
}
inline void drawTriangleLines(Vec2 a, Vec2 b, Vec2 c, float thickness, Color color) {
    SodiumDrawTriangleLines(a, b, c, thickness, color);
}
inline void drawRectangleGradientVertical(float x, float y, float width, float height, Color top,
                                          Color bottom) {
    SodiumDrawRectangleGradientVertical(x, y, width, height, top, bottom);
}
inline void drawRectangleGradientHorizontal(float x, float y, float width, float height,
                                            Color left, Color right) {
    SodiumDrawRectangleGradientHorizontal(x, y, width, height, left, right);
}
inline void drawRing(Vec2 center, float innerRadius, float outerRadius, float startAngle,
                     float endAngle, Color color) {
    SodiumDrawRing(center, innerRadius, outerRadius, startAngle, endAngle, color);
}
inline void drawCircleSector(Vec2 center, float radius, float startAngle, float endAngle,
                             Color color) {
    SodiumDrawCircleSector(center, radius, startAngle, endAngle, color);
}
inline void drawEllipseLines(float centerX, float centerY, float radiusX, float radiusY,
                             float thickness, Color color) {
    SodiumDrawEllipseLines(centerX, centerY, radiusX, radiusY, thickness, color);
}
inline void drawPolyLines(Vec2 center, int sides, float radius, float rotation, float thickness,
                          Color color) {
    SodiumDrawPolyLines(center, sides, radius, rotation, thickness, color);
}
inline void drawRoundedRectLines(float x, float y, float width, float height, float radius,
                                 float thickness, Color color) {
    SodiumDrawRoundedRectLines(x, y, width, height, radius, thickness, color);
}
inline void drawTriangleFan(const Vec2* points, int pointCount, Color color) {
    SodiumDrawTriangleFan(points, pointCount, color);
}
inline void drawTriangleStrip(const Vec2* points, int pointCount, Color color) {
    SodiumDrawTriangleStrip(points, pointCount, color);
}
inline void drawRectangleGradientEx(Rectangle rectangle, Color topLeft, Color topRight,
                                    Color bottomLeft, Color bottomRight) {
    SodiumDrawRectangleGradientEx(rectangle, topLeft, topRight, bottomLeft, bottomRight);
}
inline void drawCircleGradient(float centerX, float centerY, float radius, Color inner,
                               Color outer) {
    SodiumDrawCircleGradient(centerX, centerY, radius, inner, outer);
}
inline void drawRingLines(Vec2 center, float innerRadius, float outerRadius, float startAngle,
                          float endAngle, float thickness, Color color) {
    SodiumDrawRingLines(center, innerRadius, outerRadius, startAngle, endAngle, thickness, color);
}
inline void drawCircleSectorLines(Vec2 center, float radius, float startAngle, float endAngle,
                                  float thickness, Color color) {
    SodiumDrawCircleSectorLines(center, radius, startAngle, endAngle, thickness, color);
}
inline void drawSplineLinear(const Vec2* points, int pointCount, float thickness, Color color) {
    SodiumDrawSplineLinear(points, pointCount, thickness, color);
}
inline void drawSplineCatmullRom(const Vec2* points, int pointCount, float thickness,
                                 Color color) {
    SodiumDrawSplineCatmullRom(points, pointCount, thickness, color);
}
inline void drawSplineBezierQuadratic(const Vec2* points, int pointCount, float thickness,
                                      Color color) {
    SodiumDrawSplineBezierQuadratic(points, pointCount, thickness, color);
}
inline void drawSplineBezierCubic(const Vec2* points, int pointCount, float thickness,
                                  Color color) {
    SodiumDrawSplineBezierCubic(points, pointCount, thickness, color);
}
inline void drawSplineSegmentLinear(Vec2 p1, Vec2 p2, float thickness, Color color) {
    SodiumDrawSplineSegmentLinear(p1, p2, thickness, color);
}
inline void drawSplineSegmentCatmullRom(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float thickness,
                                        Color color) {
    SodiumDrawSplineSegmentCatmullRom(p0, p1, p2, p3, thickness, color);
}
inline void drawSplineSegmentBezierQuadratic(Vec2 p1, Vec2 p2, Vec2 p3, float thickness,
                                             Color color) {
    SodiumDrawSplineSegmentBezierQuadratic(p1, p2, p3, thickness, color);
}
inline void drawSplineSegmentBezierCubic(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, float thickness,
                                         Color color) {
    SodiumDrawSplineSegmentBezierCubic(p1, p2, p3, p4, thickness, color);
}
inline void beginScissor(float x, float y, float width, float height) {
    SodiumBeginScissor(x, y, width, height);
}
inline void beginScissorWorld(float x, float y, float width, float height) {
    SodiumBeginScissorWorld(x, y, width, height);
}
inline void endScissor() {
    SodiumEndScissor();
}

inline Texture loadTexture(const char* fileName) {
    return SodiumLoadTexture(fileName);
}
inline Texture loadTextureFromMemory(const unsigned char* pixels, int width, int height) {
    return SodiumLoadTextureFromMemory(pixels, width, height);
}
inline Image loadImage(const char* fileName) {
    return SodiumLoadImage(fileName);
}
inline Image loadImageFromMemory(const char* fileType, const unsigned char* fileData,
                                 int dataSize) {
    return SodiumLoadImageFromMemory(fileType, fileData, dataSize);
}
inline Image loadImageRaw(const char* fileName, int width, int height, int headerSize,
                          PixelFormat format) {
    return SodiumLoadImageRaw(fileName, width, height, headerSize, format);
}
inline Image loadImageAnim(const char* fileName, int* frames) {
    return SodiumLoadImageAnim(fileName, frames);
}
inline bool exportImage(Image image, const char* fileName) {
    return SodiumExportImage(image, fileName) != 0;
}
inline Image imageCopy(Image image) {
    return SodiumImageCopy(image);
}
inline bool imageFormat(Image* image, PixelFormat format) {
    return SodiumImageFormat(image, format) != 0;
}
inline bool imageToPOT(Image* image, Color fill) {
    return SodiumImageToPOT(image, fill) != 0;
}
inline bool imageBlit(Image* destination, Image source, Rectangle sourceRect,
                      Vec2 destinationPosition) {
    return SodiumImageBlit(destination, source, sourceRect, destinationPosition) != 0;
}
inline bool imageDraw(Image* destination, Image source, Rectangle sourceRect,
                      Vec2 destinationPosition, Color tint) {
    return SodiumImageDraw(destination, source, sourceRect, destinationPosition, tint) != 0;
}
inline bool imageAlphaCrop(Image* image, float threshold) {
    return SodiumImageAlphaCrop(image, threshold) != 0;
}
inline Rectangle imageAlphaBorder(Image image, float threshold) {
    return SodiumImageAlphaBorder(image, threshold);
}
inline bool imageColorInvert(Image* image) {
    return SodiumImageColorInvert(image) != 0;
}
inline bool imageColorGrayscale(Image* image) {
    return SodiumImageColorGrayscale(image) != 0;
}
inline void imageDrawRectangleRec(Image* image, Rectangle rectangle, Color color) {
    SodiumImageDrawRectangleRec(image, rectangle, color);
}
inline void imageDrawRectangleLines(Image* image, Rectangle rectangle, int thickness,
                                    Color color) {
    SodiumImageDrawRectangleLines(image, rectangle, thickness, color);
}
inline void imageDrawText(Image* image, const char* text, int x, int y, int fontSize,
                          Color color) {
    SodiumImageDrawText(image, text, x, y, fontSize, color);
}
inline Image imageText(const char* text, int fontSize, Color color) {
    return SodiumImageText(text, fontSize, color);
}
inline Color getImageColor(Image image, int x, int y) {
    return SodiumGetImageColor(image, x, y);
}
inline Image genImageColor(int width, int height, Color color) {
    return SodiumGenImageColor(width, height, color);
}
inline Image genImageGradientLinear(int width, int height, int direction, Color start,
                                    Color end) {
    return SodiumGenImageGradientLinear(width, height, direction, start, end);
}
inline Image genImageGradientRadial(int width, int height, float density, Color inner,
                                    Color outer) {
    return SodiumGenImageGradientRadial(width, height, density, inner, outer);
}
inline Image genImageGradientSquare(int width, int height, float density, Color inner,
                                    Color outer) {
    return SodiumGenImageGradientSquare(width, height, density, inner, outer);
}
inline Image genImageChecked(int width, int height, int checksX, int checksY, Color first,
                             Color second) {
    return SodiumGenImageChecked(width, height, checksX, checksY, first, second);
}
inline Image genImageWhiteNoise(int width, int height, float factor) {
    return SodiumGenImageWhiteNoise(width, height, factor);
}
inline Image genImagePerlinNoise(int width, int height, int offsetX, int offsetY,
                                 float scale) {
    return SodiumGenImagePerlinNoise(width, height, offsetX, offsetY, scale);
}
inline Image genImageCellular(int width, int height, int tileSize) {
    return SodiumGenImageCellular(width, height, tileSize);
}
inline Image genImageText(int width, int height, const char* text) {
    return SodiumGenImageText(width, height, text);
}
inline void unloadImage(Image* image) {
    SodiumUnloadImage(image);
}
inline bool resizeImage(Image* image, int width, int height) {
    return SodiumResizeImage(image, width, height) != 0;
}
inline bool cropImage(Image* image, int x, int y, int width, int height) {
    return SodiumCropImage(image, x, y, width, height) != 0;
}
inline bool flipImage(Image* image, bool horizontal, bool vertical) {
    return SodiumFlipImage(image, horizontal ? 1 : 0, vertical ? 1 : 0) != 0;
}
inline bool rotateImage(Image* image, int degrees) {
    return SodiumRotateImage(image, degrees) != 0;
}
inline bool tintImage(Image* image, Color tint) {
    return SodiumTintImage(image, tint) != 0;
}
inline void imageDrawPixel(Image* image, int x, int y, Color color) {
    SodiumImageDrawPixel(image, x, y, color);
}
inline void imageDrawLine(Image* image, int startX, int startY, int endX, int endY, Color color) {
    SodiumImageDrawLine(image, startX, startY, endX, endY, color);
}
inline void imageDrawRectangle(Image* image, int x, int y, int width, int height, Color color) {
    SodiumImageDrawRectangle(image, x, y, width, height, color);
}
inline void imageDrawCircle(Image* image, int centerX, int centerY, int radius, Color color) {
    SodiumImageDrawCircle(image, centerX, centerY, radius, color);
}
inline bool imageAlphaMask(Image* image, Image alphaMask) {
    return SodiumImageAlphaMask(image, alphaMask) != 0;
}
inline bool imageAlphaClear(Image* image, Color color, float threshold) {
    return SodiumImageAlphaClear(image, color, threshold) != 0;
}
inline bool imageAlphaPremultiply(Image* image) {
    return SodiumImageAlphaPremultiply(image) != 0;
}
inline bool imageColorReplace(Image* image, Color color, Color replace) {
    return SodiumImageColorReplace(image, color, replace) != 0;
}
inline Image imageFromImage(Image image, Rectangle rectangle) {
    return SodiumImageFromImage(image, rectangle);
}
inline bool imageResizeNearest(Image* image, int width, int height) {
    return SodiumImageResizeNearest(image, width, height) != 0;
}
inline bool imageResizeCanvas(Image* image, int newWidth, int newHeight, int offsetX,
                              int offsetY, Color fill) {
    return SodiumImageResizeCanvas(image, newWidth, newHeight, offsetX, offsetY, fill) != 0;
}
inline Image imageMipmaps(Image image) {
    return SodiumImageMipmaps(image);
}
inline Texture loadTextureFromImage(Image image) {
    return SodiumLoadTextureFromImage(image);
}
inline Image loadImageFromTexture(Texture texture) {
    return SodiumLoadImageFromTexture(texture);
}
inline bool reloadTexture(Texture texture, const char* fileName) {
    return SodiumReloadTexture(texture, fileName) != 0;
}
inline bool setTextureFilter(Texture texture, TextureFilter filter) {
    return SodiumSetTextureFilter(texture, filter) != 0;
}
inline bool setTextureWrap(Texture texture, TextureWrap wrap) {
    return SodiumSetTextureWrap(texture, wrap) != 0;
}
inline TextureFilter textureFilter(Texture texture) {
    return SodiumGetTextureFilter(texture);
}
inline TextureWrap textureWrap(Texture texture) {
    return SodiumGetTextureWrap(texture);
}
inline void unloadTexture(Texture texture) {
    SodiumUnloadTexture(texture);
}
inline void drawTexture(Texture texture, float x, float y, Color tint) {
    SodiumDrawTexture(texture, x, y, tint);
}
inline void drawTexturePro(Texture texture, float x, float y, float width, float height,
                           Color tint) {
    SodiumDrawTexturePro(texture, x, y, width, height, tint);
}
inline void drawTextureEx(Texture texture, Rectangle source, Rectangle dest, Vec2 origin,
                          float rotation, bool flipX, bool flipY, Color tint) {
    SodiumDrawTextureEx(texture, source, dest, origin, rotation, flipX ? 1 : 0, flipY ? 1 : 0,
                        tint);
}
inline void drawTexturePoly(Texture texture, Vec2 center, const Vec2* points,
                            const Vec2* texcoords, int pointCount, Color tint) {
    SodiumDrawTexturePoly(texture, center, points, texcoords, pointCount, tint);
}
inline void drawTextureRec(Texture texture, Rectangle source, Vec2 position, Color tint) {
    SodiumDrawTextureRec(texture, source, position, tint);
}
inline void drawTextureTiled(Texture texture, Rectangle source, Rectangle dest, Vec2 origin,
                             float rotation, float scale, Color tint) {
    SodiumDrawTextureTiled(texture, source, dest, origin, rotation, scale, tint);
}
inline bool updateTexture(Texture texture, const unsigned char* pixels, int x, int y,
                          int width, int height) {
    return SodiumUpdateTexture(texture, pixels, x, y, width, height) != 0;
}
inline bool genTextureMipmaps(Texture texture) {
    return SodiumGenTextureMipmaps(texture) != 0;
}
inline Atlas* loadAtlas(const char* fileName) {
    return SodiumLoadAtlas(fileName);
}
inline void unloadAtlas(Atlas* atlas) {
    SodiumUnloadAtlas(atlas);
}
inline Texture atlasTexture(const Atlas* atlas) {
    return SodiumAtlasTexture(atlas);
}
inline bool getAtlasFrame(const Atlas* atlas, const char* name, Rectangle* rectangle) {
    return SodiumGetAtlasFrame(atlas, name, rectangle) != 0;
}
inline int atlasFrameCount(const Atlas* atlas) {
    return SodiumGetAtlasFrameCount(atlas);
}
inline const char* atlasFrameName(const Atlas* atlas, int index) {
    return SodiumGetAtlasFrameName(atlas, index);
}
inline void drawAtlasFrame(const Atlas* atlas, const char* name, Rectangle dest, Vec2 origin,
                           float rotation, bool flipX, bool flipY, Color tint) {
    SodiumDrawAtlasFrame(atlas, name, dest, origin, rotation, flipX ? 1 : 0, flipY ? 1 : 0,
                        tint);
}
inline AssetManager* createAssetManager() {
    return SodiumCreateAssetManager();
}
inline void destroyAssetManager(AssetManager* manager) {
    SodiumDestroyAssetManager(manager);
}
inline Texture getTextureAsset(AssetManager* manager, const char* fileName) {
    return SodiumGetTextureAsset(manager, fileName);
}
inline Font getFontAsset(AssetManager* manager, const char* fileName, int pixelSize) {
    return SodiumGetFontAsset(manager, fileName, pixelSize);
}
inline Atlas* getAtlasAsset(AssetManager* manager, const char* fileName) {
    return SodiumGetAtlasAsset(manager, fileName);
}
inline bool releaseTextureAsset(AssetManager* manager, const char* fileName) {
    return SodiumReleaseTextureAsset(manager, fileName) != 0;
}
inline bool releaseFontAsset(AssetManager* manager, const char* fileName, int pixelSize) {
    return SodiumReleaseFontAsset(manager, fileName, pixelSize) != 0;
}
inline bool releaseAtlasAsset(AssetManager* manager, const char* fileName) {
    return SodiumReleaseAtlasAsset(manager, fileName) != 0;
}
inline int reloadAssets(AssetManager* manager) {
    return SodiumReloadAssets(manager);
}
inline int updateAssets(AssetManager* manager) {
    return SodiumUpdateAssets(manager);
}
inline void beginCamera(Camera camera) {
    SodiumBeginCamera(camera);
}
inline void endCamera() {
    SodiumEndCamera();
}
inline Vec2 worldToScreen(Camera camera, Vec2 position) {
    return SodiumWorldToScreen(camera, position);
}
inline Vec2 screenToWorld(Camera camera, Vec2 position) {
    return SodiumScreenToWorld(camera, position);
}
inline Camera followCamera(Camera camera, Vec2 target, float responsiveness, float deltaTime) {
    return SodiumFollowCamera(camera, target, responsiveness, deltaTime);
}
inline Camera panCamera(Camera camera, Vec2 delta) {
    return SodiumPanCamera(camera, delta);
}
inline Camera zoomCamera(Camera camera, Vec2 screenPoint, float amount, float minZoom,
                         float maxZoom) {
    return SodiumZoomCamera(camera, screenPoint, amount, minZoom, maxZoom);
}
inline Camera clampCamera(Camera camera, Rectangle bounds, Vec2 viewport) {
    return SodiumClampCamera(camera, bounds, viewport);
}
inline Camera3D updateCameraFree(Camera3D camera, Camera3DInput input, float deltaTime,
                                 float moveSpeed, float lookSensitivity) {
    return SodiumUpdateCameraFree(camera, input, deltaTime, moveSpeed, lookSensitivity);
}
inline Camera3D updateCameraFirstPerson(Camera3D camera, Camera3DInput input, float deltaTime,
                                        float moveSpeed, float lookSensitivity) {
    return SodiumUpdateCameraFirstPerson(camera, input, deltaTime, moveSpeed, lookSensitivity);
}
inline Camera3D updateCameraThirdPerson(Camera3D camera, Camera3DInput input, float deltaTime,
                                        float moveSpeed, float lookSensitivity) {
    return SodiumUpdateCameraThirdPerson(camera, input, deltaTime, moveSpeed, lookSensitivity);
}
inline Camera3D updateCameraOrbital(Camera3D camera, Camera3DInput input,
                                    float lookSensitivity) {
    return SodiumUpdateCameraOrbital(camera, input, lookSensitivity);
}
inline void beginMode3D(Camera3D camera) {
    SodiumBeginMode3D(camera);
}
inline void endMode3D() {
    SodiumEndMode3D();
}
inline void drawCube(Vec3 center, float width, float height, float length, Color color) {
    SodiumDrawCube(center, width, height, length, color);
}
inline void drawCubeWires(Vec3 center, float width, float height, float length, Color color) {
    SodiumDrawCubeWires(center, width, height, length, color);
}
inline void drawCubeV(Vec3 center, Vec3 size, Color color) {
    SodiumDrawCubeV(center, size, color);
}
inline void drawCubeWiresV(Vec3 center, Vec3 size, Color color) {
    SodiumDrawCubeWiresV(center, size, color);
}
inline void drawSphere(Vec3 center, float radius, Color color) {
    SodiumDrawSphere(center, radius, color);
}
inline void drawSphereWires(Vec3 center, float radius, int rings, int segments, Color color) {
    SodiumDrawSphereWires(center, radius, rings, segments, color);
}
inline void drawCylinder(Vec3 position, float radiusTop, float radiusBottom, float height,
                         int slices, Color color) {
    SodiumDrawCylinder(position, radiusTop, radiusBottom, height, slices, color);
}
inline void drawCone(Vec3 position, float radius, float height, int slices, Color color) {
    SodiumDrawCone(position, radius, height, slices, color);
}
inline void drawTorus(Vec3 center, float radius, float size, int rings, int slices,
                      Color color) {
    SodiumDrawTorus(center, radius, size, rings, slices, color);
}
inline void drawEllipsoid(Vec3 center, float radiusX, float radiusY, float radiusZ,
                          Color color) {
    SodiumDrawEllipsoid(center, radiusX, radiusY, radiusZ, color);
}
inline void drawCapsule(Vec3 start, Vec3 end, float radius, int rings, int slices,
                        Color color) {
    SodiumDrawCapsule(start, end, radius, rings, slices, color);
}
inline void drawTriangle3D(Vec3 a, Vec3 b, Vec3 c, Color color) {
    SodiumDrawTriangle3D(a, b, c, color);
}
inline void drawTriangleStrip3D(const Vec3* points, int count, Color color) {
    SodiumDrawTriangleStrip3D(points, count, color);
}
inline void drawGrid(int slices, float spacing) {
    SodiumDrawGrid(slices, spacing);
}
inline void drawLine3D(Vec3 start, Vec3 end, Color color) {
    SodiumDrawLine3D(start, end, color);
}
inline void drawPoint3D(Vec3 position, Color color) {
    SodiumDrawPoint3D(position, color);
}
inline void drawBoundingBox(BoundingBox box, Color color) {
    SodiumDrawBoundingBox(box, color);
}
inline bool setLightDirection3D(Vec3 direction) {
    return SodiumSetLightDirection3D(direction) != 0;
}
inline Vec3 lightDirection3D() {
    return SodiumGetLightDirection3D();
}
inline bool setLightAmbient3D(float ambient) {
    return SodiumSetLightAmbient3D(ambient) != 0;
}
inline float lightAmbient3D() {
    return SodiumGetLightAmbient3D();
}
inline bool setLightEnabled3D(bool enabled) {
    return SodiumSetLightEnabled3D(enabled ? 1 : 0) != 0;
}
inline bool isLightEnabled3D() {
    return SodiumIsLightEnabled3D() != 0;
}
inline void resetLight3D() {
    SodiumResetLight3D();
}
inline void drawPlane3D(Vec3 center, Vec2 size, Texture texture, Color tint) {
    SodiumDrawPlane3D(center, size, texture, tint);
}
inline void drawBillboard(Camera3D camera, Texture texture, Vec3 position, float size,
                          Color tint) {
    SodiumDrawBillboard(camera, texture, position, size, tint);
}
inline Ray3D getScreenToWorldRay(Vec2 position, Camera3D camera) {
    return SodiumGetScreenToWorldRay(position, camera);
}
inline bool ray3DSphereHit(Ray3D ray, Vec3 center, float radius, float* distance) {
    return SodiumRay3DSphereHit(ray, center, radius, distance) != 0;
}
inline bool ray3DPlaneHit(Ray3D ray, Vec3 planePosition, Vec3 planeNormal,
                          float* distance) {
    return SodiumRay3DPlaneHit(ray, planePosition, planeNormal, distance) != 0;
}
inline bool ray3DBoxHit(Ray3D ray, BoundingBox box, float* distance) {
    return SodiumRay3DBoxHit(ray, box, distance) != 0;
}
inline bool ray3DTriangleHit(Ray3D ray, Vec3 a, Vec3 b, Vec3 c, float* distance) {
    return SodiumRay3DTriangleHit(ray, a, b, c, distance) != 0;
}
inline bool ray3DQuadHit(Ray3D ray, Vec3 a, Vec3 b, Vec3 c, Vec3 d, float* distance) {
    return SodiumRay3DQuadHit(ray, a, b, c, d, distance) != 0;
}
inline bool ray3DModelHit(Ray3D ray, Model model, float* distance) {
    return SodiumRay3DModelHit(ray, model, distance) != 0;
}
inline Mesh genMeshCube(float width, float height, float length) {
    return SodiumGenMeshCube(width, height, length);
}
inline Mesh genMeshSphere(float radius, int rings, int slices) {
    return SodiumGenMeshSphere(radius, rings, slices);
}
inline Mesh genMeshCylinder(float radius, float height, int slices) {
    return SodiumGenMeshCylinder(radius, height, slices);
}
inline Mesh genMeshCone(float radius, float height, int slices) {
    return SodiumGenMeshCone(radius, height, slices);
}
inline Mesh genMeshTorus(float radius, float size, int rings, int slices) {
    return SodiumGenMeshTorus(radius, size, rings, slices);
}
inline Mesh genMeshPlane(float width, float length, int resX, int resZ) {
    return SodiumGenMeshPlane(width, length, resX, resZ);
}
inline Mesh genMeshHeightmap(Image heightmap, Vec3 size) {
    return SodiumGenMeshHeightmap(heightmap, size);
}
inline Mesh genMeshCubicmap(Image cubicmap, Vec3 cubeSize) {
    return SodiumGenMeshCubicmap(cubicmap, cubeSize);
}
inline Mesh genMeshPoly(int sides, float radius) {
    return SodiumGenMeshPoly(sides, radius);
}
inline void unloadMesh(Mesh* mesh) {
    SodiumUnloadMesh(mesh);
}
inline bool genMeshTangents(Mesh* mesh) {
    return SodiumGenMeshTangents(mesh) != 0;
}
inline BoundingBox meshBoundingBox(Mesh mesh) {
    return SodiumGetMeshBoundingBox(mesh);
}
inline Model loadModelFromMesh(Mesh mesh) {
    return SodiumLoadModelFromMesh(mesh);
}
inline bool uploadMesh(Model model, Mesh mesh) {
    return SodiumUploadMesh(model, mesh) != 0;
}
inline bool uploadMeshIndex(Model model, int mesh, Mesh source) {
    return SodiumUploadMeshIndex(model, mesh, source) != 0;
}
inline bool exportMesh(Mesh mesh, const char* fileName) {
    return SodiumExportMesh(mesh, fileName) != 0;
}
inline Model loadModel(const char* fileName) {
    return SodiumLoadModel(fileName);
}
inline void unloadModel(Model model) {
    SodiumUnloadModel(model);
}
inline bool isModelReady(Model model) {
    return SodiumIsModelReady(model) != 0;
}
inline BoundingBox modelBoundingBox(Model model) {
    return SodiumGetModelBoundingBox(model);
}
inline Material loadMaterialDefault() {
    return SodiumLoadMaterialDefault();
}
inline int modelMaterialCount(Model model) {
    return SodiumGetModelMaterialCount(model);
}
inline Material modelMaterial(Model model, int material) {
    return SodiumGetModelMaterial(model, material);
}
inline int addModelMaterial(Model model, Material material) {
    return SodiumAddModelMaterial(model, material);
}
inline bool setModelMaterial(Model model, int material, Material value) {
    return SodiumSetModelMaterial(model, material, value) != 0;
}
inline bool setModelMeshMaterial(Model model, int mesh, int material) {
    return SodiumSetModelMeshMaterial(model, mesh, material) != 0;
}
inline int modelMeshCount(Model model) {
    return SodiumGetModelMeshCount(model);
}
inline int modelSkinCount(Model model) {
    return SodiumGetModelSkinCount(model);
}
inline int modelJointCount(Model model, int skin) {
    return SodiumGetModelJointCount(model, skin);
}
inline int modelAnimationCount(Model model) {
    return SodiumGetModelAnimationCount(model);
}
inline float modelClipLength(Model model, int animation) {
    return SodiumGetModelClipLength(model, animation);
}
inline bool updateModelAnimation(Model model, int animation, float time) {
    return SodiumUpdateModelAnimation(model, animation, time) != 0;
}
inline void resetModelAnimation(Model model) {
    SodiumResetModelAnimation(model);
}
inline int modelMorphTargetCount(Model model, int mesh) {
    return SodiumGetModelMorphTargetCount(model, mesh);
}
inline float modelMorphWeight(Model model, int mesh, int target) {
    return SodiumGetModelMorphWeight(model, mesh, target);
}
inline bool setModelMorphWeight(Model model, int mesh, int target, float weight) {
    return SodiumSetModelMorphWeight(model, mesh, target, weight) != 0;
}
inline void setModelMeshTint(Model model, int mesh, Color tint) {
    SodiumSetModelMeshTint(model, mesh, tint);
}
inline void setModelMeshSpecular(Model model, int mesh, Color specular, float shininess) {
    SodiumSetModelMeshSpecular(model, mesh, specular, shininess);
}
inline void drawModel(Model model, Vec3 position, float scale, Color tint) {
    SodiumDrawModel(model, position, scale, tint);
}
inline void drawModelEx(Model model, Vec3 position, Vec3 axis, float angle, float scale,
                        Color tint) {
    SodiumDrawModelEx(model, position, axis, angle, scale, tint);
}
inline void drawModelInstanced(Model model, const Instance3D* instances, int count) {
    SodiumDrawModelInstanced(model, instances, count);
}
inline ModelAnimation loadModelAnimation(const char* fileName, Model model) {
    return SodiumLoadModelAnimation(fileName, model);
}
inline void unloadModelAnimation(ModelAnimation animation) {
    SodiumUnloadModelAnimation(animation);
}
inline float modelAnimationLength(ModelAnimation animation) {
    return SodiumGetModelAnimationLength(animation);
}
inline void drawModelAnimated(Model model, ModelAnimation animation, float time, Vec3 position,
                              Vec3 axis, float angle, float scale, Color tint) {
    SodiumDrawModelAnimated(model, animation, time, position, axis, angle, scale, tint);
}
inline bool rectsOverlap(Rectangle a, Rectangle b) {
    return SodiumRectsOverlap(a, b) != 0;
}
inline bool circlesOverlap(Vec2 a, float radiusA, Vec2 b, float radiusB) {
    return SodiumCirclesOverlap(a, radiusA, b, radiusB) != 0;
}
inline bool circleRectangleOverlap(Vec2 center, float radius, Rectangle rectangle) {
    return SodiumCircleRectangleOverlap(center, radius, rectangle) != 0;
}
inline bool pointInRectangle(Vec2 point, Rectangle rectangle) {
    return SodiumPointInRectangle(point, rectangle) != 0;
}
inline bool pointInCircle(Vec2 point, Vec2 center, float radius) {
    return SodiumPointInCircle(point, center, radius) != 0;
}
inline bool pointInTriangle(Vec2 point, Vec2 a, Vec2 b, Vec2 c) {
    return SodiumPointInTriangle(point, a, b, c) != 0;
}
inline bool pointNearLine(Vec2 point, Vec2 start, Vec2 end, float threshold) {
    return SodiumPointNearLine(point, start, end, threshold) != 0;
}
inline Rectangle collisionRectangle(Rectangle a, Rectangle b) {
    return SodiumGetCollisionRectangle(a, b);
}
inline bool rayRectangleHit(Ray ray, Rectangle rectangle, float* distance) {
    return SodiumRayRectangleHit(ray, rectangle, distance) != 0;
}
inline bool rayCircleHit(Ray ray, Vec2 center, float radius, float* distance) {
    return SodiumRayCircleHit(ray, center, radius, distance) != 0;
}
inline bool segmentRectangleHit(Vec2 start, Vec2 end, Rectangle rectangle, float* fraction) {
    return SodiumSegmentRectangleHit(start, end, rectangle, fraction) != 0;
}
inline bool segmentCircleHit(Vec2 start, Vec2 end, Vec2 center, float radius, float* fraction) {
    return SodiumSegmentCircleHit(start, end, center, radius, fraction) != 0;
}
inline bool collisionLayersMatch(CollisionLayer a, CollisionLayer b) {
    return SodiumCollisionLayersMatch(a, b) != 0;
}
inline bool collisionBodiesOverlap(const CollisionBody* a, const CollisionBody* b) {
    return SodiumCollisionBodiesOverlap(a, b) != 0;
}
inline SpatialGrid* createSpatialGrid(Rectangle bounds, int columns, int rows) {
    return SodiumCreateSpatialGrid(bounds, columns, rows);
}
inline void destroySpatialGrid(SpatialGrid* grid) {
    SodiumDestroySpatialGrid(grid);
}
inline void clearSpatialGrid(SpatialGrid* grid) {
    SodiumClearSpatialGrid(grid);
}
inline int insertSpatialItem(SpatialGrid* grid, Rectangle rectangle, int id) {
    return SodiumInsertSpatialItem(grid, rectangle, id);
}
inline int spatialItemCount(const SpatialGrid* grid) {
    return SodiumGetSpatialItemCount(grid);
}
inline bool spatialItem(const SpatialGrid* grid, int index, Rectangle* rectangle, int* id) {
    return SodiumGetSpatialItem(grid, index, rectangle, id) != 0;
}
inline int querySpatialGrid(const SpatialGrid* grid, Rectangle area, int* items, int capacity) {
    return SodiumQuerySpatialGrid(grid, area, items, capacity);
}
inline int querySpatialCircle(const SpatialGrid* grid, Vec2 center, float radius, int* items,
                              int capacity) {
    return SodiumQuerySpatialCircle(grid, center, radius, items, capacity);
}
inline float degreesToRadians(float degrees) {
    return SodiumDegreesToRadians(degrees);
}
inline float radiansToDegrees(float radians) {
    return SodiumRadiansToDegrees(radians);
}
inline float clamp(float value, float min, float max) {
    return SodiumClamp(value, min, max);
}
inline float normalize(float value, float start, float end) {
    return SodiumNormalize(value, start, end);
}
inline float remap(float value, float inMin, float inMax, float outMin, float outMax) {
    return SodiumRemap(value, inMin, inMax, outMin, outMax);
}
inline float wrap(float value, float min, float max) {
    return SodiumWrap(value, min, max);
}
inline bool floatEquals(float a, float b) {
    return SodiumFloatEquals(a, b) != 0;
}
inline Vec2 vec2Add(Vec2 a, Vec2 b) {
    return SodiumVec2Add(a, b);
}
inline Vec2 vec2Subtract(Vec2 a, Vec2 b) {
    return SodiumVec2Subtract(a, b);
}
inline Vec2 vec2Scale(Vec2 v, float scale) {
    return SodiumVec2Scale(v, scale);
}
inline Vec2 vec2Multiply(Vec2 a, Vec2 b) {
    return SodiumVec2Multiply(a, b);
}
inline Vec2 vec2Negate(Vec2 v) {
    return SodiumVec2Negate(v);
}
inline float vec2Dot(Vec2 a, Vec2 b) {
    return SodiumVec2Dot(a, b);
}
inline float vec2Length(Vec2 v) {
    return SodiumVec2Length(v);
}
inline float vec2LengthSquared(Vec2 v) {
    return SodiumVec2LengthSquared(v);
}
inline float vec2Distance(Vec2 a, Vec2 b) {
    return SodiumVec2Distance(a, b);
}
inline Vec2 vec2Normalize(Vec2 v) {
    return SodiumVec2Normalize(v);
}
inline Vec2 vec2Reflect(Vec2 v, Vec2 normal) {
    return SodiumVec2Reflect(v, normal);
}
inline Vec2 vec2Min(Vec2 a, Vec2 b) {
    return SodiumVec2Min(a, b);
}
inline Vec2 vec2Max(Vec2 a, Vec2 b) {
    return SodiumVec2Max(a, b);
}
inline Vec2 vec2MoveTowards(Vec2 from, Vec2 to, float maxDistance) {
    return SodiumVec2MoveTowards(from, to, maxDistance);
}
inline Vec2 vec2Rotate(Vec2 v, float angle) {
    return SodiumVec2Rotate(v, angle);
}
inline float vec2LineAngle(Vec2 start, Vec2 end) {
    return SodiumVec2LineAngle(start, end);
}
inline Vec2 vec2Transform(Vec2 v, Matrix matrix) {
    return SodiumVec2Transform(v, matrix);
}
inline Vec3 vec3Add(Vec3 a, Vec3 b) {
    return SodiumVec3Add(a, b);
}
inline Vec3 vec3Subtract(Vec3 a, Vec3 b) {
    return SodiumVec3Subtract(a, b);
}
inline Vec3 vec3Scale(Vec3 v, float scale) {
    return SodiumVec3Scale(v, scale);
}
inline Vec3 vec3Multiply(Vec3 a, Vec3 b) {
    return SodiumVec3Multiply(a, b);
}
inline Vec3 vec3Negate(Vec3 v) {
    return SodiumVec3Negate(v);
}
inline float vec3Dot(Vec3 a, Vec3 b) {
    return SodiumVec3Dot(a, b);
}
inline Vec3 vec3Cross(Vec3 a, Vec3 b) {
    return SodiumVec3Cross(a, b);
}
inline float vec3Length(Vec3 v) {
    return SodiumVec3Length(v);
}
inline float vec3LengthSquared(Vec3 v) {
    return SodiumVec3LengthSquared(v);
}
inline float vec3Distance(Vec3 a, Vec3 b) {
    return SodiumVec3Distance(a, b);
}
inline Vec3 vec3Normalize(Vec3 v) {
    return SodiumVec3Normalize(v);
}
inline Vec3 vec3Lerp(Vec3 from, Vec3 to, float amount) {
    return SodiumVec3Lerp(from, to, amount);
}
inline Vec3 vec3Reflect(Vec3 v, Vec3 normal) {
    return SodiumVec3Reflect(v, normal);
}
inline Vec3 vec3Min(Vec3 a, Vec3 b) {
    return SodiumVec3Min(a, b);
}
inline Vec3 vec3Max(Vec3 a, Vec3 b) {
    return SodiumVec3Max(a, b);
}
inline Vec3 vec3MoveTowards(Vec3 from, Vec3 to, float maxDistance) {
    return SodiumVec3MoveTowards(from, to, maxDistance);
}
inline Vec3 vec3Perpendicular(Vec3 v) {
    return SodiumVec3Perpendicular(v);
}
inline void vec3OrthoNormalize(Vec3* v1, Vec3* v2) {
    SodiumVec3OrthoNormalize(v1, v2);
}
inline Vec3 vec3Transform(Vec3 v, Matrix matrix) {
    return SodiumVec3Transform(v, matrix);
}
inline Vec3 vec3RotateByQuaternion(Vec3 v, Quaternion q) {
    return SodiumVec3RotateByQuaternion(v, q);
}
inline Vec4 vec4Add(Vec4 a, Vec4 b) {
    return SodiumVec4Add(a, b);
}
inline Vec4 vec4Subtract(Vec4 a, Vec4 b) {
    return SodiumVec4Subtract(a, b);
}
inline Vec4 vec4Scale(Vec4 v, float scale) {
    return SodiumVec4Scale(v, scale);
}
inline Vec4 vec4Multiply(Vec4 a, Vec4 b) {
    return SodiumVec4Multiply(a, b);
}
inline Vec4 vec4Negate(Vec4 v) {
    return SodiumVec4Negate(v);
}
inline float vec4Dot(Vec4 a, Vec4 b) {
    return SodiumVec4Dot(a, b);
}
inline float vec4Length(Vec4 v) {
    return SodiumVec4Length(v);
}
inline float vec4LengthSquared(Vec4 v) {
    return SodiumVec4LengthSquared(v);
}
inline float vec4Distance(Vec4 a, Vec4 b) {
    return SodiumVec4Distance(a, b);
}
inline Vec4 vec4Normalize(Vec4 v) {
    return SodiumVec4Normalize(v);
}
inline Vec4 vec4Lerp(Vec4 from, Vec4 to, float amount) {
    return SodiumVec4Lerp(from, to, amount);
}
inline Vec4 vec4MoveTowards(Vec4 from, Vec4 to, float maxDistance) {
    return SodiumVec4MoveTowards(from, to, maxDistance);
}
inline Quaternion quaternionIdentity() {
    return SodiumQuaternionIdentity();
}
inline Quaternion quaternionAdd(Quaternion a, Quaternion b) {
    return SodiumQuaternionAdd(a, b);
}
inline Quaternion quaternionSubtract(Quaternion a, Quaternion b) {
    return SodiumQuaternionSubtract(a, b);
}
inline Quaternion quaternionScale(Quaternion q, float scale) {
    return SodiumQuaternionScale(q, scale);
}
inline Quaternion quaternionMultiply(Quaternion a, Quaternion b) {
    return SodiumQuaternionMultiply(a, b);
}
inline float quaternionLength(Quaternion q) {
    return SodiumQuaternionLength(q);
}
inline Quaternion quaternionNormalize(Quaternion q) {
    return SodiumQuaternionNormalize(q);
}
inline Quaternion quaternionInvert(Quaternion q) {
    return SodiumQuaternionInvert(q);
}
inline Quaternion quaternionLerp(Quaternion from, Quaternion to, float amount) {
    return SodiumQuaternionLerp(from, to, amount);
}
inline Quaternion quaternionNlerp(Quaternion from, Quaternion to, float amount) {
    return SodiumQuaternionNlerp(from, to, amount);
}
inline Quaternion quaternionSlerp(Quaternion from, Quaternion to, float amount) {
    return SodiumQuaternionSlerp(from, to, amount);
}
inline Quaternion quaternionFromAxisAngle(Vec3 axis, float angle) {
    return SodiumQuaternionFromAxisAngle(axis, angle);
}
inline Quaternion quaternionFromEuler(float pitch, float yaw, float roll) {
    return SodiumQuaternionFromEuler(pitch, yaw, roll);
}
inline Quaternion quaternionFromMatrix(Matrix matrix) {
    return SodiumQuaternionFromMatrix(matrix);
}
inline Matrix quaternionToMatrix(Quaternion q) {
    return SodiumQuaternionToMatrix(q);
}
inline Vec3 quaternionToEuler(Quaternion q) {
    return SodiumQuaternionToEuler(q);
}
inline Vec3 quaternionTransform(Quaternion q, Vec3 v) {
    return SodiumQuaternionTransform(q, v);
}
inline Matrix matrixIdentity() {
    return SodiumMatrixIdentity();
}
inline Matrix matrixTranslate(float x, float y, float z) {
    return SodiumMatrixTranslate(x, y, z);
}
inline Matrix matrixRotate(Vec3 axis, float angle) {
    return SodiumMatrixRotate(axis, angle);
}
inline Matrix matrixRotateX(float angle) {
    return SodiumMatrixRotateX(angle);
}
inline Matrix matrixRotateY(float angle) {
    return SodiumMatrixRotateY(angle);
}
inline Matrix matrixRotateZ(float angle) {
    return SodiumMatrixRotateZ(angle);
}
inline Matrix matrixRotateXYZ(Vec3 angles) {
    return SodiumMatrixRotateXYZ(angles);
}
inline Matrix matrixRotateZYX(Vec3 angles) {
    return SodiumMatrixRotateZYX(angles);
}
inline Matrix matrixScale(float x, float y, float z) {
    return SodiumMatrixScale(x, y, z);
}
inline Matrix matrixMultiply(Matrix left, Matrix right) {
    return SodiumMatrixMultiply(left, right);
}
inline float matrixDeterminant(Matrix matrix) {
    return SodiumMatrixDeterminant(matrix);
}
inline float matrixTrace(Matrix matrix) {
    return SodiumMatrixTrace(matrix);
}
inline Matrix matrixTranspose(Matrix matrix) {
    return SodiumMatrixTranspose(matrix);
}
inline Matrix matrixInvert(Matrix matrix) {
    return SodiumMatrixInvert(matrix);
}
inline bool matrixDecompose(Matrix matrix, Vec3* translation, Quaternion* rotation, Vec3* scale) {
    return SodiumMatrixDecompose(matrix, translation, rotation, scale) != 0;
}
inline Float16 matrixToFloatV(Matrix matrix) {
    return SodiumMatrixToFloatV(matrix);
}
inline Matrix matrixFromFloatV(Float16 value) {
    return SodiumMatrixFromFloatV(value);
}
inline Matrix matrixLookAt(Vec3 eye, Vec3 target, Vec3 up) {
    return SodiumMatrixLookAt(eye, target, up);
}
inline Matrix matrixPerspective(float fovy, float aspect, float nearPlane, float farPlane) {
    return SodiumMatrixPerspective(fovy, aspect, nearPlane, farPlane);
}
inline Matrix matrixOrthographic(float width, float height, float nearPlane, float farPlane) {
    return SodiumMatrixOrthographic(width, height, nearPlane, farPlane);
}
inline float lerp(float from, float to, float amount) {
    return SodiumLerp(from, to, amount);
}
inline Vec2 lerpVec2(Vec2 from, Vec2 to, float amount) {
    return SodiumLerpVec2(from, to, amount);
}
inline float easeValue(Ease ease, float t) {
    return SodiumEaseValue(ease, t);
}
inline void startTween(Tween* tween, float from, float to, float duration, Ease ease) {
    SodiumStartTween(tween, from, to, duration, ease);
}
inline float updateTween(Tween* tween, float deltaTime) {
    return SodiumUpdateTween(tween, deltaTime);
}
inline float tweenValue(const Tween* tween) {
    return SodiumGetTweenValue(tween);
}
inline bool isTweenDone(const Tween* tween) {
    return SodiumIsTweenDone(tween) != 0;
}
inline void startVec2Tween(Vec2Tween* tween, Vec2 from, Vec2 to, float duration, Ease ease) {
    SodiumStartVec2Tween(tween, from, to, duration, ease);
}
inline Vec2 updateVec2Tween(Vec2Tween* tween, float deltaTime) {
    return SodiumUpdateVec2Tween(tween, deltaTime);
}
inline Vec2 vec2TweenValue(const Vec2Tween* tween) {
    return SodiumGetVec2TweenValue(tween);
}
inline bool isVec2TweenDone(const Vec2Tween* tween) {
    return SodiumIsVec2TweenDone(tween) != 0;
}
inline void startTimer(Timer* timer, double duration, bool repeating) {
    SodiumStartTimer(timer, duration, repeating ? 1 : 0);
}
inline void stopTimer(Timer* timer) {
    SodiumStopTimer(timer);
}
inline void updateTimer(Timer* timer, double deltaTime) {
    SodiumUpdateTimer(timer, deltaTime);
}
inline bool isTimerRunning(const Timer* timer) {
    return SodiumIsTimerRunning(timer) != 0;
}
inline bool isTimerDone(const Timer* timer) {
    return SodiumIsTimerDone(timer) != 0;
}
inline double timerProgress(const Timer* timer) {
    return SodiumGetTimerProgress(timer);
}
inline double timerRemaining(const Timer* timer) {
    return SodiumGetTimerRemaining(timer);
}
inline void setBlendMode(BlendMode mode) {
    SodiumSetBlendMode(mode);
}
inline void setBlendMode3D(BlendMode mode) {
    SodiumSetBlendMode3D(mode);
}
inline BlendMode blendMode3D() {
    return SodiumGetBlendMode3D();
}
inline void setDepthTest3D(bool enabled) {
    SodiumSetDepthTest3D(enabled ? 1 : 0);
}
inline bool depthTest3D() {
    return SodiumIsDepthTest3D() != 0;
}
inline void setDepthWrite3D(bool enabled) {
    SodiumSetDepthWrite3D(enabled ? 1 : 0);
}
inline bool depthWrite3D() {
    return SodiumIsDepthWrite3D() != 0;
}
inline void setCullMode3D(CullMode3D mode) {
    SodiumSetCullMode3D(mode);
}
inline CullMode3D cullMode3D() {
    return SodiumGetCullMode3D();
}
inline void resetRenderState3D() {
    SodiumResetRenderState3D();
}
inline void setMSAA(int samples) {
    SodiumSetMSAA(samples);
}
inline bool takeScreenshot(const char* fileName) {
    return SodiumTakeScreenshot(fileName) != 0;
}
inline bool saveImage(const char* fileName, int width, int height, PixelFormat format,
                      const void* pixels) {
    return SodiumSaveImage(fileName, width, height, format, pixels) != 0;
}

inline RenderTarget loadRenderTarget(int width, int height) {
    return SodiumLoadRenderTarget(width, height);
}
inline RenderTarget loadRenderTargetEx(const RenderTargetDesc& desc) {
    return SodiumLoadRenderTargetEx(&desc);
}
inline RenderTarget loadRenderTargetDepth(int width, int height) {
    return SodiumLoadRenderTargetDepth(width, height);
}
inline void unloadRenderTarget(RenderTarget target) {
    SodiumUnloadRenderTarget(target);
}
inline bool resizeRenderTarget(RenderTarget target, int width, int height) {
    return SodiumResizeRenderTarget(target, width, height) != 0;
}
inline Texture renderTargetTexture(RenderTarget target) {
    return SodiumRenderTargetTexture(target);
}
inline int renderTargetColorCount(RenderTarget target) {
    return SodiumRenderTargetColorCount(target);
}
inline Texture renderTargetColorTexture(RenderTarget target, int color) {
    return SodiumRenderTargetColorTexture(target, color);
}
inline Texture renderTargetDepthTexture(RenderTarget target) {
    return SodiumRenderTargetDepthTexture(target);
}
inline void beginRenderTarget(RenderTarget target) {
    SodiumBeginRenderTarget(target);
}
inline void beginRenderTarget(RenderTarget target, PassOptions options) {
    SodiumBeginRenderTargetEx(target, options);
}
inline void endRenderTarget() {
    SodiumEndRenderTarget();
}

inline void drawText(const char* text, float x, float y, float size, Color color) {
    SodiumDrawText(text, x, y, size, color);
}
inline Vec2 measureText(const char* text, float size) {
    return SodiumMeasureText(text, size);
}
inline void setTextLineSpacing(int spacing) {
    SodiumSetTextLineSpacing(spacing);
}
inline Font loadFont(const char* fileName, int pixelSize) {
    return SodiumLoadFont(fileName, pixelSize);
}
inline Font loadFontFromMemory(const unsigned char* data, int dataSize, int pixelSize) {
    return SodiumLoadFontFromMemory(data, dataSize, pixelSize);
}
inline Font loadFontCodepoints(const char* fileName, int pixelSize, const int* codepoints,
                               int count) {
    return SodiumLoadFontCodepoints(fileName, pixelSize, codepoints, count);
}
inline bool reloadFont(Font font, const char* fileName, int pixelSize) {
    return SodiumReloadFont(font, fileName, pixelSize) != 0;
}
inline Texture fontTexture(Font font) {
    return SodiumFontTexture(font);
}
inline int glyphIndex(Font font, int codepoint) {
    return SodiumGetGlyphIndex(font, codepoint);
}
inline void unloadFont(Font font) {
    SodiumUnloadFont(font);
}
inline void drawTextFont(Font font, const char* text, float x, float y, Color color) {
    SodiumDrawTextFont(font, text, x, y, color);
}
inline void drawFPS(int x, int y) {
    SodiumDrawFPS(x, y);
}
inline void drawTextCodepoint(Font font, int codepoint, Vec2 position, float size,
                              Color color) {
    SodiumDrawTextCodepoint(font, codepoint, position, size, color);
}
inline void drawTextCodepoints(Font font, const int* codepoints, int count, Vec2 position,
                               float size, Color color) {
    SodiumDrawTextCodepoints(font, codepoints, count, position, size, color);
}
inline Vec2 measureTextFont(Font font, const char* text) {
    return SodiumMeasureTextFont(font, text);
}
inline void drawTextStyle(const char* text, float x, float y, TextStyle style, Color color) {
    SodiumDrawTextStyle(text, x, y, style, color);
}
inline Vec2 measureTextStyle(const char* text, TextStyle style) {
    return SodiumMeasureTextStyle(text, style);
}
inline void drawTextFontStyle(Font font, const char* text, float x, float y, TextStyle style,
                              Color color) {
    SodiumDrawTextFontStyle(font, text, x, y, style, color);
}
inline Vec2 measureTextFontStyle(Font font, const char* text, TextStyle style) {
    return SodiumMeasureTextFontStyle(font, text, style);
}
inline int wrapText(const char* text, float size, float maxWidth, char* buffer, int capacity) {
    return SodiumWrapText(text, size, maxWidth, buffer, capacity);
}
inline int wrapTextFont(Font font, const char* text, float maxWidth, char* buffer,
                        int capacity) {
    return SodiumWrapTextFont(font, text, maxWidth, buffer, capacity);
}
inline char* textToUpper(const char* text) {
    return SodiumTextToUpper(text);
}
inline char* textToLower(const char* text) {
    return SodiumTextToLower(text);
}
inline int textToInteger(const char* text) {
    return SodiumTextToInteger(text);
}
inline float textToFloat(const char* text) {
    return SodiumTextToFloat(text);
}
inline char* textSubtext(const char* text, int position, int length) {
    return SodiumTextSubtext(text, position, length);
}
inline int textFindIndex(const char* text, const char* find) {
    return SodiumTextFindIndex(text, find);
}
inline char* textReplace(const char* text, const char* replace, const char* by) {
    return SodiumTextReplace(text, replace, by);
}
inline char* textJoin(const char* const* textList, int count, const char* delimiter) {
    return SodiumTextJoin(textList, count, delimiter);
}
inline char** textSplit(const char* text, char delimiter, int* count) {
    return SodiumTextSplit(text, delimiter, count);
}
inline void textSplitFree(char** list, int count) {
    SodiumTextSplitFree(list, count);
}
inline int textLength(const char* text) {
    return SodiumTextLength(text);
}
inline bool textIsEqual(const char* first, const char* second) {
    return SodiumTextIsEqual(first, second) != 0;
}
inline char* textFormat(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char* result = SodiumTextFormatV(format, args);
    va_end(args);
    return result;
}
inline void textAppend(char* text, const char* append, int* position) {
    SodiumTextAppend(text, append, position);
}
inline char* textToPascal(const char* text) {
    return SodiumTextToPascal(text);
}
inline char* textToCamel(const char* text) {
    return SodiumTextToCamel(text);
}
inline char* textToSnake(const char* text) {
    return SodiumTextToSnake(text);
}
inline int codepointCount(const char* text) {
    return SodiumGetCodepointCount(text);
}
inline int getCodepoint(const char* text, int* codepointSize) {
    return SodiumGetCodepoint(text, codepointSize);
}
inline int getCodepointNext(const char* text, int* codepointSize) {
    return SodiumGetCodepointNext(text, codepointSize);
}
inline int getCodepointPrevious(const char* text, int* codepointSize) {
    return SodiumGetCodepointPrevious(text, codepointSize);
}
inline const char* codepointToUTF8(int codepoint, int* utf8Size) {
    return SodiumCodepointToUTF8(codepoint, utf8Size);
}
inline char* textCodepointsToUTF8(const int* codepoints, int count) {
    return SodiumTextCodepointsToUTF8(codepoints, count);
}
inline int* loadCodepoints(const char* text, int* count) {
    return SodiumLoadCodepoints(text, count);
}
inline void unloadCodepoints(int* codepoints) {
    SodiumUnloadCodepoints(codepoints);
}
inline Shader loadShader(const char* fragmentCode, const char* vertexCode = nullptr) {
    return SodiumLoadShader(fragmentCode, vertexCode);
}
inline Shader loadShader3D(const char* fragmentCode, const char* vertexCode = nullptr) {
    return SodiumLoadShader3D(fragmentCode, vertexCode);
}
inline void unloadShader(Shader shader) {
    SodiumUnloadShader(shader);
}
inline void beginShaderMode(Shader shader) {
    SodiumBeginShaderMode(shader);
}
inline void endShaderMode() {
    SodiumEndShaderMode();
}
inline void beginShaderMode3D(Shader shader) {
    SodiumBeginShaderMode3D(shader);
}
inline void endShaderMode3D() {
    SodiumEndShaderMode3D();
}
inline void setShaderValue(Shader shader, int slot, float x, float y, float z, float w) {
    SodiumSetShaderValue(shader, slot, x, y, z, w);
}
inline bool setShaderTexture(Shader shader, int slot, Texture texture) {
    return SodiumSetShaderTexture(shader, slot, texture) != 0;
}
inline bool isMeshShaderSupported() {
    return SodiumIsMeshShaderSupported() != 0;
}
inline Shader loadMeshShader(const char* meshCode, const char* fragmentCode) {
    return SodiumLoadMeshShader(meshCode, fragmentCode);
}
inline void drawMeshShaderTasks(Shader shader, Texture texture, int groupsX, int groupsY,
                                int groupsZ) {
    SodiumDrawMeshShaderTasks(shader, texture, groupsX, groupsY, groupsZ);
}
inline ComputeShader loadComputeShader(const char* code) {
    return SodiumLoadComputeShader(code);
}
inline void unloadComputeShader(ComputeShader shader) {
    SodiumUnloadComputeShader(shader);
}
inline StorageBuffer loadStorageBuffer(int size, const void* data = nullptr) {
    return SodiumLoadStorageBuffer(size, data);
}
inline void unloadStorageBuffer(StorageBuffer buffer) {
    SodiumUnloadStorageBuffer(buffer);
}
inline bool updateStorageBuffer(StorageBuffer buffer, const void* data, int size) {
    return SodiumUpdateStorageBuffer(buffer, data, size) != 0;
}
inline bool readStorageBuffer(StorageBuffer buffer, void* data, int size) {
    return SodiumReadStorageBuffer(buffer, data, size) != 0;
}
inline bool bindComputeStorageBuffer(ComputeShader shader, int slot, StorageBuffer buffer) {
    return SodiumBindComputeStorageBuffer(shader, slot, buffer) != 0;
}
inline bool setComputeValue(ComputeShader shader, int slot, float x, float y, float z,
                            float w) {
    return SodiumSetComputeValue(shader, slot, x, y, z, w) != 0;
}
inline bool dispatchCompute(ComputeShader shader, int groupsX, int groupsY = 1,
                            int groupsZ = 1) {
    return SodiumDispatchCompute(shader, groupsX, groupsY, groupsZ) != 0;
}

inline bool isKeyDown(Key key) {
    return SodiumIsKeyDown(key) != 0;
}
inline bool isKeyPressed(Key key) {
    return SodiumIsKeyPressed(key) != 0;
}
inline bool isKeyReleased(Key key) {
    return SodiumIsKeyReleased(key) != 0;
}
inline Key keyPressed() {
    return SodiumGetKeyPressed();
}
inline bool isMouseButtonDown(MouseButton button) {
    return SodiumIsMouseButtonDown(button) != 0;
}
inline bool isMouseButtonPressed(MouseButton button) {
    return SodiumIsMouseButtonPressed(button) != 0;
}
inline bool isMouseButtonReleased(MouseButton button) {
    return SodiumIsMouseButtonReleased(button) != 0;
}
inline float mouseWheel() {
    return SodiumGetMouseWheel();
}
inline Vec2 mouseDelta() {
    return SodiumGetMouseDelta();
}
inline Vec2 mousePosition() {
    return SodiumGetMousePosition();
}
inline int touchCount() {
    return SodiumGetTouchCount();
}
inline Vec2 touchPosition(int index) {
    return SodiumGetTouchPosition(index);
}
inline void setGesturesEnabled(unsigned int flags) {
    SodiumSetGesturesEnabled(flags);
}
inline unsigned int gesturesEnabled() {
    return SodiumGetGesturesEnabled();
}
inline unsigned int gestureDetected() {
    return SodiumGetGestureDetected();
}
inline bool isGestureDetected(unsigned int gesture) {
    return SodiumIsGestureDetected(gesture) != 0;
}
inline float gestureHoldDuration() {
    return SodiumGetGestureHoldDuration();
}
inline Vec2 gestureDragVector() {
    return SodiumGetGestureDragVector();
}
inline float gestureDragAngle() {
    return SodiumGetGestureDragAngle();
}
inline Vec2 gesturePinchVector() {
    return SodiumGetGesturePinchVector();
}
inline float gesturePinchAngle() {
    return SodiumGetGesturePinchAngle();
}
inline AutomationEventList* createAutomationEventList(int capacity) {
    return SodiumCreateAutomationEventList(capacity);
}
inline void destroyAutomationEventList(AutomationEventList* list) {
    SodiumDestroyAutomationEventList(list);
}
inline void clearAutomationEventList(AutomationEventList* list) {
    SodiumClearAutomationEventList(list);
}
inline bool addAutomationEvent(AutomationEventList* list, AutomationEvent event) {
    return SodiumAddAutomationEvent(list, event) != 0;
}
inline int automationEventCount(const AutomationEventList* list) {
    return SodiumGetAutomationEventCount(list);
}
inline AutomationEvent automationEvent(const AutomationEventList* list, int index) {
    return SodiumGetAutomationEvent(list, index);
}
inline bool replayAutomationEvent(const AutomationEvent* event) {
    return SodiumReplayAutomationEvent(event) != 0;
}
inline int charPressed() {
    return SodiumGetCharPressed();
}
inline void initTextInput(TextInput* input, char* buffer, int capacity, bool multiline) {
    SodiumInitTextInput(input, buffer, capacity, multiline ? 1 : 0);
}
inline void setTextInputText(TextInput* input, const char* text) {
    SodiumSetTextInputText(input, text);
}
inline void setTextInputFocus(TextInput* input, bool focused) {
    SodiumSetTextInputFocus(input, focused ? 1 : 0);
}
inline bool updateTextInput(TextInput* input) {
    return SodiumUpdateTextInput(input) != 0;
}
inline void insertTextInput(TextInput* input, const char* text) {
    SodiumInsertTextInput(input, text);
}
inline void backspaceTextInput(TextInput* input) {
    SodiumBackspaceTextInput(input);
}
inline void deleteTextInput(TextInput* input) {
    SodiumDeleteTextInput(input);
}
inline void moveTextInputCaret(TextInput* input, int codepoints, bool select) {
    SodiumMoveTextInputCaret(input, codepoints, select ? 1 : 0);
}
inline void selectAllTextInput(TextInput* input) {
    SodiumSelectAllTextInput(input);
}
inline void copyTextInput(const TextInput* input) {
    SodiumCopyTextInput(input);
}
inline void cutTextInput(TextInput* input) {
    SodiumCutTextInput(input);
}
inline void pasteTextInput(TextInput* input) {
    SodiumPasteTextInput(input);
}
inline float textInputLineHeight(Font font, float fontSize) {
    return SodiumGetTextInputLineHeight(font, fontSize);
}
inline float textInputCaretX(const TextInput* input, Font font, float fontSize) {
    return SodiumGetTextInputCaretX(input, font, fontSize);
}
inline float textInputCaretY(const TextInput* input, Font font, float fontSize) {
    return SodiumGetTextInputCaretY(input, font, fontSize);
}
inline bool setTextInputCaretAt(TextInput* input, Font font, float fontSize, float x, float y,
                                bool select) {
    return SodiumSetTextInputCaretAt(input, font, fontSize, x, y, select ? 1 : 0) != 0;
}
inline bool moveTextInputCaretLine(TextInput* input, Font font, float fontSize, int direction,
                                   bool select) {
    return SodiumMoveTextInputCaretLine(input, font, fontSize, direction, select ? 1 : 0) != 0;
}
inline void scrollTextInputToCaret(TextInput* input, Font font, float fontSize, float viewWidth,
                                   float viewHeight) {
    SodiumScrollTextInputToCaret(input, font, fontSize, viewWidth, viewHeight);
}
inline void drawTextInput(TextInput* input, Rectangle bounds, TextInputStyle style,
                          const char* placeholder) {
    SodiumDrawTextInput(input, bounds, style, placeholder);
}
inline void startTextInput() {
    SodiumStartTextInput();
}
inline void stopTextInput() {
    SodiumStopTextInput();
}
inline bool isTextInputActive() {
    return SodiumIsTextInputActive() != 0;
}
inline const char* textEditing(int* cursor) {
    return SodiumGetTextEditing(cursor);
}
inline bool isGamepadAvailable() {
    return SodiumIsGamepadAvailable() != 0;
}
inline bool isGamepadButtonDown(GamepadButton button) {
    return SodiumIsGamepadButtonDown(button) != 0;
}
inline bool isGamepadButtonPressed(GamepadButton button) {
    return SodiumIsGamepadButtonPressed(button) != 0;
}
inline float gamepadAxis(GamepadAxis axis) {
    return SodiumGetGamepadAxis(axis);
}
inline InputMap* createInputMap(int actionCount) {
    return SodiumCreateInputMap(actionCount);
}
inline void destroyInputMap(InputMap* map) {
    SodiumDestroyInputMap(map);
}
inline void clearInputMap(InputMap* map) {
    SodiumClearInputMap(map);
}
inline bool bindActionKey(InputMap* map, int action, Key key) {
    return SodiumBindActionKey(map, action, key) != 0;
}
inline bool bindActionButton(InputMap* map, int action, GamepadButton button) {
    return SodiumBindActionButton(map, action, button) != 0;
}
inline bool bindActionAxis(InputMap* map, int action, GamepadAxis axis, float deadzone) {
    return SodiumBindActionAxis(map, action, axis, deadzone) != 0;
}
inline void updateInputMap(InputMap* map) {
    SodiumUpdateInputMap(map);
}
inline bool isActionDown(const InputMap* map, int action) {
    return SodiumIsActionDown(map, action) != 0;
}
inline bool isActionPressed(const InputMap* map, int action) {
    return SodiumIsActionPressed(map, action) != 0;
}
inline float actionValue(const InputMap* map, int action) {
    return SodiumGetActionValue(map, action);
}
inline Settings* createSettings() {
    return SodiumCreateSettings();
}
inline void destroySettings(Settings* settings) {
    SodiumDestroySettings(settings);
}
inline bool loadSettings(Settings* settings, const char* fileName) {
    return SodiumLoadSettings(settings, fileName) != 0;
}
inline bool saveSettings(const Settings* settings, const char* fileName) {
    return SodiumSaveSettings(settings, fileName) != 0;
}
inline void setSettingInt(Settings* settings, const char* key, int value) {
    SodiumSetSettingInt(settings, key, value);
}
inline void setSettingFloat(Settings* settings, const char* key, float value) {
    SodiumSetSettingFloat(settings, key, value);
}
inline void setSettingString(Settings* settings, const char* key, const char* value) {
    SodiumSetSettingString(settings, key, value);
}
inline int getSettingInt(const Settings* settings, const char* key, int fallback) {
    return SodiumGetSettingInt(settings, key, fallback);
}
inline float getSettingFloat(const Settings* settings, const char* key, float fallback) {
    return SodiumGetSettingFloat(settings, key, fallback);
}
inline const char* getSettingString(const Settings* settings, const char* key,
                                    const char* fallback) {
    return SodiumGetSettingString(settings, key, fallback);
}

}  // namespace sodium
