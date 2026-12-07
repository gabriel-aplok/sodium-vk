#ifndef SODIUM_H
#define SODIUM_H

#include <stdarg.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SodiumContext SodiumContext;

SodiumContext* SodiumCreateContext(void);
void SodiumDestroyContext(SodiumContext* context);
SodiumContext* SodiumGetCurrentContext(void);
void SodiumSetCurrentContext(SodiumContext* context);

typedef enum SodiumLogLevel {
    SODIUM_LOG_INFO = 0,
    SODIUM_LOG_WARNING,
    SODIUM_LOG_ERROR
} SodiumLogLevel;

/* messages below the current level are dropped, the default is SODIUM_LOG_INFO */
void SodiumSetLogLevel(SodiumLogLevel level);
void SodiumTraceLog(SodiumLogLevel level, const char* message, ...);
void SodiumTraceLogV(SodiumLogLevel level, const char* message, va_list args);
/* logs a plain message without formatting */
void SodiumTraceLogMessage(SodiumLogLevel level, const char* message);

typedef struct SodiumColor {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} SodiumColor;

typedef struct SodiumVec2 {
    float x;
    float y;
} SodiumVec2;

typedef struct SodiumVec3 {
    float x;
    float y;
    float z;
} SodiumVec3;

typedef struct SodiumVec4 {
    float x;
    float y;
    float z;
    float w;
} SodiumVec4;

/* storage order is x, y, z, w */
typedef struct SodiumQuaternion {
    float x;
    float y;
    float z;
    float w;
} SodiumQuaternion;

/* column-major, translation lives in m12, m13, m14 */
typedef struct SodiumMatrix {
    float m0;
    float m1;
    float m2;
    float m3;
    float m4;
    float m5;
    float m6;
    float m7;
    float m8;
    float m9;
    float m10;
    float m11;
    float m12;
    float m13;
    float m14;
    float m15;
} SodiumMatrix;

typedef struct SodiumFloat16 {
    float v[16];
} SodiumFloat16;

typedef struct SodiumRectangle {
    float x;
    float y;
    float width;
    float height;
} SodiumRectangle;

typedef enum SodiumPixelFormat {
    SODIUM_PIXEL_BGRA8 = 0,
    SODIUM_PIXEL_RGBA8,
    SODIUM_PIXEL_A2B10G10R10,
    SODIUM_PIXEL_A2R10G10B10,
    SODIUM_PIXEL_RGBA16,
    SODIUM_PIXEL_RGBA16F
} SodiumPixelFormat;

typedef enum SodiumBlendMode {
    SODIUM_BLEND_ALPHA = 0,
    SODIUM_BLEND_ADDITIVE,
    SODIUM_BLEND_MULTIPLY,
    SODIUM_BLEND_NONE
} SodiumBlendMode;

typedef enum SodiumCullMode3D {
    SODIUM_CULL_NONE = 0,
    SODIUM_CULL_FRONT,
    SODIUM_CULL_BACK
} SodiumCullMode3D;

typedef enum SodiumTextureFilter {
    SODIUM_TEXTURE_FILTER_POINT = 0,
    SODIUM_TEXTURE_FILTER_LINEAR
} SodiumTextureFilter;

typedef enum SodiumTextureWrap {
    SODIUM_TEXTURE_WRAP_CLAMP = 0,
    SODIUM_TEXTURE_WRAP_REPEAT,
    SODIUM_TEXTURE_WRAP_MIRROR
} SodiumTextureWrap;

typedef enum SodiumTextAlign {
    SODIUM_TEXT_LEFT = 0,
    SODIUM_TEXT_CENTER,
    SODIUM_TEXT_RIGHT
} SodiumTextAlign;

typedef struct SodiumTextStyle {
    float size;
    float maxWidth;
    float lineSpacing;
    SodiumTextAlign align;
} SodiumTextStyle;

typedef struct SodiumMeshVertex {
    float x;
    float y;
    float u;
    float v;
    SodiumColor color;
} SodiumMeshVertex;

typedef struct SodiumCamera {
    SodiumVec2 offset;
    SodiumVec2 target;
    float rotation;
    float zoom;
} SodiumCamera;

typedef enum SodiumProjection {
    SODIUM_PROJECTION_PERSPECTIVE = 0,
    SODIUM_PROJECTION_ORTHOGRAPHIC
} SodiumProjection;

typedef struct SodiumCamera3D {
    SodiumVec3 position;
    SodiumVec3 target;
    SodiumVec3 up;
    float fovy;
    SodiumProjection projection;
} SodiumCamera3D;

/* axes are in the range -1 to 1, mouseDelta is in pixels, wheel is in world units */
typedef struct SodiumCamera3DInput {
    SodiumVec2 mouseDelta;
    float wheel;
    float forward;
    float right;
    float up;
    int boost;
} SodiumCamera3DInput;

typedef struct SodiumRay {
    SodiumVec2 origin;
    SodiumVec2 direction;
} SodiumRay;

typedef struct SodiumRay3D {
    SodiumVec3 origin;
    SodiumVec3 direction;
} SodiumRay3D;

typedef struct SodiumBoundingBox {
    SodiumVec3 min;
    SodiumVec3 max;
} SodiumBoundingBox;

typedef enum SodiumEase {
    SODIUM_EASE_LINEAR = 0,
    SODIUM_EASE_IN_QUAD,
    SODIUM_EASE_OUT_QUAD,
    SODIUM_EASE_IN_OUT_QUAD,
    SODIUM_EASE_IN_CUBIC,
    SODIUM_EASE_OUT_CUBIC,
    SODIUM_EASE_IN_OUT_CUBIC,
    SODIUM_EASE_IN_SINE,
    SODIUM_EASE_OUT_SINE,
    SODIUM_EASE_IN_OUT_SINE,
    SODIUM_EASE_IN_BACK,
    SODIUM_EASE_OUT_BACK,
    SODIUM_EASE_IN_OUT_BACK
} SodiumEase;

typedef struct SodiumTween {
    float from;
    float to;
    float duration;
    float elapsed;
    SodiumEase ease;
    int running;
    int finished;
} SodiumTween;

typedef struct SodiumTimer {
    double duration;
    double elapsed;
    unsigned int laps;
    int repeating;
    int running;
    int finished;
} SodiumTimer;

typedef struct SodiumVec2Tween {
    SodiumVec2 from;
    SodiumVec2 to;
    float duration;
    float elapsed;
    SodiumEase ease;
    int running;
    int finished;
} SodiumVec2Tween;

typedef struct SodiumCollisionLayer {
    unsigned int layer;
    unsigned int mask;
} SodiumCollisionLayer;

typedef struct SodiumCollisionBody {
    SodiumRectangle bounds;
    SodiumCollisionLayer filter;
} SodiumCollisionBody;

typedef struct SodiumSpatialGrid SodiumSpatialGrid;

typedef struct SodiumInputMap SodiumInputMap;
typedef struct SodiumSettings SodiumSettings;

typedef struct SodiumFont {
    unsigned int id;
} SodiumFont;

typedef struct SodiumTextInput {
    char* buffer;
    int capacity;
    int length;
    int caret;
    int anchor;
    int focused;
    int multiline;
    float scrollX;
    float scrollY;
} SodiumTextInput;

typedef struct SodiumTextInputStyle {
    SodiumFont font;
    float fontSize;
    float padding;
    float borderWidth;
    SodiumColor background;
    SodiumColor border;
    SodiumColor focusedBorder;
    SodiumColor text;
    SodiumColor placeholderColor;
    SodiumColor selection;
    SodiumColor caret;
} SodiumTextInputStyle;

typedef struct SodiumSpriteSheet {
    int columns;
    int rows;
} SodiumSpriteSheet;

typedef struct SodiumSpriteAnimation {
    SodiumSpriteSheet sheet;
    int firstFrame;
    int frameCount;
    float frameTime;
    int loop;
} SodiumSpriteAnimation;

typedef struct SodiumSpritePlayer {
    int frame;
    float elapsed;
    int playing;
} SodiumSpritePlayer;

/* frames are caller-owned and must outlive the clip */
typedef struct SodiumSpriteClip {
    const SodiumRectangle* frames;
    int frameCount;
    float frameTime;
    int loop;
} SodiumSpriteClip;

typedef struct SodiumAnimationState {
    const char* name;
    SodiumSpriteAnimation animation;
    int next;
} SodiumAnimationState;

typedef struct SodiumAnimationStateMachine {
    const SodiumAnimationState* states;
    int stateCount;
    int current;
    SodiumSpritePlayer player;
    int finished;
} SodiumAnimationStateMachine;

typedef struct SodiumParticle {
    SodiumVec2 position;
    SodiumVec2 velocity;
    SodiumColor color;
    float size;
    float life;
    float maxLife;
} SodiumParticle;

typedef struct SodiumParticleEmitter {
    SodiumVec2 position;
    SodiumVec2 velocity;
    SodiumVec2 spread;
    float rate;
    float lifeMin;
    float lifeMax;
    float sizeMin;
    float sizeMax;
    SodiumColor color;
} SodiumParticleEmitter;

typedef struct SodiumParticleSystem SodiumParticleSystem;

typedef struct SodiumTexture {
    unsigned int id;
} SodiumTexture;

typedef struct SodiumModel {
    unsigned int id;
} SodiumModel;

typedef struct SodiumModelAnimation {
    unsigned int id;
} SodiumModelAnimation;

typedef struct SodiumMaterial {
    SodiumTexture texture;
    SodiumTexture normalTexture;
    SodiumColor diffuse;
    SodiumColor specular;
    float shininess;
    float normalScale;
} SodiumMaterial;

/* CPU mesh data, arrays hold vertexCount entries unless noted. indices are optional. */
typedef struct SodiumMesh {
    SodiumVec3* positions;
    SodiumVec3* normals;
    SodiumVec2* texcoords;
    SodiumVec4* tangents;
    unsigned int* indices;
    int vertexCount;
    int indexCount;
} SodiumMesh;

/* tightly packed RGBA8, owned by the caller through SodiumUnloadImage */
typedef struct SodiumImage {
    unsigned char* pixels;
    int width;
    int height;
} SodiumImage;

typedef struct SodiumRenderTarget {
    unsigned int id;
} SodiumRenderTarget;

typedef struct SodiumInstance3D {
    SodiumVec3 position;
    SodiumVec3 rotationAxis;
    float rotationAngle;
    float scale;
    SodiumColor tint;
} SodiumInstance3D;

typedef struct SodiumShader {
    unsigned int id;
} SodiumShader;

typedef struct SodiumComputeShader {
    unsigned int id;
} SodiumComputeShader;

typedef struct SodiumStorageBuffer {
    unsigned int id;
} SodiumStorageBuffer;

typedef struct SodiumAtlas SodiumAtlas;
typedef struct SodiumAssetManager SodiumAssetManager;

typedef enum SodiumMouseButton {
    SODIUM_MOUSE_LEFT = 0,
    SODIUM_MOUSE_MIDDLE,
    SODIUM_MOUSE_RIGHT,
    SODIUM_MOUSE_COUNT
} SodiumMouseButton;

typedef enum SodiumMouseCursor {
    SODIUM_MOUSE_CURSOR_ARROW = 0,
    SODIUM_MOUSE_CURSOR_IBEAM,
    SODIUM_MOUSE_CURSOR_CROSSHAIR,
    SODIUM_MOUSE_CURSOR_HAND,
    SODIUM_MOUSE_CURSOR_RESIZE_EW,
    SODIUM_MOUSE_CURSOR_RESIZE_NS,
    SODIUM_MOUSE_CURSOR_RESIZE_ALL,
    SODIUM_MOUSE_CURSOR_NOT_ALLOWED,
    SODIUM_MOUSE_CURSOR_COUNT
} SodiumMouseCursor;

typedef enum SodiumGamepadButton {
    SODIUM_GAMEPAD_A = 0,
    SODIUM_GAMEPAD_B,
    SODIUM_GAMEPAD_X,
    SODIUM_GAMEPAD_Y,
    SODIUM_GAMEPAD_BACK,
    SODIUM_GAMEPAD_START,
    SODIUM_GAMEPAD_LEFT_STICK,
    SODIUM_GAMEPAD_RIGHT_STICK,
    SODIUM_GAMEPAD_LEFT_SHOULDER,
    SODIUM_GAMEPAD_RIGHT_SHOULDER,
    SODIUM_GAMEPAD_DPAD_UP,
    SODIUM_GAMEPAD_DPAD_DOWN,
    SODIUM_GAMEPAD_DPAD_LEFT,
    SODIUM_GAMEPAD_DPAD_RIGHT,
    SODIUM_GAMEPAD_BUTTON_COUNT
} SodiumGamepadButton;

typedef enum SodiumGamepadAxis {
    SODIUM_GAMEPAD_LEFT_X = 0,
    SODIUM_GAMEPAD_LEFT_Y,
    SODIUM_GAMEPAD_RIGHT_X,
    SODIUM_GAMEPAD_RIGHT_Y,
    SODIUM_GAMEPAD_LEFT_TRIGGER,
    SODIUM_GAMEPAD_RIGHT_TRIGGER,
    SODIUM_GAMEPAD_AXIS_COUNT
} SodiumGamepadAxis;

typedef enum SodiumKey {
    SODIUM_KEY_UNKNOWN = 0,
    SODIUM_KEY_A,
    SODIUM_KEY_B,
    SODIUM_KEY_C,
    SODIUM_KEY_D,
    SODIUM_KEY_E,
    SODIUM_KEY_F,
    SODIUM_KEY_G,
    SODIUM_KEY_H,
    SODIUM_KEY_I,
    SODIUM_KEY_J,
    SODIUM_KEY_K,
    SODIUM_KEY_L,
    SODIUM_KEY_M,
    SODIUM_KEY_N,
    SODIUM_KEY_O,
    SODIUM_KEY_P,
    SODIUM_KEY_Q,
    SODIUM_KEY_R,
    SODIUM_KEY_S,
    SODIUM_KEY_T,
    SODIUM_KEY_U,
    SODIUM_KEY_V,
    SODIUM_KEY_W,
    SODIUM_KEY_X,
    SODIUM_KEY_Y,
    SODIUM_KEY_Z,
    SODIUM_KEY_0,
    SODIUM_KEY_1,
    SODIUM_KEY_2,
    SODIUM_KEY_3,
    SODIUM_KEY_4,
    SODIUM_KEY_5,
    SODIUM_KEY_6,
    SODIUM_KEY_7,
    SODIUM_KEY_8,
    SODIUM_KEY_9,
    SODIUM_KEY_ESCAPE,
    SODIUM_KEY_SPACE,
    SODIUM_KEY_ENTER,
    SODIUM_KEY_TAB,
    SODIUM_KEY_BACKSPACE,
    SODIUM_KEY_LEFT,
    SODIUM_KEY_RIGHT,
    SODIUM_KEY_UP,
    SODIUM_KEY_DOWN,
    SODIUM_KEY_LEFT_SHIFT,
    SODIUM_KEY_LEFT_CONTROL,
    SODIUM_KEY_LEFT_ALT,
    SODIUM_KEY_DELETE,
    SODIUM_KEY_HOME,
    SODIUM_KEY_END,
    SODIUM_KEY_APOSTROPHE,
    SODIUM_KEY_COMMA,
    SODIUM_KEY_MINUS,
    SODIUM_KEY_PERIOD,
    SODIUM_KEY_SLASH,
    SODIUM_KEY_SEMICOLON,
    SODIUM_KEY_EQUAL,
    SODIUM_KEY_LEFT_BRACKET,
    SODIUM_KEY_BACKSLASH,
    SODIUM_KEY_RIGHT_BRACKET,
    SODIUM_KEY_GRAVE,
    SODIUM_KEY_CAPS_LOCK,
    SODIUM_KEY_SCROLL_LOCK,
    SODIUM_KEY_NUM_LOCK,
    SODIUM_KEY_PRINT_SCREEN,
    SODIUM_KEY_PAUSE,
    SODIUM_KEY_INSERT,
    SODIUM_KEY_PAGE_UP,
    SODIUM_KEY_PAGE_DOWN,
    SODIUM_KEY_LEFT_SUPER,
    SODIUM_KEY_RIGHT_SHIFT,
    SODIUM_KEY_RIGHT_CONTROL,
    SODIUM_KEY_RIGHT_ALT,
    SODIUM_KEY_RIGHT_SUPER,
    SODIUM_KEY_MENU,
    SODIUM_KEY_F1,
    SODIUM_KEY_F2,
    SODIUM_KEY_F3,
    SODIUM_KEY_F4,
    SODIUM_KEY_F5,
    SODIUM_KEY_F6,
    SODIUM_KEY_F7,
    SODIUM_KEY_F8,
    SODIUM_KEY_F9,
    SODIUM_KEY_F10,
    SODIUM_KEY_F11,
    SODIUM_KEY_F12,
    SODIUM_KEY_KP_0,
    SODIUM_KEY_KP_1,
    SODIUM_KEY_KP_2,
    SODIUM_KEY_KP_3,
    SODIUM_KEY_KP_4,
    SODIUM_KEY_KP_5,
    SODIUM_KEY_KP_6,
    SODIUM_KEY_KP_7,
    SODIUM_KEY_KP_8,
    SODIUM_KEY_KP_9,
    SODIUM_KEY_KP_DECIMAL,
    SODIUM_KEY_KP_DIVIDE,
    SODIUM_KEY_KP_MULTIPLY,
    SODIUM_KEY_KP_SUBTRACT,
    SODIUM_KEY_KP_ADD,
    SODIUM_KEY_KP_ENTER,
    SODIUM_KEY_KP_EQUAL,
    SODIUM_KEY_COUNT
} SodiumKey;

typedef enum SodiumWindowState {
    SODIUM_WINDOW_STATE_RESIZABLE = 1 << 0,
    SODIUM_WINDOW_STATE_FULLSCREEN = 1 << 1,
    SODIUM_WINDOW_STATE_BORDERLESS = 1 << 2,
    SODIUM_WINDOW_STATE_ALWAYS_ON_TOP = 1 << 3
} SodiumWindowState;

int SodiumInitWindow(int width, int height, const char* title);
void SodiumCloseWindow(void);
int SodiumWindowShouldClose(void);
const char* SodiumGetLastError(void);
void SodiumSetWindowTitle(const char* title);
int SodiumSetWindowSize(int width, int height);
int SodiumSetWindowPosition(int x, int y);
int SodiumSetWindowFullscreen(int fullscreen);
void SodiumToggleFullscreen(void);
int SodiumIsWindowFullscreen(void);
void SodiumMinimizeWindow(void);
void SodiumMaximizeWindow(void);
void SodiumRestoreWindow(void);
int SodiumIsWindowFocused(void);
int SodiumIsWindowMinimized(void);
int SodiumIsWindowMaximized(void);
int SodiumIsWindowReady(void);
/* 1 while the window was resized since the last frame ended */
int SodiumIsWindowResized(void);
SodiumVec2 SodiumGetWindowPosition(void);
int SodiumSetWindowMonitor(int monitor);
int SodiumSetWindowIcon(const char* fileName);
int SodiumSetWindowResizable(int resizable);
int SodiumIsWindowResizable(void);
int SodiumSetWindowBorderless(int borderless);
int SodiumIsWindowBorderless(void);
int SodiumSetWindowAlwaysOnTop(int onTop);
int SodiumIsWindowAlwaysOnTop(void);
/* state is a bitmask of SodiumWindowState, returns 1 when every requested flag applied */
int SodiumSetWindowState(unsigned int state);
int SodiumClearWindowState(unsigned int state);
unsigned int SodiumGetWindowState(void);
/* opacity is 0 to 1, returns 1 on success */
int SodiumSetWindowOpacity(float opacity);
float SodiumGetWindowOpacity(void);
/* a zero size clears the limit */
int SodiumSetWindowMinimumSize(int width, int height);
void SodiumGetWindowMinimumSize(int* width, int* height);
int SodiumSetWindowMaximumSize(int width, int height);
void SodiumSetWindowFocused(void);
void SodiumShowCursor(void);
void SodiumHideCursor(void);
int SodiumIsCursorHidden(void);
/* hides the cursor and locks the mouse to the window */
void SodiumDisableCursor(void);
int SodiumIsCursorOnScreen(void);
/* system cursor, created on first use and kept until the window closes */
int SodiumSetMouseCursor(SodiumMouseCursor cursor);
SodiumMouseCursor SodiumGetMouseCursor(void);
void SodiumSetMousePosition(float x, float y);

int SodiumGetMonitorCount(void);
SodiumRectangle SodiumGetMonitorBounds(int monitor);
/* usable content area in pixels, excludes notches, status bars, and rounded
   corners; call after SodiumInitWindow and after a resize */
SodiumRectangle SodiumGetWindowSafeArea(void);
float SodiumGetMonitorScale(int monitor);
int SodiumGetMonitorRefreshRate(int monitor);
/* the name is owned by SDL and valid while the display exists */
const char* SodiumGetMonitorName(int monitor);
int SodiumGetCurrentMonitor(void);
float SodiumGetWindowScale(void);

int SodiumSetClipboardText(const char* text);
/* the returned string is owned by the library and replaced on the next call */
const char* SodiumGetClipboardText(void);

/* free the returned text with SodiumFree */
char* SodiumLoadFileText(const char* fileName);
int SodiumSaveFileText(const char* fileName, const char* text);
void SodiumFree(void* pointer);

/* ends with a separator, the returned string is owned by the library */
const char* SodiumGetBasePath(void);
/* creates the directory when missing, ends with a separator, free with SodiumFree */
char* SodiumGetPrefPath(const char* organization, const char* application);

typedef struct SodiumDir SodiumDir;
/* entries are base names sorted with strcmp, sodium owns them until the close */
SodiumDir* SodiumOpenDirectory(const char* directory);
const char* SodiumReadDirectory(SodiumDir* dir);
void SodiumCloseDirectory(SodiumDir* dir);

int SodiumFileExists(const char* fileName);
int SodiumDirectoryExists(const char* directory);
/* case-insensitive, the extension may include the dot */
int SodiumIsFileExtension(const char* fileName, const char* extension);
/* points inside fileName after the last dot, NULL when there is none */
const char* SodiumGetFileExtension(const char* fileName);
/* points inside filePath after the last separator */
const char* SodiumGetFileName(const char* filePath);
/* the two path helpers below allocate, free the result with SodiumFree */
char* SodiumGetFileNameWithoutExt(const char* filePath);
char* SodiumGetDirectoryPath(const char* filePath);
char* SodiumGetWorkingDirectory(void);
int SodiumMakeDirectory(const char* directory);
/* bytes, 0 on failure */
int SodiumGetFileLength(const char* fileName);
/* seconds since the epoch, 0 on failure */
int64_t SodiumGetFileModTime(const char* fileName);
int SodiumOpenURL(const char* url);
/* blocking native dialogs, filterPattern uses ; between extensions, result freed with SodiumFree */
char* SodiumOpenFileDialog(const char* title, const char* filterName,
                           const char* filterPattern, const char* defaultPath);
char* SodiumSaveFileDialog(const char* title, const char* filterName,
                           const char* filterPattern, const char* defaultPath);

/* seed 0 gives a valid sequence, the default seed keeps runs reproducible */
void SodiumSetRandomSeed(unsigned int seed);
/* min and max are inclusive, the bounds may be swapped */
int SodiumGetRandomValue(int min, int max);
float SodiumGetRandomFloat(float min, float max);
/* count unique values in [min, max], free with SodiumUnloadRandomSequence */
int* SodiumLoadRandomSequence(int count, int min, int max);
void SodiumUnloadRandomSequence(int* sequence);

int SodiumIsKeyDown(SodiumKey key);
int SodiumIsKeyPressed(SodiumKey key);
int SodiumIsKeyReleased(SodiumKey key);
/* dequeues the next key pressed since the last call, SODIUM_KEY_UNKNOWN when empty */
SodiumKey SodiumGetKeyPressed(void);
int SodiumIsMouseButtonDown(SodiumMouseButton button);
int SodiumIsMouseButtonPressed(SodiumMouseButton button);
int SodiumIsMouseButtonReleased(SodiumMouseButton button);
float SodiumGetMouseWheel(void);
SodiumVec2 SodiumGetMouseDelta(void);
SodiumVec2 SodiumGetMousePosition(void);
/* in window pixels, index below SodiumGetTouchCount */
int SodiumGetTouchCount(void);
SodiumVec2 SodiumGetTouchPosition(int index);

/* gesture bits, combine with | for SodiumSetGesturesEnabled */
typedef enum SodiumGesture {
    SODIUM_GESTURE_TAP = 1u << 0,
    SODIUM_GESTURE_DOUBLE_TAP = 1u << 1,
    SODIUM_GESTURE_HOLD = 1u << 2,
    SODIUM_GESTURE_DRAG = 1u << 3,
    SODIUM_GESTURE_SWIPE_RIGHT = 1u << 4,
    SODIUM_GESTURE_SWIPE_LEFT = 1u << 5,
    SODIUM_GESTURE_SWIPE_UP = 1u << 6,
    SODIUM_GESTURE_SWIPE_DOWN = 1u << 7,
    SODIUM_GESTURE_PINCH_IN = 1u << 8,
    SODIUM_GESTURE_PINCH_OUT = 1u << 9
} SodiumGesture;

void SodiumSetGesturesEnabled(unsigned int flags);
unsigned int SodiumGetGesturesEnabled(void);
/* gestures detected since the last window poll */
unsigned int SodiumGetGestureDetected(void);
int SodiumIsGestureDetected(unsigned int gesture);
float SodiumGetGestureHoldDuration(void);
/* angles are in degrees */
SodiumVec2 SodiumGetGestureDragVector(void);
float SodiumGetGestureDragAngle(void);
SodiumVec2 SodiumGetGesturePinchVector(void);
float SodiumGetGesturePinchAngle(void);

typedef enum SodiumAutomationEventType {
    SODIUM_AUTOMATION_KEY_DOWN = 0,
    SODIUM_AUTOMATION_KEY_UP,
    SODIUM_AUTOMATION_MOUSE_MOVE,
    SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN,
    SODIUM_AUTOMATION_MOUSE_BUTTON_UP,
    SODIUM_AUTOMATION_MOUSE_WHEEL,
    SODIUM_AUTOMATION_TOUCH_DOWN,
    SODIUM_AUTOMATION_TOUCH_UP,
    SODIUM_AUTOMATION_TOUCH_MOVE,
    SODIUM_AUTOMATION_TEXT_INPUT
} SodiumAutomationEventType;

typedef struct SodiumAutomationEvent {
    unsigned int frame;
    SodiumAutomationEventType type;
    int key;
    int button;
    float x;
    float y;
    float value;
    char text[64];
} SodiumAutomationEvent;

typedef struct SodiumAutomationEventList SodiumAutomationEventList;
SodiumAutomationEventList* SodiumCreateAutomationEventList(int capacity);
void SodiumDestroyAutomationEventList(SodiumAutomationEventList* list);
void SodiumClearAutomationEventList(SodiumAutomationEventList* list);
int SodiumAddAutomationEvent(SodiumAutomationEventList* list, SodiumAutomationEvent event);
int SodiumGetAutomationEventCount(const SodiumAutomationEventList* list);
SodiumAutomationEvent SodiumGetAutomationEvent(const SodiumAutomationEventList* list,
                                               int index);
/* pushes the event into the SDL queue for the next poll */
int SodiumReplayAutomationEvent(const SodiumAutomationEvent* event);
int SodiumGetCharPressed(void);
void SodiumInitTextInput(SodiumTextInput* input, char* buffer, int capacity, int multiline);
void SodiumSetTextInputText(SodiumTextInput* input, const char* text);
void SodiumSetTextInputFocus(SodiumTextInput* input, int focused);
int SodiumUpdateTextInput(SodiumTextInput* input);
void SodiumInsertTextInput(SodiumTextInput* input, const char* text);
void SodiumBackspaceTextInput(SodiumTextInput* input);
void SodiumDeleteTextInput(SodiumTextInput* input);
void SodiumMoveTextInputCaret(SodiumTextInput* input, int codepoints, int select);
void SodiumSelectAllTextInput(SodiumTextInput* input);
void SodiumCopyTextInput(const SodiumTextInput* input);
void SodiumCutTextInput(SodiumTextInput* input);
void SodiumPasteTextInput(SodiumTextInput* input);
float SodiumGetTextInputLineHeight(SodiumFont font, float fontSize);
float SodiumGetTextInputCaretX(const SodiumTextInput* input, SodiumFont font, float fontSize);
float SodiumGetTextInputCaretY(const SodiumTextInput* input, SodiumFont font, float fontSize);
/* x and y are relative to the text origin, the anchor follows the caret when select is 0 */
int SodiumSetTextInputCaretAt(SodiumTextInput* input, SodiumFont font, float fontSize, float x,
                              float y, int select);
/* direction is -1 for the previous line and 1 for the next line */
int SodiumMoveTextInputCaretLine(SodiumTextInput* input, SodiumFont font, float fontSize,
                                 int direction, int select);
void SodiumScrollTextInputToCaret(SodiumTextInput* input, SodiumFont font, float fontSize,
                                  float viewWidth, float viewHeight);
/* draws inside the current frame and sets its own scissor */
void SodiumDrawTextInput(SodiumTextInput* input, SodiumRectangle bounds,
                         SodiumTextInputStyle style, const char* placeholder);
void SodiumStartTextInput(void);
void SodiumStopTextInput(void);
int SodiumIsTextInputActive(void);
/* the composition string is owned by the library and cleared on commit */
const char* SodiumGetTextEditing(int* cursor);
int SodiumIsGamepadAvailable(void);
int SodiumIsGamepadButtonDown(SodiumGamepadButton button);
int SodiumIsGamepadButtonPressed(SodiumGamepadButton button);
float SodiumGetGamepadAxis(SodiumGamepadAxis axis);

SodiumInputMap* SodiumCreateInputMap(int actionCount);
void SodiumDestroyInputMap(SodiumInputMap* map);
void SodiumClearInputMap(SodiumInputMap* map);
int SodiumBindActionKey(SodiumInputMap* map, int action, SodiumKey key);
int SodiumBindActionButton(SodiumInputMap* map, int action, SodiumGamepadButton button);
int SodiumBindActionAxis(SodiumInputMap* map, int action, SodiumGamepadAxis axis,
                         float deadzone);
void SodiumUpdateInputMap(SodiumInputMap* map);
int SodiumIsActionDown(const SodiumInputMap* map, int action);
int SodiumIsActionPressed(const SodiumInputMap* map, int action);
float SodiumGetActionValue(const SodiumInputMap* map, int action);

SodiumSettings* SodiumCreateSettings(void);
void SodiumDestroySettings(SodiumSettings* settings);
int SodiumLoadSettings(SodiumSettings* settings, const char* fileName);
int SodiumSaveSettings(const SodiumSettings* settings, const char* fileName);
void SodiumSetSettingInt(SodiumSettings* settings, const char* key, int value);
void SodiumSetSettingFloat(SodiumSettings* settings, const char* key, float value);
void SodiumSetSettingString(SodiumSettings* settings, const char* key, const char* value);
int SodiumGetSettingInt(const SodiumSettings* settings, const char* key, int fallback);
float SodiumGetSettingFloat(const SodiumSettings* settings, const char* key, float fallback);
/* the returned string is owned by the settings object */
const char* SodiumGetSettingString(const SodiumSettings* settings, const char* key,
                                   const char* fallback);

int SodiumGetScreenWidth(void);
int SodiumGetScreenHeight(void);
int SodiumGetRenderWidth(void);
int SodiumGetRenderHeight(void);

/* color bits are packed as 0xRRGGBBAA */
SodiumColor SodiumGetColor(unsigned int value);
unsigned int SodiumColorToInt(SodiumColor color);
SodiumVec4 SodiumColorNormalize(SodiumColor color);
SodiumColor SodiumColorFromNormalized(SodiumVec4 normalized);
/* hue is 0 to 360, saturation and value are 0 to 1 */
SodiumVec3 SodiumColorToHSV(SodiumColor color);
SodiumColor SodiumColorFromHSV(float hue, float saturation, float value);
SodiumColor SodiumColorTint(SodiumColor color, SodiumColor tint);
/* alpha is 0 to 1 */
SodiumColor SodiumColorAlpha(SodiumColor color, float alpha);
SodiumColor SodiumColorAlphaBlend(SodiumColor destination, SodiumColor source,
                                  SodiumColor tint);
/* factor is -1 to 1 */
SodiumColor SodiumColorBrightness(SodiumColor color, float factor);
SodiumColor SodiumColorContrast(SodiumColor color, float amount);
SodiumColor SodiumColorLerp(SodiumColor from, SodiumColor to, float amount);
double SodiumGetTime(void);
void SodiumSetTargetFPS(int fps);
int SodiumGetFPS(void);
double SodiumGetFrameTime(void);

void SodiumBeginDrawing(void);
void SodiumClearBackground(SodiumColor color);
void SodiumEndDrawing(void);
/* draw calls submitted in the last finished frame */
int SodiumGetDrawCallCount(void);

/* shapes are batched into a vertex buffer, split by state changes */
void SodiumDrawTriangle(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, SodiumColor color);
void SodiumDrawRectangle(float x, float y, float width, float height, SodiumColor color);
void SodiumDrawCircle(float centerX, float centerY, float radius, SodiumColor color);
void SodiumDrawLine(float x1, float y1, float x2, float y2, float thickness, SodiumColor color);

/* rotation is in degrees, the rectangle origin is an offset inside the rectangle */
void SodiumDrawTrianglePro(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, SodiumVec2 origin,
                           float rotation, SodiumColor color);
void SodiumDrawRectanglePro(float x, float y, float width, float height, SodiumVec2 origin,
                            float rotation, SodiumColor color);

/* scissors are in screen pixels, the world variant maps the rectangle through
   the current camera and uses its bounding box */
void SodiumBeginScissor(float x, float y, float width, float height);
void SodiumBeginScissorWorld(float x, float y, float width, float height);
void SodiumEndScissor(void);

void SodiumSetBlendMode(SodiumBlendMode mode);
void SodiumSetBlendMode3D(SodiumBlendMode mode);
SodiumBlendMode SodiumGetBlendMode3D(void);
/* 3D state, applies to following 3D and mesh draws, defaults are on, on, none */
void SodiumSetDepthTest3D(int enabled);
int SodiumIsDepthTest3D(void);
void SodiumSetDepthWrite3D(int enabled);
int SodiumIsDepthWrite3D(void);
void SodiumSetCullMode3D(SodiumCullMode3D mode);
SodiumCullMode3D SodiumGetCullMode3D(void);
void SodiumResetRenderState3D(void);
void SodiumSetMSAA(int samples);
int SodiumTakeScreenshot(const char* fileName);
int SodiumSaveImage(const char* fileName, int width, int height, SodiumPixelFormat format,
                    const void* pixels);

/* transforms all drawn geometry, scissor stays in screen pixels */
void SodiumBeginCamera(SodiumCamera camera);
void SodiumEndCamera(void);
SodiumVec2 SodiumWorldToScreen(SodiumCamera camera, SodiumVec2 position);
SodiumVec2 SodiumScreenToWorld(SodiumCamera camera, SodiumVec2 position);
SodiumCamera SodiumFollowCamera(SodiumCamera camera, SodiumVec2 target, float responsiveness,
                                float deltaTime);
SodiumCamera SodiumPanCamera(SodiumCamera camera, SodiumVec2 delta);
/* keeps the world point under screenPoint fixed, amount multiplies the current zoom */
SodiumCamera SodiumZoomCamera(SodiumCamera camera, SodiumVec2 screenPoint, float amount,
                              float minZoom, float maxZoom);
/* keeps the visible world area inside bounds, viewport is in screen pixels */
SodiumCamera SodiumClampCamera(SodiumCamera camera, SodiumRectangle bounds, SodiumVec2 viewport);
/* camera helpers for a Y up world, they never read input on their own */
SodiumCamera3D SodiumUpdateCameraFree(SodiumCamera3D camera, SodiumCamera3DInput input,
                                      float deltaTime, float moveSpeed, float lookSensitivity);
SodiumCamera3D SodiumUpdateCameraFirstPerson(SodiumCamera3D camera, SodiumCamera3DInput input,
                                             float deltaTime, float moveSpeed,
                                             float lookSensitivity);
SodiumCamera3D SodiumUpdateCameraThirdPerson(SodiumCamera3D camera, SodiumCamera3DInput input,
                                             float deltaTime, float moveSpeed,
                                             float lookSensitivity);
SodiumCamera3D SodiumUpdateCameraOrbital(SodiumCamera3D camera, SodiumCamera3DInput input,
                                         float lookSensitivity);

/* 3D drawing needs a depth buffer and must run inside BeginDrawing.
   fovy is in degrees for perspective and a world height for orthographic. */
void SodiumBeginMode3D(SodiumCamera3D camera);
void SodiumEndMode3D(void);
void SodiumDrawCube(SodiumVec3 center, float width, float height, float length,
                    SodiumColor color);
void SodiumDrawCubeWires(SodiumVec3 center, float width, float height, float length,
                         SodiumColor color);
void SodiumDrawCubeV(SodiumVec3 center, SodiumVec3 size, SodiumColor color);
void SodiumDrawCubeWiresV(SodiumVec3 center, SodiumVec3 size, SodiumColor color);
void SodiumDrawSphere(SodiumVec3 center, float radius, SodiumColor color);
void SodiumDrawSphereWires(SodiumVec3 center, float radius, int rings, int segments,
                           SodiumColor color);
/* the cylinder and cone base sits at position.y and grows upward */
void SodiumDrawCylinder(SodiumVec3 position, float radiusTop, float radiusBottom, float height,
                        int slices, SodiumColor color);
void SodiumDrawCone(SodiumVec3 position, float radius, float height, int slices,
                    SodiumColor color);
void SodiumDrawTorus(SodiumVec3 center, float radius, float size, int rings, int slices,
                     SodiumColor color);
void SodiumDrawEllipsoid(SodiumVec3 center, float radiusX, float radiusY, float radiusZ,
                         SodiumColor color);
void SodiumDrawCapsule(SodiumVec3 start, SodiumVec3 end, float radius, int rings, int slices,
                       SodiumColor color);
void SodiumDrawTriangle3D(SodiumVec3 a, SodiumVec3 b, SodiumVec3 c, SodiumColor color);
void SodiumDrawTriangleStrip3D(const SodiumVec3* points, int count, SodiumColor color);
void SodiumDrawGrid(int slices, float spacing);
void SodiumDrawLine3D(SodiumVec3 start, SodiumVec3 end, SodiumColor color);
/* draws a small axis-aligned cross */
void SodiumDrawPoint3D(SodiumVec3 position, SodiumColor color);
void SodiumDrawBoundingBox(SodiumBoundingBox box, SodiumColor color);
/* plane lies on the xz plane, a texture id of 0 samples white */
void SodiumDrawPlane3D(SodiumVec3 center, SodiumVec2 size, SodiumTexture texture,
                       SodiumColor tint);
/* billboard faces the camera, a texture id of 0 samples white */
void SodiumDrawBillboard(SodiumCamera3D camera, SodiumTexture texture, SodiumVec3 position,
                         float size, SodiumColor tint);
SodiumRay3D SodiumGetScreenToWorldRay(SodiumVec2 position, SodiumCamera3D camera);

/* one directional light plus ambient, applies to the next BeginMode3D calls */
int SodiumSetLightDirection3D(SodiumVec3 direction);
SodiumVec3 SodiumGetLightDirection3D(void);
int SodiumSetLightAmbient3D(float ambient);
float SodiumGetLightAmbient3D(void);
int SodiumSetLightEnabled3D(int enabled);
int SodiumIsLightEnabled3D(void);
void SodiumResetLight3D(void);

/* procedural meshes, free with SodiumUnloadMesh or hand them to SodiumLoadModelFromMesh */
SodiumMesh SodiumGenMeshCube(float width, float height, float length);
SodiumMesh SodiumGenMeshSphere(float radius, int rings, int slices);
SodiumMesh SodiumGenMeshCylinder(float radius, float height, int slices);
SodiumMesh SodiumGenMeshCone(float radius, float height, int slices);
SodiumMesh SodiumGenMeshTorus(float radius, float size, int rings, int slices);
/* lies on the xz plane, y is up */
SodiumMesh SodiumGenMeshPlane(float width, float length, int resX, int resZ);
/* red channel drives height, size maps the image width, height, and depth */
SodiumMesh SodiumGenMeshHeightmap(SodiumImage heightmap, SodiumVec3 size);
/* white pixels become cubes, the map is centered on the origin */
SodiumMesh SodiumGenMeshCubicmap(SodiumImage cubicmap, SodiumVec3 cubeSize);
/* flat polygon on the xy plane facing +z */
SodiumMesh SodiumGenMeshPoly(int sides, float radius);
/* frees every array and zeroes the mesh */
void SodiumUnloadMesh(SodiumMesh* mesh);
/* requires positions, normals, and texcoords, replaces any previous tangents */
int SodiumGenMeshTangents(SodiumMesh* mesh);
SodiumBoundingBox SodiumGetMeshBoundingBox(SodiumMesh mesh);
int SodiumExportMesh(SodiumMesh mesh, const char* fileName);
/* copies the mesh into a new one mesh model */
SodiumModel SodiumLoadModelFromMesh(SodiumMesh mesh);
/* replaces mesh 0 of a model, call outside a frame */
int SodiumUploadMesh(SodiumModel model, SodiumMesh mesh);
/* replaces one model mesh, call outside a frame */
int SodiumUploadMeshIndex(SodiumModel model, int mesh, SodiumMesh source);

/* models draw inside BeginMode3D, tints multiply the draw tint */
SodiumModel SodiumLoadModel(const char* fileName);
void SodiumUnloadModel(SodiumModel model);
int SodiumIsModelReady(SodiumModel model);
SodiumBoundingBox SodiumGetModelBoundingBox(SodiumModel model);
/* textures in the default material sample white, the caller owns assigned textures */
SodiumMaterial SodiumLoadMaterialDefault(void);
int SodiumGetModelMaterialCount(SodiumModel model);
SodiumMaterial SodiumGetModelMaterial(SodiumModel model, int material);
/* returns the new material index, -1 on failure */
int SodiumAddModelMaterial(SodiumModel model, SodiumMaterial material);
/* replaces a material, releasing textures the model owned when nothing else uses them */
int SodiumSetModelMaterial(SodiumModel model, int material, SodiumMaterial value);
int SodiumSetModelMeshMaterial(SodiumModel model, int mesh, int material);
int SodiumRay3DModelHit(SodiumRay3D ray, SodiumModel model, float* distance);
int SodiumGetModelMeshCount(SodiumModel model);
int SodiumGetModelSkinCount(SodiumModel model);
int SodiumGetModelJointCount(SodiumModel model, int skin);
int SodiumGetModelAnimationCount(SodiumModel model);
float SodiumGetModelClipLength(SodiumModel model, int animation);
int SodiumUpdateModelAnimation(SodiumModel model, int animation, float time);
void SodiumResetModelAnimation(SodiumModel model);
int SodiumGetModelMorphTargetCount(SodiumModel model, int mesh);
float SodiumGetModelMorphWeight(SodiumModel model, int mesh, int target);
int SodiumSetModelMorphWeight(SodiumModel model, int mesh, int target, float weight);
void SodiumSetModelMeshTint(SodiumModel model, int mesh, SodiumColor tint);
void SodiumSetModelMeshSpecular(SodiumModel model, int mesh, SodiumColor specular,
                                float shininess);
void SodiumDrawModel(SodiumModel model, SodiumVec3 position, float scale, SodiumColor tint);
/* axis is normalized internally, angle is in degrees */
void SodiumDrawModelEx(SodiumModel model, SodiumVec3 position, SodiumVec3 axis, float angle,
                       float scale, SodiumColor tint);
/* one draw per mesh for all instances, per-instance tint multiplies the material tint */
void SodiumDrawModelInstanced(SodiumModel model, const SodiumInstance3D* instances, int count);
/* keyframed mesh transforms, see the README for the text file format */
SodiumModelAnimation SodiumLoadModelAnimation(const char* fileName, SodiumModel model);
void SodiumUnloadModelAnimation(SodiumModelAnimation animation);
float SodiumGetModelAnimationLength(SodiumModelAnimation animation);
void SodiumDrawModelAnimated(SodiumModel model, SodiumModelAnimation animation, float time,
                             SodiumVec3 position, SodiumVec3 axis, float angle, float scale,
                             SodiumColor tint);

/* ray distance is in direction lengths, segment fraction is 0 to 1 */
int SodiumRectsOverlap(SodiumRectangle a, SodiumRectangle b);
int SodiumCirclesOverlap(SodiumVec2 a, float radiusA, SodiumVec2 b, float radiusB);
int SodiumCircleRectangleOverlap(SodiumVec2 center, float radius, SodiumRectangle rectangle);
int SodiumPointInRectangle(SodiumVec2 point, SodiumRectangle rectangle);
int SodiumPointInCircle(SodiumVec2 point, SodiumVec2 center, float radius);
int SodiumPointInTriangle(SodiumVec2 point, SodiumVec2 a, SodiumVec2 b, SodiumVec2 c);
int SodiumPointNearLine(SodiumVec2 point, SodiumVec2 start, SodiumVec2 end, float threshold);
/* returns the shared rectangle, zero when the rectangles do not overlap */
SodiumRectangle SodiumGetCollisionRectangle(SodiumRectangle a, SodiumRectangle b);
int SodiumRayRectangleHit(SodiumRay ray, SodiumRectangle rectangle, float* distance);
int SodiumRayCircleHit(SodiumRay ray, SodiumVec2 center, float radius, float* distance);
int SodiumSegmentRectangleHit(SodiumVec2 start, SodiumVec2 end, SodiumRectangle rectangle,
                              float* fraction);
int SodiumSegmentCircleHit(SodiumVec2 start, SodiumVec2 end, SodiumVec2 center, float radius,
                           float* fraction);
/* 3D distances are in ray direction lengths, the direction does not need to be normalized */
int SodiumRay3DSphereHit(SodiumRay3D ray, SodiumVec3 center, float radius, float* distance);
int SodiumRay3DPlaneHit(SodiumRay3D ray, SodiumVec3 planePosition, SodiumVec3 planeNormal,
                        float* distance);
int SodiumRay3DBoxHit(SodiumRay3D ray, SodiumBoundingBox box, float* distance);
int SodiumRay3DTriangleHit(SodiumRay3D ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c,
                           float* distance);
int SodiumRay3DQuadHit(SodiumRay3D ray, SodiumVec3 a, SodiumVec3 b, SodiumVec3 c, SodiumVec3 d,
                       float* distance);

int SodiumCollisionLayersMatch(SodiumCollisionLayer a, SodiumCollisionLayer b);
int SodiumCollisionBodiesOverlap(const SodiumCollisionBody* a, const SodiumCollisionBody* b);

/* the grid stores item indices, insert each item once per frame after clearing */
SodiumSpatialGrid* SodiumCreateSpatialGrid(SodiumRectangle bounds, int columns, int rows);
void SodiumDestroySpatialGrid(SodiumSpatialGrid* grid);
void SodiumClearSpatialGrid(SodiumSpatialGrid* grid);
int SodiumInsertSpatialItem(SodiumSpatialGrid* grid, SodiumRectangle rectangle, int id);
int SodiumGetSpatialItemCount(const SodiumSpatialGrid* grid);
int SodiumGetSpatialItem(const SodiumSpatialGrid* grid, int index, SodiumRectangle* rectangle,
                         int* id);
int SodiumQuerySpatialGrid(const SodiumSpatialGrid* grid, SodiumRectangle area, int* items,
                           int capacity);
int SodiumQuerySpatialCircle(const SodiumSpatialGrid* grid, SodiumVec2 center, float radius,
                             int* items, int capacity);

float SodiumLerp(float from, float to, float amount);
SodiumVec2 SodiumLerpVec2(SodiumVec2 from, SodiumVec2 to, float amount);
float SodiumEaseValue(SodiumEase ease, float t);

void SodiumStartTween(SodiumTween* tween, float from, float to, float duration, SodiumEase ease);
float SodiumUpdateTween(SodiumTween* tween, float deltaTime);
float SodiumGetTweenValue(const SodiumTween* tween);
int SodiumIsTweenDone(const SodiumTween* tween);

void SodiumStartVec2Tween(SodiumVec2Tween* tween, SodiumVec2 from, SodiumVec2 to, float duration,
                          SodiumEase ease);
SodiumVec2 SodiumUpdateVec2Tween(SodiumVec2Tween* tween, float deltaTime);
SodiumVec2 SodiumGetVec2TweenValue(const SodiumVec2Tween* tween);
int SodiumIsVec2TweenDone(const SodiumVec2Tween* tween);

void SodiumStartTimer(SodiumTimer* timer, double duration, int repeating);
void SodiumStopTimer(SodiumTimer* timer);
void SodiumUpdateTimer(SodiumTimer* timer, double deltaTime);
int SodiumIsTimerRunning(const SodiumTimer* timer);
int SodiumIsTimerDone(const SodiumTimer* timer);
double SodiumGetTimerProgress(const SodiumTimer* timer);
double SodiumGetTimerRemaining(const SodiumTimer* timer);

void SodiumDrawRectangleLines(float x, float y, float width, float height, float thickness,
                              SodiumColor color);
void SodiumDrawCircleLines(float centerX, float centerY, float radius, float thickness,
                           SodiumColor color);
void SodiumDrawPolygon(SodiumVec2 center, int sides, float radius, float rotation,
                       SodiumColor color);
void SodiumDrawRectangleRounded(float x, float y, float width, float height, float radius,
                                SodiumColor color);
void SodiumDrawEllipse(float centerX, float centerY, float radiusX, float radiusY,
                       SodiumColor color);
/* angles in degrees, thickness is the ring width */
void SodiumDrawArc(float centerX, float centerY, float radius, float startAngle, float endAngle,
                   float thickness, SodiumColor color);
void SodiumDrawTriangleLines(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, float thickness,
                             SodiumColor color);
/* colors run from top to bottom and from left to right */
void SodiumDrawRectangleGradientVertical(float x, float y, float width, float height,
                                         SodiumColor top, SodiumColor bottom);
void SodiumDrawRectangleGradientHorizontal(float x, float y, float width, float height,
                                           SodiumColor left, SodiumColor right);
/* angles in degrees, innerRadius may be 0 */
void SodiumDrawRing(SodiumVec2 center, float innerRadius, float outerRadius, float startAngle,
                    float endAngle, SodiumColor color);
void SodiumDrawCircleSector(SodiumVec2 center, float radius, float startAngle, float endAngle,
                            SodiumColor color);
void SodiumDrawEllipseLines(float centerX, float centerY, float radiusX, float radiusY,
                            float thickness, SodiumColor color);
void SodiumDrawPolyLines(SodiumVec2 center, int sides, float radius, float rotation,
                         float thickness, SodiumColor color);
void SodiumDrawRoundedRectLines(float x, float y, float width, float height, float radius,
                                float thickness, SodiumColor color);
void SodiumDrawTriangleFan(const SodiumVec2* points, int pointCount, SodiumColor color);
void SodiumDrawTriangleStrip(const SodiumVec2* points, int pointCount, SodiumColor color);
/* corner colors are top left, top right, bottom left, bottom right */
void SodiumDrawRectangleGradientEx(SodiumRectangle rectangle, SodiumColor topLeft,
                                   SodiumColor topRight, SodiumColor bottomLeft,
                                   SodiumColor bottomRight);
void SodiumDrawCircleGradient(float centerX, float centerY, float radius, SodiumColor inner,
                              SodiumColor outer);
/* angles in degrees, thickness is the outline width */
void SodiumDrawRingLines(SodiumVec2 center, float innerRadius, float outerRadius,
                         float startAngle, float endAngle, float thickness, SodiumColor color);
void SodiumDrawCircleSectorLines(SodiumVec2 center, float radius, float startAngle,
                                 float endAngle, float thickness, SodiumColor color);
/* curves read points in pairs, overlapping windows, then groups of three or four */
void SodiumDrawSplineLinear(const SodiumVec2* points, int pointCount, float thickness,
                            SodiumColor color);
void SodiumDrawSplineCatmullRom(const SodiumVec2* points, int pointCount, float thickness,
                                SodiumColor color);
void SodiumDrawSplineBezierQuadratic(const SodiumVec2* points, int pointCount, float thickness,
                                     SodiumColor color);
void SodiumDrawSplineBezierCubic(const SodiumVec2* points, int pointCount, float thickness,
                                 SodiumColor color);
void SodiumDrawSplineSegmentLinear(SodiumVec2 p1, SodiumVec2 p2, float thickness,
                                   SodiumColor color);
/* interpolates p1 to p2 with p0 and p3 as neighbors */
void SodiumDrawSplineSegmentCatmullRom(SodiumVec2 p0, SodiumVec2 p1, SodiumVec2 p2,
                                       SodiumVec2 p3, float thickness, SodiumColor color);
void SodiumDrawSplineSegmentBezierQuadratic(SodiumVec2 p1, SodiumVec2 p2, SodiumVec2 p3,
                                            float thickness, SodiumColor color);
void SodiumDrawSplineSegmentBezierCubic(SodiumVec2 p1, SodiumVec2 p2, SodiumVec2 p3,
                                        SodiumVec2 p4, float thickness, SodiumColor color);

SodiumTexture SodiumLoadTexture(const char* fileName);
/* pixels are tightly packed RGBA8, the caller keeps ownership */
SodiumTexture SodiumLoadTextureFromMemory(const unsigned char* pixels, int width, int height);

SodiumImage SodiumLoadImage(const char* fileName);
SodiumImage SodiumLoadImageFromMemory(const char* fileType, const unsigned char* fileData,
                                      int dataSize);
/* headerSize bytes are skipped, format is the stored pixel format */
SodiumImage SodiumLoadImageRaw(const char* fileName, int width, int height, int headerSize,
                               SodiumPixelFormat format);
/* returns the first frame, frames receives the total frame count */
SodiumImage SodiumLoadImageAnim(const char* fileName, int* frames);
/* writes a PNG file */
int SodiumExportImage(SodiumImage image, const char* fileName);
void SodiumUnloadImage(SodiumImage* image);
SodiumImage SodiumImageCopy(SodiumImage image);
/* SodiumImage is always RGBA8, BGRA8 input is swapped in place */
int SodiumImageFormat(SodiumImage* image, SodiumPixelFormat format);
int SodiumImageToPOT(SodiumImage* image, SodiumColor fill);
/* resize uses bilinear sampling, the other edits work in place */
int SodiumResizeImage(SodiumImage* image, int width, int height);
int SodiumCropImage(SodiumImage* image, int x, int y, int width, int height);
int SodiumFlipImage(SodiumImage* image, int horizontal, int vertical);
/* degrees must be 90, 180, or 270 */
int SodiumRotateImage(SodiumImage* image, int degrees);
int SodiumTintImage(SodiumImage* image, SodiumColor tint);
void SodiumImageDrawPixel(SodiumImage* image, int x, int y, SodiumColor color);
void SodiumImageDrawLine(SodiumImage* image, int startX, int startY, int endX, int endY,
                         SodiumColor color);
void SodiumImageDrawRectangle(SodiumImage* image, int x, int y, int width, int height,
                              SodiumColor color);
void SodiumImageDrawCircle(SodiumImage* image, int centerX, int centerY, int radius,
                           SodiumColor color);
/* mask must match the image size, its brightness scales the alpha */
int SodiumImageAlphaMask(SodiumImage* image, SodiumImage alphaMask);
/* threshold is 0 to 1, pixels at or below it are replaced with color */
int SodiumImageAlphaClear(SodiumImage* image, SodiumColor color, float threshold);
int SodiumImageAlphaPremultiply(SodiumImage* image);
int SodiumImageColorReplace(SodiumImage* image, SodiumColor color, SodiumColor replace);
SodiumImage SodiumImageFromImage(SodiumImage image, SodiumRectangle rectangle);
int SodiumImageResizeNearest(SodiumImage* image, int width, int height);
int SodiumImageResizeCanvas(SodiumImage* image, int newWidth, int newHeight, int offsetX,
                            int offsetY, SodiumColor fill);
/* returns a taller image with the mip chain stacked */
SodiumImage SodiumImageMipmaps(SodiumImage image);
int SodiumImageBlit(SodiumImage* destination, SodiumImage source, SodiumRectangle sourceRect,
                    SodiumVec2 destinationPosition);
int SodiumImageDraw(SodiumImage* destination, SodiumImage source, SodiumRectangle sourceRect,
                    SodiumVec2 destinationPosition, SodiumColor tint);
int SodiumImageAlphaCrop(SodiumImage* image, float threshold);
SodiumRectangle SodiumImageAlphaBorder(SodiumImage image, float threshold);
int SodiumImageColorInvert(SodiumImage* image);
int SodiumImageColorGrayscale(SodiumImage* image);
void SodiumImageDrawRectangleRec(SodiumImage* image, SodiumRectangle rectangle,
                                 SodiumColor color);
void SodiumImageDrawRectangleLines(SodiumImage* image, SodiumRectangle rectangle, int thickness,
                                   SodiumColor color);
void SodiumImageDrawText(SodiumImage* image, const char* text, int x, int y, int fontSize,
                         SodiumColor color);
SodiumImage SodiumImageText(const char* text, int fontSize, SodiumColor color);
SodiumColor SodiumGetImageColor(SodiumImage image, int x, int y);

SodiumImage SodiumGenImageColor(int width, int height, SodiumColor color);
/* direction 0 is horizontal, 1 is vertical, 2 is diagonal */
SodiumImage SodiumGenImageGradientLinear(int width, int height, int direction,
                                         SodiumColor start, SodiumColor end);
SodiumImage SodiumGenImageGradientRadial(int width, int height, float density,
                                         SodiumColor inner, SodiumColor outer);
SodiumImage SodiumGenImageGradientSquare(int width, int height, float density,
                                         SodiumColor inner, SodiumColor outer);
SodiumImage SodiumGenImageChecked(int width, int height, int checksX, int checksY,
                                  SodiumColor first, SodiumColor second);
SodiumImage SodiumGenImageWhiteNoise(int width, int height, float factor);
SodiumImage SodiumGenImagePerlinNoise(int width, int height, int offsetX, int offsetY,
                                      float scale);
SodiumImage SodiumGenImageCellular(int width, int height, int tileSize);
SodiumImage SodiumGenImageText(int width, int height, const char* text);
SodiumImage SodiumLoadImageFromTexture(SodiumTexture texture);
SodiumTexture SodiumLoadTextureFromImage(SodiumImage image);
/* reload in place, keeps the handle valid, deferred to the frame end when needed */
int SodiumReloadTexture(SodiumTexture texture, const char* fileName);
/* call outside a frame, returns 0 on an invalid texture or frame */
int SodiumSetTextureFilter(SodiumTexture texture, SodiumTextureFilter filter);
int SodiumSetTextureWrap(SodiumTexture texture, SodiumTextureWrap wrap);
SodiumTextureFilter SodiumGetTextureFilter(SodiumTexture texture);
SodiumTextureWrap SodiumGetTextureWrap(SodiumTexture texture);
void SodiumUnloadTexture(SodiumTexture texture);
void SodiumDrawTexture(SodiumTexture texture, float x, float y, SodiumColor tint);
void SodiumDrawTexturePro(SodiumTexture texture, float x, float y, float width, float height,
                          SodiumColor tint);
/* texcoords has one entry per point plus one for the fan center */
void SodiumDrawTexturePoly(SodiumTexture texture, SodiumVec2 center, const SodiumVec2* points,
                           const SodiumVec2* texcoords, int pointCount, SodiumColor tint);
void SodiumDrawTextureEx(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                         SodiumVec2 origin, float rotation, int flipX, int flipY,
                         SodiumColor tint);
void SodiumDrawTextureRec(SodiumTexture texture, SodiumRectangle source, SodiumVec2 position,
                          SodiumColor tint);
void SodiumDrawTextureTiled(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                            SodiumVec2 origin, float rotation, float scale, SodiumColor tint);
/* pixels are tightly packed RGBA8, x and y place the region inside the texture */
int SodiumUpdateTexture(SodiumTexture texture, const unsigned char* pixels, int x, int y,
                        int width, int height);
/* requires a call outside a frame and a sampled texture */
int SodiumGenTextureMipmaps(SodiumTexture texture);
/* triangle list, count must be a multiple of 3, id 0 means no texture */
void SodiumDrawMesh(const SodiumMeshVertex* vertices, int count, SodiumTexture texture,
                    SodiumColor tint);

SodiumRectangle SodiumSpriteFrameRect(SodiumSpriteSheet sheet, int frame, SodiumTexture texture);
void SodiumDrawSprite(SodiumTexture texture, SodiumSpriteSheet sheet, int frame,
                      SodiumRectangle dest, SodiumVec2 origin, float rotation, int flipX,
                      int flipY, SodiumColor tint);
void SodiumPlaySpriteAnimation(SodiumSpritePlayer* player,
                               const SodiumSpriteAnimation* animation);
void SodiumUpdateSpriteAnimation(SodiumSpritePlayer* player,
                                 const SodiumSpriteAnimation* animation, float deltaTime);
void SodiumDrawSpriteAnimation(SodiumTexture texture, const SodiumSpriteAnimation* animation,
                               const SodiumSpritePlayer* player, SodiumRectangle dest,
                               SodiumVec2 origin, float rotation, int flipX, int flipY,
                               SodiumColor tint);
void SodiumPlaySpriteClip(SodiumSpritePlayer* player, const SodiumSpriteClip* clip);
void SodiumUpdateSpriteClip(SodiumSpritePlayer* player, const SodiumSpriteClip* clip,
                            float deltaTime);
void SodiumDrawSpriteClip(SodiumTexture texture, const SodiumSpriteClip* clip,
                          const SodiumSpritePlayer* player, SodiumRectangle dest,
                          SodiumVec2 origin, float rotation, int flipX, int flipY,
                          SodiumColor tint);

/* next is the state index to play when a non-looping state ends, or -1 */
void SodiumInitAnimationStateMachine(SodiumAnimationStateMachine* machine,
                                     const SodiumAnimationState* states, int count);
int SodiumPlayAnimationState(SodiumAnimationStateMachine* machine, const char* name);
void SodiumUpdateAnimationStateMachine(SodiumAnimationStateMachine* machine, float deltaTime);
const char* SodiumGetAnimationStateName(const SodiumAnimationStateMachine* machine, int index);
int SodiumIsAnimationStateFinished(const SodiumAnimationStateMachine* machine);

/* drag is the velocity multiplier per second, 1 keeps momentum */
void SodiumUpdateParticles(SodiumParticle* particles, int count, SodiumVec2 gravity,
                           float drag, float deltaTime);
void SodiumDrawParticles(const SodiumParticle* particles, int count);

SodiumParticleSystem* SodiumCreateParticleSystem(int capacity);
void SodiumDestroyParticleSystem(SodiumParticleSystem* system);
void SodiumSetParticleEmitter(SodiumParticleSystem* system, SodiumParticleEmitter emitter);
void SodiumSetParticlePhysics(SodiumParticleSystem* system, SodiumVec2 gravity, float drag);
void SodiumEmitParticles(SodiumParticleSystem* system, int count);
void SodiumUpdateParticleSystem(SodiumParticleSystem* system, float deltaTime);
void SodiumDrawParticleSystem(const SodiumParticleSystem* system);
int SodiumGetParticleCount(const SodiumParticleSystem* system);

void SodiumDrawNineSliceEx(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                           float left, float top, float right, float bottom, SodiumVec2 origin,
                           float rotation, SodiumColor tint);
/* border is in texture pixels and is reused as the destination border */
void SodiumDrawNineSlice(SodiumTexture texture, SodiumRectangle dest, float border,
                         SodiumColor tint);

/* atlas files use the libGDX text format with one image page */
SodiumAtlas* SodiumLoadAtlas(const char* fileName);
void SodiumUnloadAtlas(SodiumAtlas* atlas);
SodiumTexture SodiumAtlasTexture(const SodiumAtlas* atlas);
int SodiumGetAtlasFrame(const SodiumAtlas* atlas, const char* name, SodiumRectangle* rectangle);
int SodiumGetAtlasFrameCount(const SodiumAtlas* atlas);
const char* SodiumGetAtlasFrameName(const SodiumAtlas* atlas, int index);
void SodiumDrawAtlasFrame(const SodiumAtlas* atlas, const char* name, SodiumRectangle dest,
                          SodiumVec2 origin, float rotation, int flipX, int flipY,
                          SodiumColor tint);

/* handles are reference counted, fetch an asset again after a reload */
SodiumAssetManager* SodiumCreateAssetManager(void);
void SodiumDestroyAssetManager(SodiumAssetManager* manager);
SodiumTexture SodiumGetTextureAsset(SodiumAssetManager* manager, const char* fileName);
SodiumFont SodiumGetFontAsset(SodiumAssetManager* manager, const char* fileName, int pixelSize);
SodiumAtlas* SodiumGetAtlasAsset(SodiumAssetManager* manager, const char* fileName);
int SodiumReleaseTextureAsset(SodiumAssetManager* manager, const char* fileName);
int SodiumReleaseFontAsset(SodiumAssetManager* manager, const char* fileName, int pixelSize);
int SodiumReleaseAtlasAsset(SodiumAssetManager* manager, const char* fileName);
int SodiumReloadAssets(SodiumAssetManager* manager);
int SodiumUpdateAssets(SodiumAssetManager* manager);

typedef enum SodiumRenderTargetFormat {
    SODIUM_TARGET_RGBA8 = 0,
    SODIUM_TARGET_RGBA16F,
    SODIUM_TARGET_R32F
} SodiumRenderTargetFormat;

typedef struct SodiumRenderTargetDesc {
    int width;
    int height;
    SodiumRenderTargetFormat format;
    int colorCount;
    /* 0 follows the global sample count, 1 disables MSAA */
    int samples;
} SodiumRenderTargetDesc;

SodiumRenderTarget SodiumLoadRenderTarget(int width, int height);
/* single sample target with a sampleable depth attachment */
SodiumRenderTarget SodiumLoadRenderTargetDepth(int width, int height);
/* RGBA8 single, RGBA16F single or dual, R32F single. Float targets are single sample. */
SodiumRenderTarget SodiumLoadRenderTargetEx(const SodiumRenderTargetDesc* desc);
int SodiumRenderTargetColorCount(SodiumRenderTarget target);
SodiumTexture SodiumRenderTargetColorTexture(SodiumRenderTarget target, int color);
void SodiumUnloadRenderTarget(SodiumRenderTarget target);
/* recreates the attachments at the new size, call outside a frame */
int SodiumResizeRenderTarget(SodiumRenderTarget target, int width, int height);
SodiumTexture SodiumRenderTargetTexture(SodiumRenderTarget target);
SodiumTexture SodiumRenderTargetDepthTexture(SodiumRenderTarget target);
typedef struct SodiumPassOptions {
    int clearColor;
    SodiumColor color;
    int clearDepth;
    float depth;
    SodiumColor color1;
} SodiumPassOptions;
void SodiumBeginRenderTarget(SodiumRenderTarget target);
void SodiumBeginRenderTargetEx(SodiumRenderTarget target, SodiumPassOptions options);
void SodiumEndRenderTarget(void);

/* text uses a built-in pixel font, size is the pixel height of one glyph */
void SodiumDrawText(const char* text, float x, float y, float size, SodiumColor tint);
SodiumVec2 SodiumMeasureText(const char* text, float size);
/* pixels added to the line height of the built-in and loaded fonts */
void SodiumSetTextLineSpacing(int spacing);

SodiumFont SodiumLoadFont(const char* fileName, int pixelSize);
/* data is read during the call and does not need to outlive the font */
SodiumFont SodiumLoadFontFromMemory(const unsigned char* data, int dataSize, int pixelSize);
SodiumFont SodiumLoadFontCodepoints(const char* fileName, int pixelSize, const int* codepoints,
                                    int count);
/* reload in place, keeps the handle valid, deferred to the frame end when needed */
int SodiumReloadFont(SodiumFont font, const char* fileName, int pixelSize);
SodiumTexture SodiumFontTexture(SodiumFont font);
/* zero based glyph index, -1 when the codepoint is not in the font */
int SodiumGetGlyphIndex(SodiumFont font, int codepoint);
void SodiumUnloadFont(SodiumFont font);
void SodiumDrawTextFont(SodiumFont font, const char* text, float x, float y, SodiumColor tint);
SodiumVec2 SodiumMeasureTextFont(SodiumFont font, const char* text);
void SodiumDrawTextStyle(const char* text, float x, float y, SodiumTextStyle style,
                         SodiumColor tint);
SodiumVec2 SodiumMeasureTextStyle(const char* text, SodiumTextStyle style);
void SodiumDrawTextFontStyle(SodiumFont font, const char* text, float x, float y,
                             SodiumTextStyle style, SodiumColor tint);
SodiumVec2 SodiumMeasureTextFontStyle(SodiumFont font, const char* text, SodiumTextStyle style);
/* writes word-wrapped text, returns the needed size including the terminator.
   a NULL buffer only reports the size. maxWidth 0 copies the text unchanged. */
int SodiumWrapText(const char* text, float size, float maxWidth, char* buffer, int capacity);
int SodiumWrapTextFont(SodiumFont font, const char* text, float maxWidth, char* buffer,
                       int capacity);

/* the text helpers below allocate, free each result with SodiumFree */
char* SodiumTextToUpper(const char* text);
char* SodiumTextToLower(const char* text);
int SodiumTextToInteger(const char* text);
float SodiumTextToFloat(const char* text);
char* SodiumTextSubtext(const char* text, int position, int length);
int SodiumTextFindIndex(const char* text, const char* find);
char* SodiumTextReplace(const char* text, const char* replace, const char* by);
char* SodiumTextJoin(const char* const* textList, int count, const char* delimiter);
/* split allocates the array and its strings, free with SodiumTextSplitFree */
char** SodiumTextSplit(const char* text, char delimiter, int* count);
void SodiumTextSplitFree(char** list, int count);

/* byte length, 0 for NULL */
int SodiumTextLength(const char* text);
int SodiumTextIsEqual(const char* first, const char* second);
/* returns an allocated string, free with SodiumFree */
char* SodiumTextFormat(const char* format, ...);
char* SodiumTextFormatV(const char* format, va_list args);
/* writes append at position in text and advances position, text must have room */
void SodiumTextAppend(char* text, const char* append, int* position);
char* SodiumTextToPascal(const char* text);
char* SodiumTextToCamel(const char* text);
char* SodiumTextToSnake(const char* text);

void SodiumDrawFPS(int x, int y);
void SodiumDrawTextCodepoint(SodiumFont font, int codepoint, SodiumVec2 position, float size,
                             SodiumColor tint);
void SodiumDrawTextCodepoints(SodiumFont font, const int* codepoints, int count,
                              SodiumVec2 position, float size, SodiumColor tint);

int SodiumGetCodepointCount(const char* text);
/* returns 0 at the terminator, size is set to the bytes used */
int SodiumGetCodepoint(const char* text, int* codepointSize);
int SodiumGetCodepointNext(const char* text, int* codepointSize);
/* text must point past the start of the string */
int SodiumGetCodepointPrevious(const char* text, int* codepointSize);
/* the returned bytes live in a thread local buffer and change on the next call */
const char* SodiumCodepointToUTF8(int codepoint, int* utf8Size);
/* returns an allocated string, free with SodiumFree */
char* SodiumTextCodepointsToUTF8(const int* codepoints, int count);
/* returns an allocated array, free with SodiumUnloadCodepoints */
int* SodiumLoadCodepoints(const char* text, int* count);
void SodiumUnloadCodepoints(int* codepoints);

float SodiumDegreesToRadians(float degrees);
float SodiumRadiansToDegrees(float radians);
/* swaps the bounds when min is greater than max */
float SodiumClamp(float value, float min, float max);
/* returns 0 when the input range is empty */
float SodiumNormalize(float value, float start, float end);
/* maps value from one range to another, the ranges may be reversed */
float SodiumRemap(float value, float inMin, float inMax, float outMin, float outMax);
/* folds value into the half open range [min, max) */
float SodiumWrap(float value, float min, float max);
int SodiumFloatEquals(float a, float b);

SodiumVec2 SodiumVec2Add(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2Subtract(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2Scale(SodiumVec2 v, float scale);
SodiumVec2 SodiumVec2Multiply(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2Negate(SodiumVec2 v);
float SodiumVec2Dot(SodiumVec2 a, SodiumVec2 b);
float SodiumVec2Length(SodiumVec2 v);
float SodiumVec2LengthSquared(SodiumVec2 v);
float SodiumVec2Distance(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2Normalize(SodiumVec2 v);
SodiumVec2 SodiumVec2Reflect(SodiumVec2 v, SodiumVec2 normal);
SodiumVec2 SodiumVec2Min(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2Max(SodiumVec2 a, SodiumVec2 b);
SodiumVec2 SodiumVec2MoveTowards(SodiumVec2 from, SodiumVec2 to, float maxDistance);
SodiumVec2 SodiumVec2Rotate(SodiumVec2 v, float angle);
float SodiumVec2LineAngle(SodiumVec2 start, SodiumVec2 end);
SodiumVec2 SodiumVec2Transform(SodiumVec2 v, SodiumMatrix matrix);

SodiumVec3 SodiumVec3Add(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Subtract(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Scale(SodiumVec3 v, float scale);
SodiumVec3 SodiumVec3Multiply(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Negate(SodiumVec3 v);
float SodiumVec3Dot(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Cross(SodiumVec3 a, SodiumVec3 b);
float SodiumVec3Length(SodiumVec3 v);
float SodiumVec3LengthSquared(SodiumVec3 v);
float SodiumVec3Distance(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Normalize(SodiumVec3 v);
SodiumVec3 SodiumVec3Lerp(SodiumVec3 from, SodiumVec3 to, float amount);
SodiumVec3 SodiumVec3Reflect(SodiumVec3 v, SodiumVec3 normal);
SodiumVec3 SodiumVec3Min(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3Max(SodiumVec3 a, SodiumVec3 b);
SodiumVec3 SodiumVec3MoveTowards(SodiumVec3 from, SodiumVec3 to, float maxDistance);
SodiumVec3 SodiumVec3Perpendicular(SodiumVec3 v);
/* makes v1 unit length, then v2 orthogonal to it and unit length */
void SodiumVec3OrthoNormalize(SodiumVec3* v1, SodiumVec3* v2);
SodiumVec3 SodiumVec3Transform(SodiumVec3 v, SodiumMatrix matrix);
SodiumVec3 SodiumVec3RotateByQuaternion(SodiumVec3 v, SodiumQuaternion q);

SodiumVec4 SodiumVec4Add(SodiumVec4 a, SodiumVec4 b);
SodiumVec4 SodiumVec4Subtract(SodiumVec4 a, SodiumVec4 b);
SodiumVec4 SodiumVec4Scale(SodiumVec4 v, float scale);
SodiumVec4 SodiumVec4Multiply(SodiumVec4 a, SodiumVec4 b);
SodiumVec4 SodiumVec4Negate(SodiumVec4 v);
float SodiumVec4Dot(SodiumVec4 a, SodiumVec4 b);
float SodiumVec4Length(SodiumVec4 v);
float SodiumVec4LengthSquared(SodiumVec4 v);
float SodiumVec4Distance(SodiumVec4 a, SodiumVec4 b);
SodiumVec4 SodiumVec4Normalize(SodiumVec4 v);
SodiumVec4 SodiumVec4Lerp(SodiumVec4 from, SodiumVec4 to, float amount);
SodiumVec4 SodiumVec4MoveTowards(SodiumVec4 from, SodiumVec4 to, float maxDistance);

SodiumQuaternion SodiumQuaternionIdentity(void);
SodiumQuaternion SodiumQuaternionAdd(SodiumQuaternion a, SodiumQuaternion b);
SodiumQuaternion SodiumQuaternionSubtract(SodiumQuaternion a, SodiumQuaternion b);
SodiumQuaternion SodiumQuaternionScale(SodiumQuaternion q, float scale);
SodiumQuaternion SodiumQuaternionMultiply(SodiumQuaternion a, SodiumQuaternion b);
float SodiumQuaternionLength(SodiumQuaternion q);
SodiumQuaternion SodiumQuaternionNormalize(SodiumQuaternion q);
SodiumQuaternion SodiumQuaternionInvert(SodiumQuaternion q);
SodiumQuaternion SodiumQuaternionLerp(SodiumQuaternion from, SodiumQuaternion to, float amount);
SodiumQuaternion SodiumQuaternionNlerp(SodiumQuaternion from, SodiumQuaternion to, float amount);
SodiumQuaternion SodiumQuaternionSlerp(SodiumQuaternion from, SodiumQuaternion to, float amount);
/* angle is in radians */
SodiumQuaternion SodiumQuaternionFromAxisAngle(SodiumVec3 axis, float angle);
/* euler angles are in radians, applied in Z, Y, X order */
SodiumQuaternion SodiumQuaternionFromEuler(float pitch, float yaw, float roll);
SodiumQuaternion SodiumQuaternionFromMatrix(SodiumMatrix matrix);
SodiumMatrix SodiumQuaternionToMatrix(SodiumQuaternion q);
SodiumVec3 SodiumQuaternionToEuler(SodiumQuaternion q);
SodiumVec3 SodiumQuaternionTransform(SodiumQuaternion q, SodiumVec3 v);

SodiumMatrix SodiumMatrixIdentity(void);
SodiumMatrix SodiumMatrixTranslate(float x, float y, float z);
/* angle is in radians */
SodiumMatrix SodiumMatrixRotate(SodiumVec3 axis, float angle);
SodiumMatrix SodiumMatrixRotateX(float angle);
SodiumMatrix SodiumMatrixRotateY(float angle);
SodiumMatrix SodiumMatrixRotateZ(float angle);
SodiumMatrix SodiumMatrixRotateXYZ(SodiumVec3 angles);
SodiumMatrix SodiumMatrixRotateZYX(SodiumVec3 angles);
SodiumMatrix SodiumMatrixScale(float x, float y, float z);
SodiumMatrix SodiumMatrixMultiply(SodiumMatrix left, SodiumMatrix right);
float SodiumMatrixDeterminant(SodiumMatrix matrix);
float SodiumMatrixTrace(SodiumMatrix matrix);
SodiumMatrix SodiumMatrixTranspose(SodiumMatrix matrix);
/* returns the identity when the matrix is singular */
SodiumMatrix SodiumMatrixInvert(SodiumMatrix matrix);
/* returns 0 when a scale axis is degenerate, all outputs are required */
int SodiumMatrixDecompose(SodiumMatrix matrix, SodiumVec3* translation,
                          SodiumQuaternion* rotation, SodiumVec3* scale);
SodiumFloat16 SodiumMatrixToFloatV(SodiumMatrix matrix);
SodiumMatrix SodiumMatrixFromFloatV(SodiumFloat16 value);
SodiumMatrix SodiumMatrixLookAt(SodiumVec3 eye, SodiumVec3 target, SodiumVec3 up);
/* fovy is in degrees, the result matches the Sodium renderer clip space */
SodiumMatrix SodiumMatrixPerspective(float fovy, float aspect, float nearPlane, float farPlane);
SodiumMatrix SodiumMatrixOrthographic(float width, float height, float nearPlane,
                                      float farPlane);

/* fragment and vertex GLSL with the library vertex interface, vertex may be NULL.
   uniforms are 4 floats per slot, up to 6 slots, pushed to the shader. */
#define SODIUM_SHADER_TEXTURE_SLOTS 4
SodiumShader SodiumLoadShader(const char* fragmentCode, const char* vertexCode);
void SodiumUnloadShader(SodiumShader shader);
void SodiumBeginShaderMode(SodiumShader shader);
void SodiumEndShaderMode(void);
void SodiumSetShaderValue(SodiumShader shader, int slot, float x, float y, float z, float w);
/* binds an extra sampler at set 2, slots 0 to SODIUM_SHADER_TEXTURE_SLOTS - 1 */
int SodiumSetShaderTexture(SodiumShader shader, int slot, SodiumTexture texture);
/* 3D shaders use the 3D vertex interface and the set 1 light block, slot 0 is pushed */
SodiumShader SodiumLoadShader3D(const char* fragmentCode, const char* vertexCode);
void SodiumBeginShaderMode3D(SodiumShader shader);
void SodiumEndShaderMode3D(void);
/* optional GPU path, check before loading, draw inside BeginMode3D */
int SodiumIsMeshShaderSupported(void);
SodiumShader SodiumLoadMeshShader(const char* meshCode, const char* fragmentCode);
void SodiumDrawMeshShaderTasks(SodiumShader shader, SodiumTexture texture, int groupsX,
                               int groupsY, int groupsZ);

/* compute shaders use set 0, bindings 0 to SODIUM_COMPUTE_STORAGE_SLOTS - 1, and
   six vec4 push constant slots. dispatches run before drawing in the same frame. */
#define SODIUM_COMPUTE_STORAGE_SLOTS 4
SodiumComputeShader SodiumLoadComputeShader(const char* code);
void SodiumUnloadComputeShader(SodiumComputeShader shader);
SodiumStorageBuffer SodiumLoadStorageBuffer(int size, const void* data);
void SodiumUnloadStorageBuffer(SodiumStorageBuffer buffer);
int SodiumUpdateStorageBuffer(SodiumStorageBuffer buffer, const void* data, int size);
/* call outside a frame, waits for the device and copies the mapped buffer */
int SodiumReadStorageBuffer(SodiumStorageBuffer buffer, void* data, int size);
int SodiumBindComputeStorageBuffer(SodiumComputeShader shader, int slot,
                                   SodiumStorageBuffer buffer);
int SodiumSetComputeValue(SodiumComputeShader shader, int slot, float x, float y, float z,
                          float w);
int SodiumDispatchCompute(SodiumComputeShader shader, int groupsX, int groupsY, int groupsZ);

#ifdef __cplusplus
}
#endif

#endif
