#include "sodium.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#ifndef SODIUM_NO_SHADERC
#include <shaderc/shaderc.h>
#endif
#include <vulkan/vulkan.h>

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>
#endif

#include "sodium_common.h"
#include "sodium_font.h"
#include "sodium_text.h"
#include <sodium_spirv.h>

#define SODIUM_FRAMES_IN_FLIGHT 2
#define SODIUM_PIPELINE_LAYOUTS 4
#define SODIUM_LAYOUT_SWAPCHAIN 0
#define SODIUM_LAYOUT_RGBA16F 1
#define SODIUM_LAYOUT_RGBA16F_DUAL 2
#define SODIUM_LAYOUT_R32F 3
#define SODIUM_CHUNK_VERTICES 65536
#define SODIUM_INITIAL_VERTICES (SODIUM_CHUNK_VERTICES * 4)
#define SODIUM_INITIAL_VERTICES_3D SODIUM_CHUNK_VERTICES
#define SODIUM_INITIAL_INSTANCES 256
#define SODIUM_MAX_RETIRED_VERTEX_BUFFERS 128
#define SODIUM_CHAR_QUEUE 64
#define SODIUM_KEY_QUEUE 64
#define SODIUM_MAX_TOUCH_POINTS 16
#define SODIUM_WINDOW_STATE_ALL                                                            \
    (SODIUM_WINDOW_STATE_RESIZABLE | SODIUM_WINDOW_STATE_FULLSCREEN |                       \
     SODIUM_WINDOW_STATE_BORDERLESS | SODIUM_WINDOW_STATE_ALWAYS_ON_TOP)
#define SODIUM_TEXT_EDITING_SIZE 256
#define SODIUM_LOG_MESSAGE_SIZE 1024
#define SODIUM_DIRECTORY_INITIAL_CAPACITY 16
#define SODIUM_PCG_MULTIPLIER 6364136223846793005ULL
#define SODIUM_PCG_DEFAULT_SEED 0x853c49e6748fea9bULL
#define SODIUM_SEQUENCE_HASH_MULTIPLIER 2654435761u
#define SODIUM_ANGLE_STEPS 192
#define SODIUM_BLEND_MODE_COUNT 4
#define SODIUM_SAMPLE_CLASSES 4
#define SODIUM_SHADER_UNIFORMS 6
#define SODIUM_PUSH_CONSTANT_SIZE (sizeof(float) * 32)
#define SODIUM_COMPUTE_STORAGE_SLOTS 4
#define SODIUM_MAX_COMPUTE_DISPATCHES 64
#define SODIUM_COMPUTE_FALLBACK_BYTES 256
#define SODIUM_EXTRA_POOL_SETS 16
#define SODIUM_FONT_ATLAS_COLUMNS 16
#define SODIUM_WHITE_TEXTURE_ID 1
#define SODIUM_GLYPH_WIDTH 8
#define SODIUM_GLYPH_HEIGHT 8
#define SODIUM_GLYPH_CELL_WIDTH (SODIUM_GLYPH_WIDTH + 2)
#define SODIUM_GLYPH_CELL_HEIGHT (SODIUM_GLYPH_HEIGHT + 2)
#define SODIUM_ATLAS_COLUMNS 16
#define SODIUM_ATLAS_ROWS 8
#define SODIUM_BUILTIN_GLYPH_COUNT 128
#define SODIUM_DEFAULT_GLYPH_COUNT ((126 - 32 + 1) + (255 - 160 + 1) + 8)
#define SODIUM_ATLAS_WIDTH (SODIUM_ATLAS_COLUMNS * SODIUM_GLYPH_CELL_WIDTH)
#define SODIUM_ATLAS_HEIGHT (SODIUM_ATLAS_ROWS * SODIUM_GLYPH_CELL_HEIGHT)
#define SODIUM_CIRCLE_SEGMENTS 32
#define SODIUM_SPLINE_DIVISIONS 24
#define SODIUM_MAX_POLYGON_SIDES 4096
#define SODIUM_MAX_FONT_PIXEL_SIZE 4096
#define SODIUM_INFINITE_TIMEOUT UINT64_MAX
#define SODIUM_COLOR_SCALE 255.0f
#define SODIUM_SRGB_THRESHOLD 0.04045f
#define SODIUM_SRGB_SLOPE 12.92f
#define SODIUM_SRGB_OFFSET 0.055f
#define SODIUM_SRGB_SCALE 1.055f
#define SODIUM_SRGB_EXPONENT 2.4f
#define SODIUM_PI 3.14159265358979f
#define SODIUM_DEGREES_TO_RADIANS (SODIUM_PI / 180.0f)
#define SODIUM_GESTURE_TAP_SECONDS 0.30
#define SODIUM_GESTURE_DOUBLE_TAP_SECONDS 0.35
#define SODIUM_GESTURE_HOLD_SECONDS 0.50
#define SODIUM_GESTURE_TAP_DISTANCE 10.0f
#define SODIUM_GESTURE_DRAG_DISTANCE 12.0f
#define SODIUM_GESTURE_SWIPE_DISTANCE 40.0f
#define SODIUM_GESTURE_SWIPE_SECONDS 0.50
#define SODIUM_GESTURE_PINCH_DISTANCE 4.0f
#define SODIUM_MIN_LENGTH 0.000001f
#define SODIUM_NEAR3D 0.01f
#define SODIUM_FAR3D 1000.0f
#define SODIUM_DEFAULT_FOVY 45.0f
#define SODIUM_SPHERE_RINGS 16
#define SODIUM_SPHERE_SEGMENTS 24
#define SODIUM_POINT3D_RADIUS 0.05f
#define SODIUM_OBJ_LINE_SIZE 4096
#define SODIUM_OBJ_FACE_VERTICES 64
#define SODIUM_MAX_NODE_DEPTH 65
#define SODIUM_MAX_MODE3D_DEPTH 8
#define SODIUM_DEFAULT_LIGHT_X -0.45f
#define SODIUM_DEFAULT_LIGHT_Y -1.0f
#define SODIUM_DEFAULT_LIGHT_Z -0.35f
#define SODIUM_DEFAULT_LIGHT_AMBIENT 0.35f
#define SODIUM_DEFAULT_SHININESS 16.0f
#define SODIUM_MAX_SHININESS 1024.0f
#define SODIUM_RANGE_2D 0
#define SODIUM_RANGE_3D_TRIANGLES 1
#define SODIUM_RANGE_3D_LINES 2
#define SODIUM_RANGE_3D_MESH 3
#define SODIUM_RANGE_2D_INSTANCED 4

#define SODIUM_GLB_MAGIC 0x46546C67u
#define SODIUM_GLB_JSON_CHUNK 0x4E4F534Au
#define SODIUM_GLB_BIN_CHUNK 0x004E4942u
#define SODIUM_MAX_MORPH_TARGETS 64
#define SODIUM_3D_TOPOLOGY_TRIANGLES 0
#define SODIUM_3D_TOPOLOGY_LINES 1
#define SODIUM_3D_TOPOLOGY_COUNT 2

#ifndef NDEBUG
#define SODIUM_VALIDATION_LAYER "VK_LAYER_KHRONOS_validation"
#endif

typedef struct SodiumVertex {
    float x;
    float y;
    float u;
    float v;
    float r;
    float g;
    float b;
    float a;
} SodiumVertex;

typedef struct SodiumVertex3D {
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    float unlit;
    float u;
    float v;
    float r;
    float g;
    float b;
    float a;
    float tx;
    float ty;
    float tz;
    float tw;
} SodiumVertex3D;

typedef struct SodiumInstanceData {
    float transform[16];
    float color[4];
    float params[4];
} SodiumInstanceData;

typedef struct SodiumVertexStream {
    VkBuffer buffers[SODIUM_FRAMES_IN_FLIGHT];
    VkDeviceMemory memories[SODIUM_FRAMES_IN_FLIGHT];
    void* mapped[SODIUM_FRAMES_IN_FLIGHT];
    uint32_t count;
    uint32_t capacity;
} SodiumVertexStream;

typedef struct SodiumScene3D {
    float viewProjection[16];
    float camera[4];
} SodiumScene3D;

typedef struct SodiumLightBlock {
    float direction[4];
    float ambient[4];
} SodiumLightBlock;

typedef struct SodiumPush3D {
    float viewProjection[16];
    float cameraPosition[4];
    float specular[4];
    float params[4];
    float values[4];
} SodiumPush3D;

_Static_assert(sizeof(SodiumPush3D) <= SODIUM_PUSH_CONSTANT_SIZE,
               "SodiumPush3D exceeds the push constant block");

typedef struct SodiumRange {
    uint32_t firstVertex;
    uint32_t vertexCount;
    VkBuffer vertexBuffer;
    uint32_t firstInstance;
    uint32_t instanceCount;
    uint32_t textureId;
    uint32_t normalTextureId;
    uint32_t shaderId;
    uint32_t shaderSequence;
    uint32_t blendMode;
    uint32_t pass;
    uint32_t kind;
    uint32_t scene;
    float normalScale;
    float specular[3];
    float shininess;
    uint32_t meshGroups[3];
    int depthTest;
    int depthWrite;
    int cullMode;
    VkRect2D scissor;
    float uniforms[SODIUM_SHADER_UNIFORMS][4];
} SodiumRange;

typedef struct SodiumClip {
    float x;
    float y;
    float width;
    float height;
} SodiumClip;

typedef struct SodiumPass {
    uint32_t targetId;
    uint32_t firstRange;
    int clear;
    int clearDepth;
    float depthValue;
    VkExtent2D extent;
    VkClearColorValue clearColor;
    VkClearColorValue clearColor1;
} SodiumPass;

typedef struct SodiumTouchPoint {
    SDL_FingerID id;
    float x;
    float y;
} SodiumTouchPoint;

typedef struct SodiumTextureData {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkSampler sampler;
    VkDescriptorSet descriptorSet;
    VkDescriptorSet extraSet;
    VkDescriptorPool extraPool;
    uint32_t width;
    uint32_t height;
    VkFormat format;
    SodiumTextureFilter filter;
    SodiumTextureWrap wrap;
    SodiumTextureWrap wrapV;
    VkDescriptorPool descriptorPool;
    VkImage msaaImage;
    VkDeviceMemory msaaMemory;
    VkImageView msaaView;
    VkImage depthImage;
    VkDeviceMemory depthMemory;
    VkImageView depthView;
    uint32_t depthTextureId;
    uint32_t colorTextureId;
    int depthInitialized;
    int msaaInitialized;
    int depthTexture;
    int pointOnly;
    uint32_t samples;
    uint32_t mipLevels;
    int followSamples;
    int colorCount;
    int layoutId;
    int used;
    int renderTarget;
    int renderAttachment;
    int destroyPending;
} SodiumTextureData;

typedef struct SodiumModelMaterial {
    char* name;
    SodiumTexture texture;
    SodiumTexture normalTexture;
    SodiumColor diffuse;
    SodiumColor specular;
    float shininess;
    float normalScale;
    int ownsTexture;
    int ownsNormalTexture;
} SodiumModelMaterial;

typedef struct SodiumModelMesh {
    SodiumVertex3D* vertices;
    uint32_t vertexCount;
    uint32_t vertexCapacity;
    uint32_t* jointIndices;
    float* jointWeights;
    float* morphDeltas;
    float* morphWeights;
    uint32_t morphTargetCount;
    VkBuffer vertexBuffers[SODIUM_FRAMES_IN_FLIGHT];
    VkDeviceMemory vertexMemories[SODIUM_FRAMES_IN_FLIGHT];
    void* vertexMapped[SODIUM_FRAMES_IN_FLIGHT];
    uint64_t cachedVersion[SODIUM_FRAMES_IN_FLIGHT];
    uint64_t cachedFrame[SODIUM_FRAMES_IN_FLIGHT];
    uint32_t material;
    uint32_t skin;
    uint32_t node;
    SodiumColor tint;
} SodiumModelMesh;

typedef struct SodiumModelNode {
    float restTranslation[3];
    float restRotation[4];
    float restScale[3];
    float translation[3];
    float rotation[4];
    float scale[3];
    float matrix[16];
    float global[16];
    int32_t parent;
    int hasMatrix;
} SodiumModelNode;

typedef struct SodiumModelSkin {
    uint32_t* joints;
    uint32_t jointCount;
    float* inverseBindMatrices;
    float* jointMatrices;
} SodiumModelSkin;

typedef struct SodiumModelAnimationChannel {
    uint32_t node;
    uint32_t path;
    uint32_t sampler;
} SodiumModelAnimationChannel;

typedef struct SodiumModelAnimationSampler {
    float* times;
    float* values;
    uint32_t keyCount;
    uint32_t components;
    int interpolation;
    int scalar;
} SodiumModelAnimationSampler;

typedef struct SodiumModelAnimationClip {
    char* name;
    SodiumModelAnimationChannel* channels;
    uint32_t channelCount;
    SodiumModelAnimationSampler* samplers;
    uint32_t samplerCount;
    float length;
} SodiumModelAnimationClip;

typedef struct SodiumModelData {
    SodiumModelMesh* meshes;
    uint32_t meshCount;
    uint32_t meshCapacity;
    SodiumModelMaterial* materials;
    uint32_t materialCount;
    uint32_t materialCapacity;
    SodiumModelNode* nodes;
    uint32_t nodeCount;
    SodiumModelSkin* skins;
    uint32_t skinCount;
    SodiumModelAnimationClip* animations;
    uint32_t animationCount;
    int animationClip;
    float animationTime;
    uint64_t geometryVersion;
    int used;
} SodiumModelData;

typedef struct SodiumObjRef {
    uint32_t position;
    uint32_t texcoord;
    uint32_t normal;
    int hasTexcoord;
    int hasNormal;
} SodiumObjRef;

typedef struct SodiumAnimationKey {
    float time;
    SodiumVec3 translation;
    SodiumVec3 axis;
    float angle;
    float scale;
} SodiumAnimationKey;

typedef struct SodiumAnimationTrack {
    uint32_t mesh;
    SodiumAnimationKey* keys;
    uint32_t keyCount;
    uint32_t keyCapacity;
} SodiumAnimationTrack;

typedef struct SodiumModelAnimationData {
    SodiumAnimationTrack* tracks;
    uint32_t trackCount;
    uint32_t trackCapacity;
    float length;
    int used;
} SodiumModelAnimationData;

typedef struct SodiumGlyph {
    float u0;
    float v0;
    float u1;
    float v1;
    int width;
    int height;
    int offsetX;
    int offsetY;
    int advance;
} SodiumGlyph;

typedef struct SodiumGlyphEntry {
    uint32_t codepoint;
    SodiumGlyph glyph;
} SodiumGlyphEntry;

typedef struct SodiumFontData {
    uint32_t textureId;
    int lineHeight;
    int used;
    int destroyPending;
    SodiumGlyphEntry* glyphs;
    uint32_t glyphCount;
    int spaceAdvance;
} SodiumFontData;

typedef struct SodiumShaderData {
    VkShaderModule vertexModule;
    VkShaderModule fragmentModule;
    VkShaderModule meshModule;
    VkPipeline pipelines[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                        [SODIUM_BLEND_MODE_COUNT];
    VkPipeline pipelines3D[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                          [SODIUM_BLEND_MODE_COUNT][SODIUM_3D_TOPOLOGY_COUNT];
    VkPipeline meshPipelines[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                            [SODIUM_BLEND_MODE_COUNT];
    VkDescriptorPool texturePool;
    VkDescriptorSet textureSets[SODIUM_FRAMES_IN_FLIGHT];
    SodiumTexture textures[SODIUM_SHADER_TEXTURE_SLOTS];
    uint64_t textureStamp[SODIUM_FRAMES_IN_FLIGHT];
    float values[SODIUM_SHADER_UNIFORMS][4];
    int is3D;
    int isMesh;
    int customVertex;
    uint32_t inputMask;
    int used;
    int destroyPending;
} SodiumShaderData;

typedef struct SodiumStorageBufferData {
    VkBuffer buffer;
    VkDeviceMemory memory;
    void* mapped;
    uint32_t size;
    int used;
} SodiumStorageBufferData;

typedef struct SodiumComputeShaderData {
    VkShaderModule module;
    VkPipeline pipeline;
    uint32_t bindings[SODIUM_COMPUTE_STORAGE_SLOTS];
    float values[SODIUM_SHADER_UNIFORMS][4];
    int used;
} SodiumComputeShaderData;

typedef struct SodiumComputeDispatch {
    uint32_t shaderId;
    uint32_t groups[3];
    uint32_t buffers[SODIUM_COMPUTE_STORAGE_SLOTS];
    float values[SODIUM_SHADER_UNIFORMS][4];
} SodiumComputeDispatch;

typedef struct SodiumPendingReload {
    int font;
    SodiumTexture texture;
    SodiumFont fontHandle;
    char* path;
    int pixelSize;
} SodiumPendingReload;

typedef struct SodiumTransform {
    float a;
    float b;
    float c;
    float d;
    float tx;
    float ty;
} SodiumTransform;

typedef struct SodiumPoolEntry {
    VkDescriptorPool pool;
    uint32_t freeSets;
} SodiumPoolEntry;

typedef struct SodiumRetiredModelBuffer {
    VkBuffer buffer;
    VkDeviceMemory memory;
    uint64_t serial;
} SodiumRetiredModelBuffer;

typedef enum SodiumRetiredKind {
    SODIUM_RETIRED_TEXTURE,
    SODIUM_RETIRED_FONT,
    SODIUM_RETIRED_SHADER
} SodiumRetiredKind;

typedef struct SodiumRetiredResource {
    uint64_t serial;
    SodiumRetiredKind kind;
    uint32_t slot;
} SodiumRetiredResource;

typedef struct SodiumContext {
    int initialized;
    int running;
    int sdlActive;
    char error[1024];
    char* clipboardText;
    int frameActive;
    int resizeRequested;
    int windowResized;
    int batchOverflowed;

    SDL_Window* window;
    SDL_WindowID windowId;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice physicalDevice;
    VkPhysicalDeviceMemoryProperties memoryProperties;
    uint32_t queueFamily;
    VkDevice device;
    VkQueue queue;

    VkSwapchainKHR swapchain;
    VkFormat swapchainFormat;
    VkExtent2D extent;
    uint32_t imageCount;
    VkImage* images;
    VkImageView* views;
    VkSemaphore* renderFinished;

    VkDescriptorSetLayout textureSetLayout;
    VkDescriptorSetLayout shaderSetLayout;
    VkDescriptorSetLayout instanceSetLayout;
    VkDescriptorSetLayout computeSetLayout;
    VkPipelineLayout computePipelineLayout;
    VkDescriptorPool computePools[SODIUM_FRAMES_IN_FLIGHT];
    int computePoolUsed[SODIUM_FRAMES_IN_FLIGHT];
    VkDescriptorPool computeOncePool;
    VkBuffer computeFallbackBuffer;
    VkDeviceMemory computeFallbackMemory;
    SodiumStorageBufferData* storageBuffers;
    uint32_t storageBufferCapacity;
    SodiumComputeShaderData* computeShaders;
    uint32_t computeShaderCapacity;
    SodiumComputeDispatch* computeDispatches;
    uint32_t computeDispatchCapacity;
    uint32_t computeDispatchCount;
    VkDescriptorPool instancePool;
    VkDescriptorSet instanceSets[SODIUM_FRAMES_IN_FLIGHT];
    VkBuffer instanceBuffers[SODIUM_FRAMES_IN_FLIGHT];
    VkDeviceMemory instanceMemories[SODIUM_FRAMES_IN_FLIGHT];
    void* instanceMapped[SODIUM_FRAMES_IN_FLIGHT];
    uint32_t instanceCapacity[SODIUM_FRAMES_IN_FLIGHT];
    uint32_t instanceCount;
    uint32_t drawCalls;
    uint32_t lastDrawCalls;
    int meshShaderSupported;
    PFN_vkCmdDrawMeshTasksEXT cmdDrawMeshTasks;
    VkPipelineLayout pipelineLayout;
    VkPipelineLayout meshPipelineLayout;
    VkPipeline pipelines[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                        [SODIUM_BLEND_MODE_COUNT];
    VkPipeline pipelines2DInstanced[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                                   [SODIUM_BLEND_MODE_COUNT];
    VkPipeline pipelines3D[SODIUM_PIPELINE_LAYOUTS][SODIUM_SAMPLE_CLASSES]
                          [SODIUM_BLEND_MODE_COUNT][SODIUM_3D_TOPOLOGY_COUNT];
    VkFormat pipelineFormat;
    VkFormat depthFormat;
    SodiumBlendMode blendMode;
    SodiumBlendMode blendMode3D;
    uint32_t sampleCount;
    VkImage msaaImage;
    VkDeviceMemory msaaMemory;
    VkImageView msaaView;
    VkImage depthImage;
    VkDeviceMemory depthMemory;
    VkImageView depthView;
    int swapchainDepthInitialized;
    int swapchainTransferSupported;
    int portabilityEnumeration;
    int screenshotRequested;
    char screenshotPath[512];
    VkBuffer screenshotBuffer;
    VkDeviceMemory screenshotMemory;
    SodiumPoolEntry* pools;
    uint32_t poolCount;
    uint32_t poolArrayCapacity;
    uint32_t currentPool;
    SodiumPoolEntry* extraPools;
    uint32_t extraPoolCount;
    uint32_t extraPoolArrayCapacity;

    VkCommandPool commandPool;
    VkCommandBuffer commandBuffers[SODIUM_FRAMES_IN_FLIGHT];
    VkCommandBuffer oneshotCommandBuffer;
    VkFence oneshotFence;
    VkSemaphore imageAvailable[SODIUM_FRAMES_IN_FLIGHT];
    VkFence fences[SODIUM_FRAMES_IN_FLIGHT];

    VkBuffer retiredVertexBuffers[SODIUM_MAX_RETIRED_VERTEX_BUFFERS];
    VkDeviceMemory retiredVertexMemories[SODIUM_MAX_RETIRED_VERTEX_BUFFERS];
    uint32_t retiredVertexFrames[SODIUM_MAX_RETIRED_VERTEX_BUFFERS];
    uint32_t retiredVertexCount;
    SodiumRetiredModelBuffer* retiredModelBuffers;
    uint32_t retiredModelBufferCount;
    uint32_t retiredModelBufferCapacity;
    SodiumRetiredResource* retiredResources;
    uint32_t retiredResourceCount;
    uint32_t retiredResourceCapacity;
    SodiumVertexStream stream2D;
    SodiumVertexStream stream3D;

    SodiumScene3D* scenes3D;
    uint32_t sceneCount;
    uint32_t sceneCapacity;
    uint32_t scene3DStack[SODIUM_MAX_MODE3D_DEPTH];
    uint32_t currentScene3D;
    int mode3DDepth;
    int mode3D;
    SodiumVec3 lightDirection3D;
    int lightEnabled3D;
    float lightAmbient3D;
    int depthTest3D;
    int depthWrite3D;
    SodiumCullMode3D cullMode3D;
    VkDescriptorSetLayout lightSetLayout;
    VkDescriptorPool lightPool;
    VkDescriptorSet lightSets[SODIUM_FRAMES_IN_FLIGHT];
    VkBuffer lightBuffers[SODIUM_FRAMES_IN_FLIGHT];
    VkDeviceMemory lightMemories[SODIUM_FRAMES_IN_FLIGHT];
    void* lightMapped[SODIUM_FRAMES_IN_FLIGHT];

    SodiumTransform* transforms;
    uint32_t transformCount;
    uint32_t transformCapacity;

    SodiumRange* ranges;
    uint32_t rangeCount;
    uint32_t rangeCapacity;

    SodiumClip* clips;
    uint32_t clipCount;
    uint32_t clipCapacity;
    VkRect2D currentScissor;
    int scissorDirty;

    SodiumPass* passes;
    uint32_t passCount;
    uint32_t passCapacity;
    uint32_t currentPass;

    SodiumTextureData* textures;
    uint32_t textureCapacity;
    uint32_t fontTextureId;
    SodiumFontData* fonts;
    uint32_t fontCapacity;
    int textLineSpacing;
    SodiumModelData* models;
    uint32_t modelCapacity;
    SodiumModelAnimationData* animations;
    uint32_t animationCapacity;
    SodiumShaderData* shaders;
    uint32_t shaderCapacity;
    uint32_t currentShader;
    uint32_t currentShader3D;
    uint32_t shaderValueSequence;
    uint64_t frameSerial;
    uint64_t textureRevision;

    uint32_t currentFrame;
    uint32_t imageIndex;
    int acquired;

    uint64_t frameStartNs;
    uint64_t fpsWindowNs;
    uint32_t fpsFrames;
    int fps;
    int targetFPS;
    uint64_t framePacingNs;
    double frameTime;
    SodiumPendingReload* pendingReloads;
    uint32_t pendingReloadCount;
    uint32_t pendingReloadCapacity;

    unsigned char keysDown[SODIUM_KEY_COUNT];
    unsigned char keysPressed[SODIUM_KEY_COUNT];
    unsigned char keysReleased[SODIUM_KEY_COUNT];
    unsigned char mouseDown[SODIUM_MOUSE_COUNT];
    unsigned char mousePressed[SODIUM_MOUSE_COUNT];
    unsigned char mouseReleased[SODIUM_MOUSE_COUNT];
    unsigned char gamepadButtonsDown[SODIUM_GAMEPAD_BUTTON_COUNT];
    unsigned char gamepadButtonsPressed[SODIUM_GAMEPAD_BUTTON_COUNT];
    float mouseWheel;
    SodiumVec2 mouseDelta;
    SodiumVec2 mouseLastPosition;
    int mousePositionValid;

    SodiumKey keyQueue[SODIUM_KEY_QUEUE];
    uint32_t keyQueueHead;
    uint32_t keyQueueTail;

    SDL_Cursor* cursors[SODIUM_MOUSE_CURSOR_COUNT];
    SodiumMouseCursor mouseCursor;

    SodiumTouchPoint touches[SODIUM_MAX_TOUCH_POINTS];
    int touchCount;

    unsigned int gesturesEnabled;
    unsigned int gestureDetected;
    float gestureHoldDuration;
    SodiumVec2 gestureDragVector;
    float gestureDragAngle;
    SodiumVec2 gesturePinchVector;
    float gesturePinchAngle;
    int gestureTracking;
    int gestureWasDown;
    int gestureLastWasTap;
    SodiumVec2 gestureStart;
    SodiumVec2 gestureLastPosition;
    SodiumVec2 gestureLastTapPosition;
    double gestureStartTime;
    double gestureLastTapTime;
    float gesturePreviousPinchDistance;
    int gesturePinchActive;

    uint32_t charQueue[SODIUM_CHAR_QUEUE];
    uint32_t charQueueHead;
    uint32_t charQueueTail;
    char textEditing[SODIUM_TEXT_EDITING_SIZE];
    int textEditingCursor;
    SDL_Gamepad* gamepad;
    SDL_JoystickID gamepadId;
    uint32_t gamepadPollCounter;
    SDL_ThreadID ownerThread;
    int threadBound;

    SodiumColor clearColor;

#ifndef NDEBUG
    VkDebugUtilsMessengerEXT debugMessenger;
    int validationEnabled;
#endif
} SodiumContext;

static SodiumContext g_default;
static _Thread_local SodiumContext* g_current;

static SodiumContext* sodium_current(void) {
    return g_current != NULL ? g_current : &g_default;
}
#define ctx (*sodium_current())

static float sodium_srgb_table[256];
static float sodium_cos_table[SODIUM_ANGLE_STEPS];
static float sodium_sin_table[SODIUM_ANGLE_STEPS];
static SDL_SpinLock sodium_math_lock;
static SDL_AtomicInt sodium_math_ready;

static float sodium_srgb_to_linear_value(float value) {
    if (value <= SODIUM_SRGB_THRESHOLD) {
        return value / SODIUM_SRGB_SLOPE;
    }
    return powf((value + SODIUM_SRGB_OFFSET) / SODIUM_SRGB_SCALE, SODIUM_SRGB_EXPONENT);
}

static void sodium_init_math(void) {
    if (SDL_GetAtomicInt(&sodium_math_ready) != 0) {
        return;
    }
    SDL_LockSpinlock(&sodium_math_lock);
    if (SDL_GetAtomicInt(&sodium_math_ready) == 0) {
        for (int index = 0; index < 256; index++) {
            sodium_srgb_table[index] =
                sodium_srgb_to_linear_value((float)index / SODIUM_COLOR_SCALE);
        }
        for (int index = 0; index < SODIUM_ANGLE_STEPS; index++) {
            const float angle = 6.283185307179586f * (float)index / (float)SODIUM_ANGLE_STEPS;
            sodium_cos_table[index] = cosf(angle);
            sodium_sin_table[index] = sinf(angle);
        }
        SDL_SetAtomicInt(&sodium_math_ready, 1);
    }
    SDL_UnlockSpinlock(&sodium_math_lock);
}

static void sodium_handle_event(const SDL_Event* event);
static void sodium_update_gamepad_buttons(void);
static void sodium_update_gestures(void);
static uint32_t sodium_find_memory_type(uint32_t typeBits, VkMemoryPropertyFlags properties);
static uint32_t sodium_utf8_decode(const char* text, int* length);
static int sodium_check_thread(void);
static int sodium_recreate_pipeline(void);
static int sodium_rebuild_render_targets(void);
static int sodium_rebuild_render_target_msaa(void);
static void sodium_destroy_render_target_msaa(SodiumTextureData* texture);
static void sodium_destroy_render_target_depth(SodiumTextureData* texture);
static void sodium_write_texture_extra_set(SodiumTextureData* texture);
static void sodium_model_free(SodiumModelData* model);
static void sodium_animation_free(SodiumModelAnimationData* animation);
static unsigned char sodium_linear_to_srgb_byte(float value);

static void sodium_set_error(const char* message) {
    snprintf(ctx.error, sizeof ctx.error, "%s", message);
}

static void sodium_set_sdl_error(const char* function) {
    snprintf(ctx.error, sizeof ctx.error, "%s: %s", function, SDL_GetError());
}

static const char* const sodium_log_names[] = {"INFO", "WARNING", "ERROR"};

static _Thread_local SodiumLogLevel g_logLevel = SODIUM_LOG_INFO;
static _Thread_local uint64_t g_randomState;
static _Thread_local uint64_t g_randomIncrement;
static _Thread_local int g_randomReady;

void SodiumSetLogLevel(SodiumLogLevel level) {
    if (level < SODIUM_LOG_INFO || level > SODIUM_LOG_ERROR) {
        return;
    }
    g_logLevel = level;
}

static void sodium_trace_write(SodiumLogLevel level, const char* message) {
    if (level < g_logLevel || level < SODIUM_LOG_INFO || level > SODIUM_LOG_ERROR ||
        message == NULL) {
        return;
    }
    fprintf(stderr, "[%s] %s\n", sodium_log_names[level], message);
}

void SodiumTraceLogV(SodiumLogLevel level, const char* message, va_list args) {
    if (level < g_logLevel || level < SODIUM_LOG_INFO || level > SODIUM_LOG_ERROR ||
        message == NULL) {
        return;
    }
    char buffer[SODIUM_LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof buffer, message, args);
    sodium_trace_write(level, buffer);
}

void SodiumTraceLogMessage(SodiumLogLevel level, const char* message) {
    sodium_trace_write(level, message);
}

void SodiumTraceLog(SodiumLogLevel level, const char* message, ...) {
    va_list args;
    va_start(args, message);
    SodiumTraceLogV(level, message, args);
    va_end(args);
}

static uint32_t sodium_random_step(void) {
    const uint64_t previous = g_randomState;
    g_randomState = previous * SODIUM_PCG_MULTIPLIER + g_randomIncrement;
    const uint32_t shifted = (uint32_t)(((previous >> 18u) ^ previous) >> 27u);
    const uint32_t rotation = (uint32_t)(previous >> 59u);
    return (shifted >> rotation) | (shifted << ((-rotation) & 31));
}

static uint32_t sodium_random_next(void) {
    if (!g_randomReady) {
        SodiumSetRandomSeed((unsigned int)SODIUM_PCG_DEFAULT_SEED);
    }
    return sodium_random_step();
}

void SodiumSetRandomSeed(unsigned int seed) {
    g_randomState = 0;
    g_randomIncrement = ((uint64_t)seed << 1u) | 1u;
    g_randomReady = 1;
    (void)sodium_random_step();
    g_randomState += seed;
    (void)sodium_random_step();
}

int SodiumGetRandomValue(int min, int max) {
    if (min > max) {
        const int temporary = min;
        min = max;
        max = temporary;
    }
    const uint64_t span = (uint64_t)((int64_t)max - (int64_t)min) + 1u;
    const uint64_t value =
        ((uint64_t)sodium_random_next() << 32u) | (uint64_t)sodium_random_next();
    return (int)((int64_t)min + (int64_t)(value % span));
}

float SodiumGetRandomFloat(float min, float max) {
    if (!isfinite(min) || !isfinite(max)) {
        return 0.0f;
    }
    if (min > max) {
        const float temporary = min;
        min = max;
        max = temporary;
    }
    const float scale = (float)sodium_random_next() / 4294967296.0f;
    return min + (max - min) * scale;
}

int* SodiumLoadRandomSequence(int count, int min, int max) {
    if (count <= 0) {
        return NULL;
    }
    if (min > max) {
        const int temporary = min;
        min = max;
        max = temporary;
    }
    const uint64_t span = (uint64_t)((int64_t)max - (int64_t)min) + 1u;
    if ((uint64_t)count > span) {
        sodium_set_error("random sequence count exceeds the value range");
        return NULL;
    }
    if ((size_t)count > SIZE_MAX / sizeof(int)) {
        sodium_set_error("out of memory");
        return NULL;
    }
    int* sequence = malloc((size_t)count * sizeof(int));
    if (sequence == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    size_t capacity = 8;
    const size_t needed = (size_t)count * 2u;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2u) {
            capacity = needed;
            break;
        }
        capacity *= 2u;
    }
    int* table = malloc(capacity * sizeof(int));
    unsigned char* used = calloc(capacity, 1u);
    if (table == NULL || used == NULL) {
        free(sequence);
        free(table);
        free(used);
        sodium_set_error("out of memory");
        return NULL;
    }
    for (int index = 0; index < count; index++) {
        int value = min;
        for (;;) {
            const uint64_t randomValue =
                ((uint64_t)sodium_random_next() << 32u) | (uint64_t)sodium_random_next();
            value = (int)((int64_t)min + (int64_t)(randomValue % span));
            size_t slot = ((uint32_t)value * SODIUM_SEQUENCE_HASH_MULTIPLIER) & (capacity - 1u);
            while (used[slot] && table[slot] != value) {
                slot = (slot + 1u) & (capacity - 1u);
            }
            if (!used[slot]) {
                table[slot] = value;
                used[slot] = 1;
                break;
            }
        }
        sequence[index] = value;
    }
    free(table);
    free(used);
    return sequence;
}

void SodiumUnloadRandomSequence(int* sequence) {
    free(sequence);
}

char* SodiumLoadFileText(const char* fileName) {
    if (fileName == NULL) {
        return NULL;
    }
    void* data = SDL_LoadFile(fileName, NULL);
    if (data == NULL) {
        sodium_set_sdl_error("SDL_LoadFile");
        return NULL;
    }
    return data;
}

int SodiumSaveFileText(const char* fileName, const char* text) {
    if (fileName == NULL || text == NULL) {
        return 0;
    }
    if (!SDL_SaveFile(fileName, text, SDL_strlen(text))) {
        sodium_set_sdl_error("SDL_SaveFile");
        return 0;
    }
    return 1;
}

void SodiumFree(void* pointer) {
    SDL_free(pointer);
}

const char* SodiumGetBasePath(void) {
    const char* path = SDL_GetBasePath();
    if (path == NULL) {
        sodium_set_sdl_error("SDL_GetBasePath");
    }
    return path;
}

char* SodiumGetPrefPath(const char* organization, const char* application) {
    if (organization == NULL || application == NULL) {
        sodium_set_error("invalid pref path");
        return NULL;
    }
    char* path = SDL_GetPrefPath(organization, application);
    if (path == NULL) {
        sodium_set_sdl_error("SDL_GetPrefPath");
    }
    return path;
}

typedef struct SodiumDir {
    char** names;
    int count;
    int capacity;
    int index;
} SodiumDir;

static SDL_EnumerationResult SDLCALL sodium_directory_entry(void* userdata, const char* directory,
                                                            const char* name) {
    (void)directory;
    SodiumDir* dir = userdata;
    if (dir->count >= dir->capacity) {
        if (dir->capacity > INT_MAX / 2) {
            return SDL_ENUM_FAILURE;
        }
        const int capacity =
            dir->capacity > 0 ? dir->capacity * 2 : SODIUM_DIRECTORY_INITIAL_CAPACITY;
        if ((size_t)capacity > SIZE_MAX / sizeof(char*)) {
            return SDL_ENUM_FAILURE;
        }
        char** names = realloc(dir->names, (size_t)capacity * sizeof(char*));
        if (names == NULL) {
            return SDL_ENUM_FAILURE;
        }
        dir->names = names;
        dir->capacity = capacity;
    }
    char* copy = SDL_strdup(name);
    if (copy == NULL) {
        return SDL_ENUM_FAILURE;
    }
    dir->names[dir->count++] = copy;
    return SDL_ENUM_CONTINUE;
}

static int sodium_compare_names(const void* left, const void* right) {
    const char* const* leftName = left;
    const char* const* rightName = right;
    return strcmp(*leftName, *rightName);
}

SodiumDir* SodiumOpenDirectory(const char* directory) {
    if (directory == NULL) {
        return NULL;
    }
    SodiumDir* dir = calloc(1, sizeof *dir);
    if (dir == NULL) {
        return NULL;
    }
    if (!SDL_EnumerateDirectory(directory, sodium_directory_entry, dir)) {
        sodium_set_sdl_error("SDL_EnumerateDirectory");
        SodiumCloseDirectory(dir);
        return NULL;
    }
    if (dir->count > 1) {
        qsort(dir->names, (size_t)dir->count, sizeof(char*), sodium_compare_names);
    }
    return dir;
}

const char* SodiumReadDirectory(SodiumDir* dir) {
    if (dir == NULL || dir->index >= dir->count) {
        return NULL;
    }
    return dir->names[dir->index++];
}

void SodiumCloseDirectory(SodiumDir* dir) {
    if (dir == NULL) {
        return;
    }
    for (int index = 0; index < dir->count; index++) {
        SDL_free(dir->names[index]);
    }
    free(dir->names);
    free(dir);
}

int SodiumFileExists(const char* fileName) {
    SDL_PathInfo info;
    if (fileName == NULL || !SDL_GetPathInfo(fileName, &info)) {
        return 0;
    }
    return info.type == SDL_PATHTYPE_FILE;
}

int SodiumDirectoryExists(const char* directory) {
    SDL_PathInfo info;
    if (directory == NULL || !SDL_GetPathInfo(directory, &info)) {
        return 0;
    }
    return info.type == SDL_PATHTYPE_DIRECTORY;
}

const char* SodiumGetFileName(const char* filePath) {
    if (filePath == NULL) {
        return NULL;
    }
    const char* name = filePath;
    for (const char* cursor = filePath; *cursor != '\0'; cursor++) {
        if (*cursor == '/' || *cursor == '\\') {
            name = cursor + 1;
        }
    }
    return name;
}

const char* SodiumGetFileExtension(const char* fileName) {
    const char* name = SodiumGetFileName(fileName);
    if (name == NULL) {
        return NULL;
    }
    const char* dot = SDL_strrchr(name, '.');
    if (dot == NULL || dot[1] == '\0') {
        return NULL;
    }
    return dot + 1;
}

int SodiumIsFileExtension(const char* fileName, const char* extension) {
    const char* actual = SodiumGetFileExtension(fileName);
    if (actual == NULL || extension == NULL) {
        return 0;
    }
    if (*extension == '.') {
        extension++;
    }
    return SDL_strcasecmp(actual, extension) == 0;
}

char* SodiumGetFileNameWithoutExt(const char* filePath) {
    const char* name = SodiumGetFileName(filePath);
    if (name == NULL) {
        return NULL;
    }
    const char* dot = SDL_strrchr(name, '.');
    const size_t length = dot != NULL && dot > name ? (size_t)(dot - name) : SDL_strlen(name);
    char* copy = SDL_malloc(length + 1);
    if (copy == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    SDL_memcpy(copy, name, length);
    copy[length] = '\0';
    return copy;
}

char* SodiumGetDirectoryPath(const char* filePath) {
    const char* name = SodiumGetFileName(filePath);
    if (name == NULL) {
        return NULL;
    }
    size_t length = (size_t)(name - filePath);
    if (length == 0) {
        return SDL_strdup(".");
    }
    while (length > 0 && (filePath[length - 1] == '/' || filePath[length - 1] == '\\')) {
        length--;
    }
    if (length == 0) {
        length = 1;
    }
    char* directory = SDL_malloc(length + 1);
    if (directory == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    SDL_memcpy(directory, filePath, length);
    directory[length] = '\0';
    return directory;
}

char* SodiumGetWorkingDirectory(void) {
    char* directory = SDL_GetCurrentDirectory();
    if (directory == NULL) {
        sodium_set_sdl_error("SDL_GetCurrentDirectory");
    }
    return directory;
}

int SodiumMakeDirectory(const char* directory) {
    if (directory == NULL) {
        return 0;
    }
    if (!SDL_CreateDirectory(directory)) {
        sodium_set_sdl_error("SDL_CreateDirectory");
        return 0;
    }
    return 1;
}

int SodiumGetFileLength(const char* fileName) {
    SDL_PathInfo info;
    if (fileName == NULL || !SDL_GetPathInfo(fileName, &info) ||
        info.type != SDL_PATHTYPE_FILE) {
        return 0;
    }
    return info.size > (Uint64)INT_MAX ? INT_MAX : (int)info.size;
}

int64_t SodiumGetFileModTime(const char* fileName) {
    SDL_PathInfo info;
    if (fileName == NULL || !SDL_GetPathInfo(fileName, &info) || info.modify_time < 0) {
        return 0;
    }
    return (int64_t)(info.modify_time / 1000000000);
}

int SodiumOpenURL(const char* url) {
    if (url == NULL) {
        return 0;
    }
    if (!SDL_OpenURL(url)) {
        sodium_set_sdl_error("SDL_OpenURL");
        return 0;
    }
    return 1;
}

typedef struct SodiumDialogState {
    SDL_Mutex* mutex;
    char* path;
    int done;
} SodiumDialogState;

static void SDLCALL sodium_dialog_callback(void* userdata, const char* const* filelist,
                                            int filter) {
    (void)filter;
    SodiumDialogState* state = userdata;
    SDL_LockMutex(state->mutex);
    if (filelist != NULL && filelist[0] != NULL) {
        state->path = SDL_strdup(filelist[0]);
    }
    state->done = 1;
    SDL_UnlockMutex(state->mutex);
}

static char* sodium_show_file_dialog(int save, const char* title, const char* filterName,
                                     const char* filterPattern, const char* defaultPath) {
    if (!ctx.initialized) {
        sodium_set_error("call file dialogs after SodiumInitWindow");
        return NULL;
    }
    SodiumDialogState state = {0};
    state.mutex = SDL_CreateMutex();
    if (state.mutex == NULL) {
        sodium_set_sdl_error("SDL_CreateMutex");
        return NULL;
    }
    SDL_DialogFileFilter filter = {filterName != NULL ? filterName : "Files", filterPattern};
    SDL_PropertiesID properties = SDL_CreateProperties();
    if (properties == 0) {
        sodium_set_sdl_error("SDL_CreateProperties");
        SDL_DestroyMutex(state.mutex);
        return NULL;
    }
    if (title != NULL) {
        SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_TITLE_STRING, title);
    }
    if (defaultPath != NULL) {
        SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_LOCATION_STRING, defaultPath);
    }
    if (filterPattern != NULL) {
        SDL_SetPointerProperty(properties, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, &filter);
        SDL_SetNumberProperty(properties, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, 1);
    }
    if (ctx.window != NULL) {
        SDL_SetPointerProperty(properties, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, ctx.window);
    }
    SDL_ShowFileDialogWithProperties(
        save ? SDL_FILEDIALOG_SAVEFILE : SDL_FILEDIALOG_OPENFILE, sodium_dialog_callback,
        &state, properties);
    for (;;) {
        SDL_LockMutex(state.mutex);
        const int done = state.done;
        SDL_UnlockMutex(state.mutex);
        if (done) {
            break;
        }
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    SDL_LockMutex(state.mutex);
    char* path = state.path;
    state.path = NULL;
    SDL_UnlockMutex(state.mutex);
    SDL_DestroyMutex(state.mutex);
    SDL_DestroyProperties(properties);
    return path;
}

char* SodiumOpenFileDialog(const char* title, const char* filterName,
                           const char* filterPattern, const char* defaultPath) {
    return sodium_show_file_dialog(0, title, filterName, filterPattern, defaultPath);
}

char* SodiumSaveFileDialog(const char* title, const char* filterName,
                           const char* filterPattern, const char* defaultPath) {
    return sodium_show_file_dialog(1, title, filterName, filterPattern, defaultPath);
}

static int sodium_fail(const char* message) {
    sodium_set_error(message);
    fprintf(stderr, "sodium: %s\n", message);
    return 0;
}

static int sodium_vk_fail(const char* function, VkResult result) {
    snprintf(ctx.error, sizeof ctx.error, "%s failed with VkResult %d", function, (int)result);
    fprintf(stderr, "sodium: %s\n", ctx.error);
    return 0;
}

static int sodium_reserve(void** data, uint32_t* capacity, uint32_t needed, size_t elementSize) {
    if (needed <= *capacity) {
        return 1;
    }
    uint32_t newCapacity = *capacity > 0 ? *capacity : 8;
    while (newCapacity < needed) {
        if (newCapacity > UINT32_MAX / 2) {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2;
    }
    if (elementSize != 0 && (size_t)newCapacity > SIZE_MAX / elementSize) {
        return sodium_fail("out of memory");
    }
    void* resized = realloc(*data, (size_t)newCapacity * elementSize);
    if (!resized) {
        return sodium_fail("out of memory");
    }
    *data = resized;
    *capacity = newCapacity;
    return 1;
}

static void sodium_bump_texture_revision(void) {
    ctx.textureRevision++;
}

typedef void (*SodiumSlotAcquired)(void);

static int sodium_acquire_slot(void** data, uint32_t* capacity, size_t elementSize,
                               size_t usedOffset, uint32_t* slot,
                               SodiumSlotAcquired onAcquire) {
    for (uint32_t index = 0; index < *capacity; index++) {
        const unsigned char* element = (const unsigned char*)*data + (size_t)index * elementSize;
        const int* used = (const int*)(element + usedOffset);
        if (!*used) {
            *slot = index;
            if (onAcquire != NULL) {
                onAcquire();
            }
            return 1;
        }
    }
    const uint32_t oldCapacity = *capacity;
    if (!sodium_reserve(data, capacity, oldCapacity + 1, elementSize)) {
        return 0;
    }
    memset((unsigned char*)*data + (size_t)oldCapacity * elementSize, 0,
           (size_t)(*capacity - oldCapacity) * elementSize);
    *slot = oldCapacity;
    if (onAcquire != NULL) {
        onAcquire();
    }
    return 1;
}

static int sodium_acquire_texture_slot(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.textures, &ctx.textureCapacity,
                               sizeof(SodiumTextureData), offsetof(SodiumTextureData, used),
                               slot, sodium_bump_texture_revision);
}

static int sodium_acquire_font_slot(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.fonts, &ctx.fontCapacity,
                               sizeof(SodiumFontData), offsetof(SodiumFontData, used), slot,
                               NULL);
}

static void sodium_release_descriptor_set(VkDescriptorPool pool) {
    for (uint32_t index = 0; index < ctx.poolCount; index++) {
        if (ctx.pools[index].pool == pool) {
            ctx.pools[index].freeSets++;
            return;
        }
    }
}

static int sodium_reserve_descriptor_set(void) {
    if (ctx.poolCount > 0 && ctx.pools[ctx.currentPool].freeSets > 0) {
        ctx.pools[ctx.currentPool].freeSets--;
        return 1;
    }
    for (uint32_t index = 0; index < ctx.poolCount; index++) {
        if (ctx.pools[index].freeSets > 0) {
            ctx.currentPool = index;
            ctx.pools[index].freeSets--;
            return 1;
        }
    }

    uint32_t poolCapacity = ctx.textureCapacity > 64 ? ctx.textureCapacity : 64;
    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = poolCapacity;

    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets = poolCapacity;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;

    VkDescriptorPool pool = VK_NULL_HANDLE;
    const VkResult result = vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &pool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }

    if (!sodium_reserve((void**)&ctx.pools, &ctx.poolArrayCapacity, ctx.poolCount + 1,
                        sizeof(SodiumPoolEntry))) {
        vkDestroyDescriptorPool(ctx.device, pool, NULL);
        return 0;
    }
    ctx.pools[ctx.poolCount].pool = pool;
    ctx.pools[ctx.poolCount].freeSets = poolCapacity - 1;
    ctx.currentPool = ctx.poolCount;
    ctx.poolCount++;
    return 1;
}

typedef VkResult (*SodiumEnumerateProperties)(void* data, uint32_t* count, void* properties);

static int sodium_has_named_property(void* data, SodiumEnumerateProperties enumerate,
                                     size_t stride, size_t nameOffset, const char* name) {
    uint32_t count = 0;
    if (enumerate(data, &count, NULL) != VK_SUCCESS || count == 0 ||
        (size_t)count > SIZE_MAX / stride) {
        return 0;
    }
    void* properties = malloc(stride * count);
    if (properties == NULL) {
        return 0;
    }
    const VkResult result = enumerate(data, &count, properties);
    int found = 0;
    if (result == VK_SUCCESS) {
        for (uint32_t index = 0; index < count; index++) {
            const char* candidate =
                (const char*)properties + (size_t)index * stride + nameOffset;
            if (strcmp(candidate, name) == 0) {
                found = 1;
                break;
            }
        }
    }
    free(properties);
    return found;
}

static VkResult sodium_enumerate_instance_layers(void* data, uint32_t* count, void* properties) {
    (void)data;
    return vkEnumerateInstanceLayerProperties(count, (VkLayerProperties*)properties);
}

static VkResult sodium_enumerate_instance_extensions(void* data, uint32_t* count,
                                                     void* properties) {
    (void)data;
    return vkEnumerateInstanceExtensionProperties(NULL, count,
                                                  (VkExtensionProperties*)properties);
}

static VkResult sodium_enumerate_device_extensions(void* data, uint32_t* count,
                                                   void* properties) {
    const VkPhysicalDevice device = *(const VkPhysicalDevice*)data;
    return vkEnumerateDeviceExtensionProperties(device, NULL, count,
                                                (VkExtensionProperties*)properties);
}

#ifndef NDEBUG
static int sodium_has_instance_layer(const char* name) {
    return sodium_has_named_property(NULL, sodium_enumerate_instance_layers,
                                     sizeof(VkLayerProperties),
                                     offsetof(VkLayerProperties, layerName), name);
}
#endif

static int sodium_has_instance_extension(const char* name) {
    return sodium_has_named_property(NULL, sodium_enumerate_instance_extensions,
                                     sizeof(VkExtensionProperties),
                                     offsetof(VkExtensionProperties, extensionName), name);
}

static int sodium_has_device_extension(const char* name) {
    return sodium_has_named_property(&ctx.physicalDevice, sodium_enumerate_device_extensions,
                                     sizeof(VkExtensionProperties),
                                     offsetof(VkExtensionProperties, extensionName), name);
}

#ifndef NDEBUG
static VKAPI_ATTR VkBool32 VKAPI_CALL sodium_debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT types,
    const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
    void* userData) {
    (void)severity;
    (void)types;
    (void)userData;
    fprintf(stderr, "sodium validation: %s\n", callbackData->pMessage);
    return VK_FALSE;
}

static int sodium_create_debug_messenger(void) {
    PFN_vkCreateDebugUtilsMessengerEXT create =
        (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            ctx.instance, "vkCreateDebugUtilsMessengerEXT");
    if (!create) {
        return sodium_fail("vkCreateDebugUtilsMessengerEXT is not available");
    }

    VkDebugUtilsMessengerCreateInfoEXT info = {0};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = sodium_debug_callback;

    const VkResult result = create(ctx.instance, &info, NULL, &ctx.debugMessenger);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDebugUtilsMessengerEXT", result);
    }
    return 1;
}
#endif

static uint32_t sodium_query_api_version(void) {
    uint32_t version = VK_API_VERSION_1_0;
    PFN_vkEnumerateInstanceVersion enumerate =
        (PFN_vkEnumerateInstanceVersion)vkGetInstanceProcAddr(NULL, "vkEnumerateInstanceVersion");
    if (enumerate != NULL && enumerate(&version) != VK_SUCCESS) {
        version = VK_API_VERSION_1_0;
    }
    if (version > VK_API_VERSION_1_3) {
        version = VK_API_VERSION_1_3;
    }
    return version;
}

static int sodium_create_instance(void) {
    const uint32_t apiVersion = sodium_query_api_version();
    if (apiVersion < VK_API_VERSION_1_3) {
        return sodium_fail("sodium requires a Vulkan 1.3 loader");
    }

    uint32_t extensionCount = 0;
    const char* const* extensionNames = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!extensionNames) {
        sodium_set_sdl_error("SDL_Vulkan_GetInstanceExtensions");
        return 0;
    }

    const char** extensions = malloc(sizeof(char*) * (extensionCount + 2));
    if (!extensions) {
        return sodium_fail("out of memory");
    }
    memcpy(extensions, extensionNames, sizeof(char*) * extensionCount);
    uint32_t extensionTotal = extensionCount;

    ctx.portabilityEnumeration = sodium_has_instance_extension("VK_KHR_portability_enumeration");
    if (ctx.portabilityEnumeration) {
        extensions[extensionTotal++] = "VK_KHR_portability_enumeration";
    }

    const char* layers[1];
    uint32_t layerCount = 0;

#ifndef NDEBUG
    if (sodium_has_instance_layer(SODIUM_VALIDATION_LAYER) &&
        sodium_has_instance_extension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
        layers[layerCount++] = SODIUM_VALIDATION_LAYER;
        extensions[extensionTotal++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        ctx.validationEnabled = 1;
    } else {
        fprintf(stderr, "sodium: validation layers are not available\n");
    }
#endif

    VkApplicationInfo applicationInfo = {0};
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pApplicationName = "sodium";
    applicationInfo.apiVersion = apiVersion;

    VkInstanceCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &applicationInfo;
    info.enabledExtensionCount = extensionTotal;
    info.ppEnabledExtensionNames = extensions;
    info.enabledLayerCount = layerCount;
    info.ppEnabledLayerNames = layers;
    if (ctx.portabilityEnumeration) {
        info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }

    const VkResult result = vkCreateInstance(&info, NULL, &ctx.instance);
    free(extensions);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateInstance", result);
    }
    return 1;
}

static int sodium_create_surface(void) {
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(ctx.window, ctx.instance, NULL, &surface)) {
        sodium_set_sdl_error("SDL_Vulkan_CreateSurface");
        return 0;
    }
    ctx.surface = surface;
    return 1;
}

static int sodium_pick_physical_device(void) {
    uint32_t count = 0;
    VkResult result = vkEnumeratePhysicalDevices(ctx.instance, &count, NULL);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkEnumeratePhysicalDevices", result);
    }
    if (count == 0) {
        return sodium_fail("no vulkan device found");
    }

    VkPhysicalDevice* devices = malloc(sizeof(VkPhysicalDevice) * count);
    if (!devices) {
        return sodium_fail("out of memory");
    }
    result = vkEnumeratePhysicalDevices(ctx.instance, &count, devices);
    if (result != VK_SUCCESS) {
        free(devices);
        return sodium_vk_fail("vkEnumeratePhysicalDevices", result);
    }

    int found = 0;
    for (int pass = 0; pass < 2 && !found; pass++) {
        for (uint32_t deviceIndex = 0; deviceIndex < count && !found; deviceIndex++) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(devices[deviceIndex], &properties);
            if (properties.apiVersion < VK_API_VERSION_1_3) {
                continue;
            }
            if (pass == 0 && properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
                continue;
            }

            uint32_t familyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &familyCount, NULL);
            VkQueueFamilyProperties* families =
                malloc(sizeof(VkQueueFamilyProperties) * familyCount);
            if (!families) {
                continue;
            }
            vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &familyCount, families);

            for (uint32_t familyIndex = 0; familyIndex < familyCount; familyIndex++) {
                VkBool32 present = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(devices[deviceIndex], familyIndex, ctx.surface,
                                                     &present);
                const int graphics = (families[familyIndex].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
                if (graphics && present) {
                    ctx.physicalDevice = devices[deviceIndex];
                    ctx.queueFamily = familyIndex;
                    found = 1;
                    break;
                }
            }
            free(families);
        }
    }
    free(devices);

    if (!found) {
        return sodium_fail("no Vulkan 1.3 device supports graphics and presentation");
    }
    vkGetPhysicalDeviceMemoryProperties(ctx.physicalDevice, &ctx.memoryProperties);
    return 1;
}

static int sodium_create_device(void) {
    if (!sodium_has_device_extension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
        return sodium_fail("device does not support VK_KHR_swapchain");
    }

    VkPhysicalDeviceVulkan13Features available = {0};
    available.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    VkPhysicalDeviceFeatures2 features = {0};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &available;
    vkGetPhysicalDeviceFeatures2(ctx.physicalDevice, &features);
    if (!available.dynamicRendering) {
        return sodium_fail("device does not support dynamic rendering");
    }
    if (!available.maintenance4) {
        return sodium_fail("device does not support maintenance4");
    }

    int meshShaderSupported = sodium_has_device_extension(VK_EXT_MESH_SHADER_EXTENSION_NAME);
    if (meshShaderSupported) {
        VkPhysicalDeviceMeshShaderFeaturesEXT meshFeatures = {0};
        meshFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 meshQuery = {0};
        meshQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        meshQuery.pNext = &meshFeatures;
        vkGetPhysicalDeviceFeatures2(ctx.physicalDevice, &meshQuery);
        meshShaderSupported = meshFeatures.meshShader == VK_TRUE;
    }

    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo = {0};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = ctx.queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    const char* extensionNames[3] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    uint32_t extensionCount = 1;
    if (meshShaderSupported) {
        extensionNames[extensionCount++] = VK_EXT_MESH_SHADER_EXTENSION_NAME;
    }
    if (sodium_has_device_extension("VK_KHR_portability_subset")) {
        extensionNames[extensionCount++] = "VK_KHR_portability_subset";
    }

    VkPhysicalDeviceVulkan13Features enabled = {0};
    enabled.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    enabled.dynamicRendering = VK_TRUE;
    enabled.maintenance4 = VK_TRUE;

    VkPhysicalDeviceMeshShaderFeaturesEXT meshEnable = {0};
    meshEnable.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
    meshEnable.meshShader = VK_TRUE;
    if (meshShaderSupported) {
        enabled.pNext = &meshEnable;
    }

    VkDeviceCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.pNext = &enabled;
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queueInfo;
    info.enabledExtensionCount = extensionCount;
    info.ppEnabledExtensionNames = extensionNames;

    const VkResult result = vkCreateDevice(ctx.physicalDevice, &info, NULL, &ctx.device);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDevice", result);
    }
    vkGetDeviceQueue(ctx.device, ctx.queueFamily, 0, &ctx.queue);

    ctx.meshShaderSupported = meshShaderSupported;
    if (meshShaderSupported) {
        ctx.cmdDrawMeshTasks = (PFN_vkCmdDrawMeshTasksEXT)vkGetDeviceProcAddr(
            ctx.device, "vkCmdDrawMeshTasksEXT");
        if (ctx.cmdDrawMeshTasks == NULL) {
            ctx.meshShaderSupported = 0;
        }
    }
    return 1;
}

static VkExtent2D sodium_window_extent(void) {
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(ctx.window, &width, &height);
    VkExtent2D extent;
    extent.width = width > 0 ? (uint32_t)width : 0;
    extent.height = height > 0 ? (uint32_t)height : 0;
    return extent;
}

static VkFormat sodium_choose_depth_format(void) {
    const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT,
                                   VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D16_UNORM};
    for (uint32_t index = 0; index < 4; index++) {
        VkFormatProperties properties;
        vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, candidates[index], &properties);
        if ((properties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) !=
            0) {
            return candidates[index];
        }
    }
    return VK_FORMAT_UNDEFINED;
}

static void sodium_destroy_depth_attachment(VkImage* image, VkDeviceMemory* memory,
                                            VkImageView* view) {
    if (*view != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, *view, NULL);
        *view = VK_NULL_HANDLE;
    }
    if (*image != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, *image, NULL);
        *image = VK_NULL_HANDLE;
    }
    if (*memory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, *memory, NULL);
        *memory = VK_NULL_HANDLE;
    }
}

static int sodium_create_depth_attachment(uint32_t width, uint32_t height, uint32_t samples,
                                          VkImage* image, VkDeviceMemory* memory,
                                          VkImageView* view) {
    VkImageCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = ctx.depthFormat;
    info.extent.width = width;
    info.extent.height = height;
    info.extent.depth = 1;
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = (VkSampleCountFlagBits)(samples > 0 ? samples : 1);
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
                 VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkResult result = vkCreateImage(ctx.device, &info, NULL, image);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateImage", result);
    }

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, *image, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex =
        sodium_find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_destroy_depth_attachment(image, memory, view);
        return sodium_fail("no memory type for the depth buffer");
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, memory);
    if (result != VK_SUCCESS) {
        sodium_destroy_depth_attachment(image, memory, view);
        return sodium_vk_fail("vkAllocateMemory", result);
    }
    result = vkBindImageMemory(ctx.device, *image, *memory, 0);
    if (result != VK_SUCCESS) {
        sodium_destroy_depth_attachment(image, memory, view);
        return sodium_vk_fail("vkBindImageMemory", result);
    }

    VkImageViewCreateInfo viewInfo = {0};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = *image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = ctx.depthFormat;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    result = vkCreateImageView(ctx.device, &viewInfo, NULL, view);
    if (result != VK_SUCCESS) {
        sodium_destroy_depth_attachment(image, memory, view);
        return sodium_vk_fail("vkCreateImageView", result);
    }
    return 1;
}

static void sodium_destroy_swapchain(void) {
    if (ctx.device == VK_NULL_HANDLE) {
        return;
    }
    sodium_destroy_depth_attachment(&ctx.depthImage, &ctx.depthMemory, &ctx.depthView);
    ctx.swapchainDepthInitialized = 0;
    if (ctx.msaaView != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, ctx.msaaView, NULL);
        ctx.msaaView = VK_NULL_HANDLE;
    }
    if (ctx.msaaImage != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, ctx.msaaImage, NULL);
        ctx.msaaImage = VK_NULL_HANDLE;
    }
    if (ctx.msaaMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, ctx.msaaMemory, NULL);
        ctx.msaaMemory = VK_NULL_HANDLE;
    }
    if (ctx.views) {
        for (uint32_t index = 0; index < ctx.imageCount; index++) {
            vkDestroyImageView(ctx.device, ctx.views[index], NULL);
        }
        free(ctx.views);
        ctx.views = NULL;
    }
    if (ctx.renderFinished) {
        for (uint32_t index = 0; index < ctx.imageCount; index++) {
            vkDestroySemaphore(ctx.device, ctx.renderFinished[index], NULL);
        }
        free(ctx.renderFinished);
        ctx.renderFinished = NULL;
    }
    free(ctx.images);
    ctx.images = NULL;
    if (ctx.swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(ctx.device, ctx.swapchain, NULL);
        ctx.swapchain = VK_NULL_HANDLE;
    }
    ctx.imageCount = 0;
    ctx.swapchainTransferSupported = 0;
}

static int sodium_create_swapchain(void) {
    VkSurfaceCapabilitiesKHR capabilities;
    VkResult result =
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx.physicalDevice, ctx.surface, &capabilities);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", result);
    }

    const VkExtent2D windowExtent = sodium_window_extent();
    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == UINT32_MAX) {
        extent.width = windowExtent.width;
        extent.height = windowExtent.height;
        if (extent.width < capabilities.minImageExtent.width) {
            extent.width = capabilities.minImageExtent.width;
        }
        if (extent.width > capabilities.maxImageExtent.width) {
            extent.width = capabilities.maxImageExtent.width;
        }
        if (extent.height < capabilities.minImageExtent.height) {
            extent.height = capabilities.minImageExtent.height;
        }
        if (extent.height > capabilities.maxImageExtent.height) {
            extent.height = capabilities.maxImageExtent.height;
        }
    }
    if (extent.width == 0) {
        extent.width = 1;
    }
    if (extent.height == 0) {
        extent.height = 1;
    }

    uint32_t formatCount = 0;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice, ctx.surface, &formatCount, NULL);
    if (result != VK_SUCCESS || formatCount == 0) {
        return sodium_fail("surface has no formats");
    }
    VkSurfaceFormatKHR* formats = malloc(sizeof(VkSurfaceFormatKHR) * formatCount);
    if (!formats) {
        return sodium_fail("out of memory");
    }
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice, ctx.surface, &formatCount,
                                                  formats);
    if (result != VK_SUCCESS) {
        free(formats);
        return sodium_vk_fail("vkGetPhysicalDeviceSurfaceFormatsKHR", result);
    }

    VkSurfaceFormatKHR surfaceFormat = formats[0];
    for (uint32_t index = 0; index < formatCount; index++) {
        if (formats[index].format == VK_FORMAT_B8G8R8A8_SRGB &&
            formats[index].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surfaceFormat = formats[index];
            break;
        }
    }
    free(formats);

    if (surfaceFormat.format == VK_FORMAT_UNDEFINED) {
        surfaceFormat.format = VK_FORMAT_B8G8R8A8_SRGB;
    }
    if ((capabilities.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) == 0) {
        return sodium_fail("surface does not support color attachments");
    }

    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR info = {0};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = ctx.surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    ctx.swapchainTransferSupported =
        (capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (ctx.swapchainTransferSupported) {
        info.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    }
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    /* the renderer draws assuming an unrotated surface, so identity is the only
       transform it can honour; advertising the display transform rotates the
       whole image */
    if ((capabilities.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) != 0) {
        info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    } else {
        info.preTransform = capabilities.currentTransform;
    }
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if ((capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) == 0) {
        const VkCompositeAlphaFlagBitsKHR candidates[] = {
            VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR};
        for (uint32_t index = 0; index < 3; index++) {
            if ((capabilities.supportedCompositeAlpha & candidates[index]) != 0) {
                info.compositeAlpha = candidates[index];
                break;
            }
        }
    }
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;

    result = vkCreateSwapchainKHR(ctx.device, &info, NULL, &ctx.swapchain);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateSwapchainKHR", result);
    }

    ctx.swapchainFormat = surfaceFormat.format;
    ctx.extent = extent;

    uint32_t imageCapacity = 0;
    result = vkGetSwapchainImagesKHR(ctx.device, ctx.swapchain, &imageCapacity, NULL);
    if (result != VK_SUCCESS || imageCapacity == 0) {
        sodium_vk_fail("vkGetSwapchainImagesKHR", result);
        goto fail;
    }

    ctx.images = calloc(imageCapacity, sizeof(VkImage));
    ctx.views = calloc(imageCapacity, sizeof(VkImageView));
    ctx.renderFinished = calloc(imageCapacity, sizeof(VkSemaphore));
    if (!ctx.images || !ctx.views || !ctx.renderFinished) {
        sodium_fail("out of memory");
        goto fail;
    }
    ctx.imageCount = imageCapacity;
    result = vkGetSwapchainImagesKHR(ctx.device, ctx.swapchain, &ctx.imageCount, ctx.images);
    if (result != VK_SUCCESS) {
        ctx.imageCount = imageCapacity;
        sodium_vk_fail("vkGetSwapchainImagesKHR", result);
        goto fail;
    }
    if (ctx.imageCount > imageCapacity) {
        ctx.imageCount = imageCapacity;
        sodium_fail("swapchain image count changed during creation");
        goto fail;
    }

    for (uint32_t index = 0; index < ctx.imageCount; index++) {
        VkImageViewCreateInfo viewInfo = {0};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = ctx.images[index];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = ctx.swapchainFormat;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;
        result = vkCreateImageView(ctx.device, &viewInfo, NULL, &ctx.views[index]);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateImageView", result);
            goto fail;
        }

        VkSemaphoreCreateInfo semaphoreInfo = {0};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        result = vkCreateSemaphore(ctx.device, &semaphoreInfo, NULL, &ctx.renderFinished[index]);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateSemaphore", result);
            goto fail;
        }
    }

    if (ctx.sampleCount > 1) {
        VkImageCreateInfo msaaInfo = {0};
        msaaInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        msaaInfo.imageType = VK_IMAGE_TYPE_2D;
        msaaInfo.format = ctx.swapchainFormat;
        msaaInfo.extent.width = extent.width;
        msaaInfo.extent.height = extent.height;
        msaaInfo.extent.depth = 1;
        msaaInfo.mipLevels = 1;
        msaaInfo.arrayLayers = 1;
        msaaInfo.samples = (VkSampleCountFlagBits)ctx.sampleCount;
        msaaInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        msaaInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        msaaInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        msaaInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        result = vkCreateImage(ctx.device, &msaaInfo, NULL, &ctx.msaaImage);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateImage", result);
            goto fail;
        }
        VkMemoryRequirements msaaRequirements;
        vkGetImageMemoryRequirements(ctx.device, ctx.msaaImage, &msaaRequirements);
        VkMemoryAllocateInfo msaaAllocation = {0};
        msaaAllocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        msaaAllocation.allocationSize = msaaRequirements.size;
        msaaAllocation.memoryTypeIndex = sodium_find_memory_type(
            msaaRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (msaaAllocation.memoryTypeIndex == UINT32_MAX) {
            sodium_fail("no memory type for the multisample image");
            goto fail;
        }
        result = vkAllocateMemory(ctx.device, &msaaAllocation, NULL, &ctx.msaaMemory);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkAllocateMemory", result);
            goto fail;
        }
        result = vkBindImageMemory(ctx.device, ctx.msaaImage, ctx.msaaMemory, 0);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkBindImageMemory", result);
            goto fail;
        }
        VkImageViewCreateInfo msaaViewInfo = {0};
        msaaViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        msaaViewInfo.image = ctx.msaaImage;
        msaaViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        msaaViewInfo.format = ctx.swapchainFormat;
        msaaViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        msaaViewInfo.subresourceRange.levelCount = 1;
        msaaViewInfo.subresourceRange.layerCount = 1;
        result = vkCreateImageView(ctx.device, &msaaViewInfo, NULL, &ctx.msaaView);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateImageView", result);
            goto fail;
        }
    }

    if (!sodium_create_depth_attachment(extent.width, extent.height,
                                        ctx.sampleCount > 1 ? ctx.sampleCount : 1,
                                        &ctx.depthImage, &ctx.depthMemory, &ctx.depthView)) {
        goto fail;
    }

    if (ctx.pipelines[SODIUM_LAYOUT_SWAPCHAIN][0][0] != VK_NULL_HANDLE &&
        ctx.swapchainFormat != ctx.pipelineFormat) {
        if (!sodium_recreate_pipeline() || !sodium_rebuild_render_targets() ||
            !sodium_rebuild_render_target_msaa()) {
            goto fail;
        }
    }
    return 1;

fail:
    sodium_destroy_swapchain();
    return 0;
}

static int sodium_recreate_swapchain(void) {
    if (ctx.device == VK_NULL_HANDLE) {
        return 0;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_swapchain();
    return sodium_create_swapchain();
}

static int sodium_recover_surface(void) {
    if (ctx.device == VK_NULL_HANDLE || ctx.instance == VK_NULL_HANDLE) {
        return 0;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_swapchain();
    if (ctx.surface != VK_NULL_HANDLE) {
        SDL_Vulkan_DestroySurface(ctx.instance, ctx.surface, NULL);
        ctx.surface = VK_NULL_HANDLE;
    }
    if (!sodium_create_surface()) {
        return 0;
    }
    if (!sodium_create_swapchain()) {
        return 0;
    }
    return 1;
}

static uint32_t sodium_find_memory_type(uint32_t typeBits, VkMemoryPropertyFlags properties) {
    for (uint32_t index = 0; index < ctx.memoryProperties.memoryTypeCount; index++) {
        const int supported = (typeBits & (1u << index)) != 0;
        const int matches =
            (ctx.memoryProperties.memoryTypes[index].propertyFlags & properties) == properties;
        if (supported && matches) {
            return index;
        }
    }
    return UINT32_MAX;
}

static int sodium_create_buffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                VkMemoryPropertyFlags properties, VkBuffer* buffer,
                                VkDeviceMemory* memory) {
    VkBufferCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = vkCreateBuffer(ctx.device, &info, NULL, buffer);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateBuffer", result);
    }

    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(ctx.device, *buffer, &requirements);

    const uint32_t memoryType =
        sodium_find_memory_type(requirements.memoryTypeBits, properties);
    if (memoryType == UINT32_MAX) {
        vkDestroyBuffer(ctx.device, *buffer, NULL);
        *buffer = VK_NULL_HANDLE;
        return sodium_fail("no suitable memory type");
    }

    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memoryType;

    result = vkAllocateMemory(ctx.device, &allocation, NULL, memory);
    if (result != VK_SUCCESS) {
        vkDestroyBuffer(ctx.device, *buffer, NULL);
        *buffer = VK_NULL_HANDLE;
        return sodium_vk_fail("vkAllocateMemory", result);
    }

    result = vkBindBufferMemory(ctx.device, *buffer, *memory, 0);
    if (result != VK_SUCCESS) {
        vkFreeMemory(ctx.device, *memory, NULL);
        vkDestroyBuffer(ctx.device, *buffer, NULL);
        *buffer = VK_NULL_HANDLE;
        *memory = VK_NULL_HANDLE;
        return sodium_vk_fail("vkBindBufferMemory", result);
    }
    return 1;
}

static int sodium_create_commands(void) {
    VkCommandPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = ctx.queueFamily;
    VkResult result = vkCreateCommandPool(ctx.device, &poolInfo, NULL, &ctx.commandPool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateCommandPool", result);
    }

    VkCommandBufferAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocateInfo.commandPool = ctx.commandPool;
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocateInfo.commandBufferCount = SODIUM_FRAMES_IN_FLIGHT;
    result = vkAllocateCommandBuffers(ctx.device, &allocateInfo, ctx.commandBuffers);
    if (result != VK_SUCCESS) {
        vkDestroyCommandPool(ctx.device, ctx.commandPool, NULL);
        ctx.commandPool = VK_NULL_HANDLE;
        return sodium_vk_fail("vkAllocateCommandBuffers", result);
    }
    allocateInfo.commandBufferCount = 1;
    result = vkAllocateCommandBuffers(ctx.device, &allocateInfo, &ctx.oneshotCommandBuffer);
    if (result != VK_SUCCESS) {
        ctx.oneshotCommandBuffer = VK_NULL_HANDLE;
        vkDestroyCommandPool(ctx.device, ctx.commandPool, NULL);
        ctx.commandPool = VK_NULL_HANDLE;
        return sodium_vk_fail("vkAllocateCommandBuffers", result);
    }
    VkFenceCreateInfo oneshotInfo = {0};
    oneshotInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    result = vkCreateFence(ctx.device, &oneshotInfo, NULL, &ctx.oneshotFence);
    if (result != VK_SUCCESS) {
        ctx.oneshotFence = VK_NULL_HANDLE;
        ctx.oneshotCommandBuffer = VK_NULL_HANDLE;
        vkDestroyCommandPool(ctx.device, ctx.commandPool, NULL);
        ctx.commandPool = VK_NULL_HANDLE;
        return sodium_vk_fail("vkCreateFence", result);
    }
    return 1;
}

static int sodium_create_descriptors(void) {
    const VkShaderStageFlags meshStage =
        ctx.meshShaderSupported ? VK_SHADER_STAGE_MESH_BIT_EXT : 0;
    VkDescriptorSetLayoutBinding binding = {0};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT | meshStage;

    VkDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &binding;
    VkResult result =
        vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &ctx.textureSetLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorSetLayout", result);
    }

    VkDescriptorSetLayoutBinding lightBinding = {0};
    lightBinding.binding = 0;
    lightBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    lightBinding.descriptorCount = 1;
    lightBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT |
                              meshStage;
    layoutInfo.pBindings = &lightBinding;
    result = vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &ctx.lightSetLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorSetLayout", result);
    }

    VkDescriptorSetLayoutBinding shaderBindings[SODIUM_SHADER_TEXTURE_SLOTS];
    for (uint32_t index = 0; index < SODIUM_SHADER_TEXTURE_SLOTS; index++) {
        shaderBindings[index] = (VkDescriptorSetLayoutBinding){0};
        shaderBindings[index].binding = index;
        shaderBindings[index].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        shaderBindings[index].descriptorCount = 1;
        shaderBindings[index].stageFlags = VK_SHADER_STAGE_VERTEX_BIT |
                                           VK_SHADER_STAGE_FRAGMENT_BIT | meshStage;
    }
    layoutInfo.bindingCount = SODIUM_SHADER_TEXTURE_SLOTS;
    layoutInfo.pBindings = shaderBindings;
    result = vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &ctx.shaderSetLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorSetLayout", result);
    }

    VkDescriptorSetLayoutBinding instanceBinding = {0};
    instanceBinding.binding = 0;
    instanceBinding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    instanceBinding.descriptorCount = 1;
    instanceBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | meshStage;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &instanceBinding;
    result = vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &ctx.instanceSetLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorSetLayout", result);
    }

    VkDescriptorSetLayout setLayouts[4] = {ctx.textureSetLayout, ctx.lightSetLayout,
                                           ctx.shaderSetLayout, ctx.instanceSetLayout};
    VkPushConstantRange pushRange = {0};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.size = (uint32_t)SODIUM_PUSH_CONSTANT_SIZE;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {0};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 4;
    pipelineLayoutInfo.pSetLayouts = setLayouts;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushRange;
    result = vkCreatePipelineLayout(ctx.device, &pipelineLayoutInfo, NULL, &ctx.pipelineLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreatePipelineLayout", result);
    }

    if (ctx.meshShaderSupported) {
        VkPushConstantRange meshPushRange = pushRange;
        meshPushRange.stageFlags |= VK_SHADER_STAGE_MESH_BIT_EXT;
        pipelineLayoutInfo.pPushConstantRanges = &meshPushRange;
        result = vkCreatePipelineLayout(ctx.device, &pipelineLayoutInfo, NULL,
                                        &ctx.meshPipelineLayout);
        if (result != VK_SUCCESS) {
            return sodium_vk_fail("vkCreatePipelineLayout", result);
        }
    }

    VkDescriptorSetLayoutBinding computeBindings[SODIUM_COMPUTE_STORAGE_SLOTS];
    for (uint32_t index = 0; index < SODIUM_COMPUTE_STORAGE_SLOTS; index++) {
        computeBindings[index] = (VkDescriptorSetLayoutBinding){0};
        computeBindings[index].binding = index;
        computeBindings[index].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        computeBindings[index].descriptorCount = 1;
        computeBindings[index].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    layoutInfo.bindingCount = SODIUM_COMPUTE_STORAGE_SLOTS;
    layoutInfo.pBindings = computeBindings;
    result = vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &ctx.computeSetLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorSetLayout", result);
    }

    VkPushConstantRange computeRange = {0};
    computeRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    computeRange.size = (uint32_t)(sizeof(float) * 4u * SODIUM_SHADER_UNIFORMS);
    VkPipelineLayoutCreateInfo computeLayoutInfo = {0};
    computeLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    computeLayoutInfo.setLayoutCount = 1;
    computeLayoutInfo.pSetLayouts = &ctx.computeSetLayout;
    computeLayoutInfo.pushConstantRangeCount = 1;
    computeLayoutInfo.pPushConstantRanges = &computeRange;
    result = vkCreatePipelineLayout(ctx.device, &computeLayoutInfo, NULL,
                                    &ctx.computePipelineLayout);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreatePipelineLayout", result);
    }

    VkDescriptorPoolSize computePoolSize = {0};
    computePoolSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    computePoolSize.descriptorCount =
        SODIUM_MAX_COMPUTE_DISPATCHES * SODIUM_COMPUTE_STORAGE_SLOTS;
    VkDescriptorPoolCreateInfo computePoolInfo = {0};
    computePoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    computePoolInfo.maxSets = SODIUM_MAX_COMPUTE_DISPATCHES;
    computePoolInfo.poolSizeCount = 1;
    computePoolInfo.pPoolSizes = &computePoolSize;
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        result = vkCreateDescriptorPool(ctx.device, &computePoolInfo, NULL,
                                        &ctx.computePools[frame]);
        if (result != VK_SUCCESS) {
            return sodium_vk_fail("vkCreateDescriptorPool", result);
        }
    }
    result = vkCreateDescriptorPool(ctx.device, &computePoolInfo, NULL,
                                    &ctx.computeOncePool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }

    if (!sodium_create_buffer(SODIUM_COMPUTE_FALLBACK_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              &ctx.computeFallbackBuffer, &ctx.computeFallbackMemory)) {
        return 0;
    }
    return 1;
}

static int sodium_create_lights(void) {
    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = SODIUM_FRAMES_IN_FLIGHT;
    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = SODIUM_FRAMES_IN_FLIGHT;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    VkResult result = vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &ctx.lightPool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }

    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        if (!sodium_create_buffer(sizeof(SodiumLightBlock), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                  &ctx.lightBuffers[frame], &ctx.lightMemories[frame])) {
            return 0;
        }
        void* mapped = NULL;
        result = vkMapMemory(ctx.device, ctx.lightMemories[frame], 0,
                             sizeof(SodiumLightBlock), 0, &mapped);
        if (result != VK_SUCCESS) {
            return sodium_vk_fail("vkMapMemory", result);
        }
        ctx.lightMapped[frame] = mapped;

        VkDescriptorSetAllocateInfo allocateInfo = {0};
        allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocateInfo.descriptorPool = ctx.lightPool;
        allocateInfo.descriptorSetCount = 1;
        allocateInfo.pSetLayouts = &ctx.lightSetLayout;
        result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, &ctx.lightSets[frame]);
        if (result != VK_SUCCESS) {
            return sodium_vk_fail("vkAllocateDescriptorSets", result);
        }

        VkDescriptorBufferInfo bufferInfo = {0};
        bufferInfo.buffer = ctx.lightBuffers[frame];
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(SodiumLightBlock);
        VkWriteDescriptorSet write = {0};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = ctx.lightSets[frame];
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.pBufferInfo = &bufferInfo;
        vkUpdateDescriptorSets(ctx.device, 1, &write, 0, NULL);
    }
    return 1;
}

static void sodium_update_light_block(void) {
    if (ctx.lightMapped[ctx.currentFrame] == NULL) {
        return;
    }
    SodiumLightBlock* block = ctx.lightMapped[ctx.currentFrame];
    memset(block, 0, sizeof *block);
    block->direction[0] = ctx.lightDirection3D.x;
    block->direction[1] = ctx.lightDirection3D.y;
    block->direction[2] = ctx.lightDirection3D.z;
    block->direction[3] = ctx.lightEnabled3D ? 1.0f : 0.0f;
    block->ambient[0] = ctx.lightAmbient3D;
}

static void sodium_write_identity_instance(SodiumInstanceData* data) {
    memset(data, 0, sizeof *data);
    data->transform[0] = 1.0f;
    data->transform[5] = 1.0f;
    data->transform[10] = 1.0f;
    data->transform[15] = 1.0f;
    data->color[0] = 1.0f;
    data->color[1] = 1.0f;
    data->color[2] = 1.0f;
    data->color[3] = 1.0f;
    data->params[0] = 1.0f;
}

static void sodium_update_instance_descriptor(uint32_t frame) {
    VkDescriptorBufferInfo bufferInfo = {0};
    bufferInfo.buffer = ctx.instanceBuffers[frame];
    bufferInfo.offset = 0;
    bufferInfo.range = VK_WHOLE_SIZE;
    VkWriteDescriptorSet write = {0};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = ctx.instanceSets[frame];
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    write.pBufferInfo = &bufferInfo;
    vkUpdateDescriptorSets(ctx.device, 1, &write, 0, NULL);
}

static int sodium_create_instance_storage(VkBuffer* buffer, VkDeviceMemory* memory,
                                          void** mapped, uint32_t capacity) {
    const VkDeviceSize size = (VkDeviceSize)capacity * sizeof(SodiumInstanceData);
    if (!sodium_create_buffer(size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              buffer, memory)) {
        return 0;
    }
    const VkResult result = vkMapMemory(ctx.device, *memory, 0, size, 0, mapped);
    if (result != VK_SUCCESS) {
        vkDestroyBuffer(ctx.device, *buffer, NULL);
        vkFreeMemory(ctx.device, *memory, NULL);
        *buffer = VK_NULL_HANDLE;
        *memory = VK_NULL_HANDLE;
        return sodium_vk_fail("vkMapMemory", result);
    }
    return 1;
}

static void sodium_destroy_instance_storage(uint32_t frame) {
    if (ctx.instanceMapped[frame] != NULL) {
        vkUnmapMemory(ctx.device, ctx.instanceMemories[frame]);
        ctx.instanceMapped[frame] = NULL;
    }
    if (ctx.instanceBuffers[frame] != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, ctx.instanceBuffers[frame], NULL);
        ctx.instanceBuffers[frame] = VK_NULL_HANDLE;
    }
    if (ctx.instanceMemories[frame] != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, ctx.instanceMemories[frame], NULL);
        ctx.instanceMemories[frame] = VK_NULL_HANDLE;
    }
    ctx.instanceCapacity[frame] = 0;
}

static int sodium_allocate_instance_buffer(uint32_t frame, uint32_t capacity) {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = NULL;
    if (!sodium_create_instance_storage(&buffer, &memory, &mapped, capacity)) {
        return 0;
    }
    sodium_destroy_instance_storage(frame);
    ctx.instanceBuffers[frame] = buffer;
    ctx.instanceMemories[frame] = memory;
    ctx.instanceMapped[frame] = mapped;
    ctx.instanceCapacity[frame] = capacity;
    sodium_write_identity_instance(mapped);
    sodium_update_instance_descriptor(frame);
    return 1;
}

static int sodium_reserve_instances(uint32_t count) {
    const uint32_t frame = ctx.currentFrame;
    if (count <= ctx.instanceCapacity[frame]) {
        return 1;
    }
    uint32_t capacity = ctx.instanceCapacity[frame] > 0 ? ctx.instanceCapacity[frame]
                                                        : SODIUM_INITIAL_INSTANCES;
    while (capacity < count) {
        if (capacity > UINT32_MAX / 2u) {
            capacity = count;
            break;
        }
        capacity *= 2u;
    }

    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = NULL;
    if (!sodium_create_instance_storage(&buffer, &memory, &mapped, capacity)) {
        return 0;
    }
    const uint32_t previousCount = ctx.instanceCount;
    if (previousCount > 0 && ctx.instanceMapped[frame] != NULL) {
        memcpy(mapped, ctx.instanceMapped[frame],
               (size_t)previousCount * sizeof(SodiumInstanceData));
    } else {
        sodium_write_identity_instance(mapped);
    }
    sodium_destroy_instance_storage(frame);
    ctx.instanceBuffers[frame] = buffer;
    ctx.instanceMemories[frame] = memory;
    ctx.instanceMapped[frame] = mapped;
    ctx.instanceCapacity[frame] = capacity;
    sodium_update_instance_descriptor(frame);
    if (previousCount == 0) {
        ctx.instanceCount = 1;
    }
    return 1;
}

static int sodium_create_instances(void) {
    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSize.descriptorCount = SODIUM_FRAMES_IN_FLIGHT;
    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = SODIUM_FRAMES_IN_FLIGHT;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    VkResult result = vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &ctx.instancePool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }

    VkDescriptorSetLayout layouts[SODIUM_FRAMES_IN_FLIGHT];
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        layouts[frame] = ctx.instanceSetLayout;
    }
    VkDescriptorSetAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = ctx.instancePool;
    allocateInfo.descriptorSetCount = SODIUM_FRAMES_IN_FLIGHT;
    allocateInfo.pSetLayouts = layouts;
    result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, ctx.instanceSets);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkAllocateDescriptorSets", result);
    }

    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        if (!sodium_allocate_instance_buffer(frame, SODIUM_INITIAL_INSTANCES)) {
            return 0;
        }
    }
    ctx.instanceCount = 1;
    return 1;
}

static VkShaderModule sodium_create_shader_module(const uint32_t* code, size_t size) {
    VkShaderModuleCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = size;
    info.pCode = code;

    VkShaderModule module = VK_NULL_HANDLE;
    const VkResult result = vkCreateShaderModule(ctx.device, &info, NULL, &module);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateShaderModule", result);
        return VK_NULL_HANDLE;
    }
    return module;
}

static int sodium_create_graphics_pipeline(const VkPipelineShaderStageCreateInfo* stages,
                                           uint32_t stageCount,
                                           const VkPipelineVertexInputStateCreateInfo* vertexInput,
                                           VkPrimitiveTopology topology,
                                           SodiumBlendMode blendMode, uint32_t samples,
                                           int is3D, VkPipelineLayout layout, int layoutId,
                                           VkPipeline* pipeline) {
    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {0};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = topology;

    VkPipelineViewportStateCreateInfo viewportState = {0};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterization = {0};
    rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = VK_CULL_MODE_NONE;
    rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterization.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling = {0};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = (VkSampleCountFlagBits)samples;

    VkPipelineColorBlendAttachmentState blendAttachment = {0};
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blendAttachment.blendEnable = layoutId != SODIUM_LAYOUT_R32F ? VK_TRUE : VK_FALSE;
    blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    if (blendMode == SODIUM_BLEND_ADDITIVE) {
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    } else if (blendMode == SODIUM_BLEND_MULTIPLY) {
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_DST_COLOR;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    } else if (blendMode == SODIUM_BLEND_NONE) {
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    } else {
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    }

    VkPipelineColorBlendStateCreateInfo blending = {0};
    blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    const uint32_t pipelineColorCount =
        layoutId == SODIUM_LAYOUT_RGBA16F_DUAL ? 2u : 1u;
    VkPipelineColorBlendAttachmentState blendAttachments[2] = {blendAttachment,
                                                               blendAttachment};
    blending.attachmentCount = pipelineColorCount;
    blending.pAttachments = blendAttachments;

    const VkDynamicState dynamicStates2D[2] = {VK_DYNAMIC_STATE_VIEWPORT,
                                               VK_DYNAMIC_STATE_SCISSOR};
    const VkDynamicState dynamicStates3D[5] = {
        VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_CULL_MODE,
        VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE};
    VkPipelineDynamicStateCreateInfo dynamicState = {0};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = is3D ? 5u : 2u;
    dynamicState.pDynamicStates = is3D ? dynamicStates3D : dynamicStates2D;

    VkPipelineDepthStencilStateCreateInfo depthStencil = {0};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = is3D ? VK_TRUE : VK_FALSE;
    depthStencil.depthWriteEnable = is3D ? VK_TRUE : VK_FALSE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkFormat colorFormats[2] = {ctx.swapchainFormat, ctx.swapchainFormat};
    uint32_t colorAttachmentCount = pipelineColorCount;
    if (layoutId == SODIUM_LAYOUT_RGBA16F) {
        colorFormats[0] = VK_FORMAT_R16G16B16A16_SFLOAT;
    } else if (layoutId == SODIUM_LAYOUT_RGBA16F_DUAL) {
        colorFormats[0] = VK_FORMAT_R16G16B16A16_SFLOAT;
        colorFormats[1] = VK_FORMAT_R16G16B16A16_SFLOAT;
    } else if (layoutId == SODIUM_LAYOUT_R32F) {
        colorFormats[0] = VK_FORMAT_R32_SFLOAT;
    }
    VkPipelineRenderingCreateInfo renderingInfo = {0};
    renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    renderingInfo.colorAttachmentCount = colorAttachmentCount;
    renderingInfo.pColorAttachmentFormats = colorFormats;
    renderingInfo.depthAttachmentFormat = ctx.depthFormat;

    VkGraphicsPipelineCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.pNext = &renderingInfo;
    info.stageCount = stageCount;
    info.pStages = stages;
    info.pVertexInputState = vertexInput;
    info.pInputAssemblyState = &inputAssembly;
    info.pViewportState = &viewportState;
    info.pRasterizationState = &rasterization;
    info.pMultisampleState = &multisampling;
    info.pDepthStencilState = &depthStencil;
    info.pColorBlendState = &blending;
    info.pDynamicState = &dynamicState;
    info.layout = layout;

    const VkResult result =
        vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &info, NULL, pipeline);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateGraphicsPipelines", result);
    }
    return 1;
}

static int sodium_build_pipeline(VkShaderModule vertexShader, VkShaderModule fragmentShader,
                                 SodiumBlendMode blendMode, uint32_t samples, uint32_t kind,
                                 uint32_t inputMask, int layoutId, VkPipeline* pipeline) {
    VkPipelineShaderStageCreateInfo stages[2] = {0};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertexShader;
    stages[0].pName = "main";
    stages[1] = stages[0];
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentShader;

    const int is3D = kind != SODIUM_RANGE_2D && kind != SODIUM_RANGE_2D_INSTANCED;
    const uint32_t attributeLimit = is3D ? 5u : 3u;

    VkVertexInputBindingDescription binding = {0};
    binding.binding = 0;
    binding.stride = is3D ? sizeof(SodiumVertex3D) : sizeof(SodiumVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attributes[5] = {0};
    uint32_t attributeCount = 0;
    for (uint32_t location = 0; location < attributeLimit; location++) {
        if ((inputMask & (1u << location)) == 0) {
            continue;
        }
        VkVertexInputAttributeDescription* attribute = &attributes[attributeCount++];
        attribute->location = location;
        attribute->binding = 0;
        if (is3D) {
            switch (location) {
                case 0:
                    attribute->format = VK_FORMAT_R32G32B32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex3D, x);
                    break;
                case 1:
                    attribute->format = VK_FORMAT_R32G32B32A32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex3D, nx);
                    break;
                case 2:
                    attribute->format = VK_FORMAT_R32G32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex3D, u);
                    break;
                case 3:
                    attribute->format = VK_FORMAT_R32G32B32A32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex3D, r);
                    break;
                default:
                    attribute->format = VK_FORMAT_R32G32B32A32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex3D, tx);
                    break;
            }
        } else {
            switch (location) {
                case 0:
                    attribute->format = VK_FORMAT_R32G32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex, x);
                    break;
                case 1:
                    attribute->format = VK_FORMAT_R32G32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex, u);
                    break;
                default:
                    attribute->format = VK_FORMAT_R32G32B32A32_SFLOAT;
                    attribute->offset = (uint32_t)offsetof(SodiumVertex, r);
                    break;
            }
        }
    }

    VkPipelineVertexInputStateCreateInfo vertexInput = {0};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    if (attributeCount > 0) {
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &binding;
        vertexInput.vertexAttributeDescriptionCount = attributeCount;
        vertexInput.pVertexAttributeDescriptions = attributes;
    }

    const VkPrimitiveTopology topology = kind == SODIUM_RANGE_3D_LINES
                                             ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST
                                             : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    return sodium_create_graphics_pipeline(stages, 2, &vertexInput, topology, blendMode, samples,
                                           is3D, ctx.pipelineLayout, layoutId, pipeline);
}

static int sodium_build_mesh_pipeline(VkShaderModule meshShader, VkShaderModule fragmentShader,
                                      SodiumBlendMode blendMode, uint32_t samples, int layoutId,
                                      VkPipeline* pipeline) {
    VkPipelineShaderStageCreateInfo stages[2] = {0};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_MESH_BIT_EXT;
    stages[0].module = meshShader;
    stages[0].pName = "main";
    stages[1] = stages[0];
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentShader;

    VkPipelineVertexInputStateCreateInfo vertexInput = {0};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    return sodium_create_graphics_pipeline(stages, 2, &vertexInput,
                                           VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, blendMode, samples,
                                           1, ctx.meshPipelineLayout, layoutId, pipeline);
}

typedef enum SodiumShaderStage {
    SODIUM_SHADER_STAGE_VERTEX,
    SODIUM_SHADER_STAGE_FRAGMENT,
    SODIUM_SHADER_STAGE_MESH,
    SODIUM_SHADER_STAGE_COMPUTE
} SodiumShaderStage;

#ifndef SODIUM_NO_SHADERC
static uint32_t sodium_spv_input_locations(const uint32_t* code, size_t size) {
    const uint32_t wordCount = (uint32_t)(size / sizeof(uint32_t));
    if (wordCount <= 5) {
        return 0;
    }
    uint32_t inputIds[64];
    uint32_t inputCount = 0;
    uint32_t interfaceIds[64];
    uint32_t interfaceCount = 0;
    uint32_t locationIds[64];
    uint32_t locationValues[64];
    uint32_t locationCount = 0;
    uint32_t offset = 5;
    while (offset < wordCount) {
        const uint32_t word = code[offset];
        const uint32_t count = word >> 16;
        const uint32_t opcode = word & 0xFFFFu;
        if (count == 0 || offset + count > wordCount) {
            break;
        }
        if (opcode == 15 && count >= 3 && code[offset + 1] == 0) {
            uint32_t nameEnd = offset + 3;
            int terminated = 0;
            while (nameEnd < offset + count && !terminated) {
                const uint32_t value = code[nameEnd];
                for (uint32_t byte = 0; byte < 4; byte++) {
                    if (((value >> (byte * 8)) & 0xFFu) == 0) {
                        terminated = 1;
                        break;
                    }
                }
                nameEnd++;
            }
            if (terminated) {
                for (uint32_t index = nameEnd; index < offset + count; index++) {
                    if (interfaceCount < 64) {
                        interfaceIds[interfaceCount++] = code[index];
                    }
                }
            }
        } else if (opcode == 59 && count >= 4) {
            if (code[offset + 3] == 1 && inputCount < 64) {
                inputIds[inputCount++] = code[offset + 2];
            }
        } else if (opcode == 71 && count >= 4) {
            if (code[offset + 2] == 30 && locationCount < 64) {
                locationIds[locationCount] = code[offset + 1];
                locationValues[locationCount] = code[offset + 3];
                locationCount++;
            }
        }
        offset += count;
    }
    uint32_t mask = 0;
    for (uint32_t index = 0; index < interfaceCount; index++) {
        const uint32_t id = interfaceIds[index];
        int isInput = 0;
        for (uint32_t input = 0; input < inputCount; input++) {
            if (inputIds[input] == id) {
                isInput = 1;
                break;
            }
        }
        if (!isInput) {
            continue;
        }
        for (uint32_t location = 0; location < locationCount; location++) {
            if (locationIds[location] == id && locationValues[location] < 32) {
                mask |= 1u << locationValues[location];
            }
        }
    }
    return mask;
}

static shaderc_shader_kind sodium_shaderc_kind(SodiumShaderStage stage) {
    switch (stage) {
        case SODIUM_SHADER_STAGE_VERTEX:
            return shaderc_vertex_shader;
        case SODIUM_SHADER_STAGE_FRAGMENT:
            return shaderc_fragment_shader;
        case SODIUM_SHADER_STAGE_MESH:
            return shaderc_mesh_shader;
        case SODIUM_SHADER_STAGE_COMPUTE:
            return shaderc_compute_shader;
    }
    return shaderc_vertex_shader;
}

static VkShaderModule sodium_compile_glsl(const char* source, SodiumShaderStage stage,
                                          uint32_t* inputLocations) {
    if (inputLocations != NULL) {
        *inputLocations = 0;
    }
    const shaderc_shader_kind kind = sodium_shaderc_kind(stage);
    shaderc_compiler_t compiler = shaderc_compiler_initialize();
    if (!compiler) {
        sodium_set_error("shaderc initialization failed");
        return VK_NULL_HANDLE;
    }
    shaderc_compile_options_t options = shaderc_compile_options_initialize();
    if (!options) {
        shaderc_compiler_release(compiler);
        sodium_set_error("shaderc options failed");
        return VK_NULL_HANDLE;
    }
    shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan,
                                           shaderc_env_version_vulkan_1_3);
    shaderc_compile_options_set_optimization_level(options,
                                                   shaderc_optimization_level_performance);

    shaderc_compilation_result_t result =
        shaderc_compile_into_spv(compiler, source, strlen(source), kind, "sodium_shader", "main",
                                 options);
    VkShaderModule module = VK_NULL_HANDLE;
    if (!result) {
        sodium_set_error("shader compilation failed");
    } else if (shaderc_result_get_compilation_status(result) !=
               shaderc_compilation_status_success) {
        sodium_set_error(shaderc_result_get_error_message(result));
        fprintf(stderr, "sodium: %s\n", shaderc_result_get_error_message(result));
    } else {
        const size_t size = shaderc_result_get_length(result);
        const char* bytes = shaderc_result_get_bytes(result);
        if (size > 0) {
            if (inputLocations != NULL && stage == SODIUM_SHADER_STAGE_VERTEX) {
                *inputLocations =
                    sodium_spv_input_locations((const uint32_t*)bytes, size);
            }
            VkShaderModuleCreateInfo info = {0};
            info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            info.codeSize = size;
            info.pCode = (const uint32_t*)bytes;
            const VkResult vk = vkCreateShaderModule(ctx.device, &info, NULL, &module);
            if (vk != VK_SUCCESS) {
                sodium_vk_fail("vkCreateShaderModule", vk);
                module = VK_NULL_HANDLE;
            }
        }
    }

    if (result) {
        shaderc_result_release(result);
    }
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);
    return module;
}
#else
static VkShaderModule sodium_compile_glsl(const char* source, SodiumShaderStage stage,
                                          uint32_t* inputLocations) {
    (void)source;
    (void)stage;
    if (inputLocations != NULL) {
        *inputLocations = 0;
    }
    sodium_set_error("this sodium build cannot compile shaders at runtime");
    return VK_NULL_HANDLE;
}
#endif

static int sodium_supports_sample_count(uint32_t samples) {
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(ctx.physicalDevice, &properties);
    const VkSampleCountFlags supported = properties.limits.framebufferColorSampleCounts &
                                         properties.limits.framebufferDepthSampleCounts;
    return (supported & (VkSampleCountFlags)samples) != 0;
}

static uint32_t sodium_sample_count_for_class(uint32_t sampleClass) {
    static const uint32_t counts[SODIUM_SAMPLE_CLASSES] = {1u, 2u, 4u, 8u};
    return sampleClass < SODIUM_SAMPLE_CLASSES ? counts[sampleClass] : 1u;
}

static uint32_t sodium_sample_class_for_count(uint32_t samples) {
    switch (samples) {
        case 2u:
            return 1u;
        case 4u:
            return 2u;
        case 8u:
            return 3u;
        default:
            return 0u;
    }
}

static void sodium_destroy_pipelines3D(void) {
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT; topology++) {
                    if (ctx.pipelines3D[layout][sampleClass][mode][topology] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(
                            ctx.device,
                            ctx.pipelines3D[layout][sampleClass][mode][topology], NULL);
                        ctx.pipelines3D[layout][sampleClass][mode][topology] = VK_NULL_HANDLE;
                    }
                }
            }
        }
    }
}

static int sodium_create_pipeline(void) {
    const uint32_t* codes[5] = {kSodiumVertexSpirv, kSodiumFragmentSpirv, kSodium3DVertexSpirv,
                                kSodium3DFragmentSpirv, kSodiumInstancedVertexSpirv};
    const size_t sizes[5] = {sizeof(kSodiumVertexSpirv), sizeof(kSodiumFragmentSpirv),
                             sizeof(kSodium3DVertexSpirv), sizeof(kSodium3DFragmentSpirv),
                             sizeof(kSodiumInstancedVertexSpirv)};
    VkShaderModule modules[5] = {0};
    for (uint32_t index = 0; index < 5; index++) {
        modules[index] = sodium_create_shader_module(codes[index], sizes[index]);
        if (modules[index] == VK_NULL_HANDLE) {
            for (uint32_t done = 0; done < index; done++) {
                vkDestroyShaderModule(ctx.device, modules[done], NULL);
            }
            return 0;
        }
    }

    int built = 1;
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS && built; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES && built;
             sampleClass++) {
            const uint32_t samples = sodium_sample_count_for_class(sampleClass);
            if (sampleClass > 0 && (layout != SODIUM_LAYOUT_SWAPCHAIN ||
                                    !sodium_supports_sample_count(samples))) {
                continue;
            }
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                built = sodium_build_pipeline(modules[0], modules[1], (SodiumBlendMode)mode,
                                              samples, SODIUM_RANGE_2D, 0x7u, (int)layout,
                                              &ctx.pipelines[layout][sampleClass][mode]);
            }
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                built = sodium_build_pipeline(modules[4], modules[1], (SodiumBlendMode)mode,
                                              samples, SODIUM_RANGE_2D_INSTANCED, 0x7u,
                                              (int)layout,
                                              &ctx.pipelines2DInstanced[layout][sampleClass]
                                                                       [mode]);
            }
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT && built;
                     topology++) {
                    const uint32_t kind =
                        topology == SODIUM_3D_TOPOLOGY_TRIANGLES ? SODIUM_RANGE_3D_TRIANGLES
                                                                  : SODIUM_RANGE_3D_LINES;
                    built = sodium_build_pipeline(modules[2], modules[3],
                                                  (SodiumBlendMode)mode, samples, kind, 0x1Fu,
                                                  (int)layout,
                                                  &ctx.pipelines3D[layout][sampleClass][mode]
                                                                  [topology]);
                }
            }
        }
    }

    for (uint32_t index = 0; index < 5; index++) {
        vkDestroyShaderModule(ctx.device, modules[index], NULL);
    }
    if (!built) {
        for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
            for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                    if (ctx.pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          ctx.pipelines[layout][sampleClass][mode], NULL);
                        ctx.pipelines[layout][sampleClass][mode] = VK_NULL_HANDLE;
                    }
                    if (ctx.pipelines2DInstanced[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          ctx.pipelines2DInstanced[layout][sampleClass][mode],
                                          NULL);
                        ctx.pipelines2DInstanced[layout][sampleClass][mode] = VK_NULL_HANDLE;
                    }
                }
            }
        }
        sodium_destroy_pipelines3D();
        return 0;
    }
    ctx.pipelineFormat = ctx.swapchainFormat;
    return 1;
}

static void sodium_flush_retired_vertex_buffers(uint32_t frame) {
    uint32_t write = 0;
    for (uint32_t index = 0; index < ctx.retiredVertexCount; index++) {
        if (ctx.retiredVertexFrames[index] == frame) {
            vkDestroyBuffer(ctx.device, ctx.retiredVertexBuffers[index], NULL);
            vkFreeMemory(ctx.device, ctx.retiredVertexMemories[index], NULL);
            continue;
        }
        if (write != index) {
            ctx.retiredVertexBuffers[write] = ctx.retiredVertexBuffers[index];
            ctx.retiredVertexMemories[write] = ctx.retiredVertexMemories[index];
            ctx.retiredVertexFrames[write] = ctx.retiredVertexFrames[index];
        }
        write++;
    }
    ctx.retiredVertexCount = write;
}

static void sodium_destroy_retired_model_buffers(void) {
    for (uint32_t index = 0; index < ctx.retiredModelBufferCount; index++) {
        if (ctx.device != VK_NULL_HANDLE) {
            vkDestroyBuffer(ctx.device, ctx.retiredModelBuffers[index].buffer, NULL);
            vkFreeMemory(ctx.device, ctx.retiredModelBuffers[index].memory, NULL);
        }
    }
    ctx.retiredModelBufferCount = 0;
}

static void sodium_retire_model_buffer(VkBuffer buffer, VkDeviceMemory memory) {
    if (buffer == VK_NULL_HANDLE || ctx.device == VK_NULL_HANDLE) {
        return;
    }
    if (!sodium_reserve((void**)&ctx.retiredModelBuffers, &ctx.retiredModelBufferCapacity,
                        ctx.retiredModelBufferCount + 1, sizeof(SodiumRetiredModelBuffer))) {
        vkDeviceWaitIdle(ctx.device);
        vkDestroyBuffer(ctx.device, buffer, NULL);
        vkFreeMemory(ctx.device, memory, NULL);
        return;
    }
    SodiumRetiredModelBuffer* retired = &ctx.retiredModelBuffers[ctx.retiredModelBufferCount++];
    retired->buffer = buffer;
    retired->memory = memory;
    retired->serial = ctx.frameSerial + 2u;
}

static void sodium_flush_retired_model_buffers(void) {
    uint32_t write = 0;
    for (uint32_t index = 0; index < ctx.retiredModelBufferCount; index++) {
        SodiumRetiredModelBuffer* retired = &ctx.retiredModelBuffers[index];
        if (ctx.frameSerial >= retired->serial) {
            vkDestroyBuffer(ctx.device, retired->buffer, NULL);
            vkFreeMemory(ctx.device, retired->memory, NULL);
            continue;
        }
        if (write != index) {
            ctx.retiredModelBuffers[write] = *retired;
        }
        write++;
    }
    ctx.retiredModelBufferCount = write;
}

static void sodium_retire_vertex_buffer(uint32_t frame, VkBuffer buffer,
                                        VkDeviceMemory memory) {
    if (buffer == VK_NULL_HANDLE) {
        return;
    }
    if (ctx.retiredVertexCount == SODIUM_MAX_RETIRED_VERTEX_BUFFERS) {
        for (uint32_t index = 0; index < SODIUM_FRAMES_IN_FLIGHT; index++) {
            if (ctx.fences[index] != VK_NULL_HANDLE) {
                vkWaitForFences(ctx.device, 1, &ctx.fences[index], VK_TRUE,
                                SODIUM_INFINITE_TIMEOUT);
            }
        }
        for (uint32_t index = 0; index < ctx.retiredVertexCount; index++) {
            vkDestroyBuffer(ctx.device, ctx.retiredVertexBuffers[index], NULL);
            vkFreeMemory(ctx.device, ctx.retiredVertexMemories[index], NULL);
        }
        ctx.retiredVertexCount = 0;
    }
    const uint32_t slot = ctx.retiredVertexCount++;
    ctx.retiredVertexBuffers[slot] = buffer;
    ctx.retiredVertexMemories[slot] = memory;
    ctx.retiredVertexFrames[slot] = frame;
}

static int sodium_grow_stream(SodiumVertexStream* stream, uint32_t needed,
                              uint32_t initialCapacity, size_t vertexSize) {
    uint32_t newCapacity = stream->capacity > 0 ? stream->capacity : initialCapacity;
    while (newCapacity < needed) {
        if (newCapacity > UINT32_MAX / 2) {
            newCapacity = UINT32_MAX;
            break;
        }
        newCapacity *= 2;
    }

    const VkDeviceSize newSize = (VkDeviceSize)newCapacity * vertexSize;
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        if (!sodium_create_buffer(newSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                  &buffer, &memory)) {
            return 0;
        }
        void* mapped = NULL;
        const VkResult result = vkMapMemory(ctx.device, memory, 0, newSize, 0, &mapped);
        if (result != VK_SUCCESS) {
            vkDestroyBuffer(ctx.device, buffer, NULL);
            vkFreeMemory(ctx.device, memory, NULL);
            return sodium_vk_fail("vkMapMemory", result);
        }
        if (frame == ctx.currentFrame && stream->count > 0 && stream->mapped[frame]) {
            memcpy(mapped, stream->mapped[frame], (size_t)stream->count * vertexSize);
        }
        if (stream->mapped[frame]) {
            vkUnmapMemory(ctx.device, stream->memories[frame]);
        }
        sodium_retire_vertex_buffer(frame, stream->buffers[frame], stream->memories[frame]);
        stream->buffers[frame] = buffer;
        stream->memories[frame] = memory;
        stream->mapped[frame] = mapped;
    }
    stream->capacity = newCapacity;
    return 1;
}

static int sodium_create_geometry(void) {
    ctx.stream2D.capacity = 0;
    ctx.stream3D.capacity = 0;
    return sodium_grow_stream(&ctx.stream2D, SODIUM_INITIAL_VERTICES, SODIUM_INITIAL_VERTICES,
                              sizeof(SodiumVertex)) &&
           sodium_grow_stream(&ctx.stream3D, SODIUM_INITIAL_VERTICES_3D,
                              SODIUM_INITIAL_VERTICES_3D, sizeof(SodiumVertex3D));
}

static void sodium_destroy_stream(SodiumVertexStream* stream) {
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        if (ctx.device != VK_NULL_HANDLE) {
            if (stream->mapped[frame]) {
                vkUnmapMemory(ctx.device, stream->memories[frame]);
            }
            if (stream->buffers[frame] != VK_NULL_HANDLE) {
                vkDestroyBuffer(ctx.device, stream->buffers[frame], NULL);
            }
            if (stream->memories[frame] != VK_NULL_HANDLE) {
                vkFreeMemory(ctx.device, stream->memories[frame], NULL);
            }
        }
        stream->buffers[frame] = VK_NULL_HANDLE;
        stream->memories[frame] = VK_NULL_HANDLE;
        stream->mapped[frame] = NULL;
    }
    stream->count = 0;
    stream->capacity = 0;
}

static void sodium_destroy_sync_objects(uint32_t count) {
    for (uint32_t index = 0; index < count; index++) {
        if (ctx.imageAvailable[index] != VK_NULL_HANDLE) {
            vkDestroySemaphore(ctx.device, ctx.imageAvailable[index], NULL);
            ctx.imageAvailable[index] = VK_NULL_HANDLE;
        }
        if (ctx.fences[index] != VK_NULL_HANDLE) {
            vkDestroyFence(ctx.device, ctx.fences[index], NULL);
            ctx.fences[index] = VK_NULL_HANDLE;
        }
    }
    if (ctx.oneshotFence != VK_NULL_HANDLE) {
        vkDestroyFence(ctx.device, ctx.oneshotFence, NULL);
        ctx.oneshotFence = VK_NULL_HANDLE;
    }
}

static int sodium_create_sync_objects(void) {
    VkSemaphoreCreateInfo semaphoreInfo = {0};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fenceInfo = {0};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t index = 0; index < SODIUM_FRAMES_IN_FLIGHT; index++) {
        VkResult result = vkCreateSemaphore(ctx.device, &semaphoreInfo, NULL,
                                            &ctx.imageAvailable[index]);
        if (result != VK_SUCCESS) {
            sodium_destroy_sync_objects(index);
            return sodium_vk_fail("vkCreateSemaphore", result);
        }
        result = vkCreateFence(ctx.device, &fenceInfo, NULL, &ctx.fences[index]);
        if (result != VK_SUCCESS) {
            vkDestroySemaphore(ctx.device, ctx.imageAvailable[index], NULL);
            ctx.imageAvailable[index] = VK_NULL_HANDLE;
            sodium_destroy_sync_objects(index);
            return sodium_vk_fail("vkCreateFence", result);
        }
    }
    return 1;
}

static VkCommandBuffer sodium_allocate_oneshot(void) {
    if (ctx.oneshotCommandBuffer == VK_NULL_HANDLE) {
        return VK_NULL_HANDLE;
    }
    if (vkResetCommandBuffer(ctx.oneshotCommandBuffer, 0) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(ctx.oneshotCommandBuffer, &beginInfo) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    return ctx.oneshotCommandBuffer;
}

static int sodium_submit_oneshot(VkCommandBuffer commandBuffer) {
    VkResult result = vkEndCommandBuffer(commandBuffer);
    if (result == VK_SUCCESS) {
        result = vkResetFences(ctx.device, 1, &ctx.oneshotFence);
    }
    if (result == VK_SUCCESS) {
        VkSubmitInfo submitInfo = {0};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;
        result = vkQueueSubmit(ctx.queue, 1, &submitInfo, ctx.oneshotFence);
    }
    if (result == VK_SUCCESS) {
        result = vkWaitForFences(ctx.device, 1, &ctx.oneshotFence, VK_TRUE,
                                 SODIUM_INFINITE_TIMEOUT);
    }
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("one shot command failed", result);
    }
    return 1;
}


static int sodium_build_shader_pipelines(SodiumShaderData* shader) {
    int built = 1;
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS && built; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES && built;
             sampleClass++) {
            const uint32_t samples = sodium_sample_count_for_class(sampleClass);
            if (sampleClass > 0 && (layout != SODIUM_LAYOUT_SWAPCHAIN ||
                                    !sodium_supports_sample_count(samples))) {
                continue;
            }
            if (shader->isMesh) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                    built = sodium_build_mesh_pipeline(
                        shader->meshModule, shader->fragmentModule, (SodiumBlendMode)mode,
                        samples, (int)layout,
                        &shader->meshPipelines[layout][sampleClass][mode]);
                }
            } else if (shader->is3D) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                    for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT && built;
                         topology++) {
                        const uint32_t kind =
                            topology == SODIUM_3D_TOPOLOGY_TRIANGLES
                                ? SODIUM_RANGE_3D_TRIANGLES
                                : SODIUM_RANGE_3D_LINES;
                        built = sodium_build_pipeline(
                            shader->vertexModule, shader->fragmentModule,
                            (SodiumBlendMode)mode, samples, kind, shader->inputMask,
                            (int)layout,
                            &shader->pipelines3D[layout][sampleClass][mode][topology]);
                    }
                }
            } else {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT && built; mode++) {
                    built = sodium_build_pipeline(
                        shader->vertexModule, shader->fragmentModule, (SodiumBlendMode)mode,
                        samples, SODIUM_RANGE_2D, shader->inputMask, (int)layout,
                        &shader->pipelines[layout][sampleClass][mode]);
                }
            }
        }
    }
    return built;
}

static int sodium_recreate_pipeline(void) {
    vkDeviceWaitIdle(ctx.device);
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                if (ctx.pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                    vkDestroyPipeline(ctx.device,
                                      ctx.pipelines[layout][sampleClass][mode], NULL);
                    ctx.pipelines[layout][sampleClass][mode] = VK_NULL_HANDLE;
                }
                if (ctx.pipelines2DInstanced[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                    vkDestroyPipeline(ctx.device,
                                      ctx.pipelines2DInstanced[layout][sampleClass][mode], NULL);
                    ctx.pipelines2DInstanced[layout][sampleClass][mode] = VK_NULL_HANDLE;
                }
            }
        }
    }
    sodium_destroy_pipelines3D();
    if (!sodium_create_pipeline()) {
        return 0;
    }
    for (uint32_t index = 0; index < ctx.shaderCapacity; index++) {
        SodiumShaderData* shader = &ctx.shaders[index];
        if (!shader->used) {
            continue;
        }
        for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
            for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                    if (shader->pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          shader->pipelines[layout][sampleClass][mode], NULL);
                        shader->pipelines[layout][sampleClass][mode] = VK_NULL_HANDLE;
                    }
                }
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                    for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT; topology++) {
                        if (shader->pipelines3D[layout][sampleClass][mode][topology] !=
                            VK_NULL_HANDLE) {
                            vkDestroyPipeline(
                                ctx.device,
                                shader->pipelines3D[layout][sampleClass][mode][topology],
                                NULL);
                            shader->pipelines3D[layout][sampleClass][mode][topology] =
                                VK_NULL_HANDLE;
                        }
                    }
                    if (shader->meshPipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(
                            ctx.device,
                            shader->meshPipelines[layout][sampleClass][mode], NULL);
                        shader->meshPipelines[layout][sampleClass][mode] = VK_NULL_HANDLE;
                    }
                }
            }
        }
        if (!sodium_build_shader_pipelines(shader)) {
            return 0;
        }
    }
    return 1;
}

static void sodium_cmd_aspect_barrier(VkCommandBuffer commandBuffer, VkImage image,
                                      VkImageLayout oldLayout, VkImageLayout newLayout,
                                      VkAccessFlags sourceAccess, VkAccessFlags targetAccess,
                                      VkPipelineStageFlags sourceStage,
                                      VkPipelineStageFlags targetStage,
                                      VkImageAspectFlags aspect) {
    VkImageMemoryBarrier barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcAccessMask = sourceAccess;
    barrier.dstAccessMask = targetAccess;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = aspect;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(commandBuffer, sourceStage, targetStage, 0, 0, NULL, 0, NULL, 1,
                         &barrier);
}

static void sodium_cmd_image_barrier(VkCommandBuffer commandBuffer, VkImage image,
                                     VkImageLayout oldLayout, VkImageLayout newLayout,
                                     VkAccessFlags sourceAccess, VkAccessFlags targetAccess,
                                     VkPipelineStageFlags sourceStage,
                                     VkPipelineStageFlags targetStage) {
    sodium_cmd_aspect_barrier(commandBuffer, image, oldLayout, newLayout, sourceAccess,
                              targetAccess, sourceStage, targetStage, VK_IMAGE_ASPECT_COLOR_BIT);
}

typedef struct SodiumRebuildTarget {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
} SodiumRebuildTarget;

static int sodium_rebuild_render_targets(void) {
    vkDeviceWaitIdle(ctx.device);

    uint32_t targetCount = 0;
    for (uint32_t index = 0; index < ctx.textureCapacity; index++) {
        if (ctx.textures[index].used && ctx.textures[index].renderTarget &&
            ctx.textures[index].layoutId == SODIUM_LAYOUT_SWAPCHAIN) {
            targetCount++;
        }
    }
    if (targetCount == 0) {
        return 1;
    }

    SodiumRebuildTarget* rebuilt = calloc(targetCount, sizeof(SodiumRebuildTarget));
    if (!rebuilt) {
        return sodium_fail("out of memory");
    }

    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (!commandBuffer) {
        free(rebuilt);
        return 0;
    }

    uint32_t rebuiltIndex = 0;
    for (uint32_t index = 0; index < ctx.textureCapacity; index++) {
        SodiumTextureData* texture = &ctx.textures[index];
        if (!texture->used || !texture->renderTarget ||
            texture->layoutId != SODIUM_LAYOUT_SWAPCHAIN) {
            continue;
        }
        SodiumRebuildTarget* target = &rebuilt[rebuiltIndex++];

        VkImageCreateInfo imageInfo = {0};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.format = ctx.swapchainFormat;
        imageInfo.extent.width = texture->width;
        imageInfo.extent.height = texture->height;
        imageInfo.extent.depth = 1;
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                          VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        VkResult result = vkCreateImage(ctx.device, &imageInfo, NULL, &target->image);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateImage", result);
            goto fail;
        }

        VkMemoryRequirements requirements;
        vkGetImageMemoryRequirements(ctx.device, target->image, &requirements);
        VkMemoryAllocateInfo allocation = {0};
        allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocation.allocationSize = requirements.size;
        allocation.memoryTypeIndex = sodium_find_memory_type(
            requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (allocation.memoryTypeIndex == UINT32_MAX) {
            goto fail;
        }
        result = vkAllocateMemory(ctx.device, &allocation, NULL, &target->memory);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkAllocateMemory", result);
            goto fail;
        }
        result = vkBindImageMemory(ctx.device, target->image, target->memory, 0);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkBindImageMemory", result);
            goto fail;
        }

        VkImageViewCreateInfo viewInfo = {0};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = target->image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = ctx.swapchainFormat;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;
        result = vkCreateImageView(ctx.device, &viewInfo, NULL, &target->view);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkCreateImageView", result);
            goto fail;
        }

        VkFormatProperties oldProperties;
        VkFormatProperties newProperties;
        vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, texture->format, &oldProperties);
        vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, ctx.swapchainFormat, &newProperties);
        const int canBlit =
            (oldProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) != 0 &&
            (newProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) != 0;

        if (canBlit) {
            sodium_cmd_image_barrier(commandBuffer, texture->image,
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                     VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                     VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                                     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                     VK_PIPELINE_STAGE_TRANSFER_BIT);
            sodium_cmd_image_barrier(commandBuffer, target->image,
                                     VK_IMAGE_LAYOUT_UNDEFINED,
                                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                                     VK_ACCESS_TRANSFER_WRITE_BIT,
                                     VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                     VK_PIPELINE_STAGE_TRANSFER_BIT);

            VkImageBlit region = {0};
            region.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region.srcSubresource.layerCount = 1;
            region.srcOffsets[1].x = (int32_t)texture->width;
            region.srcOffsets[1].y = (int32_t)texture->height;
            region.srcOffsets[1].z = 1;
            region.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region.dstSubresource.layerCount = 1;
            region.dstOffsets[1].x = (int32_t)texture->width;
            region.dstOffsets[1].y = (int32_t)texture->height;
            region.dstOffsets[1].z = 1;
            vkCmdBlitImage(commandBuffer, texture->image,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target->image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region,
                           VK_FILTER_LINEAR);

            sodium_cmd_image_barrier(commandBuffer, target->image,
                                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                     VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                                     VK_PIPELINE_STAGE_TRANSFER_BIT,
                                     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        } else {
            sodium_cmd_image_barrier(commandBuffer, target->image,
                                     VK_IMAGE_LAYOUT_UNDEFINED,
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0,
                                     VK_ACCESS_SHADER_READ_BIT,
                                     VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        }
    }

    if (!sodium_submit_oneshot(commandBuffer)) {
        commandBuffer = VK_NULL_HANDLE;
        goto fail;
    }
    commandBuffer = VK_NULL_HANDLE;

    rebuiltIndex = 0;
    for (uint32_t index = 0; index < ctx.textureCapacity; index++) {
        SodiumTextureData* texture = &ctx.textures[index];
        if (!texture->used || !texture->renderTarget ||
            texture->layoutId != SODIUM_LAYOUT_SWAPCHAIN) {
            continue;
        }
        SodiumRebuildTarget* target = &rebuilt[rebuiltIndex++];

        VkDescriptorImageInfo descriptorImage = {0};
        descriptorImage.sampler = texture->sampler;
        descriptorImage.imageView = target->view;
        descriptorImage.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkWriteDescriptorSet write = {0};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = texture->descriptorSet;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &descriptorImage;
        vkUpdateDescriptorSets(ctx.device, 1, &write, 0, NULL);

        vkDestroyImageView(ctx.device, texture->view, NULL);
        vkDestroyImage(ctx.device, texture->image, NULL);
        vkFreeMemory(ctx.device, texture->memory, NULL);
        texture->image = target->image;
        texture->memory = target->memory;
        texture->view = target->view;
        texture->format = ctx.swapchainFormat;
        if (texture->extraSet != VK_NULL_HANDLE) {
            sodium_write_texture_extra_set(texture);
        }
    }
    sodium_bump_texture_revision();

    free(rebuilt);
    return 1;

fail:
    for (uint32_t index = 0; index < targetCount; index++) {
        if (rebuilt[index].view != VK_NULL_HANDLE) {
            vkDestroyImageView(ctx.device, rebuilt[index].view, NULL);
        }
        if (rebuilt[index].image != VK_NULL_HANDLE) {
            vkDestroyImage(ctx.device, rebuilt[index].image, NULL);
        }
        if (rebuilt[index].memory != VK_NULL_HANDLE) {
            vkFreeMemory(ctx.device, rebuilt[index].memory, NULL);
        }
    }
    free(rebuilt);
    return 0;
}

static void sodium_write_texture_extra_set(SodiumTextureData* texture) {
    VkDescriptorImageInfo images[SODIUM_SHADER_TEXTURE_SLOTS];
    VkWriteDescriptorSet writes[SODIUM_SHADER_TEXTURE_SLOTS];
    for (uint32_t slot = 0; slot < SODIUM_SHADER_TEXTURE_SLOTS; slot++) {
        images[slot] = (VkDescriptorImageInfo){0};
        images[slot].sampler = texture->sampler;
        images[slot].imageView = texture->view;
        images[slot].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        writes[slot] = (VkWriteDescriptorSet){0};
        writes[slot].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[slot].dstSet = texture->extraSet;
        writes[slot].dstBinding = slot;
        writes[slot].descriptorCount = 1;
        writes[slot].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[slot].pImageInfo = &images[slot];
    }
    vkUpdateDescriptorSets(ctx.device, SODIUM_SHADER_TEXTURE_SLOTS, writes, 0, NULL);
}

static void sodium_release_extra_set(VkDescriptorPool pool) {
    for (uint32_t index = 0; index < ctx.extraPoolCount; index++) {
        if (ctx.extraPools[index].pool == pool) {
            ctx.extraPools[index].freeSets++;
            return;
        }
    }
}

static int sodium_acquire_extra_set(VkDescriptorSet* set, VkDescriptorPool* owner) {
    *set = VK_NULL_HANDLE;
    *owner = VK_NULL_HANDLE;
    for (uint32_t index = 0; index < ctx.extraPoolCount; index++) {
        if (ctx.extraPools[index].freeSets == 0) {
            continue;
        }
        VkDescriptorSetAllocateInfo allocateInfo = {0};
        allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocateInfo.descriptorPool = ctx.extraPools[index].pool;
        allocateInfo.descriptorSetCount = 1;
        allocateInfo.pSetLayouts = &ctx.shaderSetLayout;
        const VkResult result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, set);
        if (result != VK_SUCCESS) {
            *set = VK_NULL_HANDLE;
            return sodium_vk_fail("vkAllocateDescriptorSets", result);
        }
        ctx.extraPools[index].freeSets--;
        *owner = ctx.extraPools[index].pool;
        return 1;
    }

    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = SODIUM_EXTRA_POOL_SETS * SODIUM_SHADER_TEXTURE_SLOTS;
    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets = SODIUM_EXTRA_POOL_SETS;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    VkResult result = vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &pool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }
    VkDescriptorSetAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = pool;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &ctx.shaderSetLayout;
    result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, set);
    if (result != VK_SUCCESS) {
        vkDestroyDescriptorPool(ctx.device, pool, NULL);
        return sodium_vk_fail("vkAllocateDescriptorSets", result);
    }
    if (!sodium_reserve((void**)&ctx.extraPools, &ctx.extraPoolArrayCapacity,
                        ctx.extraPoolCount + 1, sizeof(SodiumPoolEntry))) {
        vkDestroyDescriptorPool(ctx.device, pool, NULL);
        *set = VK_NULL_HANDLE;
        return 0;
    }
    SodiumPoolEntry* entry = &ctx.extraPools[ctx.extraPoolCount++];
    entry->pool = pool;
    entry->freeSets = SODIUM_EXTRA_POOL_SETS - 1;
    *owner = pool;
    return 1;
}

static int sodium_ensure_texture_extra_set(SodiumTextureData* texture) {
    if (texture == NULL || texture->view == VK_NULL_HANDLE) {
        return 0;
    }
    if (texture->extraSet != VK_NULL_HANDLE) {
        return 1;
    }
    if (!sodium_acquire_extra_set(&texture->extraSet, &texture->extraPool)) {
        return 0;
    }
    sodium_write_texture_extra_set(texture);
    return 1;
}

static void sodium_free_texture_handles(SodiumTextureData* texture) {
    sodium_bump_texture_revision();
    if (texture->extraSet != VK_NULL_HANDLE && texture->extraPool != VK_NULL_HANDLE) {
        vkFreeDescriptorSets(ctx.device, texture->extraPool, 1, &texture->extraSet);
        sodium_release_extra_set(texture->extraPool);
    }
    if (texture->descriptorSet != VK_NULL_HANDLE) {
        vkFreeDescriptorSets(ctx.device, texture->descriptorPool, 1, &texture->descriptorSet);
        sodium_release_descriptor_set(texture->descriptorPool);
    }
    if (texture->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(ctx.device, texture->sampler, NULL);
    }
    if (texture->view != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, texture->view, NULL);
    }
    if (texture->image != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, texture->image, NULL);
    }
    if (texture->memory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, texture->memory, NULL);
    }
    memset(texture, 0, sizeof *texture);
}

static void sodium_destroy_texture(uint32_t slot) {
    SodiumTextureData* texture = &ctx.textures[slot];
    if (!texture->used) {
        return;
    }
    if (texture->colorTextureId != 0) {
        sodium_destroy_texture(texture->colorTextureId - 1u);
        texture->colorTextureId = 0;
    }
    if (texture->depthTextureId != 0) {
        sodium_destroy_texture(texture->depthTextureId - 1u);
        texture->depthTextureId = 0;
    }
    sodium_destroy_render_target_msaa(texture);
    sodium_destroy_render_target_depth(texture);
    sodium_free_texture_handles(texture);
}

static VkFilter sodium_texture_vk_filter(SodiumTextureFilter filter) {
    return filter == SODIUM_TEXTURE_FILTER_POINT ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
}

static VkSamplerAddressMode sodium_texture_vk_wrap(SodiumTextureWrap wrap) {
    switch (wrap) {
        case SODIUM_TEXTURE_WRAP_REPEAT:
            return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        case SODIUM_TEXTURE_WRAP_MIRROR:
            return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case SODIUM_TEXTURE_WRAP_CLAMP:
        default:
            return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    }
}

static int sodium_create_sampler(SodiumTextureFilter filter, SodiumTextureWrap wrap,
                                 SodiumTextureWrap wrapV, uint32_t mipLevels,
                                 VkSampler* sampler) {
    *sampler = VK_NULL_HANDLE;
    VkSamplerCreateInfo samplerInfo = {0};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = sodium_texture_vk_filter(filter);
    samplerInfo.minFilter = samplerInfo.magFilter;
    samplerInfo.mipmapMode = filter == SODIUM_TEXTURE_FILTER_POINT
                                 ? VK_SAMPLER_MIPMAP_MODE_NEAREST
                                 : VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.maxLod = mipLevels > 1 ? (float)(mipLevels - 1u) : 0.0f;
    samplerInfo.addressModeU = sodium_texture_vk_wrap(wrap);
    samplerInfo.addressModeV = sodium_texture_vk_wrap(wrapV);
    samplerInfo.addressModeW = samplerInfo.addressModeU;
    const VkResult result = vkCreateSampler(ctx.device, &samplerInfo, NULL, sampler);
    if (result != VK_SUCCESS) {
        *sampler = VK_NULL_HANDLE;
        return sodium_vk_fail("vkCreateSampler", result);
    }
    return 1;
}

static int sodium_refresh_texture_sampler(SodiumTextureData* texture) {
    if (texture->descriptorSet == VK_NULL_HANDLE || texture->view == VK_NULL_HANDLE) {
        return 0;
    }
    VkSampler sampler = VK_NULL_HANDLE;
    if (!sodium_create_sampler(texture->filter, texture->wrap, texture->wrapV,
                               texture->mipLevels, &sampler)) {
        return 0;
    }
    VkDescriptorImageInfo descriptorImage = {0};
    descriptorImage.sampler = sampler;
    descriptorImage.imageView = texture->view;
    descriptorImage.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write = {0};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = texture->descriptorSet;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &descriptorImage;
    vkUpdateDescriptorSets(ctx.device, 1, &write, 0, NULL);
    if (texture->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(ctx.device, texture->sampler, NULL);
    }
    texture->sampler = sampler;
    if (texture->extraSet != VK_NULL_HANDLE) {
        sodium_write_texture_extra_set(texture);
    }
    sodium_bump_texture_revision();
    return 1;
}

static int sodium_finish_texture(SodiumTextureData* texture, uint32_t width, uint32_t height,
                                 VkImageAspectFlags aspect) {
    texture->mipLevels = 1;
    if (!sodium_create_sampler(texture->filter, texture->wrap, texture->wrapV,
                               texture->mipLevels, &texture->sampler)) {
        return 0;
    }

    VkImageViewCreateInfo viewInfo = {0};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = texture->image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = texture->format;
    viewInfo.subresourceRange.aspectMask = aspect;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    VkResult result = vkCreateImageView(ctx.device, &viewInfo, NULL, &texture->view);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateImageView", result);
    }

    if (!sodium_reserve_descriptor_set()) {
        return 0;
    }
    const VkDescriptorPool descriptorPool = ctx.pools[ctx.currentPool].pool;

    VkDescriptorSetAllocateInfo setInfo = {0};
    setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    setInfo.descriptorPool = descriptorPool;
    setInfo.descriptorSetCount = 1;
    setInfo.pSetLayouts = &ctx.textureSetLayout;
    result = vkAllocateDescriptorSets(ctx.device, &setInfo, &texture->descriptorSet);
    if (result != VK_SUCCESS) {
        sodium_release_descriptor_set(descriptorPool);
        return sodium_vk_fail("vkAllocateDescriptorSets", result);
    }
    texture->descriptorPool = descriptorPool;

    VkDescriptorImageInfo descriptorImage = {0};
    descriptorImage.sampler = texture->sampler;
    descriptorImage.imageView = texture->view;
    descriptorImage.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet write = {0};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = texture->descriptorSet;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &descriptorImage;
    vkUpdateDescriptorSets(ctx.device, 1, &write, 0, NULL);

    texture->width = width;
    texture->height = height;
    texture->used = 1;
    return 1;
}

static int sodium_create_depth_texture(uint32_t slot, uint32_t width, uint32_t height) {
    VkFormatProperties properties;
    vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, ctx.depthFormat, &properties);
    if ((properties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) == 0) {
        return sodium_fail("device cannot sample the depth format");
    }

    SodiumTextureData* texture = &ctx.textures[slot];
    memset(texture, 0, sizeof *texture);
    texture->format = ctx.depthFormat;
    texture->filter = SODIUM_TEXTURE_FILTER_POINT;
    texture->wrap = SODIUM_TEXTURE_WRAP_CLAMP;
    texture->wrapV = SODIUM_TEXTURE_WRAP_CLAMP;
    texture->depthTexture = 1;

    VkImageCreateInfo imageInfo = {0};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = ctx.depthFormat;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
                      VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkResult result = vkCreateImage(ctx.device, &imageInfo, NULL, &texture->image);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateImage", result);
        goto fail;
    }

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, texture->image, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex =
        sodium_find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_fail("no suitable memory type for the depth texture");
        goto fail;
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, &texture->memory);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkAllocateMemory", result);
        goto fail;
    }
    result = vkBindImageMemory(ctx.device, texture->image, texture->memory, 0);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkBindImageMemory", result);
        goto fail;
    }

    if (!sodium_finish_texture(texture, width, height, VK_IMAGE_ASPECT_DEPTH_BIT)) {
        goto fail;
    }

    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (!commandBuffer) {
        goto fail;
    }
    sodium_cmd_aspect_barrier(commandBuffer, texture->image, VK_IMAGE_LAYOUT_UNDEFINED,
                              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0,
                              VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                              VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    if (!sodium_submit_oneshot(commandBuffer)) {
        goto fail;
    }
    return 1;

fail:
    sodium_free_texture_handles(texture);
    return 0;
}

static void sodium_destroy_font(uint32_t slot) {
    SodiumFontData* font = &ctx.fonts[slot];
    if (!font->used) {
        return;
    }
    if (font->textureId != 0) {
        sodium_destroy_texture(font->textureId - 1);
    }
    free(font->glyphs);
    memset(font, 0, sizeof *font);
}

static int sodium_acquire_shader_slot(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.shaders, &ctx.shaderCapacity,
                               sizeof(SodiumShaderData), offsetof(SodiumShaderData, used), slot,
                               NULL);
}

static void sodium_destroy_shader(uint32_t slot) {
    SodiumShaderData* shader = &ctx.shaders[slot];
    if (!shader->used) {
        return;
    }
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                if (shader->pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                    vkDestroyPipeline(ctx.device, shader->pipelines[layout][sampleClass][mode],
                                      NULL);
                }
            }
            for (uint32_t blend = 0; blend < SODIUM_BLEND_MODE_COUNT; blend++) {
                for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT; topology++) {
                    if (shader->pipelines3D[layout][sampleClass][blend][topology] !=
                        VK_NULL_HANDLE) {
                        vkDestroyPipeline(
                            ctx.device,
                            shader->pipelines3D[layout][sampleClass][blend][topology], NULL);
                    }
                }
                if (shader->meshPipelines[layout][sampleClass][blend] != VK_NULL_HANDLE) {
                    vkDestroyPipeline(ctx.device,
                                      shader->meshPipelines[layout][sampleClass][blend], NULL);
                }
            }
        }
    }
    if (shader->vertexModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(ctx.device, shader->vertexModule, NULL);
    }
    if (shader->meshModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(ctx.device, shader->meshModule, NULL);
    }
    if (shader->fragmentModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(ctx.device, shader->fragmentModule, NULL);
    }
    if (shader->texturePool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(ctx.device, shader->texturePool, NULL);
    }
    if (ctx.currentShader == slot + 1) {
        ctx.currentShader = 0;
    }
    if (ctx.currentShader3D == slot + 1) {
        ctx.currentShader3D = 0;
    }
    memset(shader, 0, sizeof *shader);
}

static int sodium_queue_reload(int font, SodiumTexture texture, SodiumFont fontHandle,
                               const char* path, int pixelSize) {
    if (ctx.pendingReloadCount == ctx.pendingReloadCapacity) {
        uint32_t capacity = 4;
        if (ctx.pendingReloadCapacity > 0) {
            if (ctx.pendingReloadCapacity > UINT32_MAX / 2) {
                return 0;
            }
            capacity = ctx.pendingReloadCapacity * 2;
        }
        SodiumPendingReload* reloads =
            SDL_realloc(ctx.pendingReloads, (size_t)capacity * sizeof(SodiumPendingReload));
        if (reloads == NULL) {
            return 0;
        }
        ctx.pendingReloads = reloads;
        ctx.pendingReloadCapacity = capacity;
    }
    char* copy = SDL_strdup(path);
    if (copy == NULL) {
        return 0;
    }
    SodiumPendingReload* reload = &ctx.pendingReloads[ctx.pendingReloadCount++];
    reload->font = font;
    reload->texture = texture;
    reload->fontHandle = fontHandle;
    reload->path = copy;
    reload->pixelSize = pixelSize;
    return 1;
}

static void sodium_apply_pending_reloads(void) {
    if (ctx.pendingReloadCount == 0) {
        return;
    }
    for (uint32_t index = 0; index < ctx.pendingReloadCount; index++) {
        SodiumPendingReload* reload = &ctx.pendingReloads[index];
        if (reload->font) {
            (void)SodiumReloadFont(reload->fontHandle, reload->path, reload->pixelSize);
        } else {
            (void)SodiumReloadTexture(reload->texture, reload->path);
        }
        SDL_free(reload->path);
        reload->path = NULL;
    }
    ctx.pendingReloadCount = 0;
}

static int sodium_retire_resource(SodiumRetiredKind kind, uint32_t slot) {
    if (!sodium_reserve((void**)&ctx.retiredResources, &ctx.retiredResourceCapacity,
                        ctx.retiredResourceCount + 1, sizeof(SodiumRetiredResource))) {
        /* keep the resource allocated until shutdown instead of freeing it mid-frame */
        return 0;
    }
    SodiumRetiredResource* retired = &ctx.retiredResources[ctx.retiredResourceCount++];
    retired->serial = ctx.frameSerial + SODIUM_FRAMES_IN_FLIGHT;
    retired->kind = kind;
    retired->slot = slot;
    return 1;
}

static void sodium_retire_texture(uint32_t slot) {
    ctx.textures[slot].destroyPending = 1;
    sodium_retire_resource(SODIUM_RETIRED_TEXTURE, slot);
}

static void sodium_retire_font(uint32_t slot) {
    ctx.fonts[slot].destroyPending = 1;
    sodium_retire_resource(SODIUM_RETIRED_FONT, slot);
}

static void sodium_retire_shader(uint32_t slot) {
    ctx.shaders[slot].destroyPending = 1;
    sodium_retire_resource(SODIUM_RETIRED_SHADER, slot);
}

static void sodium_flush_retired_resources(void) {
    uint32_t write = 0;
    for (uint32_t index = 0; index < ctx.retiredResourceCount; index++) {
        SodiumRetiredResource* retired = &ctx.retiredResources[index];
        if (ctx.frameSerial >= retired->serial) {
            switch (retired->kind) {
                case SODIUM_RETIRED_TEXTURE:
                    if (ctx.textures[retired->slot].used &&
                        ctx.textures[retired->slot].destroyPending) {
                        sodium_destroy_texture(retired->slot);
                    }
                    break;
                case SODIUM_RETIRED_FONT:
                    if (ctx.fonts[retired->slot].used &&
                        ctx.fonts[retired->slot].destroyPending) {
                        sodium_destroy_font(retired->slot);
                    }
                    break;
                case SODIUM_RETIRED_SHADER:
                    if (ctx.shaders[retired->slot].used &&
                        ctx.shaders[retired->slot].destroyPending) {
                        sodium_destroy_shader(retired->slot);
                    }
                    break;
            }
            continue;
        }
        if (write != index) {
            ctx.retiredResources[write] = *retired;
        }
        write++;
    }
    ctx.retiredResourceCount = write;
}

static SodiumTexture sodium_create_texture_format(const unsigned char* pixels, uint32_t width,
                                                  uint32_t height, uint32_t rowPitch,
                                                  VkFormat format) {
    SodiumTexture empty;
    empty.id = 0;
    if (!pixels || width == 0 || height == 0 ||
        (uint64_t)rowPitch < (uint64_t)width * 4u ||
        (uint64_t)width * (uint64_t)height > UINT64_MAX / 4u) {
        sodium_set_error("invalid texture data");
        return empty;
    }

    uint32_t slot = 0;
    if (!sodium_acquire_texture_slot(&slot)) {
        return empty;
    }

    SodiumTextureData* texture = &ctx.textures[slot];
    memset(texture, 0, sizeof *texture);
    texture->format = format;
    texture->filter = SODIUM_TEXTURE_FILTER_LINEAR;
    texture->wrap = SODIUM_TEXTURE_WRAP_CLAMP;
    texture->wrapV = SODIUM_TEXTURE_WRAP_CLAMP;

    VkImageCreateInfo imageInfo = {0};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = format;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                      VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkResult result = vkCreateImage(ctx.device, &imageInfo, NULL, &texture->image);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateImage", result);
        memset(texture, 0, sizeof *texture);
        return empty;
    }

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, texture->image, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex =
        sodium_find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_fail("no suitable memory type for texture");
        goto fail;
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, &texture->memory);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkAllocateMemory", result);
        goto fail;
    }
    result = vkBindImageMemory(ctx.device, texture->image, texture->memory, 0);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkBindImageMemory", result);
        goto fail;
    }

    const VkDeviceSize imageSize = (VkDeviceSize)width * height * 4;
    if (!sodium_create_buffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              &stagingBuffer, &stagingMemory)) {
        goto fail;
    }

    void* mapped = NULL;
    result = vkMapMemory(ctx.device, stagingMemory, 0, imageSize, 0, &mapped);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkMapMemory", result);
        goto fail;
    }
    for (uint32_t row = 0; row < height; row++) {
        memcpy((unsigned char*)mapped + (size_t)row * width * 4,
               pixels + (size_t)row * rowPitch, (size_t)width * 4);
    }
    vkUnmapMemory(ctx.device, stagingMemory);

    commandBuffer = sodium_allocate_oneshot();
    if (!commandBuffer) {
        goto fail;
    }

    VkImageMemoryBarrier toTransfer = {0};
    toTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toTransfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.image = texture->image;
    toTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toTransfer.subresourceRange.levelCount = 1;
    toTransfer.subresourceRange.layerCount = 1;
    toTransfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &toTransfer);

    VkBufferImageCopy copy = {0};
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = width;
    copy.imageExtent.height = height;
    copy.imageExtent.depth = 1;
    vkCmdCopyBufferToImage(commandBuffer, stagingBuffer, texture->image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

    VkImageMemoryBarrier toShader = {0};
    toShader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    toShader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toShader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toShader.image = texture->image;
    toShader.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toShader.subresourceRange.levelCount = 1;
    toShader.subresourceRange.layerCount = 1;
    toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1,
                         &toShader);

    if (!sodium_submit_oneshot(commandBuffer)) {
        commandBuffer = VK_NULL_HANDLE;
        goto fail;
    }
    commandBuffer = VK_NULL_HANDLE;

    vkDestroyBuffer(ctx.device, stagingBuffer, NULL);
    vkFreeMemory(ctx.device, stagingMemory, NULL);
    stagingBuffer = VK_NULL_HANDLE;
    stagingMemory = VK_NULL_HANDLE;

    if (!sodium_finish_texture(texture, width, height, VK_IMAGE_ASPECT_COLOR_BIT)) {
        goto fail;
    }

    SodiumTexture handle;
    handle.id = slot + 1;
    return handle;

fail:
    if (stagingBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, stagingBuffer, NULL);
    }
    if (stagingMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, stagingMemory, NULL);
    }
    sodium_free_texture_handles(texture);
    return empty;
}

static SodiumTexture sodium_create_texture(const unsigned char* pixels, uint32_t width,
                                           uint32_t height, uint32_t rowPitch) {
    return sodium_create_texture_format(pixels, width, height, rowPitch,
                                        VK_FORMAT_R8G8B8A8_SRGB);
}

static int sodium_create_white_texture(void) {
    const unsigned char pixel[4] = {255, 255, 255, 255};
    const SodiumTexture white = sodium_create_texture(pixel, 1, 1, 4);
    return white.id == SODIUM_WHITE_TEXTURE_ID;
}

static int sodium_create_font(void) {
    unsigned char atlas[SODIUM_ATLAS_WIDTH * SODIUM_ATLAS_HEIGHT * 4];
    memset(atlas, 0, sizeof atlas);

    for (uint32_t glyph = 0; glyph < SODIUM_BUILTIN_GLYPH_COUNT; glyph++) {
        const uint8_t* rows = sodium_font8x8[glyph];
        const uint32_t cellX = (glyph % SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_WIDTH;
        const uint32_t cellY = (glyph / SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_HEIGHT;
        for (uint32_t row = 0; row < SODIUM_GLYPH_HEIGHT; row++) {
            for (uint32_t column = 0; column < SODIUM_GLYPH_WIDTH; column++) {
                if (((rows[row] >> column) & 1u) == 0) {
                    continue;
                }
                const size_t offset = ((size_t)(cellY + 1 + row) * SODIUM_ATLAS_WIDTH + cellX + 1 +
                                       column) * 4;
                atlas[offset + 0] = 255;
                atlas[offset + 1] = 255;
                atlas[offset + 2] = 255;
                atlas[offset + 3] = 255;
            }
        }
    }

    const SodiumTexture font =
        sodium_create_texture(atlas, SODIUM_ATLAS_WIDTH, SODIUM_ATLAS_HEIGHT,
                              SODIUM_ATLAS_WIDTH * 4);
    ctx.fontTextureId = font.id;
    if (font.id == 0) {
        return 0;
    }
    SodiumTextureData* fontTexture = &ctx.textures[font.id - 1];
    fontTexture->filter = SODIUM_TEXTURE_FILTER_POINT;
    return sodium_refresh_texture_sampler(fontTexture);
}

static void sodium_destroy_render_target_depth(SodiumTextureData* texture) {
    sodium_destroy_depth_attachment(&texture->depthImage, &texture->depthMemory,
                                    &texture->depthView);
}

static int sodium_create_render_target_depth(SodiumTextureData* texture) {
    const uint32_t samples = texture->samples > 0 ? texture->samples : 1;
    if (!sodium_create_depth_attachment(texture->width, texture->height, samples,
                                        &texture->depthImage, &texture->depthMemory,
                                        &texture->depthView)) {
        return 0;
    }
    texture->depthInitialized = 0;
    return 1;
}

static void sodium_destroy_render_target_msaa(SodiumTextureData* texture) {
    texture->msaaInitialized = 0;
    if (texture->msaaView != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, texture->msaaView, NULL);
        texture->msaaView = VK_NULL_HANDLE;
    }
    if (texture->msaaImage != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, texture->msaaImage, NULL);
        texture->msaaImage = VK_NULL_HANDLE;
    }
    if (texture->msaaMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, texture->msaaMemory, NULL);
        texture->msaaMemory = VK_NULL_HANDLE;
    }
}

static int sodium_create_render_target_msaa(SodiumTextureData* texture) {
    if (texture->samples <= 1) {
        return 1;
    }
    if (texture->msaaImage != VK_NULL_HANDLE) {
        return 1;
    }

    VkImageCreateInfo info = {0};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = texture->format;
    info.extent.width = texture->width;
    info.extent.height = texture->height;
    info.extent.depth = 1;
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = (VkSampleCountFlagBits)texture->samples;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkResult result = vkCreateImage(ctx.device, &info, NULL, &texture->msaaImage);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateImage", result);
    }

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, texture->msaaImage, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = sodium_find_memory_type(
        requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_destroy_render_target_msaa(texture);
        return sodium_fail("no memory type for the multisample render target");
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, &texture->msaaMemory);
    if (result != VK_SUCCESS) {
        sodium_destroy_render_target_msaa(texture);
        return sodium_vk_fail("vkAllocateMemory", result);
    }
    result = vkBindImageMemory(ctx.device, texture->msaaImage, texture->msaaMemory, 0);
    if (result != VK_SUCCESS) {
        sodium_destroy_render_target_msaa(texture);
        return sodium_vk_fail("vkBindImageMemory", result);
    }

    VkImageViewCreateInfo viewInfo = {0};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = texture->msaaImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = texture->format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    result = vkCreateImageView(ctx.device, &viewInfo, NULL, &texture->msaaView);
    if (result != VK_SUCCESS) {
        sodium_destroy_render_target_msaa(texture);
        return sodium_vk_fail("vkCreateImageView", result);
    }
    texture->msaaInitialized = 0;
    return 1;
}

static int sodium_rebuild_render_target_msaa(void) {
    for (uint32_t index = 0; index < ctx.textureCapacity; index++) {
        SodiumTextureData* texture = &ctx.textures[index];
        if (!texture->used || !texture->renderTarget || texture->depthTextureId != 0 ||
            texture->layoutId != SODIUM_LAYOUT_SWAPCHAIN) {
            continue;
        }
        if (texture->followSamples) {
            texture->samples = ctx.sampleCount;
        }
        sodium_destroy_render_target_msaa(texture);
        sodium_destroy_render_target_depth(texture);
        if (!sodium_create_render_target_msaa(texture)) {
            return 0;
        }
        if (!sodium_create_render_target_depth(texture)) {
            return 0;
        }
    }
    return 1;
}

static VkFormat sodium_target_format(SodiumRenderTargetFormat format) {
    switch (format) {
        case SODIUM_TARGET_RGBA16F:
            return VK_FORMAT_R16G16B16A16_SFLOAT;
        case SODIUM_TARGET_R32F:
            return VK_FORMAT_R32_SFLOAT;
        case SODIUM_TARGET_RGBA8:
        default:
            return ctx.swapchainFormat;
    }
}

static int sodium_target_layout(SodiumRenderTargetFormat format, int colorCount) {
    if (format == SODIUM_TARGET_RGBA8 && colorCount == 1) {
        return SODIUM_LAYOUT_SWAPCHAIN;
    }
    if (format == SODIUM_TARGET_RGBA16F && colorCount == 1) {
        return SODIUM_LAYOUT_RGBA16F;
    }
    if (format == SODIUM_TARGET_RGBA16F && colorCount == 2) {
        return SODIUM_LAYOUT_RGBA16F_DUAL;
    }
    if (format == SODIUM_TARGET_R32F && colorCount == 1) {
        return SODIUM_LAYOUT_R32F;
    }
    return -1;
}

static int sodium_build_color_attachment(SodiumTextureData* texture, uint32_t width,
                                         uint32_t height, VkFormat format) {
    memset(texture, 0, sizeof *texture);
    texture->format = format;
    texture->filter = format == VK_FORMAT_R32_SFLOAT ? SODIUM_TEXTURE_FILTER_POINT
                                                     : SODIUM_TEXTURE_FILTER_LINEAR;
    texture->pointOnly = format == VK_FORMAT_R32_SFLOAT;
    texture->wrap = SODIUM_TEXTURE_WRAP_CLAMP;
    texture->wrapV = SODIUM_TEXTURE_WRAP_CLAMP;

    VkImageCreateInfo imageInfo = {0};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = format;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                      VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkResult result = vkCreateImage(ctx.device, &imageInfo, NULL, &texture->image);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateImage", result);
        goto fail;
    }

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, texture->image, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex =
        sodium_find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_fail("no suitable memory type for render target");
        goto fail;
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, &texture->memory);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkAllocateMemory", result);
        goto fail;
    }
    result = vkBindImageMemory(ctx.device, texture->image, texture->memory, 0);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkBindImageMemory", result);
        goto fail;
    }

    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (!commandBuffer) {
        goto fail;
    }
    VkImageMemoryBarrier toTransfer = {0};
    toTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toTransfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.image = texture->image;
    toTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toTransfer.subresourceRange.levelCount = 1;
    toTransfer.subresourceRange.layerCount = 1;
    toTransfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &toTransfer);

    const VkClearColorValue clear = {{0.0f, 0.0f, 0.0f, 0.0f}};
    const VkImageSubresourceRange range = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdClearColorImage(commandBuffer, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                         &clear, 1, &range);

    VkImageMemoryBarrier toShader = {0};
    toShader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    toShader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toShader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toShader.image = texture->image;
    toShader.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toShader.subresourceRange.levelCount = 1;
    toShader.subresourceRange.layerCount = 1;
    toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1,
                         &toShader);

    if (!sodium_submit_oneshot(commandBuffer)) {
        goto fail;
    }
    if (!sodium_finish_texture(texture, width, height, VK_IMAGE_ASPECT_COLOR_BIT)) {
        goto fail;
    }
    return 1;

fail:
    sodium_free_texture_handles(texture);
    return 0;
}

static int sodium_build_render_target(uint32_t slot, uint32_t width, uint32_t height,
                                      SodiumRenderTargetFormat format, int colorCount,
                                      int depthTexture, uint32_t samples, int followSamples) {
    const int layoutId = sodium_target_layout(format, colorCount);
    if (layoutId < 0) {
        sodium_set_error("unsupported render target format");
        return 0;
    }
    SodiumTextureData* texture = &ctx.textures[slot];
    memset(texture, 0, sizeof *texture);
    if (!sodium_build_color_attachment(texture, width, height,
                                       sodium_target_format(format))) {
        return 0;
    }
    texture->colorCount = colorCount;
    texture->layoutId = layoutId;
    const uint32_t resolvedSamples =
        followSamples ? ctx.sampleCount : (samples > 0 ? samples : 1);
    texture->samples = layoutId == SODIUM_LAYOUT_SWAPCHAIN && !depthTexture
                           ? (resolvedSamples > 1 ? resolvedSamples : 1)
                           : 1;
    texture->followSamples = followSamples && layoutId == SODIUM_LAYOUT_SWAPCHAIN &&
                             !depthTexture;
    if (colorCount > 1) {
        uint32_t colorSlot = 0;
        if (!sodium_acquire_texture_slot(&colorSlot)) {
            goto fail;
        }
        if (!sodium_build_color_attachment(&ctx.textures[colorSlot], width, height,
                                            sodium_target_format(format))) {
            goto fail;
        }
        /* acquiring a slot may realloc ctx.textures */
        texture = &ctx.textures[slot];
        texture->colorTextureId = colorSlot + 1u;
        ctx.textures[colorSlot].renderAttachment = 1;
    }
    if (depthTexture) {
        uint32_t depthSlot = 0;
        if (!sodium_acquire_texture_slot(&depthSlot)) {
            goto fail;
        }
        if (!sodium_create_depth_texture(depthSlot, width, height)) {
            goto fail;
        }
        texture = &ctx.textures[slot];
        texture->depthTextureId = depthSlot + 1u;
        texture->depthInitialized = 1;
    } else if (layoutId != SODIUM_LAYOUT_SWAPCHAIN) {
        if (!sodium_create_depth_attachment(width, height, 1, &texture->depthImage,
                                             &texture->depthMemory, &texture->depthView)) {
            goto fail;
        }
    } else {
        if (!sodium_create_render_target_msaa(texture)) {
            goto fail;
        }
        if (!sodium_create_render_target_depth(texture)) {
            goto fail;
        }
    }
    texture->renderTarget = 1;
    return 1;

fail:
    texture = &ctx.textures[slot];
    if (texture->colorTextureId != 0) {
        sodium_destroy_texture(texture->colorTextureId - 1u);
        texture->colorTextureId = 0;
    }
    if (texture->depthTextureId != 0) {
        sodium_destroy_texture(texture->depthTextureId - 1u);
        texture->depthTextureId = 0;
    }
    texture = &ctx.textures[slot];
    sodium_destroy_render_target_msaa(texture);
    sodium_destroy_render_target_depth(texture);
    sodium_free_texture_handles(texture);
    return 0;
}

static SodiumRenderTarget sodium_create_render_target(uint32_t width, uint32_t height,
                                                      SodiumRenderTargetFormat format,
                                                      int colorCount, int depthTexture,
                                                      uint32_t samples, int followSamples) {
    SodiumRenderTarget empty;
    empty.id = 0;
    if (width == 0 || height == 0) {
        sodium_set_error("invalid render target size");
        return empty;
    }
    uint32_t slot = 0;
    if (!sodium_acquire_texture_slot(&slot)) {
        return empty;
    }
    if (!sodium_build_render_target(slot, width, height, format, colorCount, depthTexture,
                                    samples, followSamples)) {
        return empty;
    }
    SodiumRenderTarget handle;
    handle.id = slot + 1;
    return handle;
}

static SodiumTextureData* sodium_get_texture(SodiumTexture texture) {
    if (texture.id == 0 || texture.id > ctx.textureCapacity) {
        return NULL;
    }
    SodiumTextureData* data = &ctx.textures[texture.id - 1];
    return data->used ? data : NULL;
}

static void sodium_destroy_storage_buffer(uint32_t slot);
static void sodium_destroy_compute_shader(uint32_t slot);

static void sodium_shutdown(void) {
    if (ctx.device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(ctx.device);
        for (uint32_t index = 0; index < ctx.retiredVertexCount; index++) {
            vkDestroyBuffer(ctx.device, ctx.retiredVertexBuffers[index], NULL);
            vkFreeMemory(ctx.device, ctx.retiredVertexMemories[index], NULL);
        }
        sodium_destroy_retired_model_buffers();
    }
    ctx.retiredVertexCount = 0;

    sodium_destroy_stream(&ctx.stream2D);
    sodium_destroy_stream(&ctx.stream3D);

    for (uint32_t index = 0; index < ctx.fontCapacity; index++) {
        free(ctx.fonts[index].glyphs);
        memset(&ctx.fonts[index], 0, sizeof ctx.fonts[index]);
    }

    for (uint32_t index = 0; index < ctx.modelCapacity; index++) {
        if (ctx.models[index].used) {
            sodium_model_free(&ctx.models[index]);
        }
    }
    sodium_destroy_retired_model_buffers();
    for (uint32_t index = 0; index < ctx.animationCapacity; index++) {
        if (ctx.animations[index].used) {
            sodium_animation_free(&ctx.animations[index]);
        }
    }

    if (ctx.device != VK_NULL_HANDLE) {
        sodium_destroy_sync_objects(SODIUM_FRAMES_IN_FLIGHT);
        if (ctx.screenshotBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(ctx.device, ctx.screenshotBuffer, NULL);
            ctx.screenshotBuffer = VK_NULL_HANDLE;
        }
        if (ctx.screenshotMemory != VK_NULL_HANDLE) {
            vkFreeMemory(ctx.device, ctx.screenshotMemory, NULL);
            ctx.screenshotMemory = VK_NULL_HANDLE;
        }
        sodium_destroy_swapchain();
        if (ctx.commandPool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(ctx.device, ctx.commandPool, NULL);
        }
        for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
            for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                    if (ctx.pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          ctx.pipelines[layout][sampleClass][mode], NULL);
                    }
                    if (ctx.pipelines2DInstanced[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          ctx.pipelines2DInstanced[layout][sampleClass][mode],
                                          NULL);
                    }
                }
            }
        }
        sodium_destroy_pipelines3D();
        if (ctx.pipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(ctx.device, ctx.pipelineLayout, NULL);
        }
        if (ctx.meshPipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(ctx.device, ctx.meshPipelineLayout, NULL);
            ctx.meshPipelineLayout = VK_NULL_HANDLE;
        }
        for (uint32_t index = 0; index < ctx.textureCapacity; index++) {
            sodium_destroy_texture(index);
        }
        for (uint32_t index = 0; index < ctx.shaderCapacity; index++) {
            sodium_destroy_shader(index);
        }
        for (uint32_t index = 0; index < ctx.storageBufferCapacity; index++) {
            if (ctx.storageBuffers[index].used) {
                sodium_destroy_storage_buffer(index);
            }
        }
        for (uint32_t index = 0; index < ctx.computeShaderCapacity; index++) {
            if (ctx.computeShaders[index].used) {
                sodium_destroy_compute_shader(index);
            }
        }
        free(ctx.storageBuffers);
        ctx.storageBuffers = NULL;
        ctx.storageBufferCapacity = 0;
        free(ctx.computeShaders);
        ctx.computeShaders = NULL;
        ctx.computeShaderCapacity = 0;
        free(ctx.computeDispatches);
        ctx.computeDispatches = NULL;
        ctx.computeDispatchCapacity = 0;
        ctx.computeDispatchCount = 0;
        for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
            if (ctx.computePools[frame] != VK_NULL_HANDLE) {
                vkDestroyDescriptorPool(ctx.device, ctx.computePools[frame], NULL);
                ctx.computePools[frame] = VK_NULL_HANDLE;
            }
        }
        if (ctx.computeOncePool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(ctx.device, ctx.computeOncePool, NULL);
            ctx.computeOncePool = VK_NULL_HANDLE;
        }
        for (uint32_t index = 0; index < ctx.extraPoolCount; index++) {
            vkDestroyDescriptorPool(ctx.device, ctx.extraPools[index].pool, NULL);
        }
        free(ctx.extraPools);
        ctx.extraPools = NULL;
        ctx.extraPoolCount = 0;
        ctx.extraPoolArrayCapacity = 0;
        if (ctx.computeFallbackBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(ctx.device, ctx.computeFallbackBuffer, NULL);
            ctx.computeFallbackBuffer = VK_NULL_HANDLE;
        }
        if (ctx.computeFallbackMemory != VK_NULL_HANDLE) {
            vkFreeMemory(ctx.device, ctx.computeFallbackMemory, NULL);
            ctx.computeFallbackMemory = VK_NULL_HANDLE;
        }
        if (ctx.computePipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(ctx.device, ctx.computePipelineLayout, NULL);
            ctx.computePipelineLayout = VK_NULL_HANDLE;
        }
        if (ctx.computeSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(ctx.device, ctx.computeSetLayout, NULL);
            ctx.computeSetLayout = VK_NULL_HANDLE;
        }
        for (uint32_t index = 0; index < ctx.poolCount; index++) {
            vkDestroyDescriptorPool(ctx.device, ctx.pools[index].pool, NULL);
        }
        for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
            if (ctx.lightMapped[frame] != NULL) {
                vkUnmapMemory(ctx.device, ctx.lightMemories[frame]);
                ctx.lightMapped[frame] = NULL;
            }
            if (ctx.lightBuffers[frame] != VK_NULL_HANDLE) {
                vkDestroyBuffer(ctx.device, ctx.lightBuffers[frame], NULL);
                ctx.lightBuffers[frame] = VK_NULL_HANDLE;
            }
            if (ctx.lightMemories[frame] != VK_NULL_HANDLE) {
                vkFreeMemory(ctx.device, ctx.lightMemories[frame], NULL);
                ctx.lightMemories[frame] = VK_NULL_HANDLE;
            }
        }
        if (ctx.lightPool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(ctx.device, ctx.lightPool, NULL);
            ctx.lightPool = VK_NULL_HANDLE;
        }
        if (ctx.lightSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(ctx.device, ctx.lightSetLayout, NULL);
            ctx.lightSetLayout = VK_NULL_HANDLE;
        }
        for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
            sodium_destroy_instance_storage(frame);
        }
        if (ctx.instancePool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(ctx.device, ctx.instancePool, NULL);
            ctx.instancePool = VK_NULL_HANDLE;
        }
        if (ctx.instanceSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(ctx.device, ctx.instanceSetLayout, NULL);
            ctx.instanceSetLayout = VK_NULL_HANDLE;
        }
        if (ctx.textureSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(ctx.device, ctx.textureSetLayout, NULL);
        }
        if (ctx.shaderSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(ctx.device, ctx.shaderSetLayout, NULL);
            ctx.shaderSetLayout = VK_NULL_HANDLE;
        }
        vkDestroyDevice(ctx.device, NULL);
    }
    ctx.commandPool = VK_NULL_HANDLE;
    for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
        for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
            for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                ctx.pipelines[layout][sampleClass][mode] = VK_NULL_HANDLE;
            }
        }
    }
    ctx.pipelineLayout = VK_NULL_HANDLE;
    ctx.currentPool = 0;
    ctx.poolCount = 0;
    ctx.poolArrayCapacity = 0;
    for (uint32_t index = 0; index < ctx.pendingReloadCount; index++) {
        SDL_free(ctx.pendingReloads[index].path);
    }
    SDL_free(ctx.pendingReloads);
    ctx.pendingReloads = NULL;
    ctx.pendingReloadCount = 0;
    ctx.pendingReloadCapacity = 0;
    SDL_free(ctx.clipboardText);
    ctx.clipboardText = NULL;
    free(ctx.textures);
    ctx.textures = NULL;
    ctx.textureCapacity = 0;
    free(ctx.fonts);
    ctx.fonts = NULL;
    ctx.fontCapacity = 0;
    free(ctx.models);
    ctx.models = NULL;
    ctx.modelCapacity = 0;
    free(ctx.retiredModelBuffers);
    ctx.retiredModelBuffers = NULL;
    ctx.retiredModelBufferCapacity = 0;
    free(ctx.retiredResources);
    ctx.retiredResources = NULL;
    ctx.retiredResourceCount = 0;
    ctx.retiredResourceCapacity = 0;
    free(ctx.animations);
    ctx.animations = NULL;
    ctx.animationCapacity = 0;
    ctx.currentShader = 0;
    ctx.currentShader3D = 0;
    free(ctx.shaders);
    ctx.shaders = NULL;
    ctx.shaderCapacity = 0;
    free(ctx.pools);
    ctx.pools = NULL;
    ctx.textureSetLayout = VK_NULL_HANDLE;
    ctx.device = VK_NULL_HANDLE;
    ctx.queue = VK_NULL_HANDLE;

#ifndef NDEBUG
    if (ctx.debugMessenger != VK_NULL_HANDLE && ctx.instance != VK_NULL_HANDLE) {
        PFN_vkDestroyDebugUtilsMessengerEXT destroy =
            (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
                ctx.instance, "vkDestroyDebugUtilsMessengerEXT");
        if (destroy) {
            destroy(ctx.instance, ctx.debugMessenger, NULL);
        }
    }
    ctx.debugMessenger = VK_NULL_HANDLE;
    ctx.validationEnabled = 0;
#endif

    if (ctx.surface != VK_NULL_HANDLE && ctx.instance != VK_NULL_HANDLE) {
        SDL_Vulkan_DestroySurface(ctx.instance, ctx.surface, NULL);
        ctx.surface = VK_NULL_HANDLE;
    }
    if (ctx.instance != VK_NULL_HANDLE) {
        vkDestroyInstance(ctx.instance, NULL);
        ctx.instance = VK_NULL_HANDLE;
    }

    ctx.physicalDevice = VK_NULL_HANDLE;
    ctx.swapchainFormat = VK_FORMAT_UNDEFINED;
    ctx.extent.width = 0;
    ctx.extent.height = 0;
    ctx.imageCount = 0;
    ctx.stream2D.count = 0;
    ctx.stream2D.capacity = 0;
    ctx.stream3D.count = 0;
    ctx.stream3D.capacity = 0;
    ctx.mode3D = 0;
    ctx.mode3DDepth = 0;
    ctx.currentScene3D = 0;
    free(ctx.scenes3D);
    ctx.scenes3D = NULL;
    ctx.sceneCount = 0;
    ctx.sceneCapacity = 0;
    ctx.pipelineFormat = VK_FORMAT_UNDEFINED;
    ctx.rangeCount = 0;
    ctx.clipCount = 0;
    ctx.passCount = 0;
    ctx.currentPass = 0;
    ctx.scissorDirty = 1;
    free(ctx.transforms);
    ctx.transforms = NULL;
    ctx.transformCount = 0;
    ctx.transformCapacity = 0;
    free(ctx.ranges);
    ctx.ranges = NULL;
    ctx.rangeCapacity = 0;
    free(ctx.clips);
    ctx.clips = NULL;
    ctx.clipCapacity = 0;
    free(ctx.passes);
    ctx.passes = NULL;
    ctx.passCapacity = 0;
    ctx.currentFrame = 0;
    ctx.imageIndex = 0;
    ctx.acquired = 0;
    ctx.frameActive = 0;
}

static VkClearColorValue sodium_clear_value(SodiumColor color) {
    VkClearColorValue value = {0};
    value.float32[0] = sodium_srgb_table[color.r];
    value.float32[1] = sodium_srgb_table[color.g];
    value.float32[2] = sodium_srgb_table[color.b];
    value.float32[3] = (float)color.a / SODIUM_COLOR_SCALE;
    return value;
}



static SodiumTransform sodium_transform_multiply(const SodiumTransform* parent,
                                                 const SodiumTransform* child) {
    SodiumTransform result;
    result.a = parent->a * child->a + parent->c * child->b;
    result.b = parent->b * child->a + parent->d * child->b;
    result.c = parent->a * child->c + parent->c * child->d;
    result.d = parent->b * child->c + parent->d * child->d;
    result.tx = parent->a * child->tx + parent->c * child->ty + parent->tx;
    result.ty = parent->b * child->tx + parent->d * child->ty + parent->ty;
    return result;
}

static SodiumTransform sodium_camera_transform(SodiumCamera camera) {
    const float radians = -camera.rotation * SODIUM_DEGREES_TO_RADIANS;
    const float cosine = cosf(radians);
    const float sine = sinf(radians);
    const float zoom = camera.zoom != 0.0f ? camera.zoom : 1.0f;

    SodiumTransform transform;
    transform.a = cosine * zoom;
    transform.b = sine * zoom;
    transform.c = -sine * zoom;
    transform.d = cosine * zoom;
    transform.tx = camera.offset.x - (transform.a * camera.target.x + transform.c * camera.target.y);
    transform.ty = camera.offset.y - (transform.b * camera.target.x + transform.d * camera.target.y);
    return transform;
}

static SodiumVec2 sodium_transform_point(const SodiumTransform* transform, float x, float y) {
    SodiumVec2 point;
    point.x = transform->a * x + transform->c * y + transform->tx;
    point.y = transform->b * x + transform->d * y + transform->ty;
    return point;
}

static SodiumVertex sodium_make_vertex_uv(float x, float y, float u, float v,
                                          SodiumColor color) {
    SodiumVertex vertex;
    if (ctx.transformCount > 0) {
        const SodiumVec2 point =
            sodium_transform_point(&ctx.transforms[ctx.transformCount - 1], x, y);
        vertex.x = point.x;
        vertex.y = point.y;
    } else {
        vertex.x = x;
        vertex.y = y;
    }
    vertex.u = u;
    vertex.v = v;
    vertex.r = sodium_srgb_table[color.r];
    vertex.g = sodium_srgb_table[color.g];
    vertex.b = sodium_srgb_table[color.b];
    vertex.a = (float)color.a / SODIUM_COLOR_SCALE;
    return vertex;
}

static SodiumVertex sodium_make_vertex(float x, float y, SodiumColor color) {
    return sodium_make_vertex_uv(x, y, 0.5f, 0.5f, color);
}

static VkRect2D sodium_current_scissor(void) {
    if (!ctx.scissorDirty) {
        return ctx.currentScissor;
    }
    const VkExtent2D extent =
        ctx.passCount > 0 && ctx.currentPass < ctx.passCount ? ctx.passes[ctx.currentPass].extent : ctx.extent;
    SodiumClip clip;
    clip.x = 0.0f;
    clip.y = 0.0f;
    clip.width = (float)extent.width;
    clip.height = (float)extent.height;
    if (ctx.clipCount > 0) {
        clip = ctx.clips[ctx.clipCount - 1];
    }

    const float maxX = (float)extent.width;
    const float maxY = (float)extent.height;
    float left = clip.x;
    float top = clip.y;
    float right = left + clip.width;
    float bottom = top + clip.height;
    if (right < left) {
        right = left;
    }
    if (bottom < top) {
        bottom = top;
    }
    if (left < 0.0f) {
        left = 0.0f;
    }
    if (top < 0.0f) {
        top = 0.0f;
    }
    if (right < 0.0f) {
        right = 0.0f;
    }
    if (bottom < 0.0f) {
        bottom = 0.0f;
    }
    if (left > maxX) {
        left = maxX;
    }
    if (top > maxY) {
        top = maxY;
    }
    if (right > maxX) {
        right = maxX;
    }
    if (bottom > maxY) {
        bottom = maxY;
    }
    if (right < left) {
        right = left;
    }
    if (bottom < top) {
        bottom = top;
    }

    VkRect2D scissor = {0};
    const int32_t leftPixel = (int32_t)floorf(left);
    const int32_t topPixel = (int32_t)floorf(top);
    const int32_t rightPixel = (int32_t)ceilf(right);
    const int32_t bottomPixel = (int32_t)ceilf(bottom);
    scissor.offset.x = leftPixel;
    scissor.offset.y = topPixel;
    if (rightPixel > leftPixel) {
        scissor.extent.width = (uint32_t)(rightPixel - leftPixel);
    }
    if (bottomPixel > topPixel) {
        scissor.extent.height = (uint32_t)(bottomPixel - topPixel);
    }
    ctx.currentScissor = scissor;
    ctx.scissorDirty = 0;
    return scissor;
}

static int sodium_scissor_equal(VkRect2D a, VkRect2D b) {
    return a.offset.x == b.offset.x && a.offset.y == b.offset.y &&
           a.extent.width == b.extent.width && a.extent.height == b.extent.height;
}

static int sodium_begin_range_kind(uint32_t kind, uint32_t textureId, uint32_t firstInstance,
                                   uint32_t instanceCount) {
    const VkRect2D scissor = sodium_current_scissor();
    const uint32_t shaderId = kind == SODIUM_RANGE_2D ? ctx.currentShader : 0;
    if (ctx.rangeCount > 0) {
        const SodiumRange* last = &ctx.ranges[ctx.rangeCount - 1];
        const int instancesMatch = kind != SODIUM_RANGE_2D_INSTANCED ||
                                   (last->firstInstance == firstInstance &&
                                    last->instanceCount == instanceCount);
        if (last->kind == kind && last->textureId == textureId && last->shaderId == shaderId &&
            last->shaderSequence == ctx.shaderValueSequence &&
            last->blendMode == (uint32_t)ctx.blendMode && last->pass == ctx.currentPass &&
            instancesMatch && sodium_scissor_equal(last->scissor, scissor)) {
            return 1;
        }
    }
    if (!sodium_reserve((void**)&ctx.ranges, &ctx.rangeCapacity, ctx.rangeCount + 1,
                        sizeof(SodiumRange))) {
        ctx.batchOverflowed = 1;
        return 0;
    }
    SodiumRange* range = &ctx.ranges[ctx.rangeCount];
    range->firstVertex = ctx.stream2D.count;
    range->vertexCount = 0;
    range->vertexBuffer = VK_NULL_HANDLE;
    range->firstInstance = kind == SODIUM_RANGE_2D_INSTANCED ? firstInstance : 0;
    range->instanceCount = kind == SODIUM_RANGE_2D_INSTANCED ? instanceCount : 1;
    range->textureId = textureId;
    range->normalTextureId = SODIUM_WHITE_TEXTURE_ID;
    range->normalScale = 0.0f;
    range->shaderId = shaderId;
    range->shaderSequence = ctx.shaderValueSequence;
    range->blendMode = (uint32_t)ctx.blendMode;
    range->pass = ctx.currentPass;
    range->kind = kind;
    range->scene = 0;
    range->depthTest = 0;
    range->depthWrite = 0;
    range->cullMode = (int)SODIUM_CULL_NONE;
    range->scissor = scissor;
    if (shaderId != 0) {
        memcpy(range->uniforms, ctx.shaders[shaderId - 1].values, sizeof range->uniforms);
    } else {
        memset(range->uniforms, 0, sizeof range->uniforms);
    }
    ctx.rangeCount++;
    return 1;
}

static int sodium_begin_range(uint32_t textureId) {
    return sodium_begin_range_kind(SODIUM_RANGE_2D, textureId, 0, 1);
}


static int sodium_begin_range3D(uint32_t kind, uint32_t scene, uint32_t textureId,
                                uint32_t normalTextureId, float normalScale,
                                const float specular[3], float shininess,
                                uint32_t firstInstance, uint32_t instanceCount) {
    VkExtent2D extent = ctx.extent;
    if (ctx.passCount > 0 && ctx.currentPass < ctx.passCount) {
        extent = ctx.passes[ctx.currentPass].extent;
    }
    VkRect2D scissor = {0};
    scissor.extent = extent;

    if (ctx.rangeCount > 0) {
        const SodiumRange* last = &ctx.ranges[ctx.rangeCount - 1];
        if (last->kind == kind && last->scene == scene && last->textureId == textureId &&
            last->normalTextureId == normalTextureId && last->normalScale == normalScale &&
            last->pass == ctx.currentPass && last->shaderId == ctx.currentShader3D &&
            last->vertexBuffer == VK_NULL_HANDLE &&
            last->shaderSequence == ctx.shaderValueSequence &&
            last->firstInstance == firstInstance && last->instanceCount == instanceCount &&
            last->blendMode == (uint32_t)ctx.blendMode3D &&
            last->depthTest == ctx.depthTest3D && last->depthWrite == ctx.depthWrite3D &&
            last->cullMode == (int)ctx.cullMode3D &&
            last->specular[0] == specular[0] && last->specular[1] == specular[1] &&
            last->specular[2] == specular[2] && last->shininess == shininess) {
            return 1;
        }
    }
    if (!sodium_reserve((void**)&ctx.ranges, &ctx.rangeCapacity, ctx.rangeCount + 1,
                        sizeof(SodiumRange))) {
        ctx.batchOverflowed = 1;
        return 0;
    }
    SodiumRange* range = &ctx.ranges[ctx.rangeCount];
    range->firstVertex = ctx.stream3D.count;
    range->vertexCount = 0;
    range->vertexBuffer = VK_NULL_HANDLE;
    range->firstInstance = firstInstance;
    range->instanceCount = instanceCount;
    range->textureId = textureId;
    range->normalTextureId = normalTextureId;
    range->normalScale = normalScale;
    range->shaderId = ctx.currentShader3D;
    range->shaderSequence = ctx.shaderValueSequence;
    range->blendMode = (uint32_t)ctx.blendMode3D;
    range->pass = ctx.currentPass;
    range->kind = kind;
    range->scene = scene;
    range->specular[0] = specular[0];
    range->specular[1] = specular[1];
    range->specular[2] = specular[2];
    range->shininess = shininess;
    range->depthTest = ctx.depthTest3D;
    range->depthWrite = ctx.depthWrite3D;
    range->cullMode = (int)ctx.cullMode3D;
    range->scissor = scissor;
    memset(range->uniforms, 0, sizeof range->uniforms);
    if (ctx.currentShader3D != 0) {
        memcpy(range->uniforms[0], ctx.shaders[ctx.currentShader3D - 1].values[0],
               sizeof range->uniforms[0]);
    }
    ctx.rangeCount++;
    return 1;
}

static int sodium_begin_mesh_range(uint32_t shaderId, const SodiumShaderData* shader,
                                   uint32_t textureId, uint32_t groupsX, uint32_t groupsY,
                                   uint32_t groupsZ) {
    if (!ctx.frameActive || !ctx.mode3D || shaderId == 0 || shader == NULL) {
        return 0;
    }
    VkExtent2D extent = ctx.extent;
    if (ctx.passCount > 0 && ctx.currentPass < ctx.passCount) {
        extent = ctx.passes[ctx.currentPass].extent;
    }
    if (!sodium_reserve((void**)&ctx.ranges, &ctx.rangeCapacity, ctx.rangeCount + 1,
                        sizeof(SodiumRange))) {
        ctx.batchOverflowed = 1;
        return 0;
    }
    SodiumRange* range = &ctx.ranges[ctx.rangeCount];
    range->firstVertex = ctx.stream3D.count;
    range->vertexCount = 0;
    range->vertexBuffer = VK_NULL_HANDLE;
    range->firstInstance = 0;
    range->instanceCount = 1;
    range->textureId = textureId;
    range->normalTextureId = SODIUM_WHITE_TEXTURE_ID;
    range->normalScale = 0.0f;
    range->shaderId = shaderId;
    range->shaderSequence = ctx.shaderValueSequence;
    range->blendMode = (uint32_t)ctx.blendMode3D;
    range->pass = ctx.currentPass;
    range->kind = SODIUM_RANGE_3D_MESH;
    range->scene = ctx.currentScene3D;
    range->specular[0] = 0.0f;
    range->specular[1] = 0.0f;
    range->specular[2] = 0.0f;
    range->shininess = SODIUM_DEFAULT_SHININESS;
    range->depthTest = ctx.depthTest3D;
    range->depthWrite = ctx.depthWrite3D;
    range->cullMode = (int)ctx.cullMode3D;
    range->meshGroups[0] = groupsX;
    range->meshGroups[1] = groupsY;
    range->meshGroups[2] = groupsZ;
    range->scissor = (VkRect2D){0};
    range->scissor.extent = extent;
    memset(range->uniforms, 0, sizeof range->uniforms);
    memcpy(range->uniforms[0], shader->values[0], sizeof range->uniforms[0]);
    ctx.rangeCount++;
    return 1;
}

static SodiumVertex* sodium_allocate_vertices(uint32_t count, uint32_t textureId) {
    if (!ctx.frameActive) {
        return NULL;
    }
    SodiumVertexStream* stream = &ctx.stream2D;
    if (count > UINT32_MAX - stream->count) {
        ctx.batchOverflowed = 1;
        return NULL;
    }
    if (!sodium_begin_range(textureId)) {
        return NULL;
    }
    const SodiumRange* range = &ctx.ranges[ctx.rangeCount - 1];
    if (range->scissor.extent.width == 0 || range->scissor.extent.height == 0) {
        return NULL;
    }
    if (stream->count + count > stream->capacity) {
        if (!sodium_grow_stream(stream, stream->count + count, SODIUM_INITIAL_VERTICES,
                                sizeof(SodiumVertex))) {
            ctx.batchOverflowed = 1;
            return NULL;
        }
    }
    SodiumVertex* vertices = (SodiumVertex*)stream->mapped[ctx.currentFrame] + stream->count;
    stream->count += count;
    ctx.ranges[ctx.rangeCount - 1].vertexCount += count;
    return vertices;
}

static SodiumVertex* sodium_allocate_vertices_instanced(uint32_t count, uint32_t textureId,
                                                         uint32_t firstInstance,
                                                         uint32_t instanceCount) {
    if (!ctx.frameActive) {
        return NULL;
    }
    SodiumVertexStream* stream = &ctx.stream2D;
    if (count > UINT32_MAX - stream->count) {
        ctx.batchOverflowed = 1;
        return NULL;
    }
    if (!sodium_begin_range_kind(SODIUM_RANGE_2D_INSTANCED, textureId, firstInstance,
                                 instanceCount)) {
        return NULL;
    }
    const SodiumRange* range = &ctx.ranges[ctx.rangeCount - 1];
    if (range->scissor.extent.width == 0 || range->scissor.extent.height == 0) {
        return NULL;
    }
    if (stream->count + count > stream->capacity) {
        if (!sodium_grow_stream(stream, stream->count + count, SODIUM_INITIAL_VERTICES,
                                sizeof(SodiumVertex))) {
            ctx.batchOverflowed = 1;
            return NULL;
        }
    }
    SodiumVertex* vertices = (SodiumVertex*)stream->mapped[ctx.currentFrame] + stream->count;
    stream->count += count;
    ctx.ranges[ctx.rangeCount - 1].vertexCount += count;
    return vertices;
}

static SodiumVertex3D* sodium_allocate_vertices3D_instanced(uint32_t count, uint32_t kind,
                                                            uint32_t textureId,
                                                            uint32_t normalTextureId,
                                                            float normalScale,
                                                            const float specular[3],
                                                            float shininess,
                                                            uint32_t firstInstance,
                                                            uint32_t instanceCount) {
    if (!ctx.frameActive || !ctx.mode3D || ctx.mode3DDepth == 0) {
        return NULL;
    }
    SodiumVertexStream* stream = &ctx.stream3D;
    if (count > UINT32_MAX - stream->count) {
        ctx.batchOverflowed = 1;
        return NULL;
    }
    if (!sodium_begin_range3D(kind, ctx.currentScene3D, textureId, normalTextureId,
                              normalScale, specular, shininess, firstInstance, instanceCount)) {
        return NULL;
    }
    if (stream->count + count > stream->capacity) {
        if (!sodium_grow_stream(stream, stream->count + count, SODIUM_INITIAL_VERTICES_3D,
                                sizeof(SodiumVertex3D))) {
            ctx.batchOverflowed = 1;
            return NULL;
        }
    }
    SodiumVertex3D* vertices =
        (SodiumVertex3D*)stream->mapped[ctx.currentFrame] + stream->count;
    stream->count += count;
    ctx.ranges[ctx.rangeCount - 1].vertexCount += count;
    return vertices;
}

static SodiumVertex3D* sodium_allocate_vertices3D(uint32_t count, uint32_t kind,
                                                  uint32_t textureId,
                                                  const float specular[3],
                                                  float shininess) {
    return sodium_allocate_vertices3D_instanced(
        count, kind, textureId, SODIUM_WHITE_TEXTURE_ID, 0.0f, specular, shininess, 0, 1);
}

static SodiumVec2 sodium_rotate_point(SodiumVec2 point, SodiumVec2 origin, float rotation) {
    const float radians = rotation * SODIUM_DEGREES_TO_RADIANS;
    const float cosine = cosf(radians);
    const float sine = sinf(radians);
    const float dx = point.x - origin.x;
    const float dy = point.y - origin.y;
    SodiumVec2 rotated;
    rotated.x = origin.x + dx * cosine - dy * sine;
    rotated.y = origin.y + dx * sine + dy * cosine;
    return rotated;
}

static void sodium_push_triangle(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, SodiumColor color) {
    SodiumVertex* vertices = sodium_allocate_vertices(3, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex(a.x, a.y, color);
    vertices[1] = sodium_make_vertex(b.x, b.y, color);
    vertices[2] = sodium_make_vertex(c.x, c.y, color);
}

static void sodium_push_quad(const SodiumVec2 corners[4], SodiumColor color) {
    SodiumVertex* vertices = sodium_allocate_vertices(6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex(corners[0].x, corners[0].y, color);
    vertices[1] = sodium_make_vertex(corners[1].x, corners[1].y, color);
    vertices[2] = sodium_make_vertex(corners[2].x, corners[2].y, color);
    vertices[3] = sodium_make_vertex(corners[0].x, corners[0].y, color);
    vertices[4] = sodium_make_vertex(corners[2].x, corners[2].y, color);
    vertices[5] = sodium_make_vertex(corners[3].x, corners[3].y, color);
}

int SodiumInitWindow(int width, int height, const char* title) {
    if (!sodium_check_thread()) {
        return 0;
    }
    if (ctx.initialized) {
        SodiumCloseWindow();
    }
    memset(&ctx, 0, sizeof ctx);
    ctx.swapchainFormat = VK_FORMAT_UNDEFINED;
    ctx.sampleCount = 1;
    ctx.textureRevision = 1;
    ctx.lightDirection3D = (SodiumVec3){SODIUM_DEFAULT_LIGHT_X, SODIUM_DEFAULT_LIGHT_Y,
                                        SODIUM_DEFAULT_LIGHT_Z};
    ctx.lightEnabled3D = 1;
    ctx.lightAmbient3D = SODIUM_DEFAULT_LIGHT_AMBIENT;
    ctx.blendMode3D = SODIUM_BLEND_ALPHA;
    ctx.depthTest3D = 1;
    ctx.depthWrite3D = 1;
    ctx.cullMode3D = SODIUM_CULL_NONE;
    ctx.error[0] = '\0';

    if (width < 0 || height < 0 || title == NULL || (width == 0) != (height == 0)) {
        sodium_set_error("invalid window size or title");
        return 0;
    }
    sodium_init_math();
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        sodium_set_sdl_error("SDL_InitSubSystem");
        return 0;
    }
    if (!TTF_Init()) {
        sodium_set_sdl_error("TTF_Init");
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
        return 0;
    }
    ctx.sdlActive = 1;
    ctx.window = SDL_CreateWindow(title, width, height,
                                  SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE |
                                      SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!ctx.window) {
        sodium_set_sdl_error("SDL_CreateWindow");
        SodiumCloseWindow();
        return 0;
    }
    ctx.windowId = SDL_GetWindowID(ctx.window);
    ctx.ownerThread = SDL_GetCurrentThreadID();
    ctx.threadBound = 1;

#if !defined(__ANDROID__) && !defined(__IPHONEOS__)
    /* global text input is desktop friendly; on touch platforms the on-screen
       keyboard must stay down until the app asks for it */
    SDL_StartTextInput(ctx.window);
#endif
    {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids) {
            if (count > 0) {
                ctx.gamepad = SDL_OpenGamepad(ids[0]);
                if (ctx.gamepad) {
                    ctx.gamepadId = ids[0];
                }
            }
            SDL_free(ids);
        }
    }

    if (!sodium_create_instance()) {
        goto fail;
    }
#ifndef NDEBUG
    if (ctx.validationEnabled && !sodium_create_debug_messenger()) {
        goto fail;
    }
#endif
    if (!sodium_create_surface()) {
        goto fail;
    }
    if (!sodium_pick_physical_device()) {
        goto fail;
    }
    if (!sodium_create_device()) {
        goto fail;
    }
    ctx.depthFormat = sodium_choose_depth_format();
    if (ctx.depthFormat == VK_FORMAT_UNDEFINED) {
        sodium_set_error("device has no depth format");
        goto fail;
    }
    if (!sodium_create_commands()) {
        goto fail;
    }
    if (!sodium_create_swapchain()) {
        goto fail;
    }
    if (!sodium_create_descriptors()) {
        goto fail;
    }
    if (!sodium_create_instances()) {
        goto fail;
    }
    if (!sodium_create_lights()) {
        goto fail;
    }
    if (!sodium_create_white_texture()) {
        goto fail;
    }
    if (!sodium_create_font()) {
        goto fail;
    }
    if (!sodium_create_pipeline()) {
        goto fail;
    }
    if (!sodium_create_geometry()) {
        goto fail;
    }
    if (!sodium_create_sync_objects()) {
        goto fail;
    }

    ctx.initialized = 1;
    ctx.running = 1;
    ctx.clearColor = (SodiumColor){0, 0, 0, 255};
    ctx.frameStartNs = SDL_GetTicksNS();
    ctx.fpsWindowNs = ctx.frameStartNs;
    ctx.framePacingNs = 0;
    return 1;

fail:
    SodiumCloseWindow();
    return 0;
}

void SodiumCloseWindow(void) {
    if (!sodium_check_thread()) {
        return;
    }
    sodium_shutdown();
    if (ctx.gamepad) {
        SDL_CloseGamepad(ctx.gamepad);
        ctx.gamepad = NULL;
        ctx.gamepadId = 0;
    }
    if (ctx.window) {
        SDL_StopTextInput(ctx.window);
        SDL_DestroyWindow(ctx.window);
        ctx.window = NULL;
    }
    for (int index = 0; index < SODIUM_MOUSE_CURSOR_COUNT; index++) {
        if (ctx.cursors[index] != NULL) {
            SDL_DestroyCursor(ctx.cursors[index]);
            ctx.cursors[index] = NULL;
        }
    }
    if (ctx.sdlActive) {
        ctx.sdlActive = 0;
        TTF_Quit();
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    }
    ctx.initialized = 0;
    ctx.running = 0;
}

static int sodium_check_thread(void) {
    if (!ctx.threadBound || SDL_GetCurrentThreadID() == ctx.ownerThread) {
        return 1;
    }
    sodium_set_error("context used from a different thread");
    ctx.running = 0;
    return 0;
}

static void sodium_refresh_gamepad(void) {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);

    int present = 0;
    if (ctx.gamepad != NULL) {
        for (int index = 0; ids != NULL && index < count; index++) {
            if (ids[index] == ctx.gamepadId) {
                present = 1;
                break;
            }
        }
        if (!present) {
            SDL_CloseGamepad(ctx.gamepad);
            ctx.gamepad = NULL;
            ctx.gamepadId = 0;
        }
    }
    if (ctx.gamepad == NULL && ids != NULL && count > 0) {
        ctx.gamepad = SDL_OpenGamepad(ids[0]);
        if (ctx.gamepad) {
            ctx.gamepadId = ids[0];
        }
    }
    SDL_free(ids);
}

static int sodium_event_scope(const SDL_Event* event) {
    Uint32 windowId = 0;
    switch (event->type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            windowId = event->key.windowID;
            break;
        case SDL_EVENT_TEXT_INPUT:
            windowId = event->text.windowID;
            break;
        case SDL_EVENT_TEXT_EDITING:
            windowId = event->edit.windowID;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            windowId = event->button.windowID;
            break;
        case SDL_EVENT_MOUSE_MOTION:
            windowId = event->motion.windowID;
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            windowId = event->wheel.windowID;
            break;
        default:
            if (event->type >= SDL_EVENT_WINDOW_FIRST && event->type <= SDL_EVENT_WINDOW_LAST) {
                windowId = event->window.windowID;
            }
            break;
    }

    if (windowId == 0) {
        return 1;
    }
    if (SDL_GetWindowFromID(windowId) == NULL) {
        return 0;
    }
    return windowId == ctx.windowId ? 1 : -1;
}

int SodiumWindowShouldClose(void) {
    if (!ctx.initialized || !ctx.running) {
        return 1;
    }
    if (!sodium_check_thread()) {
        return 1;
    }
    ctx.gamepadPollCounter++;
    if (ctx.gamepadPollCounter % 30 == 0) {
        sodium_refresh_gamepad();
    }
    ctx.mouseWheel = 0.0f;
    ctx.windowResized = 0;
    memset(ctx.keysPressed, 0, sizeof ctx.keysPressed);
    memset(ctx.keysReleased, 0, sizeof ctx.keysReleased);
    memset(ctx.mousePressed, 0, sizeof ctx.mousePressed);
    memset(ctx.mouseReleased, 0, sizeof ctx.mouseReleased);
    memset(ctx.gamepadButtonsPressed, 0, sizeof ctx.gamepadButtonsPressed);

    const SodiumVec2 mousePosition = SodiumGetMousePosition();
    if (ctx.mousePositionValid) {
        ctx.mouseDelta.x = mousePosition.x - ctx.mouseLastPosition.x;
        ctx.mouseDelta.y = mousePosition.y - ctx.mouseLastPosition.y;
    } else {
        ctx.mouseDelta.x = 0.0f;
        ctx.mouseDelta.y = 0.0f;
        ctx.mousePositionValid = 1;
    }
    ctx.mouseLastPosition = mousePosition;

    SDL_PumpEvents();
    for (;;) {
        SDL_Event events[64];
        const int count = SDL_PeepEvents(events, 64, SDL_GETEVENT, SDL_EVENT_FIRST,
                                         SDL_EVENT_LAST);
        if (count <= 0) {
            break;
        }
        int consumed = 0;
        for (int index = 0; index < count; index++) {
            const int scope = sodium_event_scope(&events[index]);
            if (scope < 0) {
                SDL_PushEvent(&events[index]);
            } else if (scope > 0) {
                sodium_handle_event(&events[index]);
                consumed++;
            }
        }
        if (consumed == 0) {
            break;
        }
    }
    sodium_update_gamepad_buttons();
    sodium_update_gestures();
    return !ctx.running;
}

const char* SodiumGetLastError(void) {
    return ctx.error;
}

static int sodium_window_ready(void) {
    if (!ctx.initialized || ctx.window == NULL) {
        return 0;
    }
    return sodium_check_thread();
}

static SDL_WindowFlags sodium_window_flags(void) {
    if (!sodium_window_ready()) {
        return 0;
    }
    return SDL_GetWindowFlags(ctx.window);
}

void SodiumSetWindowTitle(const char* title) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_SetWindowTitle(ctx.window, title != NULL ? title : "")) {
        sodium_set_sdl_error("SDL_SetWindowTitle");
    }
}

int SodiumSetWindowSize(int width, int height) {
    if (!sodium_window_ready() || width <= 0 || height <= 0) {
        return 0;
    }
    if (!SDL_SetWindowSize(ctx.window, width, height)) {
        sodium_set_sdl_error("SDL_SetWindowSize");
        return 0;
    }
    return 1;
}

int SodiumSetWindowPosition(int x, int y) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if (!SDL_SetWindowPosition(ctx.window, x, y)) {
        sodium_set_sdl_error("SDL_SetWindowPosition");
        return 0;
    }
    return 1;
}

int SodiumSetWindowFullscreen(int fullscreen) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if (!SDL_SetWindowFullscreen(ctx.window, fullscreen != 0)) {
        sodium_set_sdl_error("SDL_SetWindowFullscreen");
        return 0;
    }
    return 1;
}

void SodiumToggleFullscreen(void) {
    if (!sodium_window_ready()) {
        return;
    }
    const SDL_WindowFlags flags = SDL_GetWindowFlags(ctx.window);
    if (!SDL_SetWindowFullscreen(ctx.window, (flags & SDL_WINDOW_FULLSCREEN) == 0)) {
        sodium_set_sdl_error("SDL_SetWindowFullscreen");
    }
}

int SodiumIsWindowFullscreen(void) {
    return (sodium_window_flags() & SDL_WINDOW_FULLSCREEN) != 0;
}

void SodiumMinimizeWindow(void) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_MinimizeWindow(ctx.window)) {
        sodium_set_sdl_error("SDL_MinimizeWindow");
    }
}

void SodiumMaximizeWindow(void) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_MaximizeWindow(ctx.window)) {
        sodium_set_sdl_error("SDL_MaximizeWindow");
    }
}

void SodiumRestoreWindow(void) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_RestoreWindow(ctx.window)) {
        sodium_set_sdl_error("SDL_RestoreWindow");
    }
}

int SodiumIsWindowFocused(void) {
    return (sodium_window_flags() & SDL_WINDOW_INPUT_FOCUS) != 0;
}

int SodiumIsWindowMinimized(void) {
    return (sodium_window_flags() & SDL_WINDOW_MINIMIZED) != 0;
}

int SodiumIsWindowMaximized(void) {
    return (sodium_window_flags() & SDL_WINDOW_MAXIMIZED) != 0;
}

int SodiumIsWindowReady(void) {
    return sodium_window_ready();
}

int SodiumIsWindowResized(void) {
    return ctx.windowResized;
}

SodiumVec2 SodiumGetWindowPosition(void) {
    SodiumVec2 position = {0.0f, 0.0f};
    if (!sodium_window_ready()) {
        return position;
    }
    int x = 0;
    int y = 0;
    if (!SDL_GetWindowPosition(ctx.window, &x, &y)) {
        sodium_set_sdl_error("SDL_GetWindowPosition");
        return position;
    }
    position.x = (float)x;
    position.y = (float)y;
    return position;
}

int SodiumSetWindowMonitor(int monitor) {
    if (!sodium_window_ready() || monitor < 0 || monitor >= SodiumGetMonitorCount()) {
        return 0;
    }
    const SodiumRectangle bounds = SodiumGetMonitorBounds(monitor);
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return 0;
    }
    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSize(ctx.window, &width, &height)) {
        sodium_set_sdl_error("SDL_GetWindowSize");
        return 0;
    }
    const int x = (int)bounds.x + ((int)bounds.width - width) / 2;
    const int y = (int)bounds.y + ((int)bounds.height - height) / 2;
    if (!SDL_SetWindowPosition(ctx.window, x, y)) {
        sodium_set_sdl_error("SDL_SetWindowPosition");
        return 0;
    }
    return 1;
}

int SodiumSetWindowIcon(const char* fileName) {
    if (!sodium_window_ready() || fileName == NULL) {
        return 0;
    }
    SDL_Surface* surface = IMG_Load(fileName);
    if (surface == NULL) {
        sodium_set_sdl_error("IMG_Load");
        return 0;
    }
    const int ok = SDL_SetWindowIcon(ctx.window, surface) ? 1 : 0;
    if (!ok) {
        sodium_set_sdl_error("SDL_SetWindowIcon");
    }
    SDL_DestroySurface(surface);
    return ok;
}

int SodiumSetWindowResizable(int resizable) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if (!SDL_SetWindowResizable(ctx.window, resizable != 0)) {
        sodium_set_sdl_error("SDL_SetWindowResizable");
        return 0;
    }
    return 1;
}

int SodiumIsWindowResizable(void) {
    return (sodium_window_flags() & SDL_WINDOW_RESIZABLE) != 0;
}

int SodiumSetWindowBorderless(int borderless) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if (!SDL_SetWindowBordered(ctx.window, borderless == 0)) {
        sodium_set_sdl_error("SDL_SetWindowBordered");
        return 0;
    }
    return 1;
}

int SodiumIsWindowBorderless(void) {
    return (sodium_window_flags() & SDL_WINDOW_BORDERLESS) != 0;
}

int SodiumSetWindowAlwaysOnTop(int onTop) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if (!SDL_SetWindowAlwaysOnTop(ctx.window, onTop != 0)) {
        sodium_set_sdl_error("SDL_SetWindowAlwaysOnTop");
        return 0;
    }
    return 1;
}

int SodiumIsWindowAlwaysOnTop(void) {
    return (sodium_window_flags() & SDL_WINDOW_ALWAYS_ON_TOP) != 0;
}

static int sodium_apply_window_state(unsigned int state, int value) {
    int result = 1;
    if ((state & SODIUM_WINDOW_STATE_RESIZABLE) != 0) {
        result &= SodiumSetWindowResizable(value);
    }
    if ((state & SODIUM_WINDOW_STATE_FULLSCREEN) != 0) {
        result &= SodiumSetWindowFullscreen(value);
    }
    if ((state & SODIUM_WINDOW_STATE_BORDERLESS) != 0) {
        result &= SodiumSetWindowBorderless(value);
    }
    if ((state & SODIUM_WINDOW_STATE_ALWAYS_ON_TOP) != 0) {
        result &= SodiumSetWindowAlwaysOnTop(value);
    }
    return result;
}

int SodiumSetWindowState(unsigned int state) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if ((state & ~(unsigned int)SODIUM_WINDOW_STATE_ALL) != 0) {
        sodium_set_error("unknown window state flag");
        return 0;
    }
    return sodium_apply_window_state(state, 1);
}

int SodiumClearWindowState(unsigned int state) {
    if (!sodium_window_ready()) {
        return 0;
    }
    if ((state & ~(unsigned int)SODIUM_WINDOW_STATE_ALL) != 0) {
        sodium_set_error("unknown window state flag");
        return 0;
    }
    return sodium_apply_window_state(state, 0);
}

unsigned int SodiumGetWindowState(void) {
    if (!sodium_window_ready()) {
        return 0;
    }
    const SDL_WindowFlags flags = SDL_GetWindowFlags(ctx.window);
    unsigned int state = 0;
    if ((flags & SDL_WINDOW_RESIZABLE) != 0) {
        state |= SODIUM_WINDOW_STATE_RESIZABLE;
    }
    if ((flags & SDL_WINDOW_FULLSCREEN) != 0) {
        state |= SODIUM_WINDOW_STATE_FULLSCREEN;
    }
    if ((flags & SDL_WINDOW_BORDERLESS) != 0) {
        state |= SODIUM_WINDOW_STATE_BORDERLESS;
    }
    if ((flags & SDL_WINDOW_ALWAYS_ON_TOP) != 0) {
        state |= SODIUM_WINDOW_STATE_ALWAYS_ON_TOP;
    }
    return state;
}

int SodiumSetWindowOpacity(float opacity) {
    if (!sodium_window_ready() || !isfinite(opacity) || opacity < 0.0f || opacity > 1.0f) {
        return 0;
    }
    if (!SDL_SetWindowOpacity(ctx.window, opacity)) {
        sodium_set_sdl_error("SDL_SetWindowOpacity");
        return 0;
    }
    return 1;
}

float SodiumGetWindowOpacity(void) {
    if (!sodium_window_ready()) {
        return 1.0f;
    }
    const float opacity = SDL_GetWindowOpacity(ctx.window);
    return opacity < 0.0f ? 1.0f : opacity;
}

int SodiumSetWindowMinimumSize(int width, int height) {
    if (!sodium_window_ready() || width < 0 || height < 0) {
        return 0;
    }
    if (!SDL_SetWindowMinimumSize(ctx.window, width, height)) {
        sodium_set_sdl_error("SDL_SetWindowMinimumSize");
        return 0;
    }
    return 1;
}

void SodiumGetWindowMinimumSize(int* width, int* height) {
    int minimumWidth = 0;
    int minimumHeight = 0;
    if (sodium_window_ready()) {
        (void)SDL_GetWindowMinimumSize(ctx.window, &minimumWidth, &minimumHeight);
    }
    if (width != NULL) {
        *width = minimumWidth;
    }
    if (height != NULL) {
        *height = minimumHeight;
    }
}

int SodiumSetWindowMaximumSize(int width, int height) {
    if (!sodium_window_ready() || width < 0 || height < 0) {
        return 0;
    }
    if (!SDL_SetWindowMaximumSize(ctx.window, width, height)) {
        sodium_set_sdl_error("SDL_SetWindowMaximumSize");
        return 0;
    }
    return 1;
}

void SodiumSetWindowFocused(void) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_RaiseWindow(ctx.window)) {
        sodium_set_sdl_error("SDL_RaiseWindow");
    }
}

void SodiumShowCursor(void) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return;
    }
    if (!SDL_ShowCursor()) {
        sodium_set_sdl_error("SDL_ShowCursor");
    }
}

void SodiumHideCursor(void) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return;
    }
    if (!SDL_HideCursor()) {
        sodium_set_sdl_error("SDL_HideCursor");
    }
}

int SodiumIsCursorHidden(void) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    return SDL_CursorVisible() ? 0 : 1;
}

void SodiumDisableCursor(void) {
    if (!sodium_window_ready()) {
        return;
    }
    if (!SDL_SetWindowRelativeMouseMode(ctx.window, true)) {
        sodium_set_sdl_error("SDL_SetWindowRelativeMouseMode");
    }
    if (!SDL_HideCursor()) {
        sodium_set_sdl_error("SDL_HideCursor");
    }
}

int SodiumIsCursorOnScreen(void) {
    return (sodium_window_flags() & SDL_WINDOW_MOUSE_FOCUS) != 0;
}

static const SDL_SystemCursor sodium_system_cursors[SODIUM_MOUSE_CURSOR_COUNT] = {
    [SODIUM_MOUSE_CURSOR_ARROW] = SDL_SYSTEM_CURSOR_DEFAULT,
    [SODIUM_MOUSE_CURSOR_IBEAM] = SDL_SYSTEM_CURSOR_TEXT,
    [SODIUM_MOUSE_CURSOR_CROSSHAIR] = SDL_SYSTEM_CURSOR_CROSSHAIR,
    [SODIUM_MOUSE_CURSOR_HAND] = SDL_SYSTEM_CURSOR_POINTER,
    [SODIUM_MOUSE_CURSOR_RESIZE_EW] = SDL_SYSTEM_CURSOR_EW_RESIZE,
    [SODIUM_MOUSE_CURSOR_RESIZE_NS] = SDL_SYSTEM_CURSOR_NS_RESIZE,
    [SODIUM_MOUSE_CURSOR_RESIZE_ALL] = SDL_SYSTEM_CURSOR_MOVE,
    [SODIUM_MOUSE_CURSOR_NOT_ALLOWED] = SDL_SYSTEM_CURSOR_NOT_ALLOWED,
};

int SodiumSetMouseCursor(SodiumMouseCursor cursor) {
    if (!ctx.initialized || !sodium_check_thread() || cursor < 0 ||
        cursor >= SODIUM_MOUSE_CURSOR_COUNT) {
        return 0;
    }
    if (ctx.cursors[cursor] == NULL) {
        ctx.cursors[cursor] = SDL_CreateSystemCursor(sodium_system_cursors[cursor]);
        if (ctx.cursors[cursor] == NULL) {
            sodium_set_sdl_error("SDL_CreateSystemCursor");
            return 0;
        }
    }
    if (!SDL_SetCursor(ctx.cursors[cursor])) {
        sodium_set_sdl_error("SDL_SetCursor");
        return 0;
    }
    ctx.mouseCursor = cursor;
    return 1;
}

SodiumMouseCursor SodiumGetMouseCursor(void) {
    if (!ctx.initialized) {
        return SODIUM_MOUSE_CURSOR_ARROW;
    }
    return ctx.mouseCursor;
}

void SodiumSetMousePosition(float x, float y) {
    if (!sodium_window_ready() || !isfinite(x) || !isfinite(y)) {
        return;
    }
    SDL_WarpMouseInWindow(ctx.window, x, y);
}

static SDL_DisplayID sodium_display_at(int monitor) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    SDL_DisplayID display = 0;
    if (displays != NULL && monitor >= 0 && monitor < count) {
        display = displays[monitor];
    }
    SDL_free(displays);
    return display;
}

int SodiumGetMonitorCount(void) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    SDL_free(displays);
    return count;
}

SodiumRectangle SodiumGetMonitorBounds(int monitor) {
    SodiumRectangle rectangle;
    memset(&rectangle, 0, sizeof rectangle);
    const SDL_DisplayID display = sodium_display_at(monitor);
    if (display == 0) {
        return rectangle;
    }
    SDL_Rect bounds;
    if (SDL_GetDisplayBounds(display, &bounds)) {
        rectangle.x = (float)bounds.x;
        rectangle.y = (float)bounds.y;
        rectangle.width = (float)bounds.w;
        rectangle.height = (float)bounds.h;
    }
    return rectangle;
}

SodiumRectangle SodiumGetWindowSafeArea(void) {
    SodiumRectangle rectangle;
    memset(&rectangle, 0, sizeof rectangle);
    if (!sodium_window_ready()) {
        return rectangle;
    }
    SDL_Rect area;
    if (!SDL_GetWindowSafeArea(ctx.window, &area)) {
        sodium_set_sdl_error("SDL_GetWindowSafeArea");
        return rectangle;
    }
    int pixelWidth = 0;
    int pixelHeight = 0;
    int windowWidth = 0;
    int windowHeight = 0;
    SDL_GetWindowSizeInPixels(ctx.window, &pixelWidth, &pixelHeight);
    SDL_GetWindowSize(ctx.window, &windowWidth, &windowHeight);
    const float scaleX = windowWidth > 0 ? (float)pixelWidth / (float)windowWidth : 1.0f;
    const float scaleY = windowHeight > 0 ? (float)pixelHeight / (float)windowHeight : 1.0f;
    rectangle.x = (float)area.x * scaleX;
    rectangle.y = (float)area.y * scaleY;
    rectangle.width = (float)area.w * scaleX;
    rectangle.height = (float)area.h * scaleY;
    return rectangle;
}

float SodiumGetMonitorScale(int monitor) {
    const SDL_DisplayID display = sodium_display_at(monitor);
    if (display == 0) {
        return 1.0f;
    }
    const float scale = SDL_GetDisplayContentScale(display);
    return scale > 0.0f ? scale : 1.0f;
}

int SodiumGetMonitorRefreshRate(int monitor) {
    const SDL_DisplayID display = sodium_display_at(monitor);
    if (display == 0) {
        return 0;
    }
    const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(display);
    return mode != NULL ? (int)(mode->refresh_rate + 0.5f) : 0;
}

const char* SodiumGetMonitorName(int monitor) {
    const SDL_DisplayID display = sodium_display_at(monitor);
    return display != 0 ? SDL_GetDisplayName(display) : NULL;
}

int SodiumGetCurrentMonitor(void) {
    if (!sodium_window_ready()) {
        return -1;
    }
    const SDL_DisplayID current = SDL_GetDisplayForWindow(ctx.window);
    if (current == 0) {
        return -1;
    }
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    int index = -1;
    for (int monitor = 0; displays != NULL && monitor < count; monitor++) {
        if (displays[monitor] == current) {
            index = monitor;
            break;
        }
    }
    SDL_free(displays);
    return index;
}

float SodiumGetWindowScale(void) {
    if (!sodium_window_ready()) {
        return 1.0f;
    }
    const float scale = SDL_GetWindowDisplayScale(ctx.window);
    return scale > 0.0f ? scale : 1.0f;
}

int SodiumSetClipboardText(const char* text) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    if (!SDL_SetClipboardText(text != NULL ? text : "")) {
        sodium_set_sdl_error("SDL_SetClipboardText");
        return 0;
    }
    return 1;
}

const char* SodiumGetClipboardText(void) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return "";
    }
    SDL_free(ctx.clipboardText);
    ctx.clipboardText = SDL_GetClipboardText();
    return ctx.clipboardText != NULL ? ctx.clipboardText : "";
}

int SodiumGetScreenWidth(void) {
    return (int)ctx.extent.width;
}

int SodiumGetScreenHeight(void) {
    return (int)ctx.extent.height;
}

int SodiumGetRenderWidth(void) {
    return (int)ctx.extent.width;
}

int SodiumGetRenderHeight(void) {
    return (int)ctx.extent.height;
}

double SodiumGetTime(void) {
    return (double)SDL_GetTicks() / 1000.0;
}

void SodiumSetTargetFPS(int fps) {
    ctx.targetFPS = fps > 0 ? fps : 0;
}

int SodiumGetFPS(void) {
    return ctx.fps;
}

int SodiumGetDrawCallCount(void) {
    return (int)ctx.lastDrawCalls;
}

double SodiumGetFrameTime(void) {
    return ctx.frameTime;
}

static const SDL_Scancode sodium_scancodes[SODIUM_KEY_COUNT] = {
    [SODIUM_KEY_A] = SDL_SCANCODE_A,
    [SODIUM_KEY_B] = SDL_SCANCODE_B,
    [SODIUM_KEY_C] = SDL_SCANCODE_C,
    [SODIUM_KEY_D] = SDL_SCANCODE_D,
    [SODIUM_KEY_E] = SDL_SCANCODE_E,
    [SODIUM_KEY_F] = SDL_SCANCODE_F,
    [SODIUM_KEY_G] = SDL_SCANCODE_G,
    [SODIUM_KEY_H] = SDL_SCANCODE_H,
    [SODIUM_KEY_I] = SDL_SCANCODE_I,
    [SODIUM_KEY_J] = SDL_SCANCODE_J,
    [SODIUM_KEY_K] = SDL_SCANCODE_K,
    [SODIUM_KEY_L] = SDL_SCANCODE_L,
    [SODIUM_KEY_M] = SDL_SCANCODE_M,
    [SODIUM_KEY_N] = SDL_SCANCODE_N,
    [SODIUM_KEY_O] = SDL_SCANCODE_O,
    [SODIUM_KEY_P] = SDL_SCANCODE_P,
    [SODIUM_KEY_Q] = SDL_SCANCODE_Q,
    [SODIUM_KEY_R] = SDL_SCANCODE_R,
    [SODIUM_KEY_S] = SDL_SCANCODE_S,
    [SODIUM_KEY_T] = SDL_SCANCODE_T,
    [SODIUM_KEY_U] = SDL_SCANCODE_U,
    [SODIUM_KEY_V] = SDL_SCANCODE_V,
    [SODIUM_KEY_W] = SDL_SCANCODE_W,
    [SODIUM_KEY_X] = SDL_SCANCODE_X,
    [SODIUM_KEY_Y] = SDL_SCANCODE_Y,
    [SODIUM_KEY_Z] = SDL_SCANCODE_Z,
    [SODIUM_KEY_0] = SDL_SCANCODE_0,
    [SODIUM_KEY_1] = SDL_SCANCODE_1,
    [SODIUM_KEY_2] = SDL_SCANCODE_2,
    [SODIUM_KEY_3] = SDL_SCANCODE_3,
    [SODIUM_KEY_4] = SDL_SCANCODE_4,
    [SODIUM_KEY_5] = SDL_SCANCODE_5,
    [SODIUM_KEY_6] = SDL_SCANCODE_6,
    [SODIUM_KEY_7] = SDL_SCANCODE_7,
    [SODIUM_KEY_8] = SDL_SCANCODE_8,
    [SODIUM_KEY_9] = SDL_SCANCODE_9,
    [SODIUM_KEY_ESCAPE] = SDL_SCANCODE_ESCAPE,
    [SODIUM_KEY_SPACE] = SDL_SCANCODE_SPACE,
    [SODIUM_KEY_ENTER] = SDL_SCANCODE_RETURN,
    [SODIUM_KEY_TAB] = SDL_SCANCODE_TAB,
    [SODIUM_KEY_BACKSPACE] = SDL_SCANCODE_BACKSPACE,
    [SODIUM_KEY_LEFT] = SDL_SCANCODE_LEFT,
    [SODIUM_KEY_RIGHT] = SDL_SCANCODE_RIGHT,
    [SODIUM_KEY_UP] = SDL_SCANCODE_UP,
    [SODIUM_KEY_DOWN] = SDL_SCANCODE_DOWN,
    [SODIUM_KEY_LEFT_SHIFT] = SDL_SCANCODE_LSHIFT,
    [SODIUM_KEY_LEFT_CONTROL] = SDL_SCANCODE_LCTRL,
    [SODIUM_KEY_LEFT_ALT] = SDL_SCANCODE_LALT,
    [SODIUM_KEY_DELETE] = SDL_SCANCODE_DELETE,
    [SODIUM_KEY_HOME] = SDL_SCANCODE_HOME,
    [SODIUM_KEY_END] = SDL_SCANCODE_END,
    [SODIUM_KEY_APOSTROPHE] = SDL_SCANCODE_APOSTROPHE,
    [SODIUM_KEY_COMMA] = SDL_SCANCODE_COMMA,
    [SODIUM_KEY_MINUS] = SDL_SCANCODE_MINUS,
    [SODIUM_KEY_PERIOD] = SDL_SCANCODE_PERIOD,
    [SODIUM_KEY_SLASH] = SDL_SCANCODE_SLASH,
    [SODIUM_KEY_SEMICOLON] = SDL_SCANCODE_SEMICOLON,
    [SODIUM_KEY_EQUAL] = SDL_SCANCODE_EQUALS,
    [SODIUM_KEY_LEFT_BRACKET] = SDL_SCANCODE_LEFTBRACKET,
    [SODIUM_KEY_BACKSLASH] = SDL_SCANCODE_BACKSLASH,
    [SODIUM_KEY_RIGHT_BRACKET] = SDL_SCANCODE_RIGHTBRACKET,
    [SODIUM_KEY_GRAVE] = SDL_SCANCODE_GRAVE,
    [SODIUM_KEY_CAPS_LOCK] = SDL_SCANCODE_CAPSLOCK,
    [SODIUM_KEY_SCROLL_LOCK] = SDL_SCANCODE_SCROLLLOCK,
    [SODIUM_KEY_NUM_LOCK] = SDL_SCANCODE_NUMLOCKCLEAR,
    [SODIUM_KEY_PRINT_SCREEN] = SDL_SCANCODE_PRINTSCREEN,
    [SODIUM_KEY_PAUSE] = SDL_SCANCODE_PAUSE,
    [SODIUM_KEY_INSERT] = SDL_SCANCODE_INSERT,
    [SODIUM_KEY_PAGE_UP] = SDL_SCANCODE_PAGEUP,
    [SODIUM_KEY_PAGE_DOWN] = SDL_SCANCODE_PAGEDOWN,
    [SODIUM_KEY_LEFT_SUPER] = SDL_SCANCODE_LGUI,
    [SODIUM_KEY_RIGHT_SHIFT] = SDL_SCANCODE_RSHIFT,
    [SODIUM_KEY_RIGHT_CONTROL] = SDL_SCANCODE_RCTRL,
    [SODIUM_KEY_RIGHT_ALT] = SDL_SCANCODE_RALT,
    [SODIUM_KEY_RIGHT_SUPER] = SDL_SCANCODE_RGUI,
    [SODIUM_KEY_MENU] = SDL_SCANCODE_APPLICATION,
    [SODIUM_KEY_F1] = SDL_SCANCODE_F1,
    [SODIUM_KEY_F2] = SDL_SCANCODE_F2,
    [SODIUM_KEY_F3] = SDL_SCANCODE_F3,
    [SODIUM_KEY_F4] = SDL_SCANCODE_F4,
    [SODIUM_KEY_F5] = SDL_SCANCODE_F5,
    [SODIUM_KEY_F6] = SDL_SCANCODE_F6,
    [SODIUM_KEY_F7] = SDL_SCANCODE_F7,
    [SODIUM_KEY_F8] = SDL_SCANCODE_F8,
    [SODIUM_KEY_F9] = SDL_SCANCODE_F9,
    [SODIUM_KEY_F10] = SDL_SCANCODE_F10,
    [SODIUM_KEY_F11] = SDL_SCANCODE_F11,
    [SODIUM_KEY_F12] = SDL_SCANCODE_F12,
    [SODIUM_KEY_KP_0] = SDL_SCANCODE_KP_0,
    [SODIUM_KEY_KP_1] = SDL_SCANCODE_KP_1,
    [SODIUM_KEY_KP_2] = SDL_SCANCODE_KP_2,
    [SODIUM_KEY_KP_3] = SDL_SCANCODE_KP_3,
    [SODIUM_KEY_KP_4] = SDL_SCANCODE_KP_4,
    [SODIUM_KEY_KP_5] = SDL_SCANCODE_KP_5,
    [SODIUM_KEY_KP_6] = SDL_SCANCODE_KP_6,
    [SODIUM_KEY_KP_7] = SDL_SCANCODE_KP_7,
    [SODIUM_KEY_KP_8] = SDL_SCANCODE_KP_8,
    [SODIUM_KEY_KP_9] = SDL_SCANCODE_KP_9,
    [SODIUM_KEY_KP_DECIMAL] = SDL_SCANCODE_KP_DECIMAL,
    [SODIUM_KEY_KP_DIVIDE] = SDL_SCANCODE_KP_DIVIDE,
    [SODIUM_KEY_KP_MULTIPLY] = SDL_SCANCODE_KP_MULTIPLY,
    [SODIUM_KEY_KP_SUBTRACT] = SDL_SCANCODE_KP_MINUS,
    [SODIUM_KEY_KP_ADD] = SDL_SCANCODE_KP_PLUS,
    [SODIUM_KEY_KP_ENTER] = SDL_SCANCODE_KP_ENTER,
    [SODIUM_KEY_KP_EQUAL] = SDL_SCANCODE_KP_EQUALS,
};

static int sodium_key_from_scancode(SDL_Scancode scancode) {
    for (uint32_t index = 1; index < SODIUM_KEY_COUNT; index++) {
        if (sodium_scancodes[index] == scancode) {
            return (int)index;
        }
    }
    return -1;
}

static void sodium_push_key(SodiumKey key) {
    const uint32_t next = (ctx.keyQueueHead + 1) % SODIUM_KEY_QUEUE;
    if (next == ctx.keyQueueTail) {
        return;
    }
    ctx.keyQueue[ctx.keyQueueHead] = key;
    ctx.keyQueueHead = next;
}

static SodiumTouchPoint* sodium_find_touch(SDL_FingerID id) {
    for (int index = 0; index < ctx.touchCount; index++) {
        if (ctx.touches[index].id == id) {
            return &ctx.touches[index];
        }
    }
    return NULL;
}

static void sodium_update_touch(const SDL_TouchFingerEvent* finger) {
    int windowWidth = 0;
    int windowHeight = 0;
    if (ctx.window == NULL ||
        !SDL_GetWindowSizeInPixels(ctx.window, &windowWidth, &windowHeight)) {
        return;
    }
    SodiumTouchPoint* touch = sodium_find_touch(finger->fingerID);
    if (touch == NULL) {
        if (ctx.touchCount >= SODIUM_MAX_TOUCH_POINTS) {
            return;
        }
        touch = &ctx.touches[ctx.touchCount++];
        touch->id = finger->fingerID;
    }
    touch->x = finger->x * (float)windowWidth;
    touch->y = finger->y * (float)windowHeight;
}

static void sodium_remove_touch(SDL_FingerID id) {
    for (int index = 0; index < ctx.touchCount; index++) {
        if (ctx.touches[index].id != id) {
            continue;
        }
        ctx.touches[index] = ctx.touches[ctx.touchCount - 1];
        ctx.touchCount--;
        return;
    }
}

static void sodium_handle_event(const SDL_Event* event) {
    switch (event->type) {
        case SDL_EVENT_QUIT:
            ctx.running = 0;
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            ctx.resizeRequested = 1;
            ctx.windowResized = 1;
            break;
        case SDL_EVENT_WINDOW_RESIZED:
            ctx.windowResized = 1;
            break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            ctx.running = 0;
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            memset(ctx.keysDown, 0, sizeof ctx.keysDown);
            memset(ctx.mouseDown, 0, sizeof ctx.mouseDown);
            ctx.keyQueueHead = ctx.keyQueueTail;
            ctx.mousePositionValid = 0;
            ctx.touchCount = 0;
            ctx.textEditing[0] = '\0';
            ctx.textEditingCursor = 0;
            break;
        case SDL_EVENT_KEY_DOWN: {
            if (event->key.repeat) {
                break;
            }
            const int key = sodium_key_from_scancode(event->key.scancode);
            if (key > 0) {
                ctx.keysPressed[key] = 1;
                ctx.keysDown[key] = 1;
                sodium_push_key((SodiumKey)key);
            }
            break;
        }
        case SDL_EVENT_KEY_UP: {
            const int key = sodium_key_from_scancode(event->key.scancode);
            if (key > 0) {
                ctx.keysDown[key] = 0;
                ctx.keysReleased[key] = 1;
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            const int button = (int)event->button.button - 1;
            if (button >= 0 && button < SODIUM_MOUSE_COUNT) {
                ctx.mousePressed[button] = 1;
                ctx.mouseDown[button] = 1;
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            const int button = (int)event->button.button - 1;
            if (button >= 0 && button < SODIUM_MOUSE_COUNT) {
                ctx.mouseDown[button] = 0;
                ctx.mouseReleased[button] = 1;
            }
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL:
            ctx.mouseWheel += event->wheel.y;
            break;
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
            sodium_update_touch(&event->tfinger);
            break;
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            sodium_remove_touch(event->tfinger.fingerID);
            break;
        case SDL_EVENT_TEXT_EDITING: {
            const char* text = event->edit.text != NULL ? event->edit.text : "";
            SDL_strlcpy(ctx.textEditing, text, sizeof ctx.textEditing);
            ctx.textEditingCursor = event->edit.start;
            break;
        }
        case SDL_EVENT_TEXT_INPUT: {
            ctx.textEditing[0] = '\0';
            ctx.textEditingCursor = 0;
            const char* text = event->text.text;
            size_t remaining = SDL_strlen(text);
            while (remaining > 0) {
                const Uint32 codepoint = SDL_StepUTF8(&text, &remaining);
                if (codepoint == 0 || codepoint == SDL_INVALID_UNICODE_CODEPOINT) {
                    continue;
                }
                const uint32_t next = (ctx.charQueueHead + 1) % SODIUM_CHAR_QUEUE;
                if (next != ctx.charQueueTail) {
                    ctx.charQueue[ctx.charQueueHead] = (uint32_t)codepoint;
                    ctx.charQueueHead = next;
                }
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_ADDED:
            if (ctx.gamepad == NULL) {
                ctx.gamepad = SDL_OpenGamepad(event->gdevice.which);
                if (ctx.gamepad) {
                    ctx.gamepadId = event->gdevice.which;
                }
            }
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (ctx.gamepad != NULL && event->gdevice.which == ctx.gamepadId) {
                SDL_CloseGamepad(ctx.gamepad);
                ctx.gamepad = NULL;
                ctx.gamepadId = 0;
            }
            break;
        default:
            break;
    }
}

int SodiumIsKeyDown(SodiumKey key) {
    if (!ctx.initialized || key <= SODIUM_KEY_UNKNOWN || key >= SODIUM_KEY_COUNT) {
        return 0;
    }
    return ctx.keysDown[key] ? 1 : 0;
}

int SodiumIsKeyPressed(SodiumKey key) {
    if (!ctx.initialized || key <= SODIUM_KEY_UNKNOWN || key >= SODIUM_KEY_COUNT) {
        return 0;
    }
    return ctx.keysPressed[key] ? 1 : 0;
}

int SodiumIsKeyReleased(SodiumKey key) {
    if (!ctx.initialized || key <= SODIUM_KEY_UNKNOWN || key >= SODIUM_KEY_COUNT) {
        return 0;
    }
    return ctx.keysReleased[key] ? 1 : 0;
}

SodiumKey SodiumGetKeyPressed(void) {
    if (!ctx.initialized || ctx.keyQueueTail == ctx.keyQueueHead) {
        return SODIUM_KEY_UNKNOWN;
    }
    const SodiumKey key = ctx.keyQueue[ctx.keyQueueTail];
    ctx.keyQueueTail = (ctx.keyQueueTail + 1) % SODIUM_KEY_QUEUE;
    return key;
}

int SodiumIsMouseButtonDown(SodiumMouseButton button) {
    if (!ctx.initialized || button < 0 || button >= SODIUM_MOUSE_COUNT) {
        return 0;
    }
    return ctx.mouseDown[button] ? 1 : 0;
}

int SodiumIsMouseButtonPressed(SodiumMouseButton button) {
    if (!ctx.initialized || button < 0 || button >= SODIUM_MOUSE_COUNT) {
        return 0;
    }
    return ctx.mousePressed[button] ? 1 : 0;
}

int SodiumIsMouseButtonReleased(SodiumMouseButton button) {
    if (!ctx.initialized || button < 0 || button >= SODIUM_MOUSE_COUNT) {
        return 0;
    }
    return ctx.mouseReleased[button] ? 1 : 0;
}

float SodiumGetMouseWheel(void) {
    return ctx.initialized ? ctx.mouseWheel : 0.0f;
}

SodiumVec2 SodiumGetMouseDelta(void) {
    SodiumVec2 delta;
    delta.x = 0.0f;
    delta.y = 0.0f;
    if (!ctx.initialized) {
        return delta;
    }
    return ctx.mouseDelta;
}

int SodiumGetTouchCount(void) {
    if (!ctx.initialized) {
        return 0;
    }
    return ctx.touchCount;
}

SodiumVec2 SodiumGetTouchPosition(int index) {
    SodiumVec2 position;
    position.x = 0.0f;
    position.y = 0.0f;
    if (!ctx.initialized || index < 0 || index >= ctx.touchCount) {
        return position;
    }
    position.x = ctx.touches[index].x;
    position.y = ctx.touches[index].y;
    return position;
}

static void sodium_update_gestures(void) {
    ctx.gestureDetected = 0;
    ctx.gestureDragVector = (SodiumVec2){0.0f, 0.0f};
    ctx.gestureDragAngle = 0.0f;
    ctx.gesturePinchVector = (SodiumVec2){0.0f, 0.0f};
    ctx.gesturePinchAngle = 0.0f;
    if (ctx.gesturesEnabled == 0) {
        return;
    }
    const double now = SodiumGetTime();
    const int mouseDown = SodiumIsMouseButtonDown(SODIUM_MOUSE_LEFT);
    const int down = mouseDown || ctx.touchCount > 0;
    SodiumVec2 position = ctx.gestureLastPosition;
    if (ctx.touchCount > 0) {
        position = SodiumGetTouchPosition(0);
    } else if (mouseDown) {
        position = SodiumGetMousePosition();
    }
    if (down) {
        ctx.gestureLastPosition = position;
    }
    if (down && !ctx.gestureWasDown) {
        ctx.gestureTracking = 1;
        ctx.gestureStart = position;
        ctx.gestureStartTime = now;
        ctx.gestureHoldDuration = 0.0f;
    } else if (down && ctx.gestureTracking) {
        const SodiumVec2 delta = {position.x - ctx.gestureStart.x,
                                  position.y - ctx.gestureStart.y};
        ctx.gestureDragVector = delta;
        const float distance = sqrtf(delta.x * delta.x + delta.y * delta.y);
        if (distance > SODIUM_GESTURE_DRAG_DISTANCE) {
            ctx.gestureDragAngle = atan2f(delta.y, delta.x) / SODIUM_DEGREES_TO_RADIANS;
            if ((ctx.gesturesEnabled & SODIUM_GESTURE_DRAG) != 0u) {
                ctx.gestureDetected |= SODIUM_GESTURE_DRAG;
            }
        }
        ctx.gestureHoldDuration = (float)(now - ctx.gestureStartTime);
        if (ctx.gestureHoldDuration >= SODIUM_GESTURE_HOLD_SECONDS &&
            (ctx.gestureDetected & SODIUM_GESTURE_DRAG) == 0u &&
            (ctx.gesturesEnabled & SODIUM_GESTURE_HOLD) != 0u) {
            ctx.gestureDetected |= SODIUM_GESTURE_HOLD;
        }
    } else if (!down && ctx.gestureWasDown && ctx.gestureTracking) {
        const double duration = now - ctx.gestureStartTime;
        const SodiumVec2 delta = {position.x - ctx.gestureStart.x,
                                  position.y - ctx.gestureStart.y};
        const float distance = sqrtf(delta.x * delta.x + delta.y * delta.y);
        if (distance <= SODIUM_GESTURE_TAP_DISTANCE &&
            duration <= SODIUM_GESTURE_TAP_SECONDS) {
            if ((ctx.gesturesEnabled & SODIUM_GESTURE_TAP) != 0u) {
                ctx.gestureDetected |= SODIUM_GESTURE_TAP;
            }
            const double sinceLast = now - ctx.gestureLastTapTime;
            const SodiumVec2 lastDelta = {ctx.gestureStart.x - ctx.gestureLastTapPosition.x,
                                          ctx.gestureStart.y - ctx.gestureLastTapPosition.y};
            const float lastDistance =
                sqrtf(lastDelta.x * lastDelta.x + lastDelta.y * lastDelta.y);
            if (ctx.gestureLastWasTap && sinceLast <= SODIUM_GESTURE_DOUBLE_TAP_SECONDS &&
                lastDistance <= SODIUM_GESTURE_TAP_DISTANCE &&
                (ctx.gesturesEnabled & SODIUM_GESTURE_DOUBLE_TAP) != 0u) {
                ctx.gestureDetected |= SODIUM_GESTURE_DOUBLE_TAP;
            }
            ctx.gestureLastWasTap = 1;
            ctx.gestureLastTapTime = now;
            ctx.gestureLastTapPosition = ctx.gestureStart;
        } else if (distance > SODIUM_GESTURE_SWIPE_DISTANCE &&
                   duration <= SODIUM_GESTURE_SWIPE_SECONDS) {
            int swipe = 0;
            if (fabsf(delta.x) > fabsf(delta.y)) {
                swipe = delta.x > 0.0f ? SODIUM_GESTURE_SWIPE_RIGHT : SODIUM_GESTURE_SWIPE_LEFT;
            } else {
                swipe = delta.y > 0.0f ? SODIUM_GESTURE_SWIPE_DOWN : SODIUM_GESTURE_SWIPE_UP;
            }
            if ((ctx.gesturesEnabled & (unsigned int)swipe) != 0u) {
                ctx.gestureDetected |= (unsigned int)swipe;
            }
            ctx.gestureLastWasTap = 0;
        } else {
            ctx.gestureLastWasTap = 0;
        }
        ctx.gestureTracking = 0;
        ctx.gestureHoldDuration = 0.0f;
    }
    ctx.gestureWasDown = down;

    if (ctx.touchCount >= 2) {
        const SodiumVec2 first = SodiumGetTouchPosition(0);
        const SodiumVec2 second = SodiumGetTouchPosition(1);
        const SodiumVec2 vector = {second.x - first.x, second.y - first.y};
        const float distance = sqrtf(vector.x * vector.x + vector.y * vector.y);
        ctx.gesturePinchVector = vector;
        ctx.gesturePinchAngle = atan2f(vector.y, vector.x) / SODIUM_DEGREES_TO_RADIANS;
        if (!ctx.gesturePinchActive) {
            ctx.gesturePreviousPinchDistance = distance;
            ctx.gesturePinchActive = 1;
        } else {
            const float change = distance - ctx.gesturePreviousPinchDistance;
            if (fabsf(change) > SODIUM_GESTURE_PINCH_DISTANCE) {
                if (change < 0.0f && (ctx.gesturesEnabled & SODIUM_GESTURE_PINCH_IN) != 0u) {
                    ctx.gestureDetected |= SODIUM_GESTURE_PINCH_IN;
                } else if (change > 0.0f &&
                           (ctx.gesturesEnabled & SODIUM_GESTURE_PINCH_OUT) != 0u) {
                    ctx.gestureDetected |= SODIUM_GESTURE_PINCH_OUT;
                }
                ctx.gesturePreviousPinchDistance = distance;
            }
        }
    } else {
        ctx.gesturePinchActive = 0;
    }
}

void SodiumSetGesturesEnabled(unsigned int flags) {
    ctx.gesturesEnabled = flags;
}

unsigned int SodiumGetGesturesEnabled(void) {
    return ctx.gesturesEnabled;
}

unsigned int SodiumGetGestureDetected(void) {
    return ctx.gestureDetected;
}

int SodiumIsGestureDetected(unsigned int gesture) {
    return (ctx.gestureDetected & gesture) != 0u;
}

float SodiumGetGestureHoldDuration(void) {
    return ctx.gestureHoldDuration;
}

SodiumVec2 SodiumGetGestureDragVector(void) {
    return ctx.gestureDragVector;
}

float SodiumGetGestureDragAngle(void) {
    return ctx.gestureDragAngle;
}

SodiumVec2 SodiumGetGesturePinchVector(void) {
    return ctx.gesturePinchVector;
}

float SodiumGetGesturePinchAngle(void) {
    return ctx.gesturePinchAngle;
}

struct SodiumAutomationEventList {
    SodiumAutomationEvent* events;
    int count;
    int capacity;
};

#define SODIUM_AUTOMATION_TEXT_SLOTS 8
static char g_automationText[SODIUM_AUTOMATION_TEXT_SLOTS][64];
static int g_automationTextIndex;

SodiumAutomationEventList* SodiumCreateAutomationEventList(int capacity) {
    if (capacity <= 0) {
        capacity = 64;
    }
    if ((size_t)capacity > SIZE_MAX / sizeof(SodiumAutomationEvent)) {
        sodium_set_error("automation list is too large");
        return NULL;
    }
    SodiumAutomationEventList* list = SDL_malloc(sizeof *list);
    if (list == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    list->events = SDL_calloc((size_t)capacity, sizeof(SodiumAutomationEvent));
    if (list->events == NULL) {
        SDL_free(list);
        sodium_set_error("out of memory");
        return NULL;
    }
    list->count = 0;
    list->capacity = capacity;
    return list;
}

void SodiumDestroyAutomationEventList(SodiumAutomationEventList* list) {
    if (list == NULL) {
        return;
    }
    SDL_free(list->events);
    SDL_free(list);
}

void SodiumClearAutomationEventList(SodiumAutomationEventList* list) {
    if (list != NULL) {
        list->count = 0;
    }
}

int SodiumAddAutomationEvent(SodiumAutomationEventList* list, SodiumAutomationEvent event) {
    if (list == NULL) {
        return 0;
    }
    if (list->count == list->capacity) {
        if (list->capacity > INT_MAX / 2) {
            return 0;
        }
        const int capacity = list->capacity * 2;
        if ((size_t)capacity > SIZE_MAX / sizeof(SodiumAutomationEvent)) {
            return 0;
        }
        SodiumAutomationEvent* events =
            SDL_realloc(list->events, (size_t)capacity * sizeof(SodiumAutomationEvent));
        if (events == NULL) {
            sodium_set_error("out of memory");
            return 0;
        }
        list->events = events;
        list->capacity = capacity;
    }
    list->events[list->count++] = event;
    return 1;
}

int SodiumGetAutomationEventCount(const SodiumAutomationEventList* list) {
    return list != NULL ? list->count : 0;
}

SodiumAutomationEvent SodiumGetAutomationEvent(const SodiumAutomationEventList* list,
                                               int index) {
    SodiumAutomationEvent empty;
    memset(&empty, 0, sizeof empty);
    if (list == NULL || index < 0 || index >= list->count) {
        return empty;
    }
    return list->events[index];
}

int SodiumReplayAutomationEvent(const SodiumAutomationEvent* event) {
    if (event == NULL) {
        return 0;
    }
    SDL_Event sdl;
    SDL_zero(sdl);
    switch (event->type) {
        case SODIUM_AUTOMATION_KEY_DOWN:
        case SODIUM_AUTOMATION_KEY_UP: {
            sdl.type = event->type == SODIUM_AUTOMATION_KEY_DOWN ? SDL_EVENT_KEY_DOWN
                                                                 : SDL_EVENT_KEY_UP;
            SDL_Scancode scancode = SDL_SCANCODE_UNKNOWN;
            if (event->key > 0 && event->key < SODIUM_KEY_COUNT) {
                scancode = sodium_scancodes[event->key];
            }
            sdl.key.scancode = scancode;
            sdl.key.key = SDL_GetKeyFromScancode(scancode, SDL_KMOD_NONE, false);
            sdl.key.down = event->type == SODIUM_AUTOMATION_KEY_DOWN;
            break;
        }
        case SODIUM_AUTOMATION_MOUSE_MOVE:
            sdl.type = SDL_EVENT_MOUSE_MOTION;
            sdl.motion.x = event->x;
            sdl.motion.y = event->y;
            break;
        case SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN:
        case SODIUM_AUTOMATION_MOUSE_BUTTON_UP:
            sdl.type = event->type == SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN
                           ? SDL_EVENT_MOUSE_BUTTON_DOWN
                           : SDL_EVENT_MOUSE_BUTTON_UP;
            sdl.button.button = (Uint8)(event->button + 1);
            sdl.button.down = event->type == SODIUM_AUTOMATION_MOUSE_BUTTON_DOWN;
            sdl.button.clicks = 1;
            sdl.button.x = event->x;
            sdl.button.y = event->y;
            break;
        case SODIUM_AUTOMATION_MOUSE_WHEEL:
            sdl.type = SDL_EVENT_MOUSE_WHEEL;
            sdl.wheel.y = event->value;
            sdl.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
            break;
        case SODIUM_AUTOMATION_TOUCH_DOWN:
        case SODIUM_AUTOMATION_TOUCH_UP:
        case SODIUM_AUTOMATION_TOUCH_MOVE:
            sdl.type = event->type == SODIUM_AUTOMATION_TOUCH_DOWN
                           ? SDL_EVENT_FINGER_DOWN
                           : (event->type == SODIUM_AUTOMATION_TOUCH_UP
                                  ? SDL_EVENT_FINGER_UP
                                  : SDL_EVENT_FINGER_MOTION);
            sdl.tfinger.fingerID = (SDL_FingerID)event->key;
            sdl.tfinger.touchID = 1;
            sdl.tfinger.x = event->x;
            sdl.tfinger.y = event->y;
            sdl.tfinger.pressure = 1.0f;
            break;
        case SODIUM_AUTOMATION_TEXT_INPUT: {
            sdl.type = SDL_EVENT_TEXT_INPUT;
            g_automationTextIndex = (g_automationTextIndex + 1) % SODIUM_AUTOMATION_TEXT_SLOTS;
            SDL_strlcpy(g_automationText[g_automationTextIndex], event->text,
                        sizeof g_automationText[g_automationTextIndex]);
            sdl.text.text = g_automationText[g_automationTextIndex];
            break;
        }
        default:
            return 0;
    }
    return SDL_PushEvent(&sdl) ? 1 : 0;
}

int SodiumGetCharPressed(void) {
    if (!ctx.initialized || ctx.charQueueTail == ctx.charQueueHead) {
        return 0;
    }
    const uint32_t value = ctx.charQueue[ctx.charQueueTail];
    ctx.charQueueTail = (ctx.charQueueTail + 1) % SODIUM_CHAR_QUEUE;
    return (int)value;
}

void SodiumStartTextInput(void) {
    if (!ctx.initialized || ctx.window == NULL) {
        return;
    }
    SDL_StartTextInput(ctx.window);
}

void SodiumStopTextInput(void) {
    if (ctx.initialized && ctx.window != NULL) {
        SDL_StopTextInput(ctx.window);
    }
    ctx.textEditing[0] = '\0';
    ctx.textEditingCursor = 0;
}

int SodiumIsTextInputActive(void) {
    if (!ctx.initialized || ctx.window == NULL) {
        return 0;
    }
    return SDL_TextInputActive(ctx.window) ? 1 : 0;
}

const char* SodiumGetTextEditing(int* cursor) {
    if (cursor != NULL) {
        *cursor = ctx.textEditingCursor;
    }
    return ctx.textEditing;
}

static const SDL_GamepadButton sodium_gamepad_buttons[SODIUM_GAMEPAD_BUTTON_COUNT] = {
    SDL_GAMEPAD_BUTTON_SOUTH,        SDL_GAMEPAD_BUTTON_EAST,
    SDL_GAMEPAD_BUTTON_WEST,         SDL_GAMEPAD_BUTTON_NORTH,
    SDL_GAMEPAD_BUTTON_BACK,         SDL_GAMEPAD_BUTTON_START,
    SDL_GAMEPAD_BUTTON_LEFT_STICK,   SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
    SDL_GAMEPAD_BUTTON_DPAD_UP,      SDL_GAMEPAD_BUTTON_DPAD_DOWN,
    SDL_GAMEPAD_BUTTON_DPAD_LEFT,    SDL_GAMEPAD_BUTTON_DPAD_RIGHT};

static const SDL_GamepadAxis sodium_gamepad_axes[SODIUM_GAMEPAD_AXIS_COUNT] = {
    SDL_GAMEPAD_AXIS_LEFTX,  SDL_GAMEPAD_AXIS_LEFTY,
    SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY,
    SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER};

int SodiumIsGamepadAvailable(void) {
    return ctx.initialized && ctx.gamepad != NULL ? 1 : 0;
}

int SodiumIsGamepadButtonDown(SodiumGamepadButton button) {
    if (!ctx.initialized || ctx.gamepad == NULL || button < 0 ||
        button >= SODIUM_GAMEPAD_BUTTON_COUNT) {
        return 0;
    }
    return SDL_GetGamepadButton(ctx.gamepad, sodium_gamepad_buttons[button]) ? 1 : 0;
}

int SodiumIsGamepadButtonPressed(SodiumGamepadButton button) {
    if (!ctx.initialized || button < 0 || button >= SODIUM_GAMEPAD_BUTTON_COUNT) {
        return 0;
    }
    return ctx.gamepadButtonsPressed[button] ? 1 : 0;
}

static void sodium_update_gamepad_buttons(void) {
    for (int button = 0; button < SODIUM_GAMEPAD_BUTTON_COUNT; button++) {
        const int down =
            ctx.gamepad != NULL &&
                    SDL_GetGamepadButton(ctx.gamepad, sodium_gamepad_buttons[button])
                ? 1
                : 0;
        ctx.gamepadButtonsPressed[button] =
            (unsigned char)(down && !ctx.gamepadButtonsDown[button]);
        ctx.gamepadButtonsDown[button] = (unsigned char)down;
    }
}

float SodiumGetGamepadAxis(SodiumGamepadAxis axis) {
    if (!ctx.initialized || ctx.gamepad == NULL || axis < 0 ||
        axis >= SODIUM_GAMEPAD_AXIS_COUNT) {
        return 0.0f;
    }
    const Sint16 value = SDL_GetGamepadAxis(ctx.gamepad, sodium_gamepad_axes[axis]);
    if (axis == SODIUM_GAMEPAD_LEFT_TRIGGER || axis == SODIUM_GAMEPAD_RIGHT_TRIGGER) {
        return (float)value / 32767.0f;
    }
    return value < 0 ? (float)value / 32768.0f : (float)value / 32767.0f;
}

SodiumVec2 SodiumGetMousePosition(void) {
    SodiumVec2 position;
    position.x = 0.0f;
    position.y = 0.0f;
    if (!ctx.initialized || ctx.window == NULL) {
        return position;
    }

    float x = 0.0f;
    float y = 0.0f;
    if (SDL_GetMouseFocus() == ctx.window) {
        (void)SDL_GetMouseState(&x, &y);
    } else {
        float globalX = 0.0f;
        float globalY = 0.0f;
        int windowX = 0;
        int windowY = 0;
        (void)SDL_GetGlobalMouseState(&globalX, &globalY);
        if (SDL_GetWindowPosition(ctx.window, &windowX, &windowY)) {
            x = globalX - (float)windowX;
            y = globalY - (float)windowY;
        }
    }

    const float density = SDL_GetWindowPixelDensity(ctx.window);
    position.x = x * density;
    position.y = y * density;
    return position;
}

void SodiumBeginDrawing(void) {
    if (!ctx.initialized || !ctx.running || ctx.frameActive) {
        return;
    }
    if (!sodium_check_thread()) {
        return;
    }
    ctx.frameActive = 1;
    ctx.frameSerial++;

    const uint64_t now = SDL_GetTicksNS();
    if (ctx.frameStartNs == 0) {
        ctx.frameStartNs = now;
        ctx.fpsWindowNs = now;
        ctx.frameTime = 0.0;
    } else {
        ctx.frameTime = (double)(now - ctx.frameStartNs) / 1000000000.0;
        ctx.frameStartNs = now;
    }
    ctx.fpsFrames++;
    if (now - ctx.fpsWindowNs >= 1000000000ull) {
        ctx.fps = (int)ctx.fpsFrames;
        ctx.fpsFrames = 0;
        ctx.fpsWindowNs = now;
    }

    ctx.stream2D.count = 0;
    ctx.stream3D.count = 0;
    ctx.sceneCount = 0;
    ctx.mode3D = 0;
    ctx.mode3DDepth = 0;
    ctx.currentScene3D = 0;
    ctx.rangeCount = 0;
    ctx.clipCount = 0;
    ctx.transformCount = 0;
    ctx.batchOverflowed = 0;
    ctx.acquired = 0;
    ctx.instanceCount = 1;

    if (ctx.resizeRequested) {
        ctx.resizeRequested = 0;
        if (!sodium_recreate_swapchain()) {
            ctx.running = 0;
            ctx.frameActive = 0;
            return;
        }
    }

    if (!sodium_reserve((void**)&ctx.passes, &ctx.passCapacity, 1, sizeof(SodiumPass))) {
        ctx.running = 0;
        ctx.frameActive = 0;
        return;
    }
    ctx.passCount = 1;
    ctx.currentPass = 0;
    ctx.passes[0].targetId = 0;
    ctx.passes[0].firstRange = 0;
    ctx.passes[0].clear = 1;
    ctx.passes[0].clearDepth = 1;
    ctx.passes[0].depthValue = 1.0f;
    ctx.passes[0].extent = ctx.extent;
    ctx.passes[0].clearColor = sodium_clear_value(ctx.clearColor);
    ctx.passes[0].clearColor1 = sodium_clear_value(ctx.clearColor);
    ctx.scissorDirty = 1;

    const VkExtent2D windowExtent = sodium_window_extent();
    if (windowExtent.width == 0 || windowExtent.height == 0) {
        ctx.frameActive = 0;
        return;
    }

    VkResult result =
        vkWaitForFences(ctx.device, 1, &ctx.fences[ctx.currentFrame], VK_TRUE, SODIUM_INFINITE_TIMEOUT);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkWaitForFences", result);
        ctx.running = 0;
        ctx.frameActive = 0;
        return;
    }
    sodium_flush_retired_vertex_buffers(ctx.currentFrame);
    sodium_flush_retired_model_buffers();
    sodium_flush_retired_resources();
    if (ctx.computePoolUsed[ctx.currentFrame]) {
        result = vkResetDescriptorPool(ctx.device, ctx.computePools[ctx.currentFrame], 0);
        if (result != VK_SUCCESS) {
            sodium_vk_fail("vkResetDescriptorPool", result);
            ctx.running = 0;
            ctx.frameActive = 0;
            return;
        }
        ctx.computePoolUsed[ctx.currentFrame] = 0;
    }
    ctx.computeDispatchCount = 0;
    sodium_update_light_block();

    result = vkAcquireNextImageKHR(ctx.device, ctx.swapchain, SODIUM_INFINITE_TIMEOUT,
                                   ctx.imageAvailable[ctx.currentFrame], VK_NULL_HANDLE,
                                   &ctx.imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        ctx.resizeRequested = 1;
        ctx.frameActive = 0;
        return;
    }
    if (result == VK_ERROR_SURFACE_LOST_KHR) {
        ctx.frameActive = 0;
        if (!sodium_recover_surface()) {
            ctx.running = 0;
        }
        return;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        sodium_vk_fail("vkAcquireNextImageKHR", result);
        ctx.running = 0;
        ctx.frameActive = 0;
        return;
    }
    if (result == VK_SUBOPTIMAL_KHR) {
        ctx.resizeRequested = 1;
    }
    ctx.acquired = 1;
}

void SodiumClearBackground(SodiumColor color) {
    ctx.clearColor = color;
    if (ctx.passCount > 0) {
        ctx.passes[ctx.currentPass].clearColor = sodium_clear_value(color);
    }
}

static int sodium_screenshot_format(VkFormat format, SDL_PixelFormat* sdlFormat,
                                    int* bytesPerPixel) {
    switch (format) {
        case VK_FORMAT_B8G8R8A8_SRGB:
        case VK_FORMAT_B8G8R8A8_UNORM:
            *sdlFormat = SDL_PIXELFORMAT_ARGB8888;
            *bytesPerPixel = 4;
            return 1;
        case VK_FORMAT_R8G8B8A8_SRGB:
        case VK_FORMAT_R8G8B8A8_UNORM:
            *sdlFormat = SDL_PIXELFORMAT_ABGR8888;
            *bytesPerPixel = 4;
            return 1;
        case VK_FORMAT_A2B10G10R10_UNORM_PACK32:
            *sdlFormat = SDL_PIXELFORMAT_ABGR2101010;
            *bytesPerPixel = 4;
            return 1;
        case VK_FORMAT_A2R10G10B10_UNORM_PACK32:
            *sdlFormat = SDL_PIXELFORMAT_ARGB2101010;
            *bytesPerPixel = 4;
            return 1;
        case VK_FORMAT_R16G16B16A16_UNORM:
            *sdlFormat = SDL_PIXELFORMAT_RGBA64;
            *bytesPerPixel = 8;
            return 1;
        case VK_FORMAT_R16G16B16A16_SFLOAT:
            *sdlFormat = SDL_PIXELFORMAT_RGBA64_FLOAT;
            *bytesPerPixel = 8;
            return 1;
        default:
            return 0;
    }
}

static int sodium_pixel_format(SodiumPixelFormat format, SDL_PixelFormat* sdlFormat,
                               int* bytesPerPixel) {
    switch (format) {
        case SODIUM_PIXEL_BGRA8:
            *sdlFormat = SDL_PIXELFORMAT_ARGB8888;
            *bytesPerPixel = 4;
            return 1;
        case SODIUM_PIXEL_RGBA8:
            *sdlFormat = SDL_PIXELFORMAT_ABGR8888;
            *bytesPerPixel = 4;
            return 1;
        case SODIUM_PIXEL_A2B10G10R10:
            *sdlFormat = SDL_PIXELFORMAT_ABGR2101010;
            *bytesPerPixel = 4;
            return 1;
        case SODIUM_PIXEL_A2R10G10B10:
            *sdlFormat = SDL_PIXELFORMAT_ARGB2101010;
            *bytesPerPixel = 4;
            return 1;
        case SODIUM_PIXEL_RGBA16:
            *sdlFormat = SDL_PIXELFORMAT_RGBA64;
            *bytesPerPixel = 8;
            return 1;
        case SODIUM_PIXEL_RGBA16F:
            *sdlFormat = SDL_PIXELFORMAT_RGBA64_FLOAT;
            *bytesPerPixel = 8;
            return 1;
        default:
            return 0;
    }
}

static int sodium_write_png(const char* fileName, int width, int height, SDL_PixelFormat format,
                            int bytesPerPixel, const void* pixels) {
    SDL_Surface* surface = SDL_CreateSurface(width, height, format);
    if (surface == NULL) {
        sodium_set_sdl_error("SDL_CreateSurface");
        return 0;
    }
    const size_t rowBytes = (size_t)width * (size_t)bytesPerPixel;
    for (int row = 0; row < height; row++) {
        memcpy((unsigned char*)surface->pixels + (size_t)row * (size_t)surface->pitch,
               (const unsigned char*)pixels + (size_t)row * rowBytes, rowBytes);
    }
    const int saved = IMG_SavePNG(surface, fileName) ? 1 : 0;
    if (!saved) {
        sodium_set_sdl_error("IMG_SavePNG");
    }
    SDL_DestroySurface(surface);
    return saved;
}

static int sodium_save_screenshot(VkDeviceSize size) {
    if (ctx.screenshotBuffer == VK_NULL_HANDLE || ctx.screenshotMemory == VK_NULL_HANDLE) {
        ctx.screenshotRequested = 0;
        return 0;
    }

    SDL_PixelFormat format = SDL_PIXELFORMAT_UNKNOWN;
    int bytesPerPixel = 0;
    int saved = 0;
    void* mapped = NULL;
    if (!sodium_screenshot_format(ctx.swapchainFormat, &format, &bytesPerPixel)) {
        sodium_set_error("unsupported screenshot format");
        goto done;
    }
    if (vkMapMemory(ctx.device, ctx.screenshotMemory, 0, size, 0, &mapped) != VK_SUCCESS) {
        sodium_set_error("screenshot readback failed");
        goto done;
    }
    saved = sodium_write_png(ctx.screenshotPath, (int)ctx.extent.width, (int)ctx.extent.height,
                             format, bytesPerPixel, mapped);

done:
    if (mapped != NULL) {
        vkUnmapMemory(ctx.device, ctx.screenshotMemory);
    }
    vkDestroyBuffer(ctx.device, ctx.screenshotBuffer, NULL);
    vkFreeMemory(ctx.device, ctx.screenshotMemory, NULL);
    ctx.screenshotBuffer = VK_NULL_HANDLE;
    ctx.screenshotMemory = VK_NULL_HANDLE;
    ctx.screenshotRequested = 0;
    return saved;
}

static SodiumStorageBufferData* sodium_get_storage_buffer(SodiumStorageBuffer handle) {
    if (handle.id == 0 || handle.id > ctx.storageBufferCapacity) {
        return NULL;
    }
    SodiumStorageBufferData* buffer = &ctx.storageBuffers[handle.id - 1];
    return buffer->used ? buffer : NULL;
}

static SodiumComputeShaderData* sodium_get_compute_shader(SodiumComputeShader shader) {
    if (shader.id == 0 || shader.id > ctx.computeShaderCapacity) {
        return NULL;
    }
    SodiumComputeShaderData* data = &ctx.computeShaders[shader.id - 1];
    return data->used ? data : NULL;
}

static int sodium_acquire_storage_buffer(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.storageBuffers, &ctx.storageBufferCapacity,
                               sizeof(SodiumStorageBufferData),
                               offsetof(SodiumStorageBufferData, used), slot, NULL);
}

static int sodium_acquire_compute_shader(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.computeShaders, &ctx.computeShaderCapacity,
                               sizeof(SodiumComputeShaderData),
                               offsetof(SodiumComputeShaderData, used), slot, NULL);
}

static void sodium_compute_barrier(VkCommandBuffer commandBuffer,
                                   VkPipelineStageFlags dstStage, VkAccessFlags dstAccess) {
    VkMemoryBarrier barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = dstAccess;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, dstStage, 0, 1,
                         &barrier, 0, NULL, 0, NULL);
}

static int sodium_record_compute_dispatch(VkCommandBuffer commandBuffer,
                                          const SodiumComputeDispatch* dispatch,
                                          VkDescriptorPool pool) {
    SodiumComputeShaderData* shader = sodium_get_compute_shader(
        (SodiumComputeShader){dispatch->shaderId});
    if (shader == NULL) {
        sodium_set_error("compute shader is not loaded");
        return 0;
    }
    VkDescriptorSetAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = pool;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &ctx.computeSetLayout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkResult result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, &set);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkAllocateDescriptorSets", result);
    }
    VkDescriptorBufferInfo infos[SODIUM_COMPUTE_STORAGE_SLOTS];
    VkWriteDescriptorSet writes[SODIUM_COMPUTE_STORAGE_SLOTS];
    for (uint32_t slot = 0; slot < SODIUM_COMPUTE_STORAGE_SLOTS; slot++) {
        const SodiumStorageBufferData* buffer =
            sodium_get_storage_buffer((SodiumStorageBuffer){dispatch->buffers[slot]});
        infos[slot] = (VkDescriptorBufferInfo){0};
        infos[slot].buffer =
            buffer != NULL ? buffer->buffer : ctx.computeFallbackBuffer;
        infos[slot].offset = 0;
        infos[slot].range = buffer != NULL ? buffer->size : SODIUM_COMPUTE_FALLBACK_BYTES;
        writes[slot] = (VkWriteDescriptorSet){0};
        writes[slot].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[slot].dstSet = set;
        writes[slot].dstBinding = slot;
        writes[slot].descriptorCount = 1;
        writes[slot].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[slot].pBufferInfo = &infos[slot];
    }
    vkUpdateDescriptorSets(ctx.device, SODIUM_COMPUTE_STORAGE_SLOTS, writes, 0, NULL);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, shader->pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE,
                            ctx.computePipelineLayout, 0, 1, &set, 0, NULL);
    vkCmdPushConstants(commandBuffer, ctx.computePipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
                       (uint32_t)sizeof(dispatch->values), dispatch->values);
    vkCmdDispatch(commandBuffer, dispatch->groups[0], dispatch->groups[1], dispatch->groups[2]);
    return 1;
}

static void sodium_record_compute_barrier(VkCommandBuffer commandBuffer) {
    sodium_compute_barrier(commandBuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                           VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT |
                               VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT |
                               VK_ACCESS_HOST_READ_BIT);
}

static void sodium_refresh_shader_textures(SodiumShaderData* shader) {
    const uint32_t frame = ctx.currentFrame;
    if (shader->textureStamp[frame] == ctx.textureRevision) {
        return;
    }
    VkDescriptorImageInfo images[SODIUM_SHADER_TEXTURE_SLOTS];
    VkWriteDescriptorSet writes[SODIUM_SHADER_TEXTURE_SLOTS];
    for (uint32_t slot = 0; slot < SODIUM_SHADER_TEXTURE_SLOTS; slot++) {
        const SodiumTextureData* texture = sodium_get_texture(shader->textures[slot]);
        if (texture == NULL || texture->destroyPending) {
            texture = &ctx.textures[SODIUM_WHITE_TEXTURE_ID - 1];
        }
        images[slot] = (VkDescriptorImageInfo){0};
        images[slot].sampler = texture->sampler;
        images[slot].imageView = texture->view;
        images[slot].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        writes[slot] = (VkWriteDescriptorSet){0};
        writes[slot].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[slot].dstSet = shader->textureSets[frame];
        writes[slot].dstBinding = slot;
        writes[slot].descriptorCount = 1;
        writes[slot].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[slot].pImageInfo = &images[slot];
    }
    vkUpdateDescriptorSets(ctx.device, SODIUM_SHADER_TEXTURE_SLOTS, writes, 0, NULL);
    shader->textureStamp[frame] = ctx.textureRevision;
}

void SodiumEndDrawing(void) {
    if (!ctx.initialized || !ctx.frameActive) {
        return;
    }
    if (!sodium_check_thread()) {
        return;
    }
    ctx.frameActive = 0;
    if (!ctx.acquired) {
        return;
    }
    if (ctx.batchOverflowed) {
        fprintf(stderr, "sodium: draw batch limit reached, some shapes were dropped\n");
    }

    VkDeviceSize screenshotSize = 0;
    if (ctx.screenshotRequested) {
        SDL_PixelFormat screenshotFormat = SDL_PIXELFORMAT_UNKNOWN;
        int screenshotBytesPerPixel = 0;
        if (!sodium_screenshot_format(ctx.swapchainFormat, &screenshotFormat,
                                      &screenshotBytesPerPixel)) {
            sodium_set_error("unsupported screenshot format");
            ctx.screenshotRequested = 0;
        } else {
            screenshotSize = (VkDeviceSize)ctx.extent.width * ctx.extent.height *
                             (VkDeviceSize)screenshotBytesPerPixel;
            if (!sodium_create_buffer(screenshotSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                      &ctx.screenshotBuffer, &ctx.screenshotMemory)) {
                ctx.screenshotRequested = 0;
            }
        }
    }

    const VkCommandBuffer commandBuffer = ctx.commandBuffers[ctx.currentFrame];
    ctx.drawCalls = 0;
    vkResetCommandBuffer(commandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    VkResult result = vkBeginCommandBuffer(commandBuffer, &beginInfo);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkBeginCommandBuffer", result);
        ctx.running = 0;
        return;
    }

    const VkDescriptorPool computePool = ctx.computePools[ctx.currentFrame];
    for (uint32_t index = 0; index < ctx.computeDispatchCount; index++) {
        if (!sodium_record_compute_dispatch(commandBuffer, &ctx.computeDispatches[index],
                                            computePool)) {
            break;
        }
        sodium_compute_barrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                               VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);
    }
    if (ctx.computeDispatchCount > 0) {
        sodium_record_compute_barrier(commandBuffer);
    }

    for (uint32_t passIndex = 0; passIndex < ctx.passCount; passIndex++) {
        const SodiumPass* pass = &ctx.passes[passIndex];
        const uint32_t firstRange = pass->firstRange;
        const uint32_t lastRange =
            passIndex + 1 < ctx.passCount ? ctx.passes[passIndex + 1].firstRange : ctx.rangeCount;
        const int isSwapchain = pass->targetId == 0;
        if (!isSwapchain) {
            if (pass->targetId > ctx.textureCapacity) {
                continue;
            }
            const SodiumTextureData* candidate = &ctx.textures[pass->targetId - 1];
            if (!candidate->used || candidate->destroyPending) {
                continue;
            }
        }
        SodiumTextureData* target =
            isSwapchain ? NULL : &ctx.textures[pass->targetId - 1];
        const int depthTexture = target != NULL && target->depthTextureId != 0;
        const uint32_t passSamples =
            isSwapchain ? ctx.sampleCount : (target->samples > 0 ? target->samples : 1u);
        const int useMSAA =
            passSamples > 1 && !depthTexture &&
            (isSwapchain || target->layoutId == SODIUM_LAYOUT_SWAPCHAIN);
        const uint32_t sampleClass = useMSAA ? sodium_sample_class_for_count(passSamples) : 0u;
        const int passLayout = isSwapchain ? SODIUM_LAYOUT_SWAPCHAIN : target->layoutId;

        VkImage image;
        VkImageView view;
        VkImage depthImage;
        VkImageView depthView;
        if (isSwapchain) {
            image = ctx.images[ctx.imageIndex];
            view = ctx.views[ctx.imageIndex];
            depthImage = ctx.depthImage;
            depthView = ctx.depthView;
        } else {
            image = target->image;
            view = target->view;
            if (depthTexture) {
                const SodiumTextureData* depth = &ctx.textures[target->depthTextureId - 1u];
                depthImage = depth->image;
                depthView = depth->view;
            } else {
                depthImage = target->depthImage;
                depthView = target->depthView;
            }
        }

        VkImageMemoryBarrier barrier = {0};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.layerCount = 1;

        if (isSwapchain) {
            if (passIndex == 0) {
                barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                     VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0,
                                     NULL, 1, &barrier);
                if (ctx.sampleCount > 1) {
                    sodium_cmd_image_barrier(
                        commandBuffer, ctx.msaaImage, VK_IMAGE_LAYOUT_UNDEFINED,
                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0,
                        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
                }
            }
        } else {
            barrier.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
            barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                 VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0,
                                 NULL, 1, &barrier);
            if (useMSAA) {
                const int msaaInitialized = target->msaaInitialized;
                sodium_cmd_image_barrier(
                    commandBuffer, target->msaaImage,
                    msaaInitialized ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                    : VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    msaaInitialized ? VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT : 0,
                    VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                    msaaInitialized ? VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                                    : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
                target->msaaInitialized = 1;
            }
            if (target->colorTextureId != 0) {
                sodium_cmd_image_barrier(
                    commandBuffer, ctx.textures[target->colorTextureId - 1u].image,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
                    VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
            }
        }

        VkImageLayout depthOldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkAccessFlags depthSourceAccess = 0;
        VkPipelineStageFlags depthSourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        if (depthTexture && target->depthInitialized) {
            depthOldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            depthSourceAccess = VK_ACCESS_SHADER_READ_BIT;
            depthSourceStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        } else if (!depthTexture &&
                   (isSwapchain ? ctx.swapchainDepthInitialized : target->depthInitialized)) {
            depthOldLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            depthSourceAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            depthSourceStage = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        }
        sodium_cmd_aspect_barrier(commandBuffer, depthImage, depthOldLayout,
                                  VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, depthSourceAccess,
                                  VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                                  depthSourceStage,
                                  VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
                                  VK_IMAGE_ASPECT_DEPTH_BIT);
        if (isSwapchain) {
            ctx.swapchainDepthInitialized = 1;
        } else if (!depthTexture) {
            target->depthInitialized = 1;
        }

        const int targetColorCount = isSwapchain ? 1 : (target->colorCount > 0 ? target->colorCount : 1);
        VkRenderingAttachmentInfo colorAttachments[2] = {{0}};
        for (int colorIndex = 0; colorIndex < targetColorCount; colorIndex++) {
            VkRenderingAttachmentInfo* attachment = &colorAttachments[colorIndex];
            attachment->sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            if (colorIndex == 0) {
                attachment->imageView =
                    useMSAA ? (isSwapchain ? ctx.msaaView : target->msaaView) : view;
            } else {
                const SodiumTextureData* extra = &ctx.textures[target->colorTextureId - 1u];
                attachment->imageView = extra->view;
            }
            attachment->imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            attachment->loadOp =
                pass->clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
            attachment->storeOp = useMSAA && isSwapchain
                                      ? VK_ATTACHMENT_STORE_OP_DONT_CARE
                                      : VK_ATTACHMENT_STORE_OP_STORE;
            attachment->clearValue.color =
                colorIndex == 0 ? pass->clearColor : pass->clearColor1;
            if (useMSAA && colorIndex == 0) {
                attachment->resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
                attachment->resolveImageView = view;
                attachment->resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            }
        }

        VkViewport viewport = {0};
        viewport.width = (float)pass->extent.width;
        viewport.height = (float)pass->extent.height;
        viewport.maxDepth = 1.0f;

        VkRenderingAttachmentInfo depthAttachment = {0};
        depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depthAttachment.imageView = depthView;
        depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depthAttachment.loadOp =
            pass->clearDepth ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
        depthAttachment.storeOp = (!isSwapchain || depthTexture)
                                      ? VK_ATTACHMENT_STORE_OP_STORE
                                      : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.clearValue.depthStencil.depth = pass->depthValue;
        depthAttachment.clearValue.depthStencil.stencil = 0;

        VkRenderingInfo renderingInfo = {0};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea.extent = pass->extent;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = (uint32_t)targetColorCount;
        renderingInfo.pColorAttachments = colorAttachments;
        renderingInfo.pDepthAttachment = &depthAttachment;

        vkCmdBeginRendering(commandBuffer, &renderingInfo);
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        int lightSetBound = 0;
        int instanceSetBound = 0;
        int boundDepthTest = -1;
        int boundDepthWrite = -1;
        int boundCullMode = -1;
        VkPipeline boundPipeline = VK_NULL_HANDLE;
        VkPipelineLayout boundPushLayout = VK_NULL_HANDLE;
        unsigned char boundPush[SODIUM_PUSH_CONSTANT_SIZE];
        uint32_t boundPushSize = 0;
        VkDescriptorSet boundTextureSet = VK_NULL_HANDLE;
        VkDescriptorSet boundExtraSet = VK_NULL_HANDLE;
        VkRect2D boundScissor = {0};
        int scissorBound = 0;
        struct {
            float screen[2];
            float padding[2];
            float values[SODIUM_SHADER_UNIFORMS][4];
        } push2D;
        SodiumPush3D push3D;
        memset(&push2D, 0, sizeof push2D);
        memset(&push3D, 0, sizeof push3D);

        for (uint32_t index = firstRange; index < lastRange; index++) {
            const SodiumRange* range = &ctx.ranges[index];
            if (range->vertexCount == 0 && range->kind != SODIUM_RANGE_3D_MESH) {
                continue;
            }
            const int is3DRange =
                range->kind != SODIUM_RANGE_2D && range->kind != SODIUM_RANGE_2D_INSTANCED;
            if (is3DRange && !lightSetBound) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        ctx.pipelineLayout, 1, 1,
                                        &ctx.lightSets[ctx.currentFrame], 0, NULL);
                lightSetBound = 1;
            }
            if ((is3DRange || range->kind == SODIUM_RANGE_2D_INSTANCED) && !instanceSetBound) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        ctx.pipelineLayout, 3, 1,
                                        &ctx.instanceSets[ctx.currentFrame], 0, NULL);
                instanceSetBound = 1;
            }

            const SodiumVertexStream* stream;
            VkDeviceSize chunkBytes;
            VkPipeline pipeline;
            const void* pushData;
            uint32_t pushSize;
            if (range->kind == SODIUM_RANGE_2D || range->kind == SODIUM_RANGE_2D_INSTANCED) {
                if (range->kind == SODIUM_RANGE_2D_INSTANCED) {
                    pipeline = ctx.pipelines2DInstanced[passLayout][sampleClass]
                                                       [range->blendMode];
                } else {
                    pipeline =
                        range->shaderId == 0
                            ? ctx.pipelines[passLayout][sampleClass][range->blendMode]
                            : ctx.shaders[range->shaderId - 1]
                                  .pipelines[passLayout][sampleClass][range->blendMode];
                }
                push2D.screen[0] = (float)pass->extent.width;
                push2D.screen[1] = (float)pass->extent.height;
                memcpy(push2D.values, range->uniforms, sizeof push2D.values);
                pushData = &push2D;
                pushSize = (uint32_t)sizeof push2D;
                stream = &ctx.stream2D;
                chunkBytes = sizeof(SodiumVertex) * SODIUM_CHUNK_VERTICES;
            } else {
                if (range->kind == SODIUM_RANGE_3D_MESH) {
                    pipeline = ctx.shaders[range->shaderId - 1]
                                   .meshPipelines[passLayout][sampleClass][range->blendMode];
                } else {
                    const uint32_t topology = range->kind == SODIUM_RANGE_3D_LINES
                                                  ? SODIUM_3D_TOPOLOGY_LINES
                                                  : SODIUM_3D_TOPOLOGY_TRIANGLES;
                    pipeline = range->shaderId == 0
                                   ? ctx.pipelines3D[passLayout][sampleClass]
                                                    [range->blendMode][topology]
                                   : ctx.shaders[range->shaderId - 1]
                                         .pipelines3D[passLayout][sampleClass]
                                                     [range->blendMode][topology];
                }
                const SodiumScene3D* scene = &ctx.scenes3D[range->scene];
                memcpy(push3D.viewProjection, scene->viewProjection,
                       sizeof push3D.viewProjection);
                memcpy(push3D.cameraPosition, scene->camera, sizeof push3D.cameraPosition);
                push3D.specular[0] = range->specular[0];
                push3D.specular[1] = range->specular[1];
                push3D.specular[2] = range->specular[2];
                push3D.specular[3] = 0.0f;
                push3D.params[0] = range->shininess;
                push3D.params[1] = 0.0f;
                push3D.params[2] = range->shaderId == 0 ? range->normalScale : 0.0f;
                push3D.params[3] = 0.0f;
                if (range->shaderId != 0) {
                    memcpy(push3D.values, range->uniforms[0], sizeof push3D.values);
                } else {
                    memset(push3D.values, 0, sizeof push3D.values);
                }
                pushData = &push3D;
                pushSize = (uint32_t)sizeof push3D;
                stream = &ctx.stream3D;
                chunkBytes = sizeof(SodiumVertex3D) * SODIUM_CHUNK_VERTICES;
            }
            if (pipeline != boundPipeline) {
                vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
                boundPipeline = pipeline;
            }

            if (is3DRange) {
                if (range->depthTest != boundDepthTest) {
                    vkCmdSetDepthTestEnable(commandBuffer,
                                            range->depthTest ? VK_TRUE : VK_FALSE);
                    boundDepthTest = range->depthTest;
                }
                if (range->depthWrite != boundDepthWrite) {
                    vkCmdSetDepthWriteEnable(commandBuffer,
                                             range->depthWrite ? VK_TRUE : VK_FALSE);
                    boundDepthWrite = range->depthWrite;
                }
                if (range->cullMode != boundCullMode) {
                    VkCullModeFlags cull = VK_CULL_MODE_NONE;
                    if (range->cullMode == SODIUM_CULL_FRONT) {
                        cull = VK_CULL_MODE_FRONT_BIT;
                    } else if (range->cullMode == SODIUM_CULL_BACK) {
                        cull = VK_CULL_MODE_BACK_BIT;
                    }
                    vkCmdSetCullMode(commandBuffer, cull);
                    boundCullMode = range->cullMode;
                }
            }

            VkShaderStageFlags pushStages = VK_SHADER_STAGE_VERTEX_BIT |
                                            VK_SHADER_STAGE_FRAGMENT_BIT;
            VkPipelineLayout pushLayout = ctx.pipelineLayout;
            if (range->kind == SODIUM_RANGE_3D_MESH) {
                pushStages |= VK_SHADER_STAGE_MESH_BIT_EXT;
                pushLayout = ctx.meshPipelineLayout;
            }
            if (pushLayout != boundPushLayout || pushSize != boundPushSize ||
                memcmp(boundPush, pushData, pushSize) != 0) {
                vkCmdPushConstants(commandBuffer, pushLayout, pushStages, 0, pushSize,
                                   pushData);
                memcpy(boundPush, pushData, pushSize);
                boundPushLayout = pushLayout;
                boundPushSize = pushSize;
            }

            if (!scissorBound || !sodium_scissor_equal(boundScissor, range->scissor)) {
                vkCmdSetScissor(commandBuffer, 0, 1, &range->scissor);
                boundScissor = range->scissor;
                scissorBound = 1;
            }
            const SodiumTextureData* texture = &ctx.textures[range->textureId - 1];
            if (texture->descriptorSet != boundTextureSet) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        ctx.pipelineLayout, 0, 1, &texture->descriptorSet, 0,
                                        NULL);
                boundTextureSet = texture->descriptorSet;
            }
            VkDescriptorSet extraSet = VK_NULL_HANDLE;
            if (range->shaderId != 0) {
                SodiumShaderData* shader = &ctx.shaders[range->shaderId - 1];
                sodium_refresh_shader_textures(shader);
                extraSet = shader->textureSets[ctx.currentFrame];
            } else if (is3DRange) {
                SodiumTextureData* normal = &ctx.textures[range->normalTextureId - 1];
                if (!sodium_ensure_texture_extra_set(normal)) {
                    continue;
                }
                extraSet = normal->extraSet;
            }
            if (extraSet != VK_NULL_HANDLE && extraSet != boundExtraSet) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        ctx.pipelineLayout, 2, 1, &extraSet, 0, NULL);
                boundExtraSet = extraSet;
            }

            uint32_t first = range->firstVertex;
            uint32_t remaining = range->vertexCount;
            if (range->kind == SODIUM_RANGE_3D_MESH) {
                ctx.cmdDrawMeshTasks(commandBuffer, range->meshGroups[0], range->meshGroups[1],
                                     range->meshGroups[2]);
                ctx.drawCalls++;
            } else if (range->vertexBuffer != VK_NULL_HANDLE) {
                const VkDeviceSize offset = 0;
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &range->vertexBuffer, &offset);
                vkCmdDraw(commandBuffer, range->vertexCount, range->instanceCount, 0,
                          range->firstInstance);
                ctx.drawCalls++;
                remaining = 0;
            }
            while (remaining > 0) {
                const uint32_t chunk = first / SODIUM_CHUNK_VERTICES;
                const uint32_t inChunk = first % SODIUM_CHUNK_VERTICES;
                uint32_t count = SODIUM_CHUNK_VERTICES - inChunk;
                if (count > remaining) {
                    count = remaining;
                }
                const VkDeviceSize offset = (VkDeviceSize)chunk * chunkBytes;
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &stream->buffers[ctx.currentFrame],
                                       &offset);
                vkCmdDraw(commandBuffer, count, range->instanceCount, inChunk,
                          range->firstInstance);
                ctx.drawCalls++;
                first += count;
                remaining -= count;
            }
        }
        vkCmdEndRendering(commandBuffer);

        if (depthTexture) {
            const SodiumTextureData* depth = &ctx.textures[target->depthTextureId - 1u];
            sodium_cmd_aspect_barrier(
                commandBuffer, depth->image, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
            target->depthInitialized = 1;
        }

        if (!isSwapchain) {
            barrier = (VkImageMemoryBarrier){0};
            barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image;
            barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.subresourceRange.levelCount = 1;
            barrier.subresourceRange.layerCount = 1;
            barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                                 VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1,
                                 &barrier);
            if (target->colorTextureId != 0) {
                sodium_cmd_image_barrier(
                    commandBuffer, ctx.textures[target->colorTextureId - 1u].image,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
            }
        }
    }
    ctx.lastDrawCalls = ctx.drawCalls;

    if (ctx.screenshotRequested && ctx.screenshotBuffer != VK_NULL_HANDLE) {
        VkImageMemoryBarrier toTransfer = {0};
        toTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toTransfer.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        toTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toTransfer.image = ctx.images[ctx.imageIndex];
        toTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        toTransfer.subresourceRange.levelCount = 1;
        toTransfer.subresourceRange.layerCount = 1;
        toTransfer.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        toTransfer.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1,
                             &toTransfer);

        VkBufferImageCopy copy = {0};
        copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.imageSubresource.layerCount = 1;
        copy.imageExtent.width = ctx.extent.width;
        copy.imageExtent.height = ctx.extent.height;
        copy.imageExtent.depth = 1;
        vkCmdCopyImageToBuffer(commandBuffer, ctx.images[ctx.imageIndex],
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, ctx.screenshotBuffer, 1,
                               &copy);

        VkImageMemoryBarrier toPresent = {0};
        toPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toPresent.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        toPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        toPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresent.image = ctx.images[ctx.imageIndex];
        toPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        toPresent.subresourceRange.levelCount = 1;
        toPresent.subresourceRange.layerCount = 1;
        toPresent.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1,
                             &toPresent);
    } else {
        VkImageMemoryBarrier toPresent = {0};
        toPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toPresent.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        toPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresent.image = ctx.images[ctx.imageIndex];
        toPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        toPresent.subresourceRange.levelCount = 1;
        toPresent.subresourceRange.layerCount = 1;
        toPresent.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                             VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1,
                             &toPresent);
    }

    result = vkEndCommandBuffer(commandBuffer);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkEndCommandBuffer", result);
        ctx.running = 0;
        return;
    }

    result = vkResetFences(ctx.device, 1, &ctx.fences[ctx.currentFrame]);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkResetFences", result);
        ctx.running = 0;
        return;
    }
    const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submitInfo = {0};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &ctx.imageAvailable[ctx.currentFrame];
    submitInfo.pWaitDstStageMask = &waitStage;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &ctx.renderFinished[ctx.imageIndex];
    result = vkQueueSubmit(ctx.queue, 1, &submitInfo, ctx.fences[ctx.currentFrame]);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkQueueSubmit", result);
        ctx.running = 0;
        return;
    }

    VkPresentInfoKHR presentInfo = {0};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &ctx.renderFinished[ctx.imageIndex];
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &ctx.swapchain;
    presentInfo.pImageIndices = &ctx.imageIndex;
    result = vkQueuePresentKHR(ctx.queue, &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        ctx.resizeRequested = 1;
    } else if (result == VK_ERROR_SURFACE_LOST_KHR) {
        if (!sodium_recover_surface()) {
            ctx.running = 0;
        }
        return;
    } else if (result != VK_SUCCESS) {
        sodium_vk_fail("vkQueuePresentKHR", result);
        ctx.running = 0;
        return;
    }

    ctx.currentFrame = (ctx.currentFrame + 1) % SODIUM_FRAMES_IN_FLIGHT;
    sodium_apply_pending_reloads();

    if (ctx.screenshotRequested) {
        vkQueueWaitIdle(ctx.queue);
        (void)sodium_save_screenshot(screenshotSize);
    }

    if (ctx.targetFPS > 0) {
        /* framePacingNs is the time this frame should finish. It advances by one
           period per frame, so waits do not drift. When the app falls behind by
           a whole period, resync to now instead of accumulating debt. */
        const uint64_t frameNs = 1000000000ull / (uint64_t)ctx.targetFPS;
        const uint64_t now = SDL_GetTicksNS();
        if (ctx.framePacingNs == 0 || now >= ctx.framePacingNs + frameNs) {
            ctx.framePacingNs = now + frameNs;
        }
        if (ctx.framePacingNs > now) {
            SDL_DelayPrecise(ctx.framePacingNs - now);
        }
        ctx.framePacingNs += frameNs;
    }
}

void SodiumDrawTriangle(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, SodiumColor color) {
    if (!isfinite(a.x) || !isfinite(a.y) || !isfinite(b.x) || !isfinite(b.y) ||
        !isfinite(c.x) || !isfinite(c.y)) {
        return;
    }
    sodium_push_triangle(a, b, c, color);
}

void SodiumDrawTrianglePro(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, SodiumVec2 origin,
                           float rotation, SodiumColor color) {
    if (!isfinite(a.x) || !isfinite(a.y) || !isfinite(b.x) || !isfinite(b.y) ||
        !isfinite(c.x) || !isfinite(c.y) || !isfinite(origin.x) || !isfinite(origin.y) ||
        !isfinite(rotation)) {
        return;
    }
    sodium_push_triangle(sodium_rotate_point(a, origin, rotation),
                         sodium_rotate_point(b, origin, rotation),
                         sodium_rotate_point(c, origin, rotation), color);
}

void SodiumDrawRectangle(float x, float y, float width, float height, SodiumColor color) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height)) {
        return;
    }
    if (width < 0.0f) {
        x += width;
        width = -width;
    }
    if (height < 0.0f) {
        y += height;
        height = -height;
    }
    if (!(width > 0.0f) || !(height > 0.0f)) {
        return;
    }
    const SodiumVec2 corners[4] = {
        {x, y}, {x + width, y}, {x + width, y + height}, {x, y + height}};
    sodium_push_quad(corners, color);
}

void SodiumDrawRectanglePro(float x, float y, float width, float height, SodiumVec2 origin,
                            float rotation, SodiumColor color) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) ||
        !isfinite(origin.x) || !isfinite(origin.y) || !isfinite(rotation)) {
        return;
    }
    if (width < 0.0f) {
        x += width;
        width = -width;
    }
    if (height < 0.0f) {
        y += height;
        height = -height;
    }
    if (!(width > 0.0f) || !(height > 0.0f)) {
        return;
    }
    const SodiumVec2 pivot = {x + origin.x, y + origin.y};
    SodiumVec2 corners[4] = {
        {x, y}, {x + width, y}, {x + width, y + height}, {x, y + height}};
    for (int index = 0; index < 4; index++) {
        corners[index] = sodium_rotate_point(corners[index], pivot, rotation);
    }
    sodium_push_quad(corners, color);
}

void SodiumDrawCircle(float centerX, float centerY, float radius, SodiumColor color) {
    if (!(radius > 0.0f) || !isfinite(radius) || !isfinite(centerX) || !isfinite(centerY)) {
        return;
    }
    SodiumVertex* vertices = sodium_allocate_vertices(SODIUM_CIRCLE_SEGMENTS * 3, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (uint32_t segment = 0; segment < SODIUM_CIRCLE_SEGMENTS; segment++) {
        const uint32_t step0 = (segment * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS;
        const uint32_t step1 =
            ((segment + 1) * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS % SODIUM_ANGLE_STEPS;
        SodiumVertex* triangle = &vertices[segment * 3];
        triangle[0] = sodium_make_vertex(centerX, centerY, color);
        triangle[1] = sodium_make_vertex(centerX + sodium_cos_table[step0] * radius,
                                         centerY + sodium_sin_table[step0] * radius, color);
        triangle[2] = sodium_make_vertex(centerX + sodium_cos_table[step1] * radius,
                                         centerY + sodium_sin_table[step1] * radius, color);
    }
}

void SodiumDrawLine(float x1, float y1, float x2, float y2, float thickness, SodiumColor color) {
    if (!isfinite(x1) || !isfinite(y1) || !isfinite(x2) || !isfinite(y2) ||
        !isfinite(thickness) || !(thickness > 0.0f)) {
        return;
    }
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    const float length = sqrtf(dx * dx + dy * dy);
    if (length <= SODIUM_MIN_LENGTH || thickness <= 0.0f) {
        return;
    }
    const float halfThickness = thickness * 0.5f;
    const float offsetX = -dy / length * halfThickness;
    const float offsetY = dx / length * halfThickness;

    SodiumVertex* vertices = sodium_allocate_vertices(6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex(x1 + offsetX, y1 + offsetY, color);
    vertices[1] = sodium_make_vertex(x2 + offsetX, y2 + offsetY, color);
    vertices[2] = sodium_make_vertex(x2 - offsetX, y2 - offsetY, color);
    vertices[3] = sodium_make_vertex(x1 + offsetX, y1 + offsetY, color);
    vertices[4] = sodium_make_vertex(x2 - offsetX, y2 - offsetY, color);
    vertices[5] = sodium_make_vertex(x1 - offsetX, y1 - offsetY, color);
}

static void sodium_push_texture_quad(uint32_t textureId, float x, float y, float width,
                                     float height, float u0, float v0, float u1, float v1,
                                     SodiumColor tint) {
    SodiumVertex* vertices = sodium_allocate_vertices(6, textureId);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex_uv(x, y, u0, v0, tint);
    vertices[1] = sodium_make_vertex_uv(x + width, y, u1, v0, tint);
    vertices[2] = sodium_make_vertex_uv(x + width, y + height, u1, v1, tint);
    vertices[3] = sodium_make_vertex_uv(x, y, u0, v0, tint);
    vertices[4] = sodium_make_vertex_uv(x + width, y + height, u1, v1, tint);
    vertices[5] = sodium_make_vertex_uv(x, y + height, u0, v1, tint);
}

static SodiumTexture sodium_load_texture_file_format(const char* fileName, VkFormat format) {
    SodiumTexture empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || !fileName) {
        return empty;
    }
    SDL_Surface* surface = IMG_Load(fileName);
    if (!surface) {
        sodium_set_sdl_error("IMG_Load");
        return empty;
    }
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (!converted) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        return empty;
    }
    const SodiumTexture texture = sodium_create_texture_format(
        (const unsigned char*)converted->pixels, (uint32_t)converted->w,
        (uint32_t)converted->h, (uint32_t)converted->pitch, format);
    SDL_DestroySurface(converted);
    return texture;
}

SodiumTexture SodiumLoadTexture(const char* fileName) {
    return sodium_load_texture_file_format(fileName, VK_FORMAT_R8G8B8A8_SRGB);
}

static SodiumTexture sodium_load_texture_from_encoded_format(const unsigned char* data,
                                                             size_t size, VkFormat format) {
    SodiumTexture empty;
    empty.id = 0;
    SDL_IOStream* stream = SDL_IOFromConstMem(data, size);
    if (stream == NULL) {
        sodium_set_sdl_error("SDL_IOFromConstMem");
        return empty;
    }
    SDL_Surface* surface = IMG_Load_IO(stream, true);
    if (surface == NULL) {
        sodium_set_sdl_error("IMG_Load_IO");
        return empty;
    }
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (converted == NULL) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        return empty;
    }
    const SodiumTexture texture = sodium_create_texture_format(
        (const unsigned char*)converted->pixels, (uint32_t)converted->w,
        (uint32_t)converted->h, (uint32_t)converted->pitch, format);
    SDL_DestroySurface(converted);
    return texture;
}

SodiumTexture SodiumLoadTextureFromMemory(const unsigned char* pixels, int width, int height) {
    SodiumTexture empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread()) {
        return empty;
    }
    if (!pixels || width <= 0 || height <= 0 || (uint64_t)width * 4u > UINT32_MAX) {
        sodium_set_error("invalid texture data");
        return empty;
    }
    return sodium_create_texture(pixels, (uint32_t)width, (uint32_t)height, (uint32_t)width * 4);
}

static int sodium_image_valid(const SodiumImage* image) {
    return image != NULL && image->pixels != NULL && image->width > 0 && image->height > 0;
}

static int sodium_image_alloc_size(int width, int height, size_t* size) {
    if (width <= 0 || height <= 0 ||
        (uint64_t)width * (uint64_t)height > SIZE_MAX / 4u) {
        return 0;
    }
    *size = (size_t)width * (size_t)height * 4u;
    return 1;
}

static SodiumImage sodium_image_from_surface(SDL_Surface* converted) {
    SodiumImage image;
    image.pixels = NULL;
    image.width = 0;
    image.height = 0;
    if (converted == NULL) {
        return image;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(converted->w, converted->h, &size)) {
        sodium_set_error("image is too large");
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    const size_t rowBytes = (size_t)converted->w * 4u;
    const unsigned char* source = converted->pixels;
    for (int row = 0; row < converted->h; row++) {
        memcpy(pixels + (size_t)row * rowBytes, source + (size_t)row * converted->pitch,
               rowBytes);
    }
    image.pixels = pixels;
    image.width = converted->w;
    image.height = converted->h;
    return image;
}

SodiumImage SodiumLoadImage(const char* fileName) {
    SodiumImage image;
    image.pixels = NULL;
    image.width = 0;
    image.height = 0;
    if (fileName == NULL) {
        sodium_set_error("invalid image file");
        return image;
    }
    SDL_Surface* surface = IMG_Load(fileName);
    if (surface == NULL) {
        sodium_set_sdl_error("IMG_Load");
        return image;
    }
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (converted == NULL) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        return image;
    }
    image = sodium_image_from_surface(converted);
    SDL_DestroySurface(converted);
    return image;
}

void SodiumUnloadImage(SodiumImage* image) {
    if (image == NULL) {
        return;
    }
    free(image->pixels);
    image->pixels = NULL;
    image->width = 0;
    image->height = 0;
}

int SodiumResizeImage(SodiumImage* image, int width, int height) {
    if (!sodium_image_valid(image) || width <= 0 || height <= 0) {
        return 0;
    }
    if (image->width == width && image->height == height) {
        return 1;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return 0;
    }
    unsigned char* target = malloc(size);
    if (target == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }

    const int sourceWidth = image->width;
    const int sourceHeight = image->height;
    const float scaleX = (float)sourceWidth / (float)width;
    const float scaleY = (float)sourceHeight / (float)height;
    for (int y = 0; y < height; y++) {
        float sourceY = ((float)y + 0.5f) * scaleY - 0.5f;
        if (sourceY < 0.0f) {
            sourceY = 0.0f;
        }
        int y0 = (int)sourceY;
        if (y0 >= sourceHeight) {
            y0 = sourceHeight - 1;
        }
        const int y1 = y0 + 1 < sourceHeight ? y0 + 1 : sourceHeight - 1;
        const float fractionY = sourceY - (float)y0;
        for (int x = 0; x < width; x++) {
            float sourceX = ((float)x + 0.5f) * scaleX - 0.5f;
            if (sourceX < 0.0f) {
                sourceX = 0.0f;
            }
            int x0 = (int)sourceX;
            if (x0 >= sourceWidth) {
                x0 = sourceWidth - 1;
            }
            const int x1 = x0 + 1 < sourceWidth ? x0 + 1 : sourceWidth - 1;
            const float fractionX = sourceX - (float)x0;
            const unsigned char* topLeft = image->pixels + ((size_t)y0 * sourceWidth + x0) * 4;
            const unsigned char* topRight = image->pixels + ((size_t)y0 * sourceWidth + x1) * 4;
            const unsigned char* bottomLeft =
                image->pixels + ((size_t)y1 * sourceWidth + x0) * 4;
            const unsigned char* bottomRight =
                image->pixels + ((size_t)y1 * sourceWidth + x1) * 4;
            unsigned char* pixel = target + ((size_t)y * width + x) * 4;
            for (int channel = 0; channel < 4; channel++) {
                const float top =
                    (float)topLeft[channel] +
                    ((float)topRight[channel] - (float)topLeft[channel]) * fractionX;
                const float bottom =
                    (float)bottomLeft[channel] +
                    ((float)bottomRight[channel] - (float)bottomLeft[channel]) * fractionX;
                const float value = top + (bottom - top) * fractionY;
                pixel[channel] = (unsigned char)(value + 0.5f);
            }
        }
    }
    free(image->pixels);
    image->pixels = target;
    image->width = width;
    image->height = height;
    return 1;
}

int SodiumCropImage(SodiumImage* image, int x, int y, int width, int height) {
    if (!sodium_image_valid(image) || x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x > image->width - width || y > image->height - height) {
        return 0;
    }
    if (x == 0 && y == 0 && width == image->width && height == image->height) {
        return 1;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return 0;
    }
    unsigned char* target = malloc(size);
    if (target == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }
    const size_t rowBytes = (size_t)width * 4u;
    for (int row = 0; row < height; row++) {
        const unsigned char* source =
            image->pixels + ((size_t)(y + row) * image->width + x) * 4u;
        memcpy(target + (size_t)row * rowBytes, source, rowBytes);
    }
    free(image->pixels);
    image->pixels = target;
    image->width = width;
    image->height = height;
    return 1;
}

int SodiumFlipImage(SodiumImage* image, int horizontal, int vertical) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    if (horizontal == 0 && vertical == 0) {
        return 1;
    }
    if (vertical) {
        for (int y = 0; y < image->height / 2; y++) {
            unsigned char* top = image->pixels + (size_t)y * image->width * 4u;
            unsigned char* bottom =
                image->pixels + (size_t)(image->height - 1 - y) * image->width * 4u;
            for (int x = 0; x < image->width * 4; x++) {
                const unsigned char value = top[x];
                top[x] = bottom[x];
                bottom[x] = value;
            }
        }
    }
    if (horizontal) {
        for (int y = 0; y < image->height; y++) {
            unsigned char* row = image->pixels + (size_t)y * image->width * 4u;
            for (int x = 0; x < image->width / 2; x++) {
                unsigned char* left = row + (size_t)x * 4u;
                unsigned char* right = row + (size_t)(image->width - 1 - x) * 4u;
                for (int channel = 0; channel < 4; channel++) {
                    const unsigned char value = left[channel];
                    left[channel] = right[channel];
                    right[channel] = value;
                }
            }
        }
    }
    return 1;
}

int SodiumRotateImage(SodiumImage* image, int degrees) {
    if (!sodium_image_valid(image) || (degrees != 90 && degrees != 180 && degrees != 270)) {
        return 0;
    }
    const int width = image->width;
    const int height = image->height;
    if (degrees == 180) {
        const size_t count = (size_t)width * (size_t)height;
        for (size_t index = 0; index < count / 2; index++) {
            unsigned char* left = image->pixels + index * 4u;
            unsigned char* right = image->pixels + (count - 1 - index) * 4u;
            for (int channel = 0; channel < 4; channel++) {
                const unsigned char value = left[channel];
                left[channel] = right[channel];
                right[channel] = value;
            }
        }
        return 1;
    }
    const int newWidth = height;
    const int newHeight = width;
    size_t size = 0;
    if (!sodium_image_alloc_size(newWidth, newHeight, &size)) {
        return 0;
    }
    unsigned char* target = malloc(size);
    if (target == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int targetX = degrees == 90 ? height - 1 - y : y;
            const int targetY = degrees == 90 ? x : width - 1 - x;
            memcpy(target + ((size_t)targetY * newWidth + targetX) * 4u,
                   image->pixels + ((size_t)y * width + x) * 4u, 4u);
        }
    }
    free(image->pixels);
    image->pixels = target;
    image->width = newWidth;
    image->height = newHeight;
    return 1;
}

int SodiumTintImage(SodiumImage* image, SodiumColor tint) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height * 4u;
    const unsigned char channels[4] = {tint.r, tint.g, tint.b, tint.a};
    for (size_t index = 0; index < count; index += 4u) {
        for (int channel = 0; channel < 4; channel++) {
            image->pixels[index + (size_t)channel] =
                (unsigned char)(((unsigned int)image->pixels[index + (size_t)channel] *
                                     channels[channel] +
                                 127u) /
                                255u);
        }
    }
    return 1;
}

static int sodium_image_pixel_index(const SodiumImage* image, int x, int y, size_t* index) {
    if (!sodium_image_valid(image) || x < 0 || y < 0 || x >= image->width || y >= image->height) {
        return 0;
    }
    *index = ((size_t)y * (size_t)image->width + (size_t)x) * 4u;
    return 1;
}

void SodiumImageDrawPixel(SodiumImage* image, int x, int y, SodiumColor color) {
    size_t index = 0;
    if (!sodium_image_pixel_index(image, x, y, &index)) {
        return;
    }
    image->pixels[index + 0u] = color.r;
    image->pixels[index + 1u] = color.g;
    image->pixels[index + 2u] = color.b;
    image->pixels[index + 3u] = color.a;
}

void SodiumImageDrawLine(SodiumImage* image, int startX, int startY, int endX, int endY,
                         SodiumColor color) {
    if (!sodium_image_valid(image)) {
        return;
    }
    const int deltaX = abs(endX - startX);
    const int stepX = startX < endX ? 1 : -1;
    const int deltaY = -abs(endY - startY);
    const int stepY = startY < endY ? 1 : -1;
    int error = deltaX + deltaY;
    for (;;) {
        SodiumImageDrawPixel(image, startX, startY, color);
        if (startX == endX && startY == endY) {
            break;
        }
        const int twice = 2 * error;
        if (twice >= deltaY) {
            error += deltaY;
            startX += stepX;
        }
        if (twice <= deltaX) {
            error += deltaX;
            startY += stepY;
        }
    }
}

void SodiumImageDrawRectangle(SodiumImage* image, int x, int y, int width, int height,
                              SodiumColor color) {
    if (!sodium_image_valid(image)) {
        return;
    }
    int64_t left = x;
    int64_t top = y;
    int64_t right = (int64_t)x + (int64_t)width;
    int64_t bottom = (int64_t)y + (int64_t)height;
    if (right < left) {
        const int64_t swap = left;
        left = right;
        right = swap;
    }
    if (bottom < top) {
        const int64_t swap = top;
        top = bottom;
        bottom = swap;
    }
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right > image->width) {
        right = image->width;
    }
    if (bottom > image->height) {
        bottom = image->height;
    }
    for (int64_t row = top; row < bottom; row++) {
        unsigned char* pixel =
            image->pixels + ((size_t)row * (size_t)image->width + (size_t)left) * 4u;
        for (int64_t column = left; column < right; column++) {
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
            pixel += 4;
        }
    }
}

void SodiumImageDrawCircle(SodiumImage* image, int centerX, int centerY, int radius,
                           SodiumColor color) {
    if (!sodium_image_valid(image) || radius <= 0) {
        return;
    }
    const int64_t radiusSquared = (int64_t)radius * (int64_t)radius;
    int64_t firstRow = (int64_t)centerY - radius;
    int64_t lastRow = (int64_t)centerY + radius;
    if (firstRow < 0) {
        firstRow = 0;
    }
    if (lastRow >= image->height) {
        lastRow = image->height - 1;
    }
    for (int64_t row = firstRow; row <= lastRow; row++) {
        const int64_t offset = row - centerY;
        const int64_t span = (int64_t)sqrt((double)(radiusSquared - offset * offset));
        int64_t startX = (int64_t)centerX - span;
        int64_t endX = (int64_t)centerX + span;
        if (endX < 0 || startX >= image->width) {
            continue;
        }
        if (startX < 0) {
            startX = 0;
        }
        if (endX >= image->width) {
            endX = image->width - 1;
        }
        SodiumImageDrawRectangle(image, (int)startX, (int)row, (int)(endX - startX + 1), 1,
                                 color);
    }
}

int SodiumImageAlphaMask(SodiumImage* image, SodiumImage alphaMask) {
    if (!sodium_image_valid(image) || !sodium_image_valid(&alphaMask) ||
        image->width != alphaMask.width || image->height != alphaMask.height) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height;
    for (size_t index = 0; index < count; index++) {
        const unsigned char* mask = alphaMask.pixels + index * 4u;
        const unsigned int brightness =
            ((unsigned int)mask[0] * 77u + (unsigned int)mask[1] * 150u +
             (unsigned int)mask[2] * 29u) >> 8;
        unsigned char* pixel = image->pixels + index * 4u;
        pixel[3] = (unsigned char)(((unsigned int)pixel[3] * brightness + 127u) / 255u);
    }
    return 1;
}

int SodiumImageAlphaClear(SodiumImage* image, SodiumColor color, float threshold) {
    if (!sodium_image_valid(image) || !isfinite(threshold)) {
        return 0;
    }
    if (threshold < 0.0f) {
        threshold = 0.0f;
    } else if (threshold > 1.0f) {
        threshold = 1.0f;
    }
    const unsigned int limit = (unsigned int)(threshold * 255.0f + 0.5f);
    const size_t count = (size_t)image->width * (size_t)image->height;
    for (size_t index = 0; index < count; index++) {
        unsigned char* pixel = image->pixels + index * 4u;
        if (pixel[3] <= limit) {
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
    return 1;
}

int SodiumImageAlphaPremultiply(SodiumImage* image) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height;
    for (size_t index = 0; index < count; index++) {
        unsigned char* pixel = image->pixels + index * 4u;
        const unsigned int alpha = pixel[3];
        for (size_t channel = 0; channel < 3; channel++) {
            pixel[channel] =
                (unsigned char)(((unsigned int)pixel[channel] * alpha + 127u) / 255u);
        }
    }
    return 1;
}

int SodiumImageColorReplace(SodiumImage* image, SodiumColor color, SodiumColor replace) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height;
    for (size_t index = 0; index < count; index++) {
        unsigned char* pixel = image->pixels + index * 4u;
        if (pixel[0] == color.r && pixel[1] == color.g && pixel[2] == color.b &&
            pixel[3] == color.a) {
            pixel[0] = replace.r;
            pixel[1] = replace.g;
            pixel[2] = replace.b;
            pixel[3] = replace.a;
        }
    }
    return 1;
}

SodiumImage SodiumImageFromImage(SodiumImage image, SodiumRectangle rectangle) {
    SodiumImage empty;
    empty.pixels = NULL;
    empty.width = 0;
    empty.height = 0;
    if (!sodium_image_valid(&image) || !isfinite(rectangle.x) || !isfinite(rectangle.y) ||
        !isfinite(rectangle.width) || !isfinite(rectangle.height) ||
        !(rectangle.width > 0.0f) || !(rectangle.height > 0.0f) ||
        rectangle.x < (float)INT_MIN || rectangle.x > (float)INT_MAX ||
        rectangle.y < (float)INT_MIN || rectangle.y > (float)INT_MAX ||
        rectangle.width > (float)INT_MAX || rectangle.height > (float)INT_MAX) {
        return empty;
    }
    int x = (int)rectangle.x;
    int y = (int)rectangle.y;
    int width = (int)rectangle.width;
    int height = (int)rectangle.height;
    int64_t left = x;
    int64_t top = y;
    int64_t right = (int64_t)x + (int64_t)width;
    int64_t bottom = (int64_t)y + (int64_t)height;
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right > image.width) {
        right = image.width;
    }
    if (bottom > image.height) {
        bottom = image.height;
    }
    if (right <= left || bottom <= top) {
        return empty;
    }
    x = (int)left;
    y = (int)top;
    width = (int)(right - left);
    height = (int)(bottom - top);
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return empty;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return empty;
    }
    const size_t rowBytes = (size_t)width * 4u;
    for (int row = 0; row < height; row++) {
        memcpy(pixels + (size_t)row * rowBytes,
               image.pixels + ((size_t)(y + row) * (size_t)image.width + (size_t)x) * 4u,
               rowBytes);
    }
    SodiumImage result;
    result.pixels = pixels;
    result.width = width;
    result.height = height;
    return result;
}

int SodiumImageResizeNearest(SodiumImage* image, int width, int height) {
    if (!sodium_image_valid(image) || width <= 0 || height <= 0) {
        return 0;
    }
    if (image->width == width && image->height == height) {
        return 1;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return 0;
    }
    unsigned char* target = malloc(size);
    if (target == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }
    for (int y = 0; y < height; y++) {
        const int sourceY = (int)((int64_t)y * (int64_t)image->height / (int64_t)height);
        for (int x = 0; x < width; x++) {
            const int sourceX = (int)((int64_t)x * (int64_t)image->width / (int64_t)width);
            memcpy(target + ((size_t)y * (size_t)width + (size_t)x) * 4u,
                   image->pixels + ((size_t)sourceY * (size_t)image->width +
                                    (size_t)sourceX) * 4u,
                   4u);
        }
    }
    free(image->pixels);
    image->pixels = target;
    image->width = width;
    image->height = height;
    return 1;
}

int SodiumImageResizeCanvas(SodiumImage* image, int newWidth, int newHeight, int offsetX,
                            int offsetY, SodiumColor fill) {
    if (!sodium_image_valid(image) || newWidth <= 0 || newHeight <= 0) {
        return 0;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(newWidth, newHeight, &size)) {
        return 0;
    }
    unsigned char* target = malloc(size);
    if (target == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }
    for (size_t index = 0; index < size; index += 4u) {
        target[index + 0u] = fill.r;
        target[index + 1u] = fill.g;
        target[index + 2u] = fill.b;
        target[index + 3u] = fill.a;
    }
    for (int y = 0; y < image->height; y++) {
        const int64_t destinationY = (int64_t)y + offsetY;
        if (destinationY < 0 || destinationY >= newHeight) {
            continue;
        }
        int64_t startX = 0;
        int64_t endX = image->width;
        if (offsetX < 0) {
            startX = -(int64_t)offsetX;
        }
        if ((int64_t)offsetX + image->width > newWidth) {
            endX = (int64_t)newWidth - offsetX;
        }
        if (endX <= startX) {
            continue;
        }
        memcpy(target + ((size_t)destinationY * (size_t)newWidth +
                         (size_t)((int64_t)offsetX + startX)) * 4u,
               image->pixels + ((size_t)y * (size_t)image->width + (size_t)startX) * 4u,
               (size_t)(endX - startX) * 4u);
    }
    free(image->pixels);
    image->pixels = target;
    image->width = newWidth;
    image->height = newHeight;
    return 1;
}

SodiumImage SodiumImageMipmaps(SodiumImage image) {
    SodiumImage empty;
    empty.pixels = NULL;
    empty.width = 0;
    empty.height = 0;
    if (!sodium_image_valid(&image)) {
        return empty;
    }
    int levelCount = 1;
    for (int levelWidth = image.width, levelHeight = image.height;
         levelWidth > 1 || levelHeight > 1;
         levelWidth = levelWidth > 1 ? levelWidth / 2 : 1,
         levelHeight = levelHeight > 1 ? levelHeight / 2 : 1) {
        levelCount++;
    }
    int64_t totalHeight = 0;
    for (int level = 0, levelHeight = image.height; level < levelCount; level++) {
        totalHeight += levelHeight;
        levelHeight = levelHeight > 1 ? levelHeight / 2 : 1;
    }
    if (totalHeight > INT_MAX) {
        return empty;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(image.width, (int)totalHeight, &size)) {
        return empty;
    }
    unsigned char* pixels = calloc(size, 1);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return empty;
    }
    memcpy(pixels, image.pixels, (size_t)image.width * (size_t)image.height * 4u);

    int previousWidth = image.width;
    int previousHeight = image.height;
    int previousRow = 0;
    int destinationRow = image.height;
    for (int level = 1; level < levelCount; level++) {
        const int levelWidth = (image.width >> level) > 0 ? image.width >> level : 1;
        const int levelHeight = (image.height >> level) > 0 ? image.height >> level : 1;
        for (int y = 0; y < levelHeight; y++) {
            for (int x = 0; x < levelWidth; x++) {
                const int sourceX0 = x * 2;
                const int sourceY0 = y * 2;
                const int sourceX1 = sourceX0 + 1 < previousWidth ? sourceX0 + 1 : previousWidth - 1;
                const int sourceY1 = sourceY0 + 1 < previousHeight ? sourceY0 + 1 : previousHeight - 1;
                const unsigned char* p00 =
                    pixels + ((size_t)(previousRow + sourceY0) * (size_t)image.width +
                              (size_t)sourceX0) * 4u;
                const unsigned char* p01 =
                    pixels + ((size_t)(previousRow + sourceY0) * (size_t)image.width +
                              (size_t)sourceX1) * 4u;
                const unsigned char* p10 =
                    pixels + ((size_t)(previousRow + sourceY1) * (size_t)image.width +
                              (size_t)sourceX0) * 4u;
                const unsigned char* p11 =
                    pixels + ((size_t)(previousRow + sourceY1) * (size_t)image.width +
                              (size_t)sourceX1) * 4u;
                unsigned char* target =
                    pixels + ((size_t)(destinationRow + y) * (size_t)image.width +
                              (size_t)x) * 4u;
                for (size_t channel = 0; channel < 4; channel++) {
                    target[channel] = (unsigned char)(((unsigned int)p00[channel] +
                                                       (unsigned int)p01[channel] +
                                                       (unsigned int)p10[channel] +
                                                       (unsigned int)p11[channel] + 2u) /
                                                      4u);
                }
            }
        }
        previousRow = destinationRow;
        previousWidth = levelWidth;
        previousHeight = levelHeight;
        destinationRow += levelHeight;
    }

    SodiumImage result;
    result.pixels = pixels;
    result.width = image.width;
    result.height = (int)totalHeight;
    return result;
}

static SodiumImage sodium_image_empty(void) {
    SodiumImage image = {NULL, 0, 0};
    return image;
}

static SodiumColor sodium_image_color_at(const SodiumImage* image, int x, int y) {
    if (!sodium_image_valid(image) || x < 0 || y < 0 || x >= image->width || y >= image->height) {
        const SodiumColor blank = {0, 0, 0, 0};
        return blank;
    }
    const unsigned char* pixel =
        image->pixels + ((size_t)y * (size_t)image->width + (size_t)x) * 4u;
    const SodiumColor color = {pixel[0], pixel[1], pixel[2], pixel[3]};
    return color;
}

static void sodium_image_blend_pixel(unsigned char* pixel, SodiumColor color) {
    const unsigned int alpha = color.a;
    if (alpha == 0u) {
        return;
    }
    if (alpha == 255u) {
        pixel[0] = color.r;
        pixel[1] = color.g;
        pixel[2] = color.b;
        pixel[3] = 255;
        return;
    }
    const unsigned int inverse = 255u - alpha;
    pixel[0] = (unsigned char)(((unsigned int)color.r * alpha + (unsigned int)pixel[0] * inverse) / 255u);
    pixel[1] = (unsigned char)(((unsigned int)color.g * alpha + (unsigned int)pixel[1] * inverse) / 255u);
    pixel[2] = (unsigned char)(((unsigned int)color.b * alpha + (unsigned int)pixel[2] * inverse) / 255u);
    pixel[3] = (unsigned char)(alpha + (unsigned int)pixel[3] * inverse / 255u);
}

SodiumImage SodiumLoadImageFromMemory(const char* fileType, const unsigned char* fileData,
                                      int dataSize) {
    SodiumImage image = sodium_image_empty();
    if (fileData == NULL || dataSize <= 0) {
        sodium_set_error("invalid image data");
        return image;
    }
    (void)fileType;
    SDL_IOStream* stream = SDL_IOFromConstMem(fileData, (size_t)dataSize);
    if (stream == NULL) {
        sodium_set_sdl_error("SDL_IOFromConstMem");
        return image;
    }
    SDL_Surface* surface = IMG_Load_IO(stream, true);
    if (surface == NULL) {
        sodium_set_sdl_error("IMG_Load_IO");
        return image;
    }
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (converted == NULL) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        return image;
    }
    image = sodium_image_from_surface(converted);
    SDL_DestroySurface(converted);
    return image;
}

SodiumImage SodiumLoadImageRaw(const char* fileName, int width, int height, int headerSize,
                               SodiumPixelFormat format) {
    SodiumImage image = sodium_image_empty();
    SDL_PixelFormat sdlFormat = SDL_PIXELFORMAT_UNKNOWN;
    int bytesPerPixel = 0;
    if (fileName == NULL || width <= 0 || height <= 0 || headerSize < 0 ||
        !sodium_pixel_format(format, &sdlFormat, &bytesPerPixel)) {
        sodium_set_error("invalid raw image request");
        return image;
    }
    if ((uint64_t)width * (uint64_t)height * (uint64_t)bytesPerPixel > SIZE_MAX ||
        (uint64_t)width * (uint64_t)bytesPerPixel > INT_MAX) {
        sodium_set_error("image is too large");
        return image;
    }
    const size_t pixelSize = (size_t)width * (size_t)height * (size_t)bytesPerPixel;
    const size_t header = (size_t)headerSize;
    if (pixelSize > SIZE_MAX - header) {
        sodium_set_error("image is too large");
        return image;
    }
    size_t totalSize = 0;
    unsigned char* data = SDL_LoadFile(fileName, &totalSize);
    if (data == NULL) {
        sodium_set_sdl_error("SDL_LoadFile");
        return image;
    }
    if (totalSize < header + pixelSize) {
        sodium_set_error("raw image file is too small");
        SDL_free(data);
        return image;
    }
    SDL_Surface* surface = SDL_CreateSurfaceFrom(width, height, sdlFormat, data + header,
                                                  width * bytesPerPixel);
    if (surface == NULL) {
        sodium_set_sdl_error("SDL_CreateSurfaceFrom");
        SDL_free(data);
        return image;
    }
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    SDL_free(data);
    if (converted == NULL) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        return image;
    }
    image = sodium_image_from_surface(converted);
    SDL_DestroySurface(converted);
    return image;
}

SodiumImage SodiumLoadImageAnim(const char* fileName, int* frames) {
    if (frames != NULL) {
        *frames = 0;
    }
    SodiumImage image = sodium_image_empty();
    if (fileName == NULL) {
        sodium_set_error("invalid animation file");
        return image;
    }
    IMG_Animation* animation = IMG_LoadAnimation(fileName);
    if (animation == NULL) {
        sodium_set_sdl_error("IMG_LoadAnimation");
        return image;
    }
    if (animation->count <= 0 || animation->frames == NULL || animation->frames[0] == NULL) {
        sodium_set_error("animation has no frames");
        IMG_FreeAnimation(animation);
        return image;
    }
    SDL_Surface* converted =
        SDL_ConvertSurface(animation->frames[0], SDL_PIXELFORMAT_RGBA32);
    if (converted == NULL) {
        sodium_set_sdl_error("SDL_ConvertSurface");
        IMG_FreeAnimation(animation);
        return image;
    }
    image = sodium_image_from_surface(converted);
    SDL_DestroySurface(converted);
    if (frames != NULL) {
        *frames = animation->count;
    }
    IMG_FreeAnimation(animation);
    return image;
}

SodiumImage SodiumImageCopy(SodiumImage image) {
    SodiumImage copy = sodium_image_empty();
    if (!sodium_image_valid(&image)) {
        return copy;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(image.width, image.height, &size)) {
        return copy;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return copy;
    }
    memcpy(pixels, image.pixels, size);
    copy.pixels = pixels;
    copy.width = image.width;
    copy.height = image.height;
    return copy;
}

int SodiumImageFormat(SodiumImage* image, SodiumPixelFormat format) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    if (format == SODIUM_PIXEL_RGBA8) {
        return 1;
    }
    if (format == SODIUM_PIXEL_BGRA8) {
        const size_t count = (size_t)image->width * (size_t)image->height;
        for (size_t index = 0; index < count; index++) {
            unsigned char* pixel = image->pixels + index * 4u;
            const unsigned char red = pixel[0];
            pixel[0] = pixel[2];
            pixel[2] = red;
        }
        return 1;
    }
    sodium_set_error("SodiumImage stores RGBA8 only");
    return 0;
}

int SodiumImageToPOT(SodiumImage* image, SodiumColor fill) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    int width = 1;
    while (width < image->width) {
        if (width > INT_MAX / 2) {
            return 0;
        }
        width *= 2;
    }
    int height = 1;
    while (height < image->height) {
        if (height > INT_MAX / 2) {
            return 0;
        }
        height *= 2;
    }
    if (width == image->width && height == image->height) {
        return 1;
    }
    return SodiumImageResizeCanvas(image, width, height, 0, 0, fill);
}

int SodiumImageBlit(SodiumImage* destination, SodiumImage source, SodiumRectangle sourceRect,
                    SodiumVec2 destinationPosition) {
    if (!sodium_image_valid(destination) || !sodium_image_valid(&source) ||
        !isfinite(sourceRect.x) || !isfinite(sourceRect.y) || !isfinite(sourceRect.width) ||
        !isfinite(sourceRect.height) || !(sourceRect.width > 0.0f) ||
        !(sourceRect.height > 0.0f) || !isfinite(destinationPosition.x) ||
        !isfinite(destinationPosition.y) || sourceRect.x < (float)INT_MIN ||
        sourceRect.x > (float)INT_MAX || sourceRect.y < (float)INT_MIN ||
        sourceRect.y > (float)INT_MAX || sourceRect.width > (float)INT_MAX ||
        sourceRect.height > (float)INT_MAX || destinationPosition.x < (float)INT_MIN ||
        destinationPosition.x > (float)INT_MAX || destinationPosition.y < (float)INT_MIN ||
        destinationPosition.y > (float)INT_MAX) {
        return 0;
    }
    int sourceX = (int)sourceRect.x;
    int sourceY = (int)sourceRect.y;
    int width = (int)sourceRect.width;
    int height = (int)sourceRect.height;
    int destinationX = (int)destinationPosition.x;
    int destinationY = (int)destinationPosition.y;
    if (sourceX < 0) {
        width += sourceX;
        destinationX -= sourceX;
        sourceX = 0;
    }
    if (sourceY < 0) {
        height += sourceY;
        destinationY -= sourceY;
        sourceY = 0;
    }
    if (sourceX + width > source.width) {
        width = source.width - sourceX;
    }
    if (sourceY + height > source.height) {
        height = source.height - sourceY;
    }
    if (destinationX < 0) {
        sourceX -= destinationX;
        width += destinationX;
        destinationX = 0;
    }
    if (destinationY < 0) {
        sourceY -= destinationY;
        height += destinationY;
        destinationY = 0;
    }
    if (destinationX + width > destination->width) {
        width = destination->width - destinationX;
    }
    if (destinationY + height > destination->height) {
        height = destination->height - destinationY;
    }
    if (width <= 0 || height <= 0) {
        return 1;
    }
    const size_t rowBytes = (size_t)width * 4u;
    for (int row = 0; row < height; row++) {
        memcpy(destination->pixels + ((size_t)(destinationY + row) *
                                      (size_t)destination->width + (size_t)destinationX) * 4u,
               source.pixels + ((size_t)(sourceY + row) * (size_t)source.width +
                                (size_t)sourceX) * 4u,
               rowBytes);
    }
    return 1;
}

int SodiumImageDraw(SodiumImage* destination, SodiumImage source, SodiumRectangle sourceRect,
                    SodiumVec2 destinationPosition, SodiumColor tint) {
    if (!sodium_image_valid(destination) || !sodium_image_valid(&source) ||
        !isfinite(sourceRect.x) || !isfinite(sourceRect.y) || !isfinite(sourceRect.width) ||
        !isfinite(sourceRect.height) || !(sourceRect.width > 0.0f) ||
        !(sourceRect.height > 0.0f) || !isfinite(destinationPosition.x) ||
        !isfinite(destinationPosition.y) || sourceRect.x < (float)INT_MIN ||
        sourceRect.x > (float)INT_MAX || sourceRect.y < (float)INT_MIN ||
        sourceRect.y > (float)INT_MAX || sourceRect.width > (float)INT_MAX ||
        sourceRect.height > (float)INT_MAX || destinationPosition.x < (float)INT_MIN ||
        destinationPosition.x > (float)INT_MAX || destinationPosition.y < (float)INT_MIN ||
        destinationPosition.y > (float)INT_MAX) {
        return 0;
    }
    const int width = (int)sourceRect.width;
    const int height = (int)sourceRect.height;
    const int destinationX = (int)destinationPosition.x;
    const int destinationY = (int)destinationPosition.y;
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < width; column++) {
            const int sourceX = (int)sourceRect.x + column;
            const int sourceY = (int)sourceRect.y + row;
            const int targetX = destinationX + column;
            const int targetY = destinationY + row;
            if (sourceX < 0 || sourceY < 0 || sourceX >= source.width ||
                sourceY >= source.height || targetX < 0 || targetY < 0 ||
                targetX >= destination->width || targetY >= destination->height) {
                continue;
            }
            SodiumColor color = sodium_image_color_at(&source, sourceX, sourceY);
            color = SodiumColorTint(color, tint);
            if (color.a == 0) {
                continue;
            }
            unsigned char* target = destination->pixels +
                                    ((size_t)targetY * (size_t)destination->width +
                                     (size_t)targetX) * 4u;
            sodium_image_blend_pixel(target, color);
        }
    }
    return 1;
}

SodiumRectangle SodiumImageAlphaBorder(SodiumImage image, float threshold);

void SodiumImageDrawRectangleRec(SodiumImage* image, SodiumRectangle rectangle,
                                 SodiumColor color) {
    if (image == NULL || !isfinite(rectangle.x) || !isfinite(rectangle.y) ||
        !isfinite(rectangle.width) || !isfinite(rectangle.height) ||
        rectangle.x < (float)INT_MIN || rectangle.x > (float)INT_MAX ||
        rectangle.y < (float)INT_MIN || rectangle.y > (float)INT_MAX ||
        fabsf(rectangle.width) > (float)INT_MAX || fabsf(rectangle.height) > (float)INT_MAX) {
        return;
    }
    SodiumRectangle normalized = rectangle;
    if (normalized.width < 0.0f) {
        normalized.x += normalized.width;
        normalized.width = -normalized.width;
    }
    if (normalized.height < 0.0f) {
        normalized.y += normalized.height;
        normalized.height = -normalized.height;
    }
    if (!(normalized.width > 0.0f) || !(normalized.height > 0.0f)) {
        return;
    }
    SodiumImageDrawRectangle(image, (int)normalized.x, (int)normalized.y,
                             (int)normalized.width, (int)normalized.height, color);
}

void SodiumImageDrawRectangleLines(SodiumImage* image, SodiumRectangle rectangle, int thickness,
                                   SodiumColor color) {
    if (thickness <= 0) {
        return;
    }
    SodiumRectangle normalized = rectangle;
    if (!isfinite(normalized.x) || !isfinite(normalized.y) || !isfinite(normalized.width) ||
        !isfinite(normalized.height) || normalized.x < (float)INT_MIN ||
        normalized.x > (float)INT_MAX || normalized.y < (float)INT_MIN ||
        normalized.y > (float)INT_MAX || fabsf(normalized.width) > (float)INT_MAX ||
        fabsf(normalized.height) > (float)INT_MAX) {
        return;
    }
    if (normalized.width < 0.0f) {
        normalized.x += normalized.width;
        normalized.width = -normalized.width;
    }
    if (normalized.height < 0.0f) {
        normalized.y += normalized.height;
        normalized.height = -normalized.height;
    }
    if (!(normalized.width > 0.0f) || !(normalized.height > 0.0f)) {
        return;
    }
    const int x = (int)normalized.x;
    const int y = (int)normalized.y;
    const int width = (int)normalized.width;
    const int height = (int)normalized.height;
    SodiumImageDrawRectangle(image, x, y, width, thickness, color);
    SodiumImageDrawRectangle(image, x, y + height - thickness, width, thickness, color);
    SodiumImageDrawRectangle(image, x, y, thickness, height, color);
    SodiumImageDrawRectangle(image, x + width - thickness, y, thickness, height, color);
}

int SodiumImageAlphaCrop(SodiumImage* image, float threshold) {
    if (!sodium_image_valid(image) || !isfinite(threshold)) {
        return 0;
    }
    const SodiumRectangle border = SodiumImageAlphaBorder(*image, threshold);
    if (border.width <= 0.0f || border.height <= 0.0f) {
        return 0;
    }
    if (border.x == 0.0f && border.y == 0.0f &&
        (int)border.width == image->width && (int)border.height == image->height) {
        return 1;
    }
    return SodiumCropImage(image, (int)border.x, (int)border.y, (int)border.width,
                           (int)border.height);
}

SodiumRectangle SodiumImageAlphaBorder(SodiumImage image, float threshold) {
    SodiumRectangle border = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!sodium_image_valid(&image) || !isfinite(threshold)) {
        return border;
    }
    const int limit = (int)(SodiumClamp(threshold, 0.0f, 1.0f) * 255.0f);
    int minimumX = image.width;
    int minimumY = image.height;
    int maximumX = -1;
    int maximumY = -1;
    for (int y = 0; y < image.height; y++) {
        for (int x = 0; x < image.width; x++) {
            const unsigned char* pixel =
                image.pixels + ((size_t)y * (size_t)image.width + (size_t)x) * 4u;
            if (pixel[3] <= limit) {
                continue;
            }
            if (x < minimumX) minimumX = x;
            if (y < minimumY) minimumY = y;
            if (x > maximumX) maximumX = x;
            if (y > maximumY) maximumY = y;
        }
    }
    if (maximumX < minimumX || maximumY < minimumY) {
        return border;
    }
    border.x = (float)minimumX;
    border.y = (float)minimumY;
    border.width = (float)(maximumX - minimumX + 1);
    border.height = (float)(maximumY - minimumY + 1);
    return border;
}

int SodiumImageColorInvert(SodiumImage* image) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height * 4u;
    for (size_t index = 0; index < count; index += 4u) {
        image->pixels[index + 0u] = (unsigned char)(255u - image->pixels[index + 0u]);
        image->pixels[index + 1u] = (unsigned char)(255u - image->pixels[index + 1u]);
        image->pixels[index + 2u] = (unsigned char)(255u - image->pixels[index + 2u]);
    }
    return 1;
}

int SodiumImageColorGrayscale(SodiumImage* image) {
    if (!sodium_image_valid(image)) {
        return 0;
    }
    const size_t count = (size_t)image->width * (size_t)image->height * 4u;
    for (size_t index = 0; index < count; index += 4u) {
        const unsigned int gray = ((unsigned int)image->pixels[index + 0u] * 299u +
                                   (unsigned int)image->pixels[index + 1u] * 587u +
                                   (unsigned int)image->pixels[index + 2u] * 114u) /
                                  1000u;
        image->pixels[index + 0u] = (unsigned char)gray;
        image->pixels[index + 1u] = (unsigned char)gray;
        image->pixels[index + 2u] = (unsigned char)gray;
    }
    return 1;
}

SodiumColor SodiumGetImageColor(SodiumImage image, int x, int y) {
    return sodium_image_color_at(&image, x, y);
}

static void sodium_image_draw_text_internal(SodiumImage* image, const char* text, int x, int y,
                                            int fontSize, SodiumColor color) {
    if (!sodium_image_valid(image) || text == NULL || fontSize <= 0) {
        return;
    }
    const float scale = (float)fontSize / (float)SODIUM_GLYPH_HEIGHT;
    const float advance = (float)(SODIUM_GLYPH_WIDTH + 1) * scale;
    const float lineHeight = (float)(SODIUM_GLYPH_HEIGHT + 2) * scale;
    float penX = (float)x;
    float penY = (float)y;
    const int glyphWidth = (int)ceilf((float)SODIUM_GLYPH_WIDTH * scale);
    const int glyphHeight = (int)ceilf((float)SODIUM_GLYPH_HEIGHT * scale);
    const char* cursor = text;
    while (*cursor != '\0') {
        if (*cursor == '\n') {
            penX = (float)x;
            penY += lineHeight;
            cursor++;
            continue;
        }
        int length = 1;
        uint32_t codepoint = sodium_utf8_decode(cursor, &length);
        if (codepoint >= 128u) {
            codepoint = '?';
        }
        const uint8_t* glyph = sodium_font8x8[codepoint];
        const int originX = (int)penX;
        const int originY = (int)penY;
        for (int targetRow = 0; targetRow < glyphHeight; targetRow++) {
            const int sourceRow = (int)((float)targetRow / scale);
            if (sourceRow < 0 || sourceRow >= SODIUM_GLYPH_HEIGHT) {
                continue;
            }
            for (int targetColumn = 0; targetColumn < glyphWidth; targetColumn++) {
                const int sourceColumn = (int)((float)targetColumn / scale);
                if (sourceColumn < 0 || sourceColumn >= SODIUM_GLYPH_WIDTH) {
                    continue;
                }
                if ((glyph[sourceRow] & (1u << sourceColumn)) == 0u) {
                    continue;
                }
                const int targetX = originX + targetColumn;
                const int targetY = originY + targetRow;
                if (targetX < 0 || targetY < 0 || targetX >= image->width ||
                    targetY >= image->height) {
                    continue;
                }
                unsigned char* pixel = image->pixels +
                                        ((size_t)targetY * (size_t)image->width +
                                         (size_t)targetX) * 4u;
                sodium_image_blend_pixel(pixel, color);
            }
        }
        penX += advance;
        cursor += length;
    }
}

void SodiumImageDrawText(SodiumImage* image, const char* text, int x, int y, int fontSize,
                         SodiumColor color) {
    sodium_image_draw_text_internal(image, text, x, y, fontSize, color);
}

SodiumImage SodiumImageText(const char* text, int fontSize, SodiumColor color) {
    SodiumImage image = sodium_image_empty();
    if (text == NULL || fontSize <= 0) {
        return image;
    }
    const float scale = (float)fontSize / (float)SODIUM_GLYPH_HEIGHT;
    const int advance = (int)ceilf((float)(SODIUM_GLYPH_WIDTH + 1) * scale);
    const int lineHeight = (int)ceilf((float)(SODIUM_GLYPH_HEIGHT + 2) * scale);
    int widest = 0;
    int current = 0;
    int lines = 1;
    for (const char* cursor = text; *cursor != '\0';) {
        if (*cursor == '\n') {
            if (current > widest) widest = current;
            current = 0;
            lines++;
            cursor++;
            continue;
        }
        int length = 1;
        (void)sodium_utf8_decode(cursor, &length);
        current += advance;
        cursor += length;
    }
    if (current > widest) {
        widest = current;
    }
    if (widest <= 0) {
        widest = advance;
    }
    const int64_t totalHeight = (int64_t)lines * (int64_t)lineHeight;
    if (totalHeight > INT_MAX) {
        return image;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(widest, (int)totalHeight, &size)) {
        return image;
    }
    unsigned char* pixels = calloc(size, 1);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    image.pixels = pixels;
    image.width = widest;
    image.height = (int)totalHeight;
    sodium_image_draw_text_internal(&image, text, 0, 0, fontSize, color);
    return image;
}

SodiumImage SodiumGenImageColor(int width, int height, SodiumColor color) {
    SodiumImage image = sodium_image_empty();
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    for (size_t index = 0; index < size; index += 4u) {
        pixels[index + 0u] = color.r;
        pixels[index + 1u] = color.g;
        pixels[index + 2u] = color.b;
        pixels[index + 3u] = color.a;
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageGradientLinear(int width, int height, int direction,
                                         SodiumColor start, SodiumColor end) {
    SodiumImage image = sodium_image_empty();
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float amount = 0.0f;
            if (direction == 1) {
                amount = height > 1 ? (float)y / (float)(height - 1) : 0.0f;
            } else if (direction == 2) {
                const float horizontal = width > 1 ? (float)x / (float)(width - 1) : 0.0f;
                const float vertical = height > 1 ? (float)y / (float)(height - 1) : 0.0f;
                amount = (horizontal + vertical) * 0.5f;
            } else {
                amount = width > 1 ? (float)x / (float)(width - 1) : 0.0f;
            }
            const SodiumColor color = SodiumColorLerp(start, end, amount);
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageGradientRadial(int width, int height, float density,
                                         SodiumColor inner, SodiumColor outer) {
    SodiumImage image = sodium_image_empty();
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    const float centerX = (float)width * 0.5f;
    const float centerY = (float)height * 0.5f;
    const float maxDistance = sqrtf(centerX * centerX + centerY * centerY);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const float dx = (float)x + 0.5f - centerX;
            const float dy = (float)y + 0.5f - centerY;
            float amount = maxDistance > 0.0f ? sqrtf(dx * dx + dy * dy) / maxDistance : 0.0f;
            amount = powf(SodiumClamp(amount, 0.0f, 1.0f), density > 0.0f ? 1.0f / density : 1.0f);
            const SodiumColor color = SodiumColorLerp(inner, outer, amount);
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageGradientSquare(int width, int height, float density,
                                         SodiumColor inner, SodiumColor outer) {
    SodiumImage image = sodium_image_empty();
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    const float centerX = (float)width * 0.5f;
    const float centerY = (float)height * 0.5f;
    const float maxDistance = fmaxf(centerX, centerY);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const float dx = fabsf((float)x + 0.5f - centerX);
            const float dy = fabsf((float)y + 0.5f - centerY);
            float amount = maxDistance > 0.0f ? fmaxf(dx, dy) / maxDistance : 0.0f;
            amount = powf(SodiumClamp(amount, 0.0f, 1.0f), density > 0.0f ? 1.0f / density : 1.0f);
            const SodiumColor color = SodiumColorLerp(inner, outer, amount);
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageChecked(int width, int height, int checksX, int checksY,
                                  SodiumColor first, SodiumColor second) {
    SodiumImage image = sodium_image_empty();
    if (checksX <= 0 || checksY <= 0) {
        return image;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    const int cellWidth = width / checksX > 0 ? width / checksX : 1;
    const int cellHeight = height / checksY > 0 ? height / checksY : 1;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int cell = ((x / cellWidth) + (y / cellHeight)) % 2;
            const SodiumColor color = cell ? second : first;
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageWhiteNoise(int width, int height, float factor) {
    SodiumImage image = SodiumGenImageColor(width, height, (SodiumColor){0, 0, 0, 255});
    if (!sodium_image_valid(&image)) {
        return image;
    }
    const float scale = SodiumClamp(factor, 0.0f, 1.0f);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const unsigned char value =
                (unsigned char)(SodiumGetRandomValue(0, 255) * scale);
            unsigned char* pixel = image.pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = value;
            pixel[1] = value;
            pixel[2] = value;
            pixel[3] = 255;
        }
    }
    return image;
}

static float sodium_perlin_hash(int x, int y) {
    uint32_t hash = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    hash = (hash ^ (hash >> 13)) * 1274126177u;
    return (float)(hash & 0xFFFFu) / 65535.0f;
}

static float sodium_perlin_gradient(int x, int y, float dx, float dy) {
    const float angle = sodium_perlin_hash(x, y) * 2.0f * SODIUM_PI;
    return cosf(angle) * dx + sinf(angle) * dy;
}

static float sodium_perlin_noise(float x, float y) {
    const int left = (int)floorf(x);
    const int top = (int)floorf(y);
    const float fx = x - (float)left;
    const float fy = y - (float)top;
    const float u = fx * fx * fx * (fx * (fx * 6.0f - 15.0f) + 10.0f);
    const float v = fy * fy * fy * (fy * (fy * 6.0f - 15.0f) + 10.0f);
    const float n00 = sodium_perlin_gradient(left, top, fx, fy);
    const float n10 = sodium_perlin_gradient(left + 1, top, fx - 1.0f, fy);
    const float n01 = sodium_perlin_gradient(left, top + 1, fx, fy - 1.0f);
    const float n11 = sodium_perlin_gradient(left + 1, top + 1, fx - 1.0f, fy - 1.0f);
    const float nx0 = n00 + (n10 - n00) * u;
    const float nx1 = n01 + (n11 - n01) * u;
    return nx0 + (nx1 - nx0) * v;
}

SodiumImage SodiumGenImagePerlinNoise(int width, int height, int offsetX, int offsetY,
                                      float scale) {
    SodiumImage image = sodium_image_empty();
    if (!(scale > 0.0f) || !isfinite(scale)) {
        return image;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const float noise = sodium_perlin_noise((float)(x + offsetX) / scale,
                                                    (float)(y + offsetY) / scale);
            const unsigned char value = SodiumClamp((noise * 0.5f + 0.5f), 0.0f, 1.0f) * 255.0f;
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = value;
            pixel[1] = value;
            pixel[2] = value;
            pixel[3] = 255;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageCellular(int width, int height, int tileSize) {
    SodiumImage image = sodium_image_empty();
    if (tileSize <= 0) {
        return image;
    }
    size_t size = 0;
    if (!sodium_image_alloc_size(width, height, &size)) {
        return image;
    }
    unsigned char* pixels = malloc(size);
    if (pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    const float inverseTile = 1.0f / (float)tileSize;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int cellX = (int)((float)x * inverseTile);
            const int cellY = (int)((float)y * inverseTile);
            float nearest = 1e30f;
            for (int offsetY = -1; offsetY <= 1; offsetY++) {
                for (int offsetX = -1; offsetX <= 1; offsetX++) {
                    const int currentX = cellX + offsetX;
                    const int currentY = cellY + offsetY;
                    const float pointX =
                        ((float)currentX + sodium_perlin_hash(currentX, currentY)) * tileSize;
                    const float pointY =
                        ((float)currentY + sodium_perlin_hash(currentY, currentX)) * tileSize;
                    const float dx = pointX - (float)x;
                    const float dy = pointY - (float)y;
                    const float distance = dx * dx + dy * dy;
                    if (distance < nearest) {
                        nearest = distance;
                    }
                }
            }
            const float distance = sqrtf(nearest) / (float)tileSize;
            const unsigned char value =
                (unsigned char)(SodiumClamp(1.0f - distance, 0.0f, 1.0f) * 255.0f);
            unsigned char* pixel = pixels + ((size_t)y * (size_t)width + (size_t)x) * 4u;
            pixel[0] = value;
            pixel[1] = value;
            pixel[2] = value;
            pixel[3] = 255;
        }
    }
    image.pixels = pixels;
    image.width = width;
    image.height = height;
    return image;
}

SodiumImage SodiumGenImageText(int width, int height, const char* text) {
    SodiumImage image = SodiumGenImageColor(width, height, (SodiumColor){0, 0, 0, 0});
    if (sodium_image_valid(&image)) {
        SodiumImageDrawText(&image, text, 0, 0, SODIUM_GLYPH_HEIGHT,
                            (SodiumColor){255, 255, 255, 255});
    }
    return image;
}

static float sodium_half_to_float(uint16_t half) {
    const int sign = (half >> 15) & 1;
    const int exponent = (half >> 10) & 0x1F;
    const int mantissa = half & 0x3FF;
    float value;
    if (exponent == 0) {
        value = ldexpf((float)mantissa / 1024.0f, -14);
    } else if (exponent == 31) {
        value = mantissa != 0 ? NAN : INFINITY;
    } else {
        value = ldexpf(1.0f + (float)mantissa / 1024.0f, exponent - 15);
    }
    return sign != 0 ? -value : value;
}

static unsigned char sodium_byte_from_unit(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 1.0f) {
        return 255;
    }
    return (unsigned char)(value * 255.0f + 0.5f);
}

SodiumImage SodiumLoadImageFromTexture(SodiumTexture texture) {
    SodiumImage image;
    image.pixels = NULL;
    image.width = 0;
    image.height = 0;
    if (!ctx.initialized || ctx.frameActive) {
        sodium_set_error("texture readback must happen outside a frame");
        return image;
    }
    if (!sodium_check_thread()) {
        return image;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->destroyPending || data->width == 0 || data->height == 0) {
        sodium_set_error("invalid texture");
        return image;
    }

    const VkImageAspectFlags aspect = data->depthTexture ? VK_IMAGE_ASPECT_DEPTH_BIT
                                                         : VK_IMAGE_ASPECT_COLOR_BIT;
    uint32_t bytesPerPixel = 0;
    int mode = 0;
    const VkFormat format = data->format;
    if (data->depthTexture) {
        if (format == VK_FORMAT_D32_SFLOAT || format == VK_FORMAT_D32_SFLOAT_S8_UINT) {
            bytesPerPixel = 4;
            mode = 1;
        } else if (format == VK_FORMAT_D24_UNORM_S8_UINT) {
            bytesPerPixel = 4;
            mode = 2;
        } else if (format == VK_FORMAT_D16_UNORM) {
            bytesPerPixel = 2;
            mode = 3;
        }
    } else if (format == VK_FORMAT_R8G8B8A8_SRGB || format == VK_FORMAT_R8G8B8A8_UNORM) {
        bytesPerPixel = 4;
        mode = 4;
    } else if (format == VK_FORMAT_B8G8R8A8_SRGB || format == VK_FORMAT_B8G8R8A8_UNORM) {
        bytesPerPixel = 4;
        mode = 5;
    } else if (format == VK_FORMAT_R16G16B16A16_SFLOAT) {
        bytesPerPixel = 8;
        mode = 6;
    } else if (format == VK_FORMAT_R32_SFLOAT) {
        bytesPerPixel = 4;
        mode = 7;
    }
    if (mode == 0) {
        sodium_set_error("texture format cannot be read back");
        return image;
    }

    const size_t pixelCount = (size_t)data->width * data->height;
    if (pixelCount > SIZE_MAX / 4u) {
        sodium_set_error("texture is too large");
        return image;
    }
    image.pixels = malloc(pixelCount * 4u);
    if (image.pixels == NULL) {
        sodium_set_error("out of memory");
        return image;
    }
    image.width = (int)data->width;
    image.height = (int)data->height;

    const VkDeviceSize bufferSize = (VkDeviceSize)pixelCount * bytesPerPixel;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    void* mapped = NULL;
    int ok = sodium_create_buffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                  &buffer, &memory);
    if (ok) {
        commandBuffer = sodium_allocate_oneshot();
        ok = commandBuffer != VK_NULL_HANDLE;
    }
    if (ok) {
        sodium_cmd_aspect_barrier(commandBuffer, data->image,
                                  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                  VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                  VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT, aspect);
        VkBufferImageCopy copy = {0};
        copy.imageSubresource.aspectMask = aspect;
        copy.imageSubresource.layerCount = 1;
        copy.imageExtent.width = data->width;
        copy.imageExtent.height = data->height;
        copy.imageExtent.depth = 1;
        vkCmdCopyImageToBuffer(commandBuffer, data->image,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &copy);
        sodium_cmd_aspect_barrier(commandBuffer, data->image,
                                  VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                  VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, aspect);
        ok = sodium_submit_oneshot(commandBuffer);
        commandBuffer = VK_NULL_HANDLE;
    }
    if (ok) {
        ok = vkMapMemory(ctx.device, memory, 0, bufferSize, 0, &mapped) == VK_SUCCESS;
        if (!ok) {
            sodium_set_error("texture readback map failed");
        }
    }
    if (ok) {
        const unsigned char* source = mapped;
        unsigned char* target = image.pixels;
        for (size_t index = 0; index < pixelCount; index++) {
            switch (mode) {
                case 1: {
                    float depth = 0.0f;
                    memcpy(&depth, source + index * 4u, sizeof depth);
                    const unsigned char grey = sodium_byte_from_unit(depth);
                    target[0] = grey;
                    target[1] = grey;
                    target[2] = grey;
                    target[3] = 255;
                    break;
                }
                case 2: {
                    uint32_t depth = 0;
                    memcpy(&depth, source + index * 4u, sizeof depth);
                    const unsigned char grey =
                        sodium_byte_from_unit((float)(depth & 0xFFFFFFu) / 16777215.0f);
                    target[0] = grey;
                    target[1] = grey;
                    target[2] = grey;
                    target[3] = 255;
                    break;
                }
                case 3: {
                    uint16_t depth = 0;
                    memcpy(&depth, source + index * 2u, sizeof depth);
                    const unsigned char grey =
                        sodium_byte_from_unit((float)depth / 65535.0f);
                    target[0] = grey;
                    target[1] = grey;
                    target[2] = grey;
                    target[3] = 255;
                    break;
                }
                case 4:
                    target[0] = source[index * 4u + 0u];
                    target[1] = source[index * 4u + 1u];
                    target[2] = source[index * 4u + 2u];
                    target[3] = source[index * 4u + 3u];
                    break;
                case 5:
                    target[0] = source[index * 4u + 2u];
                    target[1] = source[index * 4u + 1u];
                    target[2] = source[index * 4u + 0u];
                    target[3] = source[index * 4u + 3u];
                    break;
                case 6: {
                    const uint16_t* halves = (const uint16_t*)(source + index * 8u);
                    target[0] = sodium_linear_to_srgb_byte(sodium_half_to_float(halves[0]));
                    target[1] = sodium_linear_to_srgb_byte(sodium_half_to_float(halves[1]));
                    target[2] = sodium_linear_to_srgb_byte(sodium_half_to_float(halves[2]));
                    target[3] = sodium_byte_from_unit(sodium_half_to_float(halves[3]));
                    break;
                }
                case 7: {
                    float red = 0.0f;
                    memcpy(&red, source + index * 4u, sizeof red);
                    target[0] = sodium_linear_to_srgb_byte(red);
                    target[1] = 0;
                    target[2] = 0;
                    target[3] = 255;
                    break;
                }
                default:
                    break;
            }
            target += 4;
        }
    }
    if (mapped != NULL) {
        vkUnmapMemory(ctx.device, memory);
    }
    if (buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, buffer, NULL);
    }
    if (memory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, memory, NULL);
    }
    if (!ok) {
        free(image.pixels);
        image.pixels = NULL;
        image.width = 0;
        image.height = 0;
    }
    return image;
}

SodiumTexture SodiumLoadTextureFromImage(SodiumImage image) {
    return SodiumLoadTextureFromMemory(image.pixels, image.width, image.height);
}

int SodiumReloadTexture(SodiumTexture texture, const char* fileName) {
    if (!ctx.initialized || !sodium_check_thread() || fileName == NULL) {
        return 0;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->renderTarget || data->depthTexture || data->destroyPending) {
        return 0;
    }
    if (ctx.frameActive) {
        return sodium_queue_reload(0, texture, (SodiumFont){0}, fileName, 0);
    }
    const SodiumTextureFilter filter = data->filter;
    const SodiumTextureWrap wrap = data->wrap;
    const SodiumTextureWrap wrapV = data->wrapV;
    const SodiumTexture replacement = SodiumLoadTexture(fileName);
    if (replacement.id == 0) {
        return 0;
    }
    const uint32_t slot = texture.id - 1;
    const uint32_t replacementSlot = replacement.id - 1;
    SodiumTextureData* replacementData = &ctx.textures[replacementSlot];
    if (replacementData->filter != filter || replacementData->wrap != wrap ||
        replacementData->wrapV != wrapV) {
        replacementData->filter = filter;
        replacementData->wrap = wrap;
        replacementData->wrapV = wrapV;
        if (!sodium_refresh_texture_sampler(replacementData)) {
            replacementData->filter = SODIUM_TEXTURE_FILTER_LINEAR;
            replacementData->wrap = SODIUM_TEXTURE_WRAP_CLAMP;
            replacementData->wrapV = SODIUM_TEXTURE_WRAP_CLAMP;
            SodiumUnloadTexture(replacement);
            return 0;
        }
    }
    const SodiumTextureData previous = ctx.textures[slot];
    ctx.textures[slot] = ctx.textures[replacementSlot];
    ctx.textures[replacementSlot] = previous;
    sodium_retire_texture(replacementSlot);
    return 1;
}

static int sodium_apply_texture_sampler(SodiumTextureData* data, SodiumTextureFilter filter,
                                        SodiumTextureWrap wrap, SodiumTextureWrap wrapV) {
    if (data->filter == filter && data->wrap == wrap && data->wrapV == wrapV) {
        return 1;
    }
    const SodiumTextureFilter previousFilter = data->filter;
    const SodiumTextureWrap previousWrap = data->wrap;
    const SodiumTextureWrap previousWrapV = data->wrapV;
    data->filter = filter;
    data->wrap = wrap;
    data->wrapV = wrapV;
    if (!sodium_refresh_texture_sampler(data)) {
        data->filter = previousFilter;
        data->wrap = previousWrap;
        data->wrapV = previousWrapV;
        return 0;
    }
    return 1;
}

int SodiumSetTextureFilter(SodiumTexture texture, SodiumTextureFilter filter) {
    if (!ctx.initialized || !sodium_check_thread() || ctx.frameActive ||
        (filter != SODIUM_TEXTURE_FILTER_POINT && filter != SODIUM_TEXTURE_FILTER_LINEAR)) {
        return 0;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->destroyPending || data->depthTexture ||
        (data->pointOnly && filter != SODIUM_TEXTURE_FILTER_POINT)) {
        return 0;
    }
    if (data->filter == filter) {
        return 1;
    }
    vkDeviceWaitIdle(ctx.device);
    return sodium_apply_texture_sampler(data, filter, data->wrap, data->wrapV);
}

int SodiumSetTextureWrap(SodiumTexture texture, SodiumTextureWrap wrap) {
    if (!ctx.initialized || !sodium_check_thread() || ctx.frameActive ||
        (wrap != SODIUM_TEXTURE_WRAP_CLAMP && wrap != SODIUM_TEXTURE_WRAP_REPEAT &&
         wrap != SODIUM_TEXTURE_WRAP_MIRROR)) {
        return 0;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->destroyPending) {
        return 0;
    }
    if (data->wrap == wrap && data->wrapV == wrap) {
        return 1;
    }
    vkDeviceWaitIdle(ctx.device);
    return sodium_apply_texture_sampler(data, data->filter, wrap, wrap);
}

SodiumTextureFilter SodiumGetTextureFilter(SodiumTexture texture) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    return data != NULL ? data->filter : SODIUM_TEXTURE_FILTER_LINEAR;
}

SodiumTextureWrap SodiumGetTextureWrap(SodiumTexture texture) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    return data != NULL ? data->wrap : SODIUM_TEXTURE_WRAP_CLAMP;
}

void SodiumUnloadTexture(SodiumTexture texture) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (!data || data->depthTexture) {
        return;
    }
    if (ctx.frameActive) {
        sodium_retire_texture(texture.id - 1);
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_texture(texture.id - 1);
}

static uint32_t sodium_mip_extent(uint32_t size, uint32_t level);
static void sodium_cmd_mipmap_barrier(VkCommandBuffer commandBuffer, VkImage image,
                                      VkImageLayout oldLayout, VkImageLayout newLayout,
                                      VkAccessFlags sourceAccess, VkAccessFlags targetAccess,
                                      VkPipelineStageFlags sourceStage,
                                      VkPipelineStageFlags targetStage, uint32_t baseLevel,
                                      uint32_t levels);

int SodiumUpdateTexture(SodiumTexture texture, const unsigned char* pixels, int x, int y,
                        int width, int height) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->renderTarget || data->renderAttachment || data->depthTexture ||
        data->destroyPending || pixels == NULL || width <= 0 || height <= 0 || x < 0 || y < 0 ||
        (int64_t)x + (int64_t)width > (int64_t)data->width ||
        (int64_t)y + (int64_t)height > (int64_t)data->height) {
        sodium_set_error("invalid texture update");
        return 0;
    }
    if (data->mipLevels > 1) {
        VkFormatProperties properties;
        vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, data->format, &properties);
        const VkFormatFeatureFlags blitFeatures =
            VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
        if ((properties.optimalTilingFeatures & blitFeatures) != blitFeatures) {
            sodium_set_error("texture format cannot be blitted for mipmaps");
            return 0;
        }
    }
    size_t regionSize = 0;
    if (!sodium_image_alloc_size(width, height, &regionSize)) {
        return 0;
    }
    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    if (!sodium_create_buffer((VkDeviceSize)regionSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              &stagingBuffer, &stagingMemory)) {
        return 0;
    }
    void* mapped = NULL;
    VkResult result = vkMapMemory(ctx.device, stagingMemory, 0, (VkDeviceSize)regionSize, 0,
                                  &mapped);
    if (result != VK_SUCCESS) {
        vkDestroyBuffer(ctx.device, stagingBuffer, NULL);
        vkFreeMemory(ctx.device, stagingMemory, NULL);
        return sodium_vk_fail("vkMapMemory", result);
    }
    memcpy(mapped, pixels, regionSize);
    vkUnmapMemory(ctx.device, stagingMemory);

    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (commandBuffer == VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, stagingBuffer, NULL);
        vkFreeMemory(ctx.device, stagingMemory, NULL);
        return 0;
    }
    sodium_cmd_image_barrier(commandBuffer, data->image,
                             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                             VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
                             VK_ACCESS_TRANSFER_WRITE_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy copy = {0};
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageOffset.x = x;
    copy.imageOffset.y = y;
    copy.imageExtent.width = (uint32_t)width;
    copy.imageExtent.height = (uint32_t)height;
    copy.imageExtent.depth = 1;
    vkCmdCopyBufferToImage(commandBuffer, stagingBuffer, data->image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    if (data->mipLevels > 1) {
        sodium_cmd_mipmap_barrier(commandBuffer, data->image,
                                  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                  VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                                  VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1);
        sodium_cmd_mipmap_barrier(commandBuffer, data->image,
                                  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                  VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_SHADER_READ_BIT,
                                  VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT, 1, data->mipLevels - 1);
        for (uint32_t level = 1; level < data->mipLevels; level++) {
            VkMemoryBarrier barrier = {0};
            barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, NULL, 0,
                                 NULL);
            VkImageBlit blit = {0};
            blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            blit.srcSubresource.mipLevel = level - 1;
            blit.srcSubresource.layerCount = 1;
            blit.srcOffsets[1].x = (int32_t)sodium_mip_extent(data->width, level - 1);
            blit.srcOffsets[1].y = (int32_t)sodium_mip_extent(data->height, level - 1);
            blit.srcOffsets[1].z = 1;
            blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            blit.dstSubresource.mipLevel = level;
            blit.dstSubresource.layerCount = 1;
            blit.dstOffsets[1].x = (int32_t)sodium_mip_extent(data->width, level);
            blit.dstOffsets[1].y = (int32_t)sodium_mip_extent(data->height, level);
            blit.dstOffsets[1].z = 1;
            vkCmdBlitImage(commandBuffer, data->image, VK_IMAGE_LAYOUT_GENERAL, data->image,
                           VK_IMAGE_LAYOUT_GENERAL, 1, &blit, VK_FILTER_LINEAR);
        }
        sodium_cmd_mipmap_barrier(commandBuffer, data->image, VK_IMAGE_LAYOUT_GENERAL,
                                  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                  VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, data->mipLevels);
    } else {
        sodium_cmd_image_barrier(commandBuffer, data->image,
                                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                 VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                                 VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }
    const int ok = sodium_submit_oneshot(commandBuffer);
    vkDestroyBuffer(ctx.device, stagingBuffer, NULL);
    vkFreeMemory(ctx.device, stagingMemory, NULL);
    return ok;
}

static uint32_t sodium_mip_extent(uint32_t size, uint32_t level) {
    const uint32_t extent = size >> level;
    return extent > 0 ? extent : 1;
}

static void sodium_restore_shader_layout(VkImage image) {
    if (image == VK_NULL_HANDLE) {
        return;
    }
    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (commandBuffer == VK_NULL_HANDLE) {
        return;
    }
    sodium_cmd_image_barrier(commandBuffer, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                             VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    (void)sodium_submit_oneshot(commandBuffer);
}

static void sodium_cmd_mipmap_barrier(VkCommandBuffer commandBuffer, VkImage image,
                                      VkImageLayout oldLayout, VkImageLayout newLayout,
                                      VkAccessFlags sourceAccess, VkAccessFlags targetAccess,
                                      VkPipelineStageFlags sourceStage,
                                      VkPipelineStageFlags targetStage, uint32_t baseLevel,
                                      uint32_t levels) {
    VkImageMemoryBarrier barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = baseLevel;
    barrier.subresourceRange.levelCount = levels;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = sourceAccess;
    barrier.dstAccessMask = targetAccess;
    vkCmdPipelineBarrier(commandBuffer, sourceStage, targetStage, 0, 0, NULL, 0, NULL, 1,
                         &barrier);
}

int SodiumGenTextureMipmaps(SodiumTexture texture) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->renderTarget || data->renderAttachment || data->depthTexture ||
        data->destroyPending || data->width == 0 || data->height == 0) {
        sodium_set_error("texture cannot have mipmaps");
        return 0;
    }
    if (ctx.frameActive) {
        sodium_set_error("call SodiumGenTextureMipmaps outside a frame");
        return 0;
    }
    if (data->mipLevels > 1) {
        return 1;
    }
    uint32_t levels = 1;
    for (uint32_t size = data->width > data->height ? data->width : data->height; size > 1;
         size >>= 1) {
        levels++;
    }
    if (levels == 1) {
        return 1;
    }
    VkFormatProperties properties;
    vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, data->format, &properties);
    const VkFormatFeatureFlags blitFeatures =
        VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
    if ((properties.optimalTilingFeatures & blitFeatures) != blitFeatures) {
        sodium_set_error("texture format cannot be blitted for mipmaps");
        return 0;
    }

    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    int mipSubmitted = 0;

    VkImageCreateInfo imageInfo = {0};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = data->format;
    imageInfo.extent.width = data->width;
    imageInfo.extent.height = data->height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = levels;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                      VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkResult result = vkCreateImage(ctx.device, &imageInfo, NULL, &image);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateImage", result);
        goto fail;
    }
    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(ctx.device, image, &requirements);
    VkMemoryAllocateInfo allocation = {0};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex =
        sodium_find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (allocation.memoryTypeIndex == UINT32_MAX) {
        sodium_fail("no memory type for the mipmapped texture");
        goto fail;
    }
    result = vkAllocateMemory(ctx.device, &allocation, NULL, &memory);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkAllocateMemory", result);
        goto fail;
    }
    result = vkBindImageMemory(ctx.device, image, memory, 0);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkBindImageMemory", result);
        goto fail;
    }

    commandBuffer = sodium_allocate_oneshot();
    if (commandBuffer == VK_NULL_HANDLE) {
        goto fail;
    }
    sodium_cmd_image_barrier(commandBuffer, data->image,
                             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                             VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
                             VK_ACCESS_TRANSFER_READ_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT);
    sodium_cmd_mipmap_barrier(commandBuffer, image, VK_IMAGE_LAYOUT_UNDEFINED,
                              VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                              VK_PIPELINE_STAGE_TRANSFER_BIT, 0, levels);

    VkImageCopy copy = {0};
    copy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.srcSubresource.layerCount = 1;
    copy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.dstSubresource.layerCount = 1;
    copy.extent.width = data->width;
    copy.extent.height = data->height;
    copy.extent.depth = 1;
    vkCmdCopyImage(commandBuffer, data->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image,
                   VK_IMAGE_LAYOUT_GENERAL, 1, &copy);

    for (uint32_t level = 1; level < levels; level++) {
        VkMemoryBarrier barrier = {0};
        barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, NULL, 0, NULL);

        VkImageBlit blit = {0};
        blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        blit.srcSubresource.mipLevel = level - 1;
        blit.srcSubresource.layerCount = 1;
        blit.srcOffsets[1].x = (int32_t)sodium_mip_extent(data->width, level - 1);
        blit.srcOffsets[1].y = (int32_t)sodium_mip_extent(data->height, level - 1);
        blit.srcOffsets[1].z = 1;
        blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        blit.dstSubresource.mipLevel = level;
        blit.dstSubresource.layerCount = 1;
        blit.dstOffsets[1].x = (int32_t)sodium_mip_extent(data->width, level);
        blit.dstOffsets[1].y = (int32_t)sodium_mip_extent(data->height, level);
        blit.dstOffsets[1].z = 1;
        vkCmdBlitImage(commandBuffer, image, VK_IMAGE_LAYOUT_GENERAL, image,
                       VK_IMAGE_LAYOUT_GENERAL, 1, &blit, VK_FILTER_LINEAR);
    }

    sodium_cmd_mipmap_barrier(commandBuffer, image, VK_IMAGE_LAYOUT_GENERAL,
                              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                              VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                              VK_PIPELINE_STAGE_TRANSFER_BIT,
                              VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, levels);
    if (!sodium_submit_oneshot(commandBuffer)) {
        commandBuffer = VK_NULL_HANDLE;
        goto fail;
    }
    commandBuffer = VK_NULL_HANDLE;
    mipSubmitted = 1;

    VkImageViewCreateInfo viewInfo = {0};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = data->format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = levels;
    viewInfo.subresourceRange.layerCount = 1;
    result = vkCreateImageView(ctx.device, &viewInfo, NULL, &view);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateImageView", result);
        goto fail;
    }

    const VkImage previousImage = data->image;
    const VkDeviceMemory previousMemory = data->memory;
    const VkImageView previousView = data->view;
    const uint32_t previousLevels = data->mipLevels;
    data->image = image;
    data->memory = memory;
    data->view = view;
    data->mipLevels = levels;
    if (!sodium_refresh_texture_sampler(data)) {
        data->image = previousImage;
        data->memory = previousMemory;
        data->view = previousView;
        data->mipLevels = previousLevels;
        goto fail;
    }
    vkDestroyImageView(ctx.device, previousView, NULL);
    vkDestroyImage(ctx.device, previousImage, NULL);
    vkFreeMemory(ctx.device, previousMemory, NULL);
    sodium_bump_texture_revision();
    return 1;

fail:
    if (mipSubmitted) {
        sodium_restore_shader_layout(data->image);
    }
    if (view != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, view, NULL);
    }
    if (image != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, image, NULL);
    }
    if (memory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, memory, NULL);
    }
    return 0;
}

void SodiumDrawTexture(SodiumTexture texture, float x, float y, SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (!data) {
        return;
    }
    sodium_push_texture_quad(texture.id, x, y, (float)data->width, (float)data->height, 0.0f,
                             0.0f, 1.0f, 1.0f, tint);
}

void SodiumDrawTextureEx(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                         SodiumVec2 origin, float rotation, int flipX, int flipY,
                         SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (!data || data->width == 0 || data->height == 0) {
        return;
    }

    const float textureWidth = (float)data->width;
    const float textureHeight = (float)data->height;
    float u0 = source.x / textureWidth;
    float v0 = source.y / textureHeight;
    float u1 = (source.x + source.width) / textureWidth;
    float v1 = (source.y + source.height) / textureHeight;
    if (flipX) {
        const float swap = u0;
        u0 = u1;
        u1 = swap;
    }
    if (flipY) {
        const float swap = v0;
        v0 = v1;
        v1 = swap;
    }

    SodiumVec2 corners[4] = {
        {dest.x, dest.y},
        {dest.x + dest.width, dest.y},
        {dest.x + dest.width, dest.y + dest.height},
        {dest.x, dest.y + dest.height}};
    if (rotation != 0.0f) {
        const SodiumVec2 pivot = {dest.x + origin.x, dest.y + origin.y};
        for (int index = 0; index < 4; index++) {
            corners[index] = sodium_rotate_point(corners[index], pivot, rotation);
        }
    }

    SodiumVertex* vertices = sodium_allocate_vertices(6, texture.id);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex_uv(corners[0].x, corners[0].y, u0, v0, tint);
    vertices[1] = sodium_make_vertex_uv(corners[1].x, corners[1].y, u1, v0, tint);
    vertices[2] = sodium_make_vertex_uv(corners[2].x, corners[2].y, u1, v1, tint);
    vertices[3] = sodium_make_vertex_uv(corners[0].x, corners[0].y, u0, v0, tint);
    vertices[4] = sodium_make_vertex_uv(corners[2].x, corners[2].y, u1, v1, tint);
    vertices[5] = sodium_make_vertex_uv(corners[3].x, corners[3].y, u0, v1, tint);
}

void SodiumDrawTexturePro(SodiumTexture texture, float x, float y, float width, float height,
                          SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (!data) {
        return;
    }
    const SodiumRectangle source = {0.0f, 0.0f, (float)data->width, (float)data->height};
    const SodiumRectangle dest = {x, y, width, height};
    SodiumDrawTextureEx(texture, source, dest, (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0, tint);
}

void SodiumDrawTextureRec(SodiumTexture texture, SodiumRectangle source, SodiumVec2 position,
                          SodiumColor tint) {
    if (sodium_get_texture(texture) == NULL) {
        return;
    }
    const SodiumRectangle dest = {position.x, position.y, source.width, source.height};
    SodiumDrawTextureEx(texture, source, dest, (SodiumVec2){0.0f, 0.0f}, 0.0f, 0, 0, tint);
}

void SodiumDrawTextureTiled(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                            SodiumVec2 origin, float rotation, float scale, SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || data->width == 0 || data->height == 0 ||
        !(source.width > 0.0f) || !(source.height > 0.0f) || !(dest.width > 0.0f) ||
        !(dest.height > 0.0f) || !isfinite(scale) || !(scale > 0.0f) ||
        !isfinite(rotation) || !isfinite(dest.x) || !isfinite(dest.y) ||
        !isfinite(source.x) || !isfinite(source.y) || !isfinite(origin.x) ||
        !isfinite(origin.y)) {
        return;
    }
    const float tileWidth = source.width * scale;
    const float tileHeight = source.height * scale;
    if (!(tileWidth > 0.0f) || !(tileHeight > 0.0f)) {
        return;
    }
    const float textureWidth = (float)data->width;
    const float textureHeight = (float)data->height;
    const SodiumVec2 pivot = {dest.x + origin.x, dest.y + origin.y};
    const float right = dest.x + dest.width;
    const float bottom = dest.y + dest.height;
    for (float top = dest.y; top < bottom; top += tileHeight) {
        const float tileBottom = top + tileHeight;
        for (float left = dest.x; left < right; left += tileWidth) {
            const float tileRight = left + tileWidth;
            const float x0 = left > dest.x ? left : dest.x;
            const float y0 = top > dest.y ? top : dest.y;
            const float x1 = tileRight < right ? tileRight : right;
            const float y1 = tileBottom < bottom ? tileBottom : bottom;
            if (x1 <= x0 || y1 <= y0) {
                continue;
            }
            const float u0 = (source.x + (x0 - left) / scale) / textureWidth;
            const float v0 = (source.y + (y0 - top) / scale) / textureHeight;
            const float u1 = (source.x + (x1 - left) / scale) / textureWidth;
            const float v1 = (source.y + (y1 - top) / scale) / textureHeight;
            SodiumVec2 corners[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
            if (rotation != 0.0f) {
                for (int index = 0; index < 4; index++) {
                    corners[index] = sodium_rotate_point(corners[index], pivot, rotation);
                }
            }
            SodiumVertex* vertices = sodium_allocate_vertices(6, texture.id);
            if (vertices == NULL) {
                return;
            }
            vertices[0] = sodium_make_vertex_uv(corners[0].x, corners[0].y, u0, v0, tint);
            vertices[1] = sodium_make_vertex_uv(corners[1].x, corners[1].y, u1, v0, tint);
            vertices[2] = sodium_make_vertex_uv(corners[2].x, corners[2].y, u1, v1, tint);
            vertices[3] = sodium_make_vertex_uv(corners[0].x, corners[0].y, u0, v0, tint);
            vertices[4] = sodium_make_vertex_uv(corners[2].x, corners[2].y, u1, v1, tint);
            vertices[5] = sodium_make_vertex_uv(corners[3].x, corners[3].y, u0, v1, tint);
        }
    }
}

void SodiumDrawText(const char* text, float x, float y, float size, SodiumColor tint) {
    if (!text || ctx.fontTextureId == 0 || size <= 0.0f) {
        return;
    }
    const float scale = size / (float)SODIUM_GLYPH_HEIGHT;
    const float advance = (float)(SODIUM_GLYPH_WIDTH + 1) * scale;
    const float lineHeight =
        (float)(SODIUM_GLYPH_HEIGHT + 2) * scale + (float)ctx.textLineSpacing;
    const float glyphWidth = (float)SODIUM_GLYPH_WIDTH * scale;
    const float glyphHeight = (float)SODIUM_GLYPH_HEIGHT * scale;

    float penX = x;
    float penY = y;
    const char* cursor = text;
    while (*cursor != '\0') {
        if (*cursor == '\n') {
            penX = x;
            penY += lineHeight;
            cursor++;
            continue;
        }
        int length = 1;
        const uint32_t codepoint = sodium_utf8_decode(cursor, &length);
        if (codepoint < SODIUM_BUILTIN_GLYPH_COUNT) {
            const float u0 =
                (float)((int)(codepoint % SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_WIDTH + 1) /
                (float)SODIUM_ATLAS_WIDTH;
            const float v0 =
                (float)((int)(codepoint / SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_HEIGHT + 1) /
                (float)SODIUM_ATLAS_HEIGHT;
            const float u1 = u0 + (float)SODIUM_GLYPH_WIDTH / (float)SODIUM_ATLAS_WIDTH;
            const float v1 = v0 + (float)SODIUM_GLYPH_HEIGHT / (float)SODIUM_ATLAS_HEIGHT;
            sodium_push_texture_quad(ctx.fontTextureId, penX, penY, glyphWidth, glyphHeight, u0,
                                     v0, u1, v1, tint);
        }
        penX += advance;
        cursor += length;
    }
}

SodiumVec2 SodiumMeasureText(const char* text, float size) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    if (!text || *text == '\0' || size <= 0.0f) {
        return result;
    }
    const float scale = size / (float)SODIUM_GLYPH_HEIGHT;
    const float advance = (float)(SODIUM_GLYPH_WIDTH + 1) * scale;
    const float lineHeight =
        (float)(SODIUM_GLYPH_HEIGHT + 2) * scale + (float)ctx.textLineSpacing;

    float lineWidth = 0.0f;
    float widest = 0.0f;
    uint32_t lines = 1;
    const char* cursor = text;
    while (*cursor != '\0') {
        if (*cursor == '\n') {
            if (lineWidth > widest) {
                widest = lineWidth;
            }
            lineWidth = 0.0f;
            lines++;
            cursor++;
            continue;
        }
        int length = 1;
        (void)sodium_utf8_decode(cursor, &length);
        lineWidth += advance;
        cursor += length;
    }
    if (lineWidth > widest) {
        widest = lineWidth;
    }
    result.x = widest;
    result.y = lineHeight * (float)lines;
    return result;
}

void SodiumSetTextLineSpacing(int spacing) {
    ctx.textLineSpacing = spacing;
}

void SodiumBeginScissor(float x, float y, float width, float height) {
    if (!ctx.initialized) {
        return;
    }
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height)) {
        x = 0.0f;
        y = 0.0f;
        width = 0.0f;
        height = 0.0f;
    }
    SodiumClip clip;
    clip.x = x;
    clip.y = y;
    clip.width = width;
    clip.height = height;

    if (ctx.clipCount > 0) {
        const SodiumClip* parent = &ctx.clips[ctx.clipCount - 1];
        const float left = x > parent->x ? x : parent->x;
        const float top = y > parent->y ? y : parent->y;
        const float parentRight = parent->x + parent->width;
        const float parentBottom = parent->y + parent->height;
        const float right = (x + width) < parentRight ? (x + width) : parentRight;
        const float bottom = (y + height) < parentBottom ? (y + height) : parentBottom;
        clip.x = left;
        clip.y = top;
        clip.width = right > left ? right - left : 0.0f;
        clip.height = bottom > top ? bottom - top : 0.0f;
    }

    if (!sodium_reserve((void**)&ctx.clips, &ctx.clipCapacity, ctx.clipCount + 1,
                        sizeof(SodiumClip))) {
        return;
    }
    ctx.clips[ctx.clipCount] = clip;
    ctx.clipCount++;
    ctx.scissorDirty = 1;
}

void SodiumEndScissor(void) {
    if (!ctx.initialized) {
        return;
    }
    if (ctx.clipCount > 0) {
        ctx.clipCount--;
        ctx.scissorDirty = 1;
    }
}

void SodiumDrawRectangleLines(float x, float y, float width, float height, float thickness,
                              SodiumColor color) {
    SodiumDrawLine(x, y, x + width, y, thickness, color);
    SodiumDrawLine(x + width, y, x + width, y + height, thickness, color);
    SodiumDrawLine(x + width, y + height, x, y + height, thickness, color);
    SodiumDrawLine(x, y + height, x, y, thickness, color);
}

void SodiumDrawCircleLines(float centerX, float centerY, float radius, float thickness,
                           SodiumColor color) {
    if (radius <= 0.0f || thickness <= 0.0f) {
        return;
    }
    const float inner = radius - thickness * 0.5f;
    const float outer = radius + thickness * 0.5f;
    SodiumVertex* vertices = sodium_allocate_vertices(SODIUM_CIRCLE_SEGMENTS * 6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (uint32_t segment = 0; segment < SODIUM_CIRCLE_SEGMENTS; segment++) {
        const uint32_t step0 = (segment * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS;
        const uint32_t step1 =
            ((segment + 1) * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS % SODIUM_ANGLE_STEPS;
        const float cos0 = sodium_cos_table[step0];
        const float sin0 = sodium_sin_table[step0];
        const float cos1 = sodium_cos_table[step1];
        const float sin1 = sodium_sin_table[step1];

        SodiumVertex* quad = &vertices[segment * 6];
        quad[0] = sodium_make_vertex(centerX + cos0 * inner, centerY + sin0 * inner, color);
        quad[1] = sodium_make_vertex(centerX + cos1 * inner, centerY + sin1 * inner, color);
        quad[2] = sodium_make_vertex(centerX + cos1 * outer, centerY + sin1 * outer, color);
        quad[3] = sodium_make_vertex(centerX + cos0 * inner, centerY + sin0 * inner, color);
        quad[4] = sodium_make_vertex(centerX + cos1 * outer, centerY + sin1 * outer, color);
        quad[5] = sodium_make_vertex(centerX + cos0 * outer, centerY + sin0 * outer, color);
    }
}

void SodiumDrawPolygon(SodiumVec2 center, int sides, float radius, float rotation,
                       SodiumColor color) {
    if (sides < 3 || sides > SODIUM_MAX_POLYGON_SIDES || radius <= 0.0f) {
        return;
    }
    SodiumVertex* vertices = sodium_allocate_vertices((uint32_t)sides * 3, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    const float step = SODIUM_PI * 2.0f / (float)sides;
    const float start = rotation * SODIUM_DEGREES_TO_RADIANS;
    for (int side = 0; side < sides; side++) {
        const float angle0 = start + step * (float)side;
        const float angle1 = start + step * (float)(side + 1);
        SodiumVertex* triangle = &vertices[side * 3];
        triangle[0] = sodium_make_vertex(center.x, center.y, color);
        triangle[1] = sodium_make_vertex(center.x + cosf(angle0) * radius,
                                         center.y + sinf(angle0) * radius, color);
        triangle[2] = sodium_make_vertex(center.x + cosf(angle1) * radius,
                                         center.y + sinf(angle1) * radius, color);
    }
}

SodiumRenderTarget SodiumLoadRenderTarget(int width, int height) {
    SodiumRenderTarget empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || width <= 0 || height <= 0) {
        sodium_set_error("invalid render target");
        return empty;
    }
    return sodium_create_render_target((uint32_t)width, (uint32_t)height,
                                       SODIUM_TARGET_RGBA8, 1, 0, 0, 1);
}

SodiumRenderTarget SodiumLoadRenderTargetDepth(int width, int height) {
    SodiumRenderTarget empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || width <= 0 || height <= 0) {
        sodium_set_error("invalid render target");
        return empty;
    }
    return sodium_create_render_target((uint32_t)width, (uint32_t)height,
                                       SODIUM_TARGET_RGBA8, 1, 1, 1, 0);
}

SodiumRenderTarget SodiumLoadRenderTargetEx(const SodiumRenderTargetDesc* desc) {
    SodiumRenderTarget empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || desc == NULL || desc->width <= 0 ||
        desc->height <= 0) {
        sodium_set_error("invalid render target");
        return empty;
    }
    if (desc->format < SODIUM_TARGET_RGBA8 || desc->format > SODIUM_TARGET_R32F) {
        sodium_set_error("unsupported render target format");
        return empty;
    }
    if (desc->colorCount < 1 || desc->colorCount > 2) {
        sodium_set_error("render target color count must be 1 or 2");
        return empty;
    }
    if (sodium_target_layout(desc->format, desc->colorCount) < 0) {
        sodium_set_error("unsupported render target format combination");
        return empty;
    }
    if (desc->samples != 0 && desc->samples != 1 && desc->samples != 2 && desc->samples != 4 &&
        desc->samples != 8) {
        sodium_set_error("unsupported sample count");
        return empty;
    }
    if (desc->samples > 1 &&
        (desc->format != SODIUM_TARGET_RGBA8 || desc->colorCount != 1)) {
        sodium_set_error("only RGBA8 single targets support MSAA");
        return empty;
    }
    if (desc->samples > 1 && !sodium_supports_sample_count((uint32_t)desc->samples)) {
        sodium_set_error("sample count not supported by the device");
        return empty;
    }
    return sodium_create_render_target((uint32_t)desc->width, (uint32_t)desc->height,
                                       desc->format, desc->colorCount, 0,
                                       (uint32_t)(desc->samples > 0 ? desc->samples : 1),
                                       desc->samples == 0);
}

void SodiumUnloadRenderTarget(SodiumRenderTarget target) {
    if (!ctx.initialized || !sodium_check_thread() || target.id == 0 ||
        target.id > ctx.textureCapacity) {
        return;
    }
    SodiumTextureData* data = &ctx.textures[target.id - 1];
    if (!data->used || !data->renderTarget) {
        return;
    }
    if (ctx.frameActive) {
        sodium_retire_texture(target.id - 1);
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_texture(target.id - 1);
}

int SodiumResizeRenderTarget(SodiumRenderTarget target, int width, int height) {
    if (!ctx.initialized || !sodium_check_thread() || ctx.frameActive || width <= 0 ||
        height <= 0 || target.id == 0 || target.id > ctx.textureCapacity) {
        return 0;
    }
    SodiumTextureData* data = &ctx.textures[target.id - 1];
    if (!data->used || !data->renderTarget) {
        return 0;
    }
    if (data->width == (uint32_t)width && data->height == (uint32_t)height) {
        return 1;
    }
    const SodiumTextureFilter filter = data->filter;
    const SodiumTextureWrap wrap = data->wrap;
    const SodiumTextureWrap wrapV = data->wrapV;
    const int depthTexture = data->depthTextureId != 0;
    const int colorCount = data->colorCount > 0 ? data->colorCount : 1;
    const uint32_t samples = data->samples > 0 ? data->samples : 1;
    const int followSamples = data->followSamples;
    SodiumRenderTargetFormat format = SODIUM_TARGET_RGBA8;
    if (data->layoutId == SODIUM_LAYOUT_RGBA16F || data->layoutId == SODIUM_LAYOUT_RGBA16F_DUAL) {
        format = SODIUM_TARGET_RGBA16F;
    } else if (data->layoutId == SODIUM_LAYOUT_R32F) {
        format = SODIUM_TARGET_R32F;
    }
    vkDeviceWaitIdle(ctx.device);
    const uint32_t slot = target.id - 1;
    uint32_t newSlot = 0;
    if (!sodium_acquire_texture_slot(&newSlot)) {
        return 0;
    }
    if (!sodium_build_render_target(newSlot, (uint32_t)width, (uint32_t)height, format,
                                    colorCount, depthTexture, samples, followSamples)) {
        return 0;
    }
    if (!sodium_apply_texture_sampler(&ctx.textures[newSlot], filter, wrap, wrapV)) {
        sodium_destroy_texture(newSlot);
        return 0;
    }
    const SodiumTextureData previous = ctx.textures[slot];
    ctx.textures[slot] = ctx.textures[newSlot];
    ctx.textures[newSlot] = previous;
    sodium_destroy_texture(newSlot);
    return 1;
}

SodiumTexture SodiumRenderTargetTexture(SodiumRenderTarget target) {
    SodiumTexture texture;
    texture.id = 0;
    if (!ctx.initialized || target.id == 0 || target.id > ctx.textureCapacity) {
        return texture;
    }
    if (!ctx.textures[target.id - 1].used || !ctx.textures[target.id - 1].renderTarget) {
        return texture;
    }
    texture.id = target.id;
    return texture;
}

SodiumTexture SodiumRenderTargetDepthTexture(SodiumRenderTarget target) {
    SodiumTexture texture;
    texture.id = 0;
    if (!ctx.initialized || target.id == 0 || target.id > ctx.textureCapacity) {
        return texture;
    }
    const SodiumTextureData* data = &ctx.textures[target.id - 1];
    if (!data->used || !data->renderTarget || data->depthTextureId == 0) {
        return texture;
    }
    texture.id = data->depthTextureId;
    return texture;
}

int SodiumRenderTargetColorCount(SodiumRenderTarget target) {
    if (!ctx.initialized || target.id == 0 || target.id > ctx.textureCapacity) {
        return 0;
    }
    const SodiumTextureData* data = &ctx.textures[target.id - 1];
    if (!data->used || !data->renderTarget) {
        return 0;
    }
    return data->colorCount;
}

SodiumTexture SodiumRenderTargetColorTexture(SodiumRenderTarget target, int color) {
    SodiumTexture texture;
    texture.id = 0;
    if (!ctx.initialized || target.id == 0 || target.id > ctx.textureCapacity || color < 0) {
        return texture;
    }
    const SodiumTextureData* data = &ctx.textures[target.id - 1];
    if (!data->used || !data->renderTarget || color >= data->colorCount) {
        return texture;
    }
    if (color == 0) {
        texture.id = target.id;
    } else {
        texture.id = data->colorTextureId;
    }
    return texture;
}

void SodiumBeginRenderTargetEx(SodiumRenderTarget target, SodiumPassOptions options) {
    if (!ctx.initialized || !ctx.frameActive) {
        return;
    }
    if (target.id == 0 || target.id > ctx.textureCapacity) {
        return;
    }
    if (!ctx.textures[target.id - 1].used || !ctx.textures[target.id - 1].renderTarget) {
        return;
    }
    if (ctx.currentPass > 0 && ctx.passes[ctx.currentPass].targetId != 0) {
        return;
    }
    if (!isfinite(options.depth)) {
        return;
    }
    float depthValue = options.depth;
    if (depthValue < 0.0f) {
        depthValue = 0.0f;
    }
    if (depthValue > 1.0f) {
        depthValue = 1.0f;
    }
    if (!sodium_reserve((void**)&ctx.passes, &ctx.passCapacity, ctx.passCount + 1,
                        sizeof(SodiumPass))) {
        return;
    }
    ctx.passes[ctx.passCount].targetId = target.id;
    ctx.passes[ctx.passCount].firstRange = ctx.rangeCount;
    ctx.passes[ctx.passCount].clear = options.clearColor != 0;
    ctx.passes[ctx.passCount].clearDepth = options.clearDepth != 0;
    ctx.passes[ctx.passCount].depthValue = depthValue;
    ctx.passes[ctx.passCount].extent.width = ctx.textures[target.id - 1].width;
    ctx.passes[ctx.passCount].extent.height = ctx.textures[target.id - 1].height;
    ctx.passes[ctx.passCount].clearColor = sodium_clear_value(options.color);
    ctx.passes[ctx.passCount].clearColor1 = sodium_clear_value(options.color1);
    ctx.passCount++;
    ctx.scissorDirty = 1;
    ctx.currentPass = ctx.passCount - 1;
}

void SodiumBeginRenderTarget(SodiumRenderTarget target) {
    SodiumPassOptions options;
    options.clearColor = 1;
    options.color = ctx.clearColor;
    options.clearDepth = 1;
    options.depth = 1.0f;
    options.color1 = ctx.clearColor;
    SodiumBeginRenderTargetEx(target, options);
}

void SodiumEndRenderTarget(void) {
    if (!ctx.initialized || !ctx.frameActive) {
        return;
    }
    if (ctx.currentPass == 0 || ctx.passes[ctx.currentPass].targetId == 0) {
        return;
    }
    if (!sodium_reserve((void**)&ctx.passes, &ctx.passCapacity, ctx.passCount + 1,
                        sizeof(SodiumPass))) {
        return;
    }
    ctx.passes[ctx.passCount].targetId = 0;
    ctx.passes[ctx.passCount].firstRange = ctx.rangeCount;
    ctx.passes[ctx.passCount].clear = 0;
    ctx.passes[ctx.passCount].clearDepth = 1;
    ctx.passes[ctx.passCount].depthValue = 1.0f;
    ctx.passes[ctx.passCount].extent = ctx.extent;
    ctx.passes[ctx.passCount].clearColor = sodium_clear_value(ctx.clearColor);
    ctx.passes[ctx.passCount].clearColor1 = sodium_clear_value(ctx.clearColor);
    ctx.passCount++;
    ctx.scissorDirty = 1;
    ctx.currentPass = ctx.passCount - 1;
}

static uint32_t sodium_utf8_decode(const char* text, int* length) {
    const unsigned char* bytes = (const unsigned char*)text;
    *length = 1;
    if (bytes[0] < 0x80) {
        return bytes[0];
    }
    if (bytes[0] >= 0xC2 && bytes[0] <= 0xDF && bytes[1] != 0 &&
        (bytes[1] & 0xC0) == 0x80) {
        *length = 2;
        return ((uint32_t)(bytes[0] & 0x1F) << 6) | (uint32_t)(bytes[1] & 0x3F);
    }
    if (bytes[0] >= 0xE0 && bytes[0] <= 0xEF && bytes[1] != 0 && bytes[2] != 0 &&
        (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80) {
        const uint32_t codepoint = ((uint32_t)(bytes[0] & 0x0F) << 12) |
                                   ((uint32_t)(bytes[1] & 0x3F) << 6) |
                                   (uint32_t)(bytes[2] & 0x3F);
        if (codepoint >= 0x800u && (codepoint < 0xD800u || codepoint > 0xDFFFu)) {
            *length = 3;
            return codepoint;
        }
        return '?';
    }
    if (bytes[0] >= 0xF0 && bytes[0] <= 0xF4 && bytes[1] != 0 && bytes[2] != 0 &&
        bytes[3] != 0 && (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80 &&
        (bytes[3] & 0xC0) == 0x80) {
        const uint32_t codepoint = ((uint32_t)(bytes[0] & 0x07) << 18) |
                                   ((uint32_t)(bytes[1] & 0x3F) << 12) |
                                   ((uint32_t)(bytes[2] & 0x3F) << 6) |
                                   (uint32_t)(bytes[3] & 0x3F);
        if (codepoint >= 0x10000u && codepoint <= 0x10FFFFu) {
            *length = 4;
            return codepoint;
        }
    }
    return '?';
}

static int sodium_font_glyph_index(const SodiumFontData* font, uint32_t codepoint) {
    uint32_t low = 0;
    uint32_t high = font->glyphCount;
    while (low < high) {
        const uint32_t middle = (low + high) / 2;
        if (font->glyphs[middle].codepoint < codepoint) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low < font->glyphCount && font->glyphs[low].codepoint == codepoint) {
        return (int)low;
    }
    return -1;
}

static const SodiumGlyph* sodium_font_glyph(const SodiumFontData* font, uint32_t codepoint) {
    const int index = sodium_font_glyph_index(font, codepoint);
    return index >= 0 ? &font->glyphs[index].glyph : NULL;
}

typedef struct SodiumTextEngine {
    float lineHeight;
    float scale;
    int isFont;
    const SodiumFontData* font;
    SodiumColor tint;
} SodiumTextEngine;

static float sodium_text_advance(const SodiumTextEngine* engine, uint32_t codepoint) {
    if (engine->isFont) {
        const SodiumGlyph* glyph = sodium_font_glyph(engine->font, codepoint);
        const float advance = glyph ? (float)glyph->advance : (float)engine->font->spaceAdvance;
        return advance * engine->scale;
    }
    return (float)(SODIUM_GLYPH_WIDTH + 1) * engine->scale;
}

static void sodium_text_draw_glyph(const SodiumTextEngine* engine, uint32_t codepoint, float x,
                                   float y) {
    if (engine->isFont) {
        const SodiumGlyph* glyph = sodium_font_glyph(engine->font, codepoint);
        if (glyph == NULL || glyph->width <= 0) {
            return;
        }
        sodium_push_texture_quad(engine->font->textureId, x + (float)glyph->offsetX * engine->scale,
                                 y, (float)glyph->width * engine->scale,
                                 (float)glyph->height * engine->scale, glyph->u0, glyph->v0,
                                 glyph->u1, glyph->v1, engine->tint);
        return;
    }
    if (codepoint >= SODIUM_BUILTIN_GLYPH_COUNT || ctx.fontTextureId == 0) {
        return;
    }
    const float u0 = (float)((int)(codepoint % SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_WIDTH + 1) /
                     (float)SODIUM_ATLAS_WIDTH;
    const float v0 = (float)((int)(codepoint / SODIUM_ATLAS_COLUMNS) * SODIUM_GLYPH_CELL_HEIGHT + 1) /
                     (float)SODIUM_ATLAS_HEIGHT;
    const float u1 = u0 + (float)SODIUM_GLYPH_WIDTH / (float)SODIUM_ATLAS_WIDTH;
    const float v1 = v0 + (float)SODIUM_GLYPH_HEIGHT / (float)SODIUM_ATLAS_HEIGHT;
    sodium_push_texture_quad(ctx.fontTextureId, x, y, (float)SODIUM_GLYPH_WIDTH * engine->scale,
                             (float)SODIUM_GLYPH_HEIGHT * engine->scale, u0, v0, u1, v1,
                             engine->tint);
}

static SodiumVec2 sodium_text_layout(const char* text, float x, float y, float maxWidth,
                                     float lineSpacing, SodiumTextAlign align,
                                     const SodiumTextEngine* engine, int draw) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    if (text == NULL || *text == '\0') {
        return result;
    }

    const float lineHeight = engine->lineHeight + lineSpacing;
    const char* cursor = text;
    float penY = y;
    float widest = 0.0f;
    uint32_t lines = 0;

    while (*cursor != '\0') {
        const char* lineStart = cursor;
        const char* lineEnd = cursor;
        const char* next = cursor;
        const char* lastSpace = NULL;
        float width = 0.0f;
        int wrapped = 0;

        const char* scan = cursor;
        while (*scan != '\0' && *scan != '\n') {
            int length = 1;
            const uint32_t codepoint = sodium_utf8_decode(scan, &length);
            const float advance = sodium_text_advance(engine, codepoint);
            if (maxWidth > 0.0f && width + advance > maxWidth && scan != lineStart) {
                if (lastSpace != NULL) {
                    lineEnd = lastSpace;
                    next = lastSpace + 1;
                    while (*next == ' ') {
                        next++;
                    }
                } else {
                    lineEnd = scan;
                    next = scan;
                    if (*next == ' ') {
                        next++;
                    }
                }
                wrapped = 1;
                break;
            }
            if (codepoint == ' ' && width > 0.0f) {
                lastSpace = scan;
            }
            width += advance;
            scan += length;
        }

        if (!wrapped) {
            lineEnd = scan;
            next = (*scan == '\n') ? scan + 1 : scan;
        }

        const char* trimmed = lineEnd;
        while (trimmed > lineStart && trimmed[-1] == ' ') {
            trimmed--;
        }

        float lineWidth = 0.0f;
        const char* measure = lineStart;
        while (measure < trimmed) {
            int length = 1;
            const uint32_t codepoint = sodium_utf8_decode(measure, &length);
            lineWidth += sodium_text_advance(engine, codepoint);
            measure += length;
        }

        float offset = 0.0f;
        if (maxWidth > 0.0f) {
            if (align == SODIUM_TEXT_CENTER) {
                offset = (maxWidth - lineWidth) * 0.5f;
            } else if (align == SODIUM_TEXT_RIGHT) {
                offset = maxWidth - lineWidth;
            }
        }

        if (draw) {
            float penX = x + offset;
            const char* glyphCursor = lineStart;
            while (glyphCursor < trimmed) {
                int length = 1;
                const uint32_t codepoint = sodium_utf8_decode(glyphCursor, &length);
                sodium_text_draw_glyph(engine, codepoint, penX, penY);
                penX += sodium_text_advance(engine, codepoint);
                glyphCursor += length;
            }
        }

        if (lineWidth > widest) {
            widest = lineWidth;
        }
        lines++;
        penY += lineHeight;
        cursor = next;
        if (cursor == lineStart) {
            int length = 1;
            sodium_utf8_decode(cursor, &length);
            cursor += length;
        }
    }

    result.x = widest;
    result.y = (float)lines * lineHeight;
    return result;
}

static int sodium_compare_codepoints(const void* left, const void* right) {
    const uint32_t a = *(const uint32_t*)left;
    const uint32_t b = *(const uint32_t*)right;
    return a < b ? -1 : (a > b ? 1 : 0);
}

static SodiumFont sodium_build_ttf_font(TTF_Font* ttf, int pixelSize,
                                        const uint32_t* requested,
                                        uint32_t requestedCount) {
    SodiumFont empty;
    empty.id = 0;
    if (ttf == NULL || pixelSize <= 0 || !requested || requestedCount == 0) {
        if (ttf != NULL) {
            TTF_CloseFont(ttf);
        }
        sodium_set_error("invalid font request");
        return empty;
    }

    uint32_t* codepoints = malloc(sizeof(uint32_t) * requestedCount);
    SDL_Surface** surfaces = calloc(requestedCount, sizeof(SDL_Surface*));
    SodiumGlyphEntry* entries = calloc(requestedCount, sizeof(SodiumGlyphEntry));
    unsigned char* atlas = NULL;
    SodiumFontData* font = NULL;
    uint32_t slot = 0;

    if (!codepoints || !surfaces || !entries) {
        sodium_set_error("out of memory");
        goto fail;
    }
    memcpy(codepoints, requested, sizeof(uint32_t) * requestedCount);
    qsort(codepoints, requestedCount, sizeof(uint32_t), sodium_compare_codepoints);
    uint32_t count = 0;
    for (uint32_t index = 0; index < requestedCount; index++) {
        if (index == 0 || codepoints[index] != codepoints[index - 1]) {
            codepoints[count++] = codepoints[index];
        }
    }
    if (count == 0) {
        sodium_set_error("invalid font request");
        goto fail;
    }

    int maxWidth = 1;
    int lineHeight = TTF_GetFontHeight(ttf);
    int maxHeight = lineHeight;
    int spaceAdvance = 0;

    for (uint32_t index = 0; index < count; index++) {
        int minx = 0;
        int maxx = 0;
        int miny = 0;
        int maxy = 0;
        int advance = 0;
        entries[index].glyph.advance = -1;
        if (!TTF_GetGlyphMetrics(ttf, codepoints[index], &minx, &maxx, &miny, &maxy, &advance)) {
            continue;
        }
        entries[index].codepoint = codepoints[index];
        entries[index].glyph.advance = advance;
        entries[index].glyph.offsetX = minx;
        if (codepoints[index] == ' ') {
            spaceAdvance = advance;
        }

        SDL_Surface* surface =
            TTF_RenderGlyph_Blended(ttf, codepoints[index], (SDL_Color){255, 255, 255, 255});
        if (surface == NULL) {
            continue;
        }
        SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        if (converted == NULL) {
            continue;
        }
        surfaces[index] = converted;
        if (converted->w > maxWidth) {
            maxWidth = converted->w;
        }
        if (converted->h > maxHeight) {
            maxHeight = converted->h;
        }
    }

    const int cellWidth = maxWidth + 4;
    const int cellHeight = maxHeight + 4;
    const int columns = SODIUM_FONT_ATLAS_COLUMNS;
    const int rows = (int)((count + (uint32_t)columns - 1) / (uint32_t)columns);
    const int atlasWidth = columns * cellWidth;
    const int atlasHeight = rows * cellHeight;
    atlas = calloc((size_t)atlasWidth * (size_t)atlasHeight * 4, 1);
    if (atlas == NULL) {
        sodium_set_error("out of memory");
        goto fail;
    }

    uint32_t valid = 0;
    for (uint32_t index = 0; index < count; index++) {
        if (entries[index].glyph.advance < 0) {
            continue;
        }
        SodiumGlyphEntry entry = entries[index];
        if (surfaces[index] != NULL) {
            const int cellX = (int)(valid % (uint32_t)columns) * cellWidth;
            const int cellY = (int)(valid / (uint32_t)columns) * cellHeight;
            const int width = surfaces[index]->w;
            const int height = surfaces[index]->h;
            for (int row = 0; row < height; row++) {
                memcpy(atlas + ((size_t)(cellY + 2 + row) * (size_t)atlasWidth +
                                (size_t)cellX + 2) * 4,
                       (unsigned char*)surfaces[index]->pixels +
                           (size_t)row * (size_t)surfaces[index]->pitch,
                       (size_t)width * 4);
            }
            entry.glyph.width = width;
            entry.glyph.height = height;
            entry.glyph.u0 = (float)(cellX + 2) / (float)atlasWidth;
            entry.glyph.v0 = (float)(cellY + 2) / (float)atlasHeight;
            entry.glyph.u1 = (float)(cellX + 2 + width) / (float)atlasWidth;
            entry.glyph.v1 = (float)(cellY + 2 + height) / (float)atlasHeight;
        }
        entries[valid++] = entry;
    }

    if (valid == 0) {
        sodium_set_error("font has no usable glyphs");
        goto fail;
    }
    if (!sodium_acquire_font_slot(&slot)) {
        goto fail;
    }
    font = &ctx.fonts[slot];
    memset(font, 0, sizeof *font);
    font->lineHeight = lineHeight;
    font->spaceAdvance = spaceAdvance > 0 ? spaceAdvance : (lineHeight / 3 > 0 ? lineHeight / 3 : 1);
    font->glyphs = entries;
    font->glyphCount = valid;
    entries = NULL;

    {
        const SodiumTexture texture = sodium_create_texture(
            atlas, (uint32_t)atlasWidth, (uint32_t)atlasHeight, (uint32_t)atlasWidth * 4);
        if (texture.id == 0) {
            free(font->glyphs);
            memset(font, 0, sizeof *font);
            goto fail;
        }
        font->textureId = texture.id;
    }
    font->used = 1;

    for (uint32_t index = 0; index < count; index++) {
        if (surfaces[index] != NULL) {
            SDL_DestroySurface(surfaces[index]);
        }
    }
    free(surfaces);
    free(codepoints);
    free(atlas);

    SodiumFont handle;
    handle.id = slot + 1;
    TTF_CloseFont(ttf);
    return handle;

fail:
    if (surfaces != NULL) {
        for (uint32_t index = 0; index < requestedCount; index++) {
            if (surfaces[index] != NULL) {
                SDL_DestroySurface(surfaces[index]);
            }
        }
        free(surfaces);
    }
    free(entries);
    free(codepoints);
    free(atlas);
    TTF_CloseFont(ttf);
    return empty;
}

static int sodium_default_codepoints(uint32_t* codepoints) {
    static const uint32_t punctuation[] = {0x2013, 0x2014, 0x2018, 0x2019,
                                           0x201C, 0x201D, 0x2026, 0x20AC};
    int count = 0;
    for (uint32_t codepoint = 32; codepoint <= 126; codepoint++) {
        codepoints[count++] = codepoint;
    }
    for (uint32_t codepoint = 160; codepoint <= 255; codepoint++) {
        codepoints[count++] = codepoint;
    }
    for (size_t index = 0; index < sizeof punctuation / sizeof punctuation[0]; index++) {
        codepoints[count++] = punctuation[index];
    }
    return count;
}

static SodiumFont sodium_create_ttf_font(const char* fileName, int pixelSize,
                                         const uint32_t* requested, uint32_t requestedCount) {
    SodiumFont empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || !fileName || pixelSize <= 0 ||
        pixelSize > SODIUM_MAX_FONT_PIXEL_SIZE || !requested || requestedCount == 0) {
        sodium_set_error("invalid font request");
        return empty;
    }
    TTF_Font* ttf = TTF_OpenFont(fileName, (float)pixelSize);
    if (ttf == NULL) {
        sodium_set_sdl_error("TTF_OpenFont");
        return empty;
    }
    return sodium_build_ttf_font(ttf, pixelSize, requested, requestedCount);
}

SodiumFont SodiumLoadFont(const char* fileName, int pixelSize) {
    uint32_t codepoints[SODIUM_DEFAULT_GLYPH_COUNT];
    const int count = sodium_default_codepoints(codepoints);
    return sodium_create_ttf_font(fileName, pixelSize, codepoints, (uint32_t)count);
}

SodiumFont SodiumLoadFontFromMemory(const unsigned char* data, int dataSize, int pixelSize) {
    SodiumFont empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || data == NULL || dataSize <= 0 ||
        pixelSize <= 0 || pixelSize > SODIUM_MAX_FONT_PIXEL_SIZE) {
        sodium_set_error("invalid font request");
        return empty;
    }
    uint32_t codepoints[SODIUM_DEFAULT_GLYPH_COUNT];
    const int count = sodium_default_codepoints(codepoints);
    SDL_IOStream* stream = SDL_IOFromMem((void*)data, (size_t)dataSize);
    if (stream == NULL) {
        sodium_set_sdl_error("SDL_IOFromMem");
        return empty;
    }
    TTF_Font* ttf = TTF_OpenFontIO(stream, false, (float)pixelSize);
    if (ttf == NULL) {
        sodium_set_sdl_error("TTF_OpenFontIO");
        SDL_CloseIO(stream);
        return empty;
    }
    const SodiumFont font = sodium_build_ttf_font(ttf, pixelSize, codepoints, (uint32_t)count);
    SDL_CloseIO(stream);
    return font;
}

SodiumFont SodiumLoadFontCodepoints(const char* fileName, int pixelSize, const int* codepoints,
                                    int count) {
    SodiumFont empty;
    empty.id = 0;
    if (!fileName || pixelSize <= 0 || codepoints == NULL || count <= 0) {
        sodium_set_error("invalid font request");
        return empty;
    }
    uint32_t* list = malloc(sizeof(uint32_t) * (size_t)count);
    if (list == NULL) {
        sodium_set_error("out of memory");
        return empty;
    }
    for (int index = 0; index < count; index++) {
        list[index] = codepoints[index] > 0 ? (uint32_t)codepoints[index] : (uint32_t)'?';
    }
    const SodiumFont font = sodium_create_ttf_font(fileName, pixelSize, list, (uint32_t)count);
    free(list);
    return font;
}

SodiumTexture SodiumFontTexture(SodiumFont font) {
    SodiumTexture texture;
    texture.id = 0;
    if (!ctx.initialized || font.id == 0 || font.id > ctx.fontCapacity) {
        return texture;
    }
    const SodiumFontData* data = &ctx.fonts[font.id - 1];
    if (data->used) {
        texture.id = data->textureId;
    }
    return texture;
}

int SodiumGetGlyphIndex(SodiumFont font, int codepoint) {
    if (!ctx.initialized || font.id == 0 || font.id > ctx.fontCapacity || codepoint < 0) {
        return -1;
    }
    const SodiumFontData* data = &ctx.fonts[font.id - 1];
    if (!data->used) {
        return -1;
    }
    return sodium_font_glyph_index(data, (uint32_t)codepoint);
}

void SodiumUnloadFont(SodiumFont font) {
    if (!ctx.initialized || !sodium_check_thread() || font.id == 0 ||
        font.id > ctx.fontCapacity) {
        return;
    }
    SodiumFontData* data = &ctx.fonts[font.id - 1];
    if (!data->used) {
        return;
    }
    if (ctx.frameActive) {
        sodium_retire_font(font.id - 1);
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_font(font.id - 1);
}

int SodiumReloadFont(SodiumFont font, const char* fileName, int pixelSize) {
    if (!ctx.initialized || !sodium_check_thread() || fileName == NULL || pixelSize <= 0 ||
        font.id == 0 || font.id > ctx.fontCapacity) {
        return 0;
    }
    const SodiumFontData* data = &ctx.fonts[font.id - 1];
    if (!data->used || data->destroyPending) {
        return 0;
    }
    if (ctx.frameActive) {
        return sodium_queue_reload(1, (SodiumTexture){0}, font, fileName, pixelSize);
    }
    const uint32_t slot = font.id - 1;
    const uint32_t oldTextureId = data->textureId;
    SodiumTextureFilter filter = SODIUM_TEXTURE_FILTER_LINEAR;
    SodiumTextureWrap wrap = SODIUM_TEXTURE_WRAP_CLAMP;
    SodiumTextureWrap wrapV = SODIUM_TEXTURE_WRAP_CLAMP;
    if (oldTextureId > 0 && oldTextureId <= ctx.textureCapacity) {
        filter = ctx.textures[oldTextureId - 1].filter;
        wrap = ctx.textures[oldTextureId - 1].wrap;
        wrapV = ctx.textures[oldTextureId - 1].wrapV;
    }
    const SodiumFont replacement = SodiumLoadFont(fileName, pixelSize);
    if (replacement.id == 0) {
        return 0;
    }
    const uint32_t replacementSlot = replacement.id - 1;
    const uint32_t newTextureId = ctx.fonts[replacementSlot].textureId;
    if (oldTextureId > 0 && newTextureId > 0 && oldTextureId != newTextureId) {
        SodiumTextureData* newTexture = &ctx.textures[newTextureId - 1];
        if (newTexture->filter != filter || newTexture->wrap != wrap ||
            newTexture->wrapV != wrapV) {
            newTexture->filter = filter;
            newTexture->wrap = wrap;
            newTexture->wrapV = wrapV;
            if (!sodium_refresh_texture_sampler(newTexture)) {
                newTexture->filter = SODIUM_TEXTURE_FILTER_LINEAR;
                newTexture->wrap = SODIUM_TEXTURE_WRAP_CLAMP;
                newTexture->wrapV = SODIUM_TEXTURE_WRAP_CLAMP;
                SodiumUnloadFont(replacement);
                return 0;
            }
        }
    }
    if (oldTextureId > 0 && newTextureId > 0 && oldTextureId != newTextureId) {
        const SodiumTextureData previousTexture = ctx.textures[oldTextureId - 1];
        ctx.textures[oldTextureId - 1] = ctx.textures[newTextureId - 1];
        ctx.textures[newTextureId - 1] = previousTexture;
        ctx.fonts[slot].textureId = newTextureId;
        ctx.fonts[replacementSlot].textureId = oldTextureId;
    } else if (oldTextureId == newTextureId) {
        ctx.fonts[replacementSlot].textureId = 0;
    }
    const SodiumFontData previous = ctx.fonts[slot];
    ctx.fonts[slot] = ctx.fonts[replacementSlot];
    ctx.fonts[replacementSlot] = previous;
    sodium_retire_font(replacementSlot);
    return 1;
}

static int sodium_font_engine(SodiumFont font, SodiumColor tint, SodiumTextEngine* engine) {
    if (font.id == 0 || font.id > ctx.fontCapacity) {
        return 0;
    }
    const SodiumFontData* data = &ctx.fonts[font.id - 1];
    if (!data->used) {
        return 0;
    }
    engine->lineHeight = (float)data->lineHeight + (float)ctx.textLineSpacing;
    engine->scale = 1.0f;
    engine->isFont = 1;
    engine->font = data;
    engine->tint = tint;
    return 1;
}

static SodiumTextEngine sodium_builtin_engine(float size, SodiumColor tint) {
    SodiumTextEngine engine;
    engine.lineHeight = (float)(SODIUM_GLYPH_HEIGHT + 2) *
                            (size / (float)SODIUM_GLYPH_HEIGHT) +
                        (float)ctx.textLineSpacing;
    engine.scale = size / (float)SODIUM_GLYPH_HEIGHT;
    engine.isFont = 0;
    engine.font = NULL;
    engine.tint = tint;
    return engine;
}

void SodiumDrawTextFont(SodiumFont font, const char* text, float x, float y, SodiumColor tint) {
    SodiumTextEngine engine;
    if (!text || !sodium_font_engine(font, tint, &engine)) {
        return;
    }
    (void)sodium_text_layout(text, x, y, 0.0f, 0.0f, SODIUM_TEXT_LEFT, &engine, 1);
}

SodiumVec2 SodiumMeasureTextFont(SodiumFont font, const char* text) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    SodiumTextEngine engine;
    if (!text || !sodium_font_engine(font, (SodiumColor){255, 255, 255, 255}, &engine)) {
        return result;
    }
    return sodium_text_layout(text, 0.0f, 0.0f, 0.0f, 0.0f, SODIUM_TEXT_LEFT, &engine, 0);
}

void SodiumDrawTextStyle(const char* text, float x, float y, SodiumTextStyle style,
                         SodiumColor tint) {
    if (!text || style.size <= 0.0f) {
        return;
    }
    const SodiumTextEngine engine = sodium_builtin_engine(style.size, tint);
    (void)sodium_text_layout(text, x, y, style.maxWidth, style.lineSpacing, style.align, &engine, 1);
}

SodiumVec2 SodiumMeasureTextStyle(const char* text, SodiumTextStyle style) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    if (!text || style.size <= 0.0f) {
        return result;
    }
    const SodiumTextEngine engine = sodium_builtin_engine(style.size, (SodiumColor){255, 255, 255, 255});
    return sodium_text_layout(text, 0.0f, 0.0f, style.maxWidth, style.lineSpacing, style.align,
                              &engine, 0);
}

void SodiumDrawTextFontStyle(SodiumFont font, const char* text, float x, float y,
                             SodiumTextStyle style, SodiumColor tint) {
    SodiumTextEngine engine;
    if (!text || !sodium_font_engine(font, tint, &engine)) {
        return;
    }
    (void)sodium_text_layout(text, x, y, style.maxWidth, style.lineSpacing, style.align, &engine, 1);
}

SodiumVec2 SodiumMeasureTextFontStyle(SodiumFont font, const char* text, SodiumTextStyle style) {
    SodiumVec2 result;
    result.x = 0.0f;
    result.y = 0.0f;
    SodiumTextEngine engine;
    if (!text || !sodium_font_engine(font, (SodiumColor){255, 255, 255, 255}, &engine)) {
        return result;
    }
    return sodium_text_layout(text, 0.0f, 0.0f, style.maxWidth, style.lineSpacing, style.align,
                              &engine, 0);
}

static void sodium_wrap_put(char* buffer, int capacity, int* needed, char value) {
    if (buffer != NULL && capacity > 0 && *needed < capacity - 1) {
        buffer[*needed] = value;
    }
    (*needed)++;
}

static int sodium_wrap_layout(const SodiumTextEngine* engine, const char* text, float maxWidth,
                              char* buffer, int capacity) {
    int needed = 0;
    const char* cursor = text;
    while (*cursor != '\0') {
        const char* lineStart = cursor;
        const char* lineEnd = cursor;
        const char* next = cursor;
        const char* lastSpace = NULL;
        float width = 0.0f;
        int wrapped = 0;

        const char* scan = cursor;
        while (*scan != '\0' && *scan != '\n') {
            int length = 1;
            const uint32_t codepoint = sodium_utf8_decode(scan, &length);
            const float advance = sodium_text_advance(engine, codepoint);
            if (maxWidth > 0.0f && width + advance > maxWidth && scan != lineStart) {
                if (lastSpace != NULL) {
                    lineEnd = lastSpace;
                    next = lastSpace + 1;
                    while (*next == ' ') {
                        next++;
                    }
                } else {
                    lineEnd = scan;
                    next = scan;
                    if (*next == ' ') {
                        next++;
                    }
                }
                wrapped = 1;
                break;
            }
            if (codepoint == ' ' && width > 0.0f) {
                lastSpace = scan;
            }
            width += advance;
            scan += length;
        }

        if (!wrapped) {
            lineEnd = scan;
            next = (*scan == '\n') ? scan + 1 : scan;
        }

        const char* trimmed = lineEnd;
        while (trimmed > lineStart && trimmed[-1] == ' ') {
            trimmed--;
        }
        for (const char* value = lineStart; value < trimmed; value++) {
            sodium_wrap_put(buffer, capacity, &needed, *value);
        }
        if (*next != '\0' || *scan == '\n') {
            sodium_wrap_put(buffer, capacity, &needed, '\n');
        }

        cursor = next;
        if (cursor == lineStart) {
            int length = 1;
            (void)sodium_utf8_decode(cursor, &length);
            cursor += length;
        }
    }
    if (buffer != NULL && capacity > 0) {
        buffer[needed < capacity ? needed : capacity - 1] = '\0';
    }
    return needed + 1;
}

int SodiumWrapText(const char* text, float size, float maxWidth, char* buffer, int capacity) {
    if (text == NULL || !(size > 0.0f) || !isfinite(size) || !isfinite(maxWidth)) {
        return 0;
    }
    const SodiumTextEngine engine =
        sodium_builtin_engine(size, (SodiumColor){255, 255, 255, 255});
    return sodium_wrap_layout(&engine, text, maxWidth, buffer, capacity);
}

int SodiumWrapTextFont(SodiumFont font, const char* text, float maxWidth, char* buffer,
                       int capacity) {
    SodiumTextEngine engine;
    if (text == NULL || !isfinite(maxWidth) ||
        !sodium_font_engine(font, (SodiumColor){255, 255, 255, 255}, &engine)) {
        return 0;
    }
    return sodium_wrap_layout(&engine, text, maxWidth, buffer, capacity);
}

static char* sodium_text_map_case(const char* text, int upper) {
    if (text == NULL) {
        return NULL;
    }
    const size_t length = SDL_strlen(text);
    char* result = SDL_malloc(length + 1);
    if (result == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    for (size_t index = 0; index <= length; index++) {
        char character = text[index];
        if (upper && character >= 'a' && character <= 'z') {
            character = (char)(character - ('a' - 'A'));
        } else if (!upper && character >= 'A' && character <= 'Z') {
            character = (char)(character + ('a' - 'A'));
        }
        result[index] = character;
    }
    return result;
}

char* SodiumTextToUpper(const char* text) {
    return sodium_text_map_case(text, 1);
}

char* SodiumTextToLower(const char* text) {
    return sodium_text_map_case(text, 0);
}

int SodiumTextToInteger(const char* text) {
    if (text == NULL) {
        return 0;
    }
    return (int)SDL_strtol(text, NULL, 10);
}

float SodiumTextToFloat(const char* text) {
    if (text == NULL) {
        return 0.0f;
    }
    return (float)SDL_strtod(text, NULL);
}

char* SodiumTextSubtext(const char* text, int position, int length) {
    if (text == NULL) {
        return NULL;
    }
    const size_t textLength = SDL_strlen(text);
    size_t start = position < 0 ? 0u : (size_t)position;
    if (start > textLength) {
        start = textLength;
    }
    size_t count = length < 0 ? 0u : (size_t)length;
    if (count > textLength - start) {
        count = textLength - start;
    }
    char* result = SDL_malloc(count + 1);
    if (result == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    SDL_memcpy(result, text + start, count);
    result[count] = '\0';
    return result;
}

int SodiumTextFindIndex(const char* text, const char* find) {
    if (text == NULL || find == NULL || find[0] == '\0') {
        return -1;
    }
    const char* found = SDL_strstr(text, find);
    if (found == NULL) {
        return -1;
    }
    const size_t index = (size_t)(found - text);
    return index > (size_t)INT_MAX ? -1 : (int)index;
}

char* SodiumTextReplace(const char* text, const char* replace, const char* by) {
    if (text == NULL || replace == NULL || by == NULL) {
        return NULL;
    }
    if (replace[0] == '\0') {
        return SDL_strdup(text);
    }
    const size_t replaceLength = SDL_strlen(replace);
    const size_t byLength = SDL_strlen(by);
    const size_t textLength = SDL_strlen(text);
    size_t count = 0;
    const char* cursor = text;
    while ((cursor = SDL_strstr(cursor, replace)) != NULL) {
        count++;
        cursor += replaceLength;
    }
    size_t resultLength = textLength;
    if (byLength >= replaceLength) {
        const size_t delta = byLength - replaceLength;
        if (delta != 0 && count > (SIZE_MAX - 1u - textLength) / delta) {
            sodium_set_error("out of memory");
            return NULL;
        }
        resultLength += count * delta;
    } else {
        const size_t delta = replaceLength - byLength;
        resultLength -= count * delta;
    }
    char* result = SDL_malloc(resultLength + 1);
    if (result == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    char* write = result;
    cursor = text;
    const char* found = NULL;
    while ((found = SDL_strstr(cursor, replace)) != NULL) {
        const size_t chunk = (size_t)(found - cursor);
        SDL_memcpy(write, cursor, chunk);
        write += chunk;
        if (byLength > 0) {
            SDL_memcpy(write, by, byLength);
            write += byLength;
        }
        cursor = found + replaceLength;
    }
    const size_t written = (size_t)(write - result);
    SDL_strlcpy(write, cursor, resultLength - written + 1);
    return result;
}

char* SodiumTextJoin(const char* const* textList, int count, const char* delimiter) {
    if (textList == NULL || count < 0) {
        return NULL;
    }
    const char* separator = delimiter != NULL ? delimiter : "";
    const size_t separatorLength = SDL_strlen(separator);
    size_t length = 1;
    for (int index = 0; index < count; index++) {
        if (textList[index] != NULL) {
            const size_t partLength = SDL_strlen(textList[index]);
            if (partLength > SIZE_MAX - length) {
                sodium_set_error("out of memory");
                return NULL;
            }
            length += partLength;
        }
        if (index + 1 < count) {
            if (separatorLength > SIZE_MAX - length) {
                sodium_set_error("out of memory");
                return NULL;
            }
            length += separatorLength;
        }
    }
    char* result = SDL_malloc(length);
    if (result == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    char* write = result;
    for (int index = 0; index < count; index++) {
        const char* part = textList[index] != NULL ? textList[index] : "";
        const size_t partLength = SDL_strlen(part);
        SDL_memcpy(write, part, partLength);
        write += partLength;
        if (index + 1 < count) {
            SDL_memcpy(write, separator, separatorLength);
            write += separatorLength;
        }
    }
    *write = '\0';
    return result;
}

char** SodiumTextSplit(const char* text, char delimiter, int* count) {
    if (count != NULL) {
        *count = 0;
    }
    if (text == NULL || count == NULL) {
        return NULL;
    }
    const size_t length = SDL_strlen(text);
    if (length == 0) {
        return NULL;
    }
    size_t parts = 1;
    for (size_t index = 0; index < length; index++) {
        if (text[index] == delimiter) {
            parts++;
        }
    }
    if (parts > (size_t)INT_MAX || parts > SIZE_MAX / sizeof(char*)) {
        sodium_set_error("out of memory");
        return NULL;
    }
    char** list = SDL_malloc(parts * sizeof(char*));
    if (list == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    size_t partIndex = 0;
    const char* start = text;
    for (size_t index = 0; index <= length; index++) {
        if (index < length && text[index] != delimiter) {
            continue;
        }
        const size_t partLength = (size_t)(text + index - start);
        char* part = SDL_malloc(partLength + 1);
        if (part == NULL) {
            for (size_t freeIndex = 0; freeIndex < partIndex; freeIndex++) {
                SDL_free(list[freeIndex]);
            }
            SDL_free(list);
            sodium_set_error("out of memory");
            return NULL;
        }
        SDL_memcpy(part, start, partLength);
        part[partLength] = '\0';
        list[partIndex++] = part;
        start = text + index + 1;
    }
    *count = (int)partIndex;
    return list;
}

void SodiumTextSplitFree(char** list, int count) {
    if (list == NULL) {
        return;
    }
    for (int index = 0; index < count; index++) {
        SDL_free(list[index]);
    }
    SDL_free(list);
}

int SodiumTextLength(const char* text) {
    if (text == NULL) {
        return 0;
    }
    const size_t length = SDL_strlen(text);
    return length > (size_t)INT_MAX ? INT_MAX : (int)length;
}

int SodiumTextIsEqual(const char* first, const char* second) {
    if (first == NULL || second == NULL) {
        return first == second;
    }
    return SDL_strcmp(first, second) == 0;
}

char* SodiumTextFormatV(const char* format, va_list args) {
    if (format == NULL) {
        return NULL;
    }
    va_list copy;
    va_copy(copy, args);
    const int needed = SDL_vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (needed < 0) {
        sodium_set_error("text format failed");
        return NULL;
    }
    char* buffer = SDL_malloc((size_t)needed + 1u);
    if (buffer == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    SDL_vsnprintf(buffer, (size_t)needed + 1u, format, args);
    return buffer;
}

char* SodiumTextFormat(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char* result = SodiumTextFormatV(format, args);
    va_end(args);
    return result;
}

void SodiumTextAppend(char* text, const char* append, int* position) {
    if (text == NULL || append == NULL || position == NULL || *position < 0) {
        return;
    }
    const size_t length = SDL_strlen(append);
    if (length > (size_t)(INT_MAX - *position)) {
        return;
    }
    SDL_memcpy(text + *position, append, length);
    text[*position + (int)length] = '\0';
    *position += (int)length;
}

static char* sodium_text_named_case(const char* text, int style) {
    if (text == NULL) {
        return NULL;
    }
    const size_t length = SDL_strlen(text);
    char* result = SDL_malloc(length + 1u);
    if (result == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    size_t write = 0;
    int newWord = 1;
    int wroteAny = 0;
    for (size_t index = 0; index < length; index++) {
        const unsigned char character = (unsigned char)text[index];
        const int alphanumeric = (character >= '0' && character <= '9') ||
                                 (character >= 'a' && character <= 'z') ||
                                 (character >= 'A' && character <= 'Z');
        if (!alphanumeric) {
            newWord = 1;
            if (style == 2 && wroteAny && write > 0 && result[write - 1] != '_') {
                result[write++] = '_';
            }
            continue;
        }
        char output = (char)character;
        if (output >= 'A' && output <= 'Z') {
            output = (char)(output - 'A' + 'a');
        }
        if (style == 2) {
            result[write++] = output;
        } else if (newWord) {
            const int capitalize = style == 0 || wroteAny;
            result[write++] =
                capitalize && output >= 'a' && output <= 'z' ? (char)(output - 'a' + 'A')
                                                             : output;
        } else {
            result[write++] = output;
        }
        wroteAny = 1;
        newWord = 0;
    }
    while (style == 2 && write > 0 && result[write - 1] == '_') {
        write--;
    }
    result[write] = '\0';
    return result;
}

char* SodiumTextToPascal(const char* text) {
    return sodium_text_named_case(text, 0);
}

char* SodiumTextToCamel(const char* text) {
    return sodium_text_named_case(text, 1);
}

char* SodiumTextToSnake(const char* text) {
    return sodium_text_named_case(text, 2);
}

static int sodium_text_encode_codepoint(uint32_t codepoint, char bytes[4]) {
    if (codepoint < 0x80u) {
        bytes[0] = (char)codepoint;
        return 1;
    }
    if (codepoint < 0x800u) {
        bytes[0] = (char)(0xC0u | (codepoint >> 6));
        bytes[1] = (char)(0x80u | (codepoint & 0x3Fu));
        return 2;
    }
    if (codepoint < 0x10000u) {
        if (codepoint >= 0xD800u && codepoint <= 0xDFFFu) {
            bytes[0] = '?';
            return 1;
        }
        bytes[0] = (char)(0xE0u | (codepoint >> 12));
        bytes[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        bytes[2] = (char)(0x80u | (codepoint & 0x3Fu));
        return 3;
    }
    if (codepoint <= 0x10FFFFu) {
        bytes[0] = (char)(0xF0u | (codepoint >> 18));
        bytes[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
        bytes[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        bytes[3] = (char)(0x80u | (codepoint & 0x3Fu));
        return 4;
    }
    bytes[0] = '?';
    return 1;
}

void SodiumDrawTextCodepoints(SodiumFont font, const int* codepoints, int count,
                              SodiumVec2 position, float size, SodiumColor tint) {
    if (!ctx.initialized || codepoints == NULL || count <= 0 || !(size > 0.0f) ||
        !isfinite(size) || !isfinite(position.x) || !isfinite(position.y)) {
        return;
    }
    if ((size_t)count > (SIZE_MAX - 1u) / 4u) {
        return;
    }
    char* text = SDL_malloc((size_t)count * 4u + 1u);
    if (text == NULL) {
        sodium_set_error("out of memory");
        return;
    }
    size_t length = 0;
    for (int index = 0; index < count; index++) {
        char bytes[4];
        if (codepoints[index] < 0) {
            bytes[0] = '?';
            text[length++] = bytes[0];
            continue;
        }
        const int encoded = sodium_text_encode_codepoint((uint32_t)codepoints[index], bytes);
        SDL_memcpy(text + length, bytes, (size_t)encoded);
        length += (size_t)encoded;
    }
    text[length] = '\0';
    SodiumTextEngine engine;
    if (font.id == 0) {
        engine = sodium_builtin_engine(size, tint);
    } else if (sodium_font_engine(font, tint, &engine)) {
        const SodiumFontData* data = &ctx.fonts[font.id - 1];
        const float baked = data->lineHeight > 0 ? (float)data->lineHeight : 1.0f;
        engine.scale = size / baked;
        engine.lineHeight = size;
    } else {
        SDL_free(text);
        return;
    }
    (void)sodium_text_layout(text, position.x, position.y, 0.0f, 0.0f, SODIUM_TEXT_LEFT,
                             &engine, 1);
    SDL_free(text);
}

void SodiumDrawTextCodepoint(SodiumFont font, int codepoint, SodiumVec2 position, float size,
                             SodiumColor tint) {
    SodiumDrawTextCodepoints(font, &codepoint, 1, position, size, tint);
}

int SodiumGetCodepointCount(const char* text) {
    if (text == NULL) {
        return 0;
    }
    int count = 0;
    const char* cursor = text;
    while (*cursor != '\0') {
        int length = 1;
        (void)sodium_utf8_decode(cursor, &length);
        cursor += length;
        count++;
    }
    return count;
}

int SodiumGetCodepoint(const char* text, int* codepointSize) {
    if (codepointSize != NULL) {
        *codepointSize = 0;
    }
    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    int length = 1;
    const uint32_t codepoint = sodium_utf8_decode(text, &length);
    if (codepointSize != NULL) {
        *codepointSize = length;
    }
    return (int)codepoint;
}

int SodiumGetCodepointNext(const char* text, int* codepointSize) {
    return SodiumGetCodepoint(text, codepointSize);
}

int SodiumGetCodepointPrevious(const char* text, int* codepointSize) {
    if (codepointSize != NULL) {
        *codepointSize = 1;
    }
    if (text == NULL) {
        return '?';
    }
    const unsigned char* cursor = (const unsigned char*)text;
    do {
        cursor--;
    } while ((*cursor & 0xC0u) == 0x80u);
    int length = 1;
    const uint32_t codepoint = sodium_utf8_decode((const char*)cursor, &length);
    if (codepointSize != NULL) {
        *codepointSize = length;
    }
    return (int)codepoint;
}

const char* SodiumCodepointToUTF8(int codepoint, int* utf8Size) {
    static _Thread_local char buffer[5];
    memset(buffer, 0, sizeof buffer);
    int size = 0;
    if (codepoint >= 0 && codepoint <= 0x10FFFF && !(codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        size = sodium_text_encode_codepoint((uint32_t)codepoint, buffer);
    } else {
        buffer[0] = '?';
        size = 1;
    }
    if (utf8Size != NULL) {
        *utf8Size = size;
    }
    return buffer;
}

char* SodiumTextCodepointsToUTF8(const int* codepoints, int count) {
    if (codepoints == NULL || count <= 0 || (size_t)count > (SIZE_MAX - 1u) / 4u) {
        return NULL;
    }
    char* text = SDL_malloc((size_t)count * 4u + 1u);
    if (text == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    size_t length = 0;
    for (int index = 0; index < count; index++) {
        char bytes[4];
        int encoded = 0;
        if (codepoints[index] >= 0 && codepoints[index] <= 0x10FFFF &&
            !(codepoints[index] >= 0xD800 && codepoints[index] <= 0xDFFF)) {
            encoded = sodium_text_encode_codepoint((uint32_t)codepoints[index], bytes);
        } else {
            bytes[0] = '?';
            encoded = 1;
        }
        SDL_memcpy(text + length, bytes, (size_t)encoded);
        length += (size_t)encoded;
    }
    text[length] = '\0';
    return text;
}

int* SodiumLoadCodepoints(const char* text, int* count) {
    if (count == NULL) {
        return NULL;
    }
    *count = 0;
    if (text == NULL || text[0] == '\0') {
        return NULL;
    }
    const int codepointCount = SodiumGetCodepointCount(text);
    if (codepointCount <= 0 ||
        (size_t)codepointCount > SIZE_MAX / sizeof(int)) {
        return NULL;
    }
    int* codepoints = SDL_malloc((size_t)codepointCount * sizeof(int));
    if (codepoints == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    const char* cursor = text;
    int index = 0;
    while (*cursor != '\0' && index < codepointCount) {
        int length = 1;
        const uint32_t codepoint = sodium_utf8_decode(cursor, &length);
        codepoints[index++] = (int)codepoint;
        cursor += length;
    }
    *count = index;
    return codepoints;
}

void SodiumUnloadCodepoints(int* codepoints) {
    SDL_free(codepoints);
}

void SodiumDrawTriangleLines(SodiumVec2 a, SodiumVec2 b, SodiumVec2 c, float thickness,
                             SodiumColor color) {
    SodiumDrawLine(a.x, a.y, b.x, b.y, thickness, color);
    SodiumDrawLine(b.x, b.y, c.x, c.y, thickness, color);
    SodiumDrawLine(c.x, c.y, a.x, a.y, thickness, color);
}

void SodiumDrawRectangleRounded(float x, float y, float width, float height, float radius,
                                SodiumColor color) {
    if (width <= 0.0f || height <= 0.0f) {
        return;
    }
    float limit = width < height ? width * 0.5f : height * 0.5f;
    if (radius > limit) {
        radius = limit;
    }
    if (radius <= 0.0f) {
        SodiumDrawRectangle(x, y, width, height, color);
        return;
    }

    SodiumDrawRectangle(x + radius, y, width - radius * 2.0f, height, color);
    SodiumDrawRectangle(x, y + radius, radius, height - radius * 2.0f, color);
    SodiumDrawRectangle(x + width - radius, y + radius, radius, height - radius * 2.0f, color);

    const int segments = 8;
    const float centerXs[4] = {x + radius, x + width - radius, x + width - radius, x + radius};
    const float centerYs[4] = {y + radius, y + radius, y + height - radius,
                               y + height - radius};
    const float startAngles[4] = {180.0f, 270.0f, 0.0f, 90.0f};

    for (int corner = 0; corner < 4; corner++) {
        SodiumVertex* vertices =
            sodium_allocate_vertices((uint32_t)segments * 3, SODIUM_WHITE_TEXTURE_ID);
        if (!vertices) {
            return;
        }
        const int startStep =
            (int)(startAngles[corner] * (float)SODIUM_ANGLE_STEPS / 360.0f);
        for (int segment = 0; segment < segments; segment++) {
            const uint32_t step0 = (uint32_t)((startStep + segment * SODIUM_ANGLE_STEPS /
                                                              segments) %
                                              SODIUM_ANGLE_STEPS);
            const uint32_t step1 = (uint32_t)((startStep + (segment + 1) * SODIUM_ANGLE_STEPS /
                                                                segments) %
                                              SODIUM_ANGLE_STEPS);
            SodiumVertex* triangle = &vertices[segment * 3];
            triangle[0] = sodium_make_vertex(centerXs[corner], centerYs[corner], color);
            triangle[1] = sodium_make_vertex(centerXs[corner] + sodium_cos_table[step0] * radius,
                                             centerYs[corner] + sodium_sin_table[step0] * radius,
                                             color);
            triangle[2] = sodium_make_vertex(centerXs[corner] + sodium_cos_table[step1] * radius,
                                             centerYs[corner] + sodium_sin_table[step1] * radius,
                                             color);
        }
    }
}

void SodiumDrawEllipse(float centerX, float centerY, float radiusX, float radiusY,
                       SodiumColor color) {
    if (radiusX <= 0.0f || radiusY <= 0.0f) {
        return;
    }
    const int segments = 48;
    SodiumVertex* vertices =
        sodium_allocate_vertices((uint32_t)segments * 3, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (int segment = 0; segment < segments; segment++) {
        const uint32_t step0 = (uint32_t)(segment * SODIUM_ANGLE_STEPS) / (uint32_t)segments;
        const uint32_t step1 =
            (uint32_t)((segment + 1) * SODIUM_ANGLE_STEPS) / (uint32_t)segments %
            SODIUM_ANGLE_STEPS;
        SodiumVertex* triangle = &vertices[segment * 3];
        triangle[0] = sodium_make_vertex(centerX, centerY, color);
        triangle[1] = sodium_make_vertex(centerX + sodium_cos_table[step0] * radiusX,
                                         centerY + sodium_sin_table[step0] * radiusY, color);
        triangle[2] = sodium_make_vertex(centerX + sodium_cos_table[step1] * radiusX,
                                         centerY + sodium_sin_table[step1] * radiusY, color);
    }
}

void SodiumDrawArc(float centerX, float centerY, float radius, float startAngle, float endAngle,
                   float thickness, SodiumColor color) {
    if (!isfinite(radius) || !isfinite(startAngle) || !isfinite(endAngle) ||
        !isfinite(thickness) || radius <= 0.0f || thickness <= 0.0f ||
        endAngle <= startAngle) {
        return;
    }
    if (thickness > radius * 2.0f) {
        thickness = radius * 2.0f;
    }
    const float inner = radius - thickness * 0.5f;
    const float outer = radius + thickness * 0.5f;
    float sweep = endAngle - startAngle;
    if (sweep > 360.0f) {
        sweep = 360.0f;
    }
    int segments = (int)(sweep / 360.0f * 64.0f);
    if (segments < 2) {
        segments = 2;
    }
    const float step = sweep / (float)segments * SODIUM_DEGREES_TO_RADIANS;
    const float start = startAngle * SODIUM_DEGREES_TO_RADIANS;

    SodiumVertex* vertices =
        sodium_allocate_vertices((uint32_t)segments * 6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (int segment = 0; segment < segments; segment++) {
        const float angle0 = start + step * (float)segment;
        const float angle1 = start + step * (float)(segment + 1);
        const float cos0 = cosf(angle0);
        const float sin0 = sinf(angle0);
        const float cos1 = cosf(angle1);
        const float sin1 = sinf(angle1);
        SodiumVertex* quad = &vertices[segment * 6];
        quad[0] = sodium_make_vertex(centerX + cos0 * inner, centerY + sin0 * inner, color);
        quad[1] = sodium_make_vertex(centerX + cos1 * inner, centerY + sin1 * inner, color);
        quad[2] = sodium_make_vertex(centerX + cos1 * outer, centerY + sin1 * outer, color);
        quad[3] = sodium_make_vertex(centerX + cos0 * inner, centerY + sin0 * inner, color);
        quad[4] = sodium_make_vertex(centerX + cos1 * outer, centerY + sin1 * outer, color);
        quad[5] = sodium_make_vertex(centerX + cos0 * outer, centerY + sin0 * outer, color);
    }
}

void SodiumDrawRectangleGradientVertical(float x, float y, float width, float height,
                                         SodiumColor top, SodiumColor bottom) {
    if (!(width > 0.0f) || !(height > 0.0f)) {
        return;
    }
    SodiumVertex* vertices = sodium_allocate_vertices(6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex(x, y, top);
    vertices[1] = sodium_make_vertex(x + width, y, top);
    vertices[2] = sodium_make_vertex(x + width, y + height, bottom);
    vertices[3] = sodium_make_vertex(x, y, top);
    vertices[4] = sodium_make_vertex(x + width, y + height, bottom);
    vertices[5] = sodium_make_vertex(x, y + height, bottom);
}

void SodiumDrawRectangleGradientHorizontal(float x, float y, float width, float height,
                                           SodiumColor left, SodiumColor right) {
    if (!(width > 0.0f) || !(height > 0.0f)) {
        return;
    }
    SodiumVertex* vertices = sodium_allocate_vertices(6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    vertices[0] = sodium_make_vertex(x, y, left);
    vertices[1] = sodium_make_vertex(x + width, y, right);
    vertices[2] = sodium_make_vertex(x + width, y + height, right);
    vertices[3] = sodium_make_vertex(x, y, left);
    vertices[4] = sodium_make_vertex(x + width, y + height, right);
    vertices[5] = sodium_make_vertex(x, y + height, left);
}

void SodiumDrawRing(SodiumVec2 center, float innerRadius, float outerRadius, float startAngle,
                    float endAngle, SodiumColor color) {
    if (!isfinite(innerRadius) || !isfinite(outerRadius) || !isfinite(startAngle) ||
        !isfinite(endAngle) || innerRadius < 0.0f || outerRadius <= innerRadius ||
        endAngle <= startAngle) {
        return;
    }
    float sweep = endAngle - startAngle;
    if (sweep > 360.0f) {
        sweep = 360.0f;
    }
    int segments = (int)(sweep / 360.0f * 64.0f);
    if (segments < 2) {
        segments = 2;
    }
    const float step = sweep / (float)segments * SODIUM_DEGREES_TO_RADIANS;
    const float start = startAngle * SODIUM_DEGREES_TO_RADIANS;

    if (innerRadius <= 0.0f) {
        SodiumVertex* vertices =
            sodium_allocate_vertices((uint32_t)segments * 3, SODIUM_WHITE_TEXTURE_ID);
        if (!vertices) {
            return;
        }
        for (int segment = 0; segment < segments; segment++) {
            const float angle0 = start + step * (float)segment;
            const float angle1 = start + step * (float)(segment + 1);
            SodiumVertex* triangle = &vertices[segment * 3];
            triangle[0] = sodium_make_vertex(center.x, center.y, color);
            triangle[1] = sodium_make_vertex(center.x + cosf(angle0) * outerRadius,
                                             center.y + sinf(angle0) * outerRadius, color);
            triangle[2] = sodium_make_vertex(center.x + cosf(angle1) * outerRadius,
                                             center.y + sinf(angle1) * outerRadius, color);
        }
        return;
    }

    SodiumVertex* vertices =
        sodium_allocate_vertices((uint32_t)segments * 6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (int segment = 0; segment < segments; segment++) {
        const float angle0 = start + step * (float)segment;
        const float angle1 = start + step * (float)(segment + 1);
        const float cos0 = cosf(angle0);
        const float sin0 = sinf(angle0);
        const float cos1 = cosf(angle1);
        const float sin1 = sinf(angle1);
        SodiumVertex* quad = &vertices[segment * 6];
        quad[0] = sodium_make_vertex(center.x + cos0 * innerRadius,
                                     center.y + sin0 * innerRadius, color);
        quad[1] = sodium_make_vertex(center.x + cos1 * innerRadius,
                                     center.y + sin1 * innerRadius, color);
        quad[2] = sodium_make_vertex(center.x + cos1 * outerRadius,
                                     center.y + sin1 * outerRadius, color);
        quad[3] = sodium_make_vertex(center.x + cos0 * innerRadius,
                                     center.y + sin0 * innerRadius, color);
        quad[4] = sodium_make_vertex(center.x + cos1 * outerRadius,
                                     center.y + sin1 * outerRadius, color);
        quad[5] = sodium_make_vertex(center.x + cos0 * outerRadius,
                                     center.y + sin0 * outerRadius, color);
    }
}

void SodiumDrawCircleSector(SodiumVec2 center, float radius, float startAngle, float endAngle,
                            SodiumColor color) {
    SodiumDrawRing(center, 0.0f, radius, startAngle, endAngle, color);
}

void SodiumDrawEllipseLines(float centerX, float centerY, float radiusX, float radiusY,
                            float thickness, SodiumColor color) {
    if (!isfinite(radiusX) || !isfinite(radiusY) || !isfinite(thickness) || radiusX <= 0.0f ||
        radiusY <= 0.0f || thickness <= 0.0f) {
        return;
    }
    const float halfThickness = thickness * 0.5f;
    const float innerX = radiusX - halfThickness;
    const float innerY = radiusY - halfThickness;
    if (innerX <= 0.0f || innerY <= 0.0f) {
        SodiumDrawEllipse(centerX, centerY, radiusX, radiusY, color);
        return;
    }
    const float outerX = radiusX + halfThickness;
    const float outerY = radiusY + halfThickness;
    const int segments = 48;
    SodiumVertex* vertices =
        sodium_allocate_vertices((uint32_t)segments * 6, SODIUM_WHITE_TEXTURE_ID);
    if (!vertices) {
        return;
    }
    for (int segment = 0; segment < segments; segment++) {
        const uint32_t step0 = (uint32_t)(segment * SODIUM_ANGLE_STEPS) / (uint32_t)segments;
        const uint32_t step1 =
            (uint32_t)((segment + 1) * SODIUM_ANGLE_STEPS) / (uint32_t)segments %
            SODIUM_ANGLE_STEPS;
        const float cos0 = sodium_cos_table[step0];
        const float sin0 = sodium_sin_table[step0];
        const float cos1 = sodium_cos_table[step1];
        const float sin1 = sodium_sin_table[step1];
        SodiumVertex* quad = &vertices[segment * 6];
        quad[0] = sodium_make_vertex(centerX + cos0 * innerX, centerY + sin0 * innerY, color);
        quad[1] = sodium_make_vertex(centerX + cos1 * innerX, centerY + sin1 * innerY, color);
        quad[2] = sodium_make_vertex(centerX + cos1 * outerX, centerY + sin1 * outerY, color);
        quad[3] = sodium_make_vertex(centerX + cos0 * innerX, centerY + sin0 * innerY, color);
        quad[4] = sodium_make_vertex(centerX + cos1 * outerX, centerY + sin1 * outerY, color);
        quad[5] = sodium_make_vertex(centerX + cos0 * outerX, centerY + sin0 * outerY, color);
    }
}

void SodiumDrawPolyLines(SodiumVec2 center, int sides, float radius, float rotation,
                         float thickness, SodiumColor color) {
    if (sides < 3 || sides > SODIUM_MAX_POLYGON_SIDES || radius <= 0.0f || thickness <= 0.0f) {
        return;
    }
    const float step = SODIUM_PI * 2.0f / (float)sides;
    const float start = rotation * SODIUM_DEGREES_TO_RADIANS;
    float previousX = center.x + cosf(start) * radius;
    float previousY = center.y + sinf(start) * radius;
    for (int side = 1; side <= sides; side++) {
        const float angle = start + step * (float)side;
        const float nextX = center.x + cosf(angle) * radius;
        const float nextY = center.y + sinf(angle) * radius;
        SodiumDrawLine(previousX, previousY, nextX, nextY, thickness, color);
        previousX = nextX;
        previousY = nextY;
    }
}

void SodiumDrawRoundedRectLines(float x, float y, float width, float height, float radius,
                                float thickness, SodiumColor color) {
    if (!(width > 0.0f) || !(height > 0.0f) || !(thickness > 0.0f)) {
        return;
    }
    const float limit = width < height ? width * 0.5f : height * 0.5f;
    if (radius > limit) {
        radius = limit;
    }
    if (radius <= 0.0f) {
        SodiumDrawRectangleLines(x, y, width, height, thickness, color);
        return;
    }
    SodiumDrawLine(x + radius, y, x + width - radius, y, thickness, color);
    SodiumDrawLine(x + width, y + radius, x + width, y + height - radius, thickness, color);
    SodiumDrawLine(x + width - radius, y + height, x + radius, y + height, thickness, color);
    SodiumDrawLine(x, y + height - radius, x, y + radius, thickness, color);

    SodiumDrawArc(x + radius, y + radius, radius, 180.0f, 270.0f, thickness, color);
    SodiumDrawArc(x + width - radius, y + radius, radius, 270.0f, 360.0f, thickness, color);
    SodiumDrawArc(x + width - radius, y + height - radius, radius, 0.0f, 90.0f, thickness,
                  color);
    SodiumDrawArc(x + radius, y + height - radius, radius, 90.0f, 180.0f, thickness, color);
}

static int sodium_spline_point_valid(SodiumVec2 point) {
    return isfinite(point.x) && isfinite(point.y);
}

void SodiumDrawSplineSegmentLinear(SodiumVec2 p1, SodiumVec2 p2, float thickness,
                                   SodiumColor color) {
    if (!isfinite(thickness) || thickness <= 0.0f || !sodium_spline_point_valid(p1) ||
        !sodium_spline_point_valid(p2)) {
        return;
    }
    SodiumDrawLine(p1.x, p1.y, p2.x, p2.y, thickness, color);
}

void SodiumDrawSplineSegmentCatmullRom(SodiumVec2 p0, SodiumVec2 p1, SodiumVec2 p2,
                                       SodiumVec2 p3, float thickness, SodiumColor color) {
    if (!isfinite(thickness) || thickness <= 0.0f || !sodium_spline_point_valid(p0) ||
        !sodium_spline_point_valid(p1) || !sodium_spline_point_valid(p2) ||
        !sodium_spline_point_valid(p3)) {
        return;
    }
    SodiumVec2 previous = p1;
    for (int step = 1; step <= SODIUM_SPLINE_DIVISIONS; step++) {
        const float t = (float)step / (float)SODIUM_SPLINE_DIVISIONS;
        const float t2 = t * t;
        const float t3 = t2 * t;
        SodiumVec2 point;
        point.x = 0.5f * (2.0f * p1.x + (-p0.x + p2.x) * t +
                          (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
                          (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
        point.y = 0.5f * (2.0f * p1.y + (-p0.y + p2.y) * t +
                          (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 +
                          (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
        SodiumDrawLine(previous.x, previous.y, point.x, point.y, thickness, color);
        previous = point;
    }
}

void SodiumDrawSplineSegmentBezierQuadratic(SodiumVec2 p1, SodiumVec2 p2, SodiumVec2 p3,
                                            float thickness, SodiumColor color) {
    if (!isfinite(thickness) || thickness <= 0.0f || !sodium_spline_point_valid(p1) ||
        !sodium_spline_point_valid(p2) || !sodium_spline_point_valid(p3)) {
        return;
    }
    SodiumVec2 previous = p1;
    for (int step = 1; step <= SODIUM_SPLINE_DIVISIONS; step++) {
        const float t = (float)step / (float)SODIUM_SPLINE_DIVISIONS;
        const float inverse = 1.0f - t;
        SodiumVec2 point;
        point.x = inverse * inverse * p1.x + 2.0f * inverse * t * p2.x + t * t * p3.x;
        point.y = inverse * inverse * p1.y + 2.0f * inverse * t * p2.y + t * t * p3.y;
        SodiumDrawLine(previous.x, previous.y, point.x, point.y, thickness, color);
        previous = point;
    }
}

void SodiumDrawSplineSegmentBezierCubic(SodiumVec2 p1, SodiumVec2 p2, SodiumVec2 p3,
                                        SodiumVec2 p4, float thickness, SodiumColor color) {
    if (!isfinite(thickness) || thickness <= 0.0f || !sodium_spline_point_valid(p1) ||
        !sodium_spline_point_valid(p2) || !sodium_spline_point_valid(p3) ||
        !sodium_spline_point_valid(p4)) {
        return;
    }
    SodiumVec2 previous = p1;
    for (int step = 1; step <= SODIUM_SPLINE_DIVISIONS; step++) {
        const float t = (float)step / (float)SODIUM_SPLINE_DIVISIONS;
        const float inverse = 1.0f - t;
        const float inverse2 = inverse * inverse;
        const float t2 = t * t;
        SodiumVec2 point;
        point.x = inverse2 * inverse * p1.x + 3.0f * inverse2 * t * p2.x +
                  3.0f * inverse * t2 * p3.x + t2 * t * p4.x;
        point.y = inverse2 * inverse * p1.y + 3.0f * inverse2 * t * p2.y +
                  3.0f * inverse * t2 * p3.y + t2 * t * p4.y;
        SodiumDrawLine(previous.x, previous.y, point.x, point.y, thickness, color);
        previous = point;
    }
}

void SodiumDrawSplineLinear(const SodiumVec2* points, int pointCount, float thickness,
                            SodiumColor color) {
    if (points == NULL || pointCount < 2) {
        return;
    }
    for (int index = 0; index < pointCount - 1; index++) {
        SodiumDrawSplineSegmentLinear(points[index], points[index + 1], thickness, color);
    }
}

void SodiumDrawSplineCatmullRom(const SodiumVec2* points, int pointCount, float thickness,
                                SodiumColor color) {
    if (points == NULL || pointCount < 2) {
        return;
    }
    for (int index = 0; index < pointCount - 1; index++) {
        const SodiumVec2 p0 = index > 0 ? points[index - 1] : points[0];
        const SodiumVec2 p1 = points[index];
        const SodiumVec2 p2 = points[index + 1];
        const SodiumVec2 p3 = index < pointCount - 2 ? points[index + 2] : p2;
        SodiumDrawSplineSegmentCatmullRom(p0, p1, p2, p3, thickness, color);
    }
}

void SodiumDrawSplineBezierQuadratic(const SodiumVec2* points, int pointCount, float thickness,
                                     SodiumColor color) {
    if (points == NULL || pointCount < 3) {
        return;
    }
    for (int index = 0; index + 2 < pointCount; index += 2) {
        SodiumDrawSplineSegmentBezierQuadratic(points[index], points[index + 1],
                                               points[index + 2], thickness, color);
    }
}

void SodiumDrawSplineBezierCubic(const SodiumVec2* points, int pointCount, float thickness,
                                 SodiumColor color) {
    if (points == NULL || pointCount < 4) {
        return;
    }
    for (int index = 0; index + 3 < pointCount; index += 3) {
        SodiumDrawSplineSegmentBezierCubic(points[index], points[index + 1], points[index + 2],
                                           points[index + 3], thickness, color);
    }
}

void SodiumDrawTriangleFan(const SodiumVec2* points, int pointCount, SodiumColor color) {
    if (points == NULL || pointCount < 3) {
        return;
    }
    const uint32_t triangles = (uint32_t)(pointCount - 2);
    if (triangles > UINT32_MAX / 3u) {
        return;
    }
    SodiumVertex* vertices =
        sodium_allocate_vertices(triangles * 3u, SODIUM_WHITE_TEXTURE_ID);
    if (vertices == NULL) {
        return;
    }
    for (uint32_t index = 0; index < triangles; index++) {
        SodiumVertex* triangle = &vertices[index * 3u];
        triangle[0] = sodium_make_vertex(points[0].x, points[0].y, color);
        triangle[1] = sodium_make_vertex(points[index + 1].x, points[index + 1].y, color);
        triangle[2] = sodium_make_vertex(points[index + 2].x, points[index + 2].y, color);
    }
}

void SodiumDrawTriangleStrip(const SodiumVec2* points, int pointCount, SodiumColor color) {
    if (points == NULL || pointCount < 3) {
        return;
    }
    const uint32_t triangles = (uint32_t)(pointCount - 2);
    if (triangles > UINT32_MAX / 3u) {
        return;
    }
    SodiumVertex* vertices =
        sodium_allocate_vertices(triangles * 3u, SODIUM_WHITE_TEXTURE_ID);
    if (vertices == NULL) {
        return;
    }
    for (uint32_t index = 0; index < triangles; index++) {
        SodiumVertex* triangle = &vertices[index * 3u];
        triangle[0] = sodium_make_vertex(points[index].x, points[index].y, color);
        triangle[1] = sodium_make_vertex(points[index + 1].x, points[index + 1].y, color);
        triangle[2] = sodium_make_vertex(points[index + 2].x, points[index + 2].y, color);
    }
}

void SodiumDrawRectangleGradientEx(SodiumRectangle rectangle, SodiumColor topLeft,
                                   SodiumColor topRight, SodiumColor bottomLeft,
                                   SodiumColor bottomRight) {
    if (!(rectangle.width > 0.0f) || !(rectangle.height > 0.0f) ||
        !isfinite(rectangle.x) || !isfinite(rectangle.y) ||
        !isfinite(rectangle.width) || !isfinite(rectangle.height)) {
        return;
    }
    SodiumVertex* vertices = sodium_allocate_vertices(6, SODIUM_WHITE_TEXTURE_ID);
    if (vertices == NULL) {
        return;
    }
    const float right = rectangle.x + rectangle.width;
    const float bottom = rectangle.y + rectangle.height;
    vertices[0] = sodium_make_vertex(rectangle.x, rectangle.y, topLeft);
    vertices[1] = sodium_make_vertex(right, rectangle.y, topRight);
    vertices[2] = sodium_make_vertex(right, bottom, bottomRight);
    vertices[3] = sodium_make_vertex(rectangle.x, rectangle.y, topLeft);
    vertices[4] = sodium_make_vertex(right, bottom, bottomRight);
    vertices[5] = sodium_make_vertex(rectangle.x, bottom, bottomLeft);
}

void SodiumDrawCircleGradient(float centerX, float centerY, float radius, SodiumColor inner,
                              SodiumColor outer) {
    if (!isfinite(centerX) || !isfinite(centerY) || !isfinite(radius) || radius <= 0.0f) {
        return;
    }
    SodiumVertex* vertices =
        sodium_allocate_vertices(SODIUM_CIRCLE_SEGMENTS * 3, SODIUM_WHITE_TEXTURE_ID);
    if (vertices == NULL) {
        return;
    }
    for (uint32_t segment = 0; segment < SODIUM_CIRCLE_SEGMENTS; segment++) {
        const uint32_t step0 = (segment * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS;
        const uint32_t step1 =
            ((segment + 1) * SODIUM_ANGLE_STEPS) / SODIUM_CIRCLE_SEGMENTS % SODIUM_ANGLE_STEPS;
        SodiumVertex* triangle = &vertices[segment * 3];
        triangle[0] = sodium_make_vertex(centerX, centerY, inner);
        triangle[1] = sodium_make_vertex(centerX + sodium_cos_table[step0] * radius,
                                         centerY + sodium_sin_table[step0] * radius, outer);
        triangle[2] = sodium_make_vertex(centerX + sodium_cos_table[step1] * radius,
                                         centerY + sodium_sin_table[step1] * radius, outer);
    }
}

static void sodium_draw_arc_outline(SodiumVec2 center, float radius, float start,
                                    float step, int segments, float thickness,
                                    SodiumColor color) {
    SodiumVec2 previous;
    previous.x = center.x + cosf(start) * radius;
    previous.y = center.y + sinf(start) * radius;
    for (int segment = 1; segment <= segments; segment++) {
        const float angle = start + step * (float)segment;
        SodiumVec2 point;
        point.x = center.x + cosf(angle) * radius;
        point.y = center.y + sinf(angle) * radius;
        SodiumDrawLine(previous.x, previous.y, point.x, point.y, thickness, color);
        previous = point;
    }
}

void SodiumDrawRingLines(SodiumVec2 center, float innerRadius, float outerRadius,
                         float startAngle, float endAngle, float thickness, SodiumColor color) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(innerRadius) ||
        !isfinite(outerRadius) || !isfinite(startAngle) || !isfinite(endAngle) ||
        !isfinite(thickness) || innerRadius < 0.0f || outerRadius <= innerRadius ||
        endAngle <= startAngle || thickness <= 0.0f) {
        return;
    }
    float sweep = endAngle - startAngle;
    if (sweep > 360.0f) {
        sweep = 360.0f;
    }
    int segments = (int)(sweep / 360.0f * 64.0f);
    if (segments < 2) {
        segments = 2;
    }
    const float start = startAngle * SODIUM_DEGREES_TO_RADIANS;
    const float step = sweep / (float)segments * SODIUM_DEGREES_TO_RADIANS;
    if (innerRadius > 0.0f) {
        sodium_draw_arc_outline(center, innerRadius, start, step, segments, thickness, color);
    }
    sodium_draw_arc_outline(center, outerRadius, start, step, segments, thickness, color);
    if (sweep < 360.0f) {
        const float end = start + sweep * SODIUM_DEGREES_TO_RADIANS;
        const float cosStart = cosf(start);
        const float sinStart = sinf(start);
        const float cosEnd = cosf(end);
        const float sinEnd = sinf(end);
        SodiumDrawLine(center.x + cosStart * innerRadius, center.y + sinStart * innerRadius,
                       center.x + cosStart * outerRadius, center.y + sinStart * outerRadius,
                       thickness, color);
        SodiumDrawLine(center.x + cosEnd * innerRadius, center.y + sinEnd * innerRadius,
                       center.x + cosEnd * outerRadius, center.y + sinEnd * outerRadius,
                       thickness, color);
    }
}

void SodiumDrawCircleSectorLines(SodiumVec2 center, float radius, float startAngle,
                                 float endAngle, float thickness, SodiumColor color) {
    SodiumDrawRingLines(center, 0.0f, radius, startAngle, endAngle, thickness, color);
}

void SodiumDrawTexturePoly(SodiumTexture texture, SodiumVec2 center, const SodiumVec2* points,
                           const SodiumVec2* texcoords, int pointCount, SodiumColor tint) {
    if (points == NULL || texcoords == NULL || pointCount < 3 ||
        (uint32_t)pointCount > UINT32_MAX / 3u) {
        return;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    if (sodium_get_texture(texture) != NULL) {
        textureId = texture.id;
    }
    SodiumVertex* vertices = sodium_allocate_vertices((uint32_t)pointCount * 3u, textureId);
    if (vertices == NULL) {
        return;
    }
    const SodiumVec2 centerUv = texcoords[pointCount];
    for (int index = 0; index < pointCount; index++) {
        const int next = (index + 1) % pointCount;
        SodiumVertex* triangle = &vertices[(size_t)index * 3u];
        triangle[0] =
            sodium_make_vertex_uv(center.x, center.y, centerUv.x, centerUv.y, tint);
        triangle[1] = sodium_make_vertex_uv(points[index].x, points[index].y,
                                            texcoords[index].x, texcoords[index].y, tint);
        triangle[2] = sodium_make_vertex_uv(points[next].x, points[next].y,
                                            texcoords[next].x, texcoords[next].y, tint);
    }
}

static int sodium_create_shader_textures(SodiumShaderData* shader) {
    const SodiumTexture white = {SODIUM_WHITE_TEXTURE_ID};
    for (uint32_t slot = 0; slot < SODIUM_SHADER_TEXTURE_SLOTS; slot++) {
        shader->textures[slot] = white;
    }

    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = SODIUM_FRAMES_IN_FLIGHT * SODIUM_SHADER_TEXTURE_SLOTS;
    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = SODIUM_FRAMES_IN_FLIGHT;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    VkResult result = vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &shader->texturePool);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkCreateDescriptorPool", result);
    }

    VkDescriptorSetLayout layouts[SODIUM_FRAMES_IN_FLIGHT];
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        layouts[frame] = ctx.shaderSetLayout;
    }
    VkDescriptorSetAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = shader->texturePool;
    allocateInfo.descriptorSetCount = SODIUM_FRAMES_IN_FLIGHT;
    allocateInfo.pSetLayouts = layouts;
    result = vkAllocateDescriptorSets(ctx.device, &allocateInfo, shader->textureSets);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkAllocateDescriptorSets", result);
    }

    const SodiumTextureData* texture = &ctx.textures[SODIUM_WHITE_TEXTURE_ID - 1];
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT; frame++) {
        VkDescriptorImageInfo images[SODIUM_SHADER_TEXTURE_SLOTS];
        VkWriteDescriptorSet writes[SODIUM_SHADER_TEXTURE_SLOTS];
        for (uint32_t slot = 0; slot < SODIUM_SHADER_TEXTURE_SLOTS; slot++) {
            images[slot] = (VkDescriptorImageInfo){0};
            images[slot].sampler = texture->sampler;
            images[slot].imageView = texture->view;
            images[slot].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            writes[slot] = (VkWriteDescriptorSet){0};
            writes[slot].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[slot].dstSet = shader->textureSets[frame];
            writes[slot].dstBinding = slot;
            writes[slot].descriptorCount = 1;
            writes[slot].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            writes[slot].pImageInfo = &images[slot];
        }
        vkUpdateDescriptorSets(ctx.device, SODIUM_SHADER_TEXTURE_SLOTS, writes, 0, NULL);
        shader->textureStamp[frame] = ctx.textureRevision;
    }
    return 1;
}

static SodiumShader sodium_load_shader(const char* fragmentCode, const char* vertexCode,
                                       int is3D, int isMesh) {
    SodiumShader empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || !fragmentCode || (isMesh && !vertexCode)) {
        sodium_set_error("invalid shader source");
        return empty;
    }
    if (isMesh && (!ctx.meshShaderSupported || ctx.cmdDrawMeshTasks == NULL ||
                   ctx.meshPipelineLayout == VK_NULL_HANDLE)) {
        sodium_set_error("mesh shaders are not supported by this device");
        return empty;
    }

    uint32_t slot = 0;
    if (!sodium_acquire_shader_slot(&slot)) {
        return empty;
    }

    SodiumShaderData* shader = &ctx.shaders[slot];
    memset(shader, 0, sizeof *shader);
    shader->is3D = isMesh ? 1 : is3D;
    shader->isMesh = isMesh;
    shader->customVertex = !isMesh && vertexCode != NULL;

    if (isMesh) {
        shader->meshModule = sodium_compile_glsl(vertexCode, SODIUM_SHADER_STAGE_MESH, NULL);
    } else if (vertexCode) {
        shader->vertexModule =
            sodium_compile_glsl(vertexCode, SODIUM_SHADER_STAGE_VERTEX, &shader->inputMask);
    } else if (is3D) {
        shader->vertexModule =
            sodium_create_shader_module(kSodium3DVertexSpirv, sizeof(kSodium3DVertexSpirv));
    } else {
        shader->vertexModule =
            sodium_create_shader_module(kSodiumVertexSpirv, sizeof(kSodiumVertexSpirv));
    }
    shader->fragmentModule = sodium_compile_glsl(fragmentCode, SODIUM_SHADER_STAGE_FRAGMENT, NULL);
    if (!isMesh && vertexCode == NULL) {
        shader->inputMask = is3D ? 0x1Fu : 0x7u;
    }

    const VkShaderModule sourceModule = isMesh ? shader->meshModule : shader->vertexModule;
    int built = sourceModule != VK_NULL_HANDLE && shader->fragmentModule != VK_NULL_HANDLE;
    if (built && !isMesh && vertexCode != NULL) {
        const uint32_t validMask = is3D ? 0x1Fu : 0x7u;
        if ((shader->inputMask & ~validMask) != 0) {
            sodium_set_error("custom vertex shader uses an unsupported input location");
            built = 0;
        }
    }
    if (built) {
        built = sodium_build_shader_pipelines(shader);
    }
    if (built) {
        built = sodium_create_shader_textures(shader);
    }
    if (!built) {
        for (uint32_t layout = 0; layout < SODIUM_PIPELINE_LAYOUTS; layout++) {
            for (uint32_t sampleClass = 0; sampleClass < SODIUM_SAMPLE_CLASSES; sampleClass++) {
                for (uint32_t mode = 0; mode < SODIUM_BLEND_MODE_COUNT; mode++) {
                    if (shader->pipelines[layout][sampleClass][mode] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          shader->pipelines[layout][sampleClass][mode], NULL);
                    }
                }
                for (uint32_t blend = 0; blend < SODIUM_BLEND_MODE_COUNT; blend++) {
                    for (uint32_t topology = 0; topology < SODIUM_3D_TOPOLOGY_COUNT;
                         topology++) {
                        if (shader->pipelines3D[layout][sampleClass][blend][topology] !=
                            VK_NULL_HANDLE) {
                            vkDestroyPipeline(
                                ctx.device,
                                shader->pipelines3D[layout][sampleClass][blend][topology],
                                NULL);
                        }
                    }
                    if (shader->meshPipelines[layout][sampleClass][blend] != VK_NULL_HANDLE) {
                        vkDestroyPipeline(ctx.device,
                                          shader->meshPipelines[layout][sampleClass][blend],
                                          NULL);
                    }
                }
            }
        }
        if (shader->vertexModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(ctx.device, shader->vertexModule, NULL);
        }
        if (shader->meshModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(ctx.device, shader->meshModule, NULL);
        }
        if (shader->fragmentModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(ctx.device, shader->fragmentModule, NULL);
        }
        if (shader->texturePool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(ctx.device, shader->texturePool, NULL);
        }
        memset(shader, 0, sizeof *shader);
        return empty;
    }

    shader->used = 1;
    SodiumShader handle;
    handle.id = slot + 1;
    return handle;
}

SodiumShader SodiumLoadShader(const char* fragmentCode, const char* vertexCode) {
    return sodium_load_shader(fragmentCode, vertexCode, 0, 0);
}

SodiumShader SodiumLoadShader3D(const char* fragmentCode, const char* vertexCode) {
    return sodium_load_shader(fragmentCode, vertexCode, 1, 0);
}

SodiumShader SodiumLoadMeshShader(const char* meshCode, const char* fragmentCode) {
    return sodium_load_shader(fragmentCode, meshCode, 1, 1);
}

int SodiumIsMeshShaderSupported(void) {
    return ctx.initialized && ctx.meshShaderSupported && ctx.cmdDrawMeshTasks != NULL &&
           ctx.meshPipelineLayout != VK_NULL_HANDLE;
}

void SodiumDrawMeshShaderTasks(SodiumShader shader, SodiumTexture texture, int groupsX,
                               int groupsY, int groupsZ) {
    if (!ctx.initialized || !ctx.frameActive || !ctx.mode3D || groupsX <= 0 || groupsY <= 0 ||
        groupsZ <= 0 || shader.id == 0 || shader.id > ctx.shaderCapacity) {
        return;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used || !data->isMesh) {
        return;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    if (texture.id != 0) {
        const SodiumTextureData* textureData = sodium_get_texture(texture);
        if (textureData != NULL) {
            textureId = texture.id;
        }
    }
    sodium_begin_mesh_range(shader.id, data, textureId, (uint32_t)groupsX, (uint32_t)groupsY,
                            (uint32_t)groupsZ);
}

void SodiumUnloadShader(SodiumShader shader) {
    if (!ctx.initialized || !sodium_check_thread() || shader.id == 0 ||
        shader.id > ctx.shaderCapacity) {
        return;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used) {
        return;
    }
    if (ctx.currentShader == shader.id) {
        ctx.currentShader = 0;
    }
    if (ctx.currentShader3D == shader.id) {
        ctx.currentShader3D = 0;
    }
    if (ctx.frameActive) {
        sodium_retire_shader(shader.id - 1);
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_shader(shader.id - 1);
}

static void sodium_destroy_storage_buffer(uint32_t slot) {
    SodiumStorageBufferData* buffer = &ctx.storageBuffers[slot];
    if (buffer->mapped != NULL) {
        vkUnmapMemory(ctx.device, buffer->memory);
    }
    if (buffer->buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, buffer->buffer, NULL);
    }
    if (buffer->memory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, buffer->memory, NULL);
    }
    memset(buffer, 0, sizeof *buffer);
}

static void sodium_destroy_compute_shader(uint32_t slot) {
    SodiumComputeShaderData* shader = &ctx.computeShaders[slot];
    if (shader->pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(ctx.device, shader->pipeline, NULL);
    }
    if (shader->module != VK_NULL_HANDLE) {
        vkDestroyShaderModule(ctx.device, shader->module, NULL);
    }
    memset(shader, 0, sizeof *shader);
}

SodiumStorageBuffer SodiumLoadStorageBuffer(int size, const void* data) {
    SodiumStorageBuffer empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || size <= 0) {
        sodium_set_error("invalid storage buffer size");
        return empty;
    }
    uint32_t slot = 0;
    if (!sodium_acquire_storage_buffer(&slot)) {
        return empty;
    }
    SodiumStorageBufferData* buffer = &ctx.storageBuffers[slot];
    memset(buffer, 0, sizeof *buffer);
    if (!sodium_create_buffer((VkDeviceSize)size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              &buffer->buffer, &buffer->memory)) {
        return empty;
    }
    void* mapped = NULL;
    const VkResult result =
        vkMapMemory(ctx.device, buffer->memory, 0, (VkDeviceSize)size, 0, &mapped);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkMapMemory", result);
        sodium_destroy_storage_buffer(slot);
        return empty;
    }
    buffer->mapped = mapped;
    buffer->size = (uint32_t)size;
    buffer->used = 1;
    if (data != NULL) {
        memcpy(mapped, data, (size_t)size);
    } else {
        memset(mapped, 0, (size_t)size);
    }
    SodiumStorageBuffer handle;
    handle.id = slot + 1;
    return handle;
}

void SodiumUnloadStorageBuffer(SodiumStorageBuffer buffer) {
    if (!sodium_check_thread()) {
        return;
    }
    SodiumStorageBufferData* data = sodium_get_storage_buffer(buffer);
    if (data == NULL) {
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_storage_buffer(buffer.id - 1u);
}

int SodiumUpdateStorageBuffer(SodiumStorageBuffer buffer, const void* data, int size) {
    if (!sodium_check_thread()) {
        return 0;
    }
    SodiumStorageBufferData* target = sodium_get_storage_buffer(buffer);
    if (target == NULL || data == NULL || size <= 0 || (uint32_t)size > target->size) {
        sodium_set_error("invalid storage buffer update");
        return 0;
    }
    memcpy(target->mapped, data, (size_t)size);
    return 1;
}

int SodiumReadStorageBuffer(SodiumStorageBuffer buffer, void* data, int size) {
    if (!ctx.initialized || !sodium_check_thread() || ctx.frameActive) {
        sodium_set_error("call SodiumReadStorageBuffer outside a frame");
        return 0;
    }
    SodiumStorageBufferData* source = sodium_get_storage_buffer(buffer);
    if (source == NULL || data == NULL || size <= 0 || (uint32_t)size > source->size) {
        sodium_set_error("invalid storage buffer read");
        return 0;
    }
    const VkResult result = vkDeviceWaitIdle(ctx.device);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkDeviceWaitIdle", result);
    }
    memcpy(data, source->mapped, (size_t)size);
    return 1;
}

SodiumComputeShader SodiumLoadComputeShader(const char* code) {
    SodiumComputeShader empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || code == NULL) {
        sodium_set_error("invalid compute shader source");
        return empty;
    }
    uint32_t slot = 0;
    if (!sodium_acquire_compute_shader(&slot)) {
        return empty;
    }
    SodiumComputeShaderData* shader = &ctx.computeShaders[slot];
    memset(shader, 0, sizeof *shader);
    shader->module = sodium_compile_glsl(code, SODIUM_SHADER_STAGE_COMPUTE, NULL);
    if (shader->module == VK_NULL_HANDLE) {
        return empty;
    }
    VkComputePipelineCreateInfo pipelineInfo = {0};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipelineInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    pipelineInfo.stage.module = shader->module;
    pipelineInfo.stage.pName = "main";
    pipelineInfo.layout = ctx.computePipelineLayout;
    const VkResult result = vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1,
                                                     &pipelineInfo, NULL, &shader->pipeline);
    if (result != VK_SUCCESS) {
        sodium_vk_fail("vkCreateComputePipelines", result);
        vkDestroyShaderModule(ctx.device, shader->module, NULL);
        memset(shader, 0, sizeof *shader);
        return empty;
    }
    shader->used = 1;
    SodiumComputeShader handle;
    handle.id = slot + 1;
    return handle;
}

void SodiumUnloadComputeShader(SodiumComputeShader shader) {
    if (!sodium_check_thread() || sodium_get_compute_shader(shader) == NULL) {
        return;
    }
    vkDeviceWaitIdle(ctx.device);
    sodium_destroy_compute_shader(shader.id - 1u);
}

int SodiumBindComputeStorageBuffer(SodiumComputeShader shader, int slot,
                                   SodiumStorageBuffer buffer) {
    if (!sodium_check_thread()) {
        return 0;
    }
    SodiumComputeShaderData* data = sodium_get_compute_shader(shader);
    if (data == NULL || slot < 0 || slot >= SODIUM_COMPUTE_STORAGE_SLOTS) {
        sodium_set_error("invalid compute storage binding");
        return 0;
    }
    if (buffer.id != 0 && sodium_get_storage_buffer(buffer) == NULL) {
        sodium_set_error("storage buffer is not loaded");
        return 0;
    }
    data->bindings[slot] = buffer.id;
    return 1;
}

int SodiumSetComputeValue(SodiumComputeShader shader, int slot, float x, float y, float z,
                          float w) {
    if (!sodium_check_thread()) {
        return 0;
    }
    SodiumComputeShaderData* data = sodium_get_compute_shader(shader);
    if (data == NULL || slot < 0 || slot >= SODIUM_SHADER_UNIFORMS) {
        sodium_set_error("invalid compute uniform slot");
        return 0;
    }
    data->values[slot][0] = x;
    data->values[slot][1] = y;
    data->values[slot][2] = z;
    data->values[slot][3] = w;
    return 1;
}

int SodiumDispatchCompute(SodiumComputeShader shader, int groupsX, int groupsY, int groupsZ) {
    if (!sodium_check_thread()) {
        return 0;
    }
    SodiumComputeShaderData* data = sodium_get_compute_shader(shader);
    if (data == NULL || groupsX <= 0 || groupsY <= 0 || groupsZ <= 0) {
        sodium_set_error("invalid compute dispatch");
        return 0;
    }
    SodiumComputeDispatch dispatch;
    memset(&dispatch, 0, sizeof dispatch);
    dispatch.shaderId = shader.id;
    dispatch.groups[0] = (uint32_t)groupsX;
    dispatch.groups[1] = (uint32_t)groupsY;
    dispatch.groups[2] = (uint32_t)groupsZ;
    memcpy(dispatch.buffers, data->bindings, sizeof dispatch.buffers);
    memcpy(dispatch.values, data->values, sizeof dispatch.values);
    if (ctx.frameActive) {
        if (ctx.computeDispatchCount >= SODIUM_MAX_COMPUTE_DISPATCHES) {
            sodium_set_error("too many compute dispatches in one frame");
            return 0;
        }
        if (ctx.computeDispatchCount == ctx.computeDispatchCapacity) {
            if (!sodium_reserve((void**)&ctx.computeDispatches, &ctx.computeDispatchCapacity,
                                ctx.computeDispatchCount + 1,
                                sizeof(SodiumComputeDispatch))) {
                return 0;
            }
        }
        ctx.computeDispatches[ctx.computeDispatchCount++] = dispatch;
        ctx.computePoolUsed[ctx.currentFrame] = 1;
        return 1;
    }

    VkCommandBuffer commandBuffer = sodium_allocate_oneshot();
    if (commandBuffer == VK_NULL_HANDLE) {
        return 0;
    }
    VkResult result = vkResetDescriptorPool(ctx.device, ctx.computeOncePool, 0);
    if (result != VK_SUCCESS) {
        return sodium_vk_fail("vkResetDescriptorPool", result);
    }
    if (!sodium_record_compute_dispatch(commandBuffer, &dispatch, ctx.computeOncePool)) {
        return 0;
    }
    sodium_record_compute_barrier(commandBuffer);
    return sodium_submit_oneshot(commandBuffer);
}

void SodiumBeginShaderMode(SodiumShader shader) {
    if (!ctx.initialized || shader.id == 0 || shader.id > ctx.shaderCapacity) {
        return;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used || data->is3D) {
        return;
    }
    ctx.currentShader = shader.id;
}

void SodiumEndShaderMode(void) {
    ctx.currentShader = 0;
}

void SodiumBeginShaderMode3D(SodiumShader shader) {
    if (!ctx.initialized || shader.id == 0 || shader.id > ctx.shaderCapacity) {
        return;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used || !data->is3D || data->isMesh) {
        return;
    }
    ctx.currentShader3D = shader.id;
}

void SodiumEndShaderMode3D(void) {
    ctx.currentShader3D = 0;
}

void SodiumSetShaderValue(SodiumShader shader, int slot, float x, float y, float z, float w) {
    if (!ctx.initialized || !sodium_check_thread() || shader.id == 0 ||
        shader.id > ctx.shaderCapacity) {
        return;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used || slot < 0 || slot >= SODIUM_SHADER_UNIFORMS) {
        return;
    }
    data->values[slot][0] = x;
    data->values[slot][1] = y;
    data->values[slot][2] = z;
    data->values[slot][3] = w;
    ctx.shaderValueSequence++;
}

int SodiumSetShaderTexture(SodiumShader shader, int slot, SodiumTexture texture) {
    if (!ctx.initialized || !sodium_check_thread() || shader.id == 0 ||
        shader.id > ctx.shaderCapacity || slot < 0 || slot >= SODIUM_SHADER_TEXTURE_SLOTS) {
        return 0;
    }
    SodiumShaderData* data = &ctx.shaders[shader.id - 1];
    if (!data->used) {
        return 0;
    }
    if (texture.id != 0 && sodium_get_texture(texture) == NULL) {
        return 0;
    }
    data->textures[slot] = texture;
    sodium_bump_texture_revision();
    return 1;
}

SodiumContext* SodiumCreateContext(void) {
    return calloc(1, sizeof(SodiumContext));
}

void SodiumDestroyContext(SodiumContext* context) {
    if (context == NULL || context == &g_default) {
        return;
    }
    if (context->threadBound && SDL_GetCurrentThreadID() != context->ownerThread) {
        return;
    }
    SodiumContext* previous = g_current;
    g_current = context;
    SodiumCloseWindow();
    g_current = (previous == context) ? &g_default : previous;
    free(context);
}

SodiumContext* SodiumGetCurrentContext(void) {
    return sodium_current();
}

void SodiumSetCurrentContext(SodiumContext* context) {
    g_current = context != NULL ? context : &g_default;
}

void SodiumBeginCamera(SodiumCamera camera) {
    if (!ctx.initialized) {
        return;
    }
    if (!sodium_reserve((void**)&ctx.transforms, &ctx.transformCapacity, ctx.transformCount + 1,
                        sizeof(SodiumTransform))) {
        return;
    }
    const SodiumTransform local = sodium_camera_transform(camera);
    if (ctx.transformCount == 0) {
        ctx.transforms[0] = local;
    } else {
        ctx.transforms[ctx.transformCount] =
            sodium_transform_multiply(&ctx.transforms[ctx.transformCount - 1], &local);
    }
    ctx.transformCount++;
}

void SodiumEndCamera(void) {
    if (ctx.transformCount > 0) {
        ctx.transformCount--;
    }
}

SodiumVec2 SodiumWorldToScreen(SodiumCamera camera, SodiumVec2 position) {
    const SodiumTransform transform = sodium_camera_transform(camera);
    return sodium_transform_point(&transform, position.x, position.y);
}

SodiumVec2 SodiumScreenToWorld(SodiumCamera camera, SodiumVec2 position) {
    SodiumVec2 result = position;
    const SodiumTransform transform = sodium_camera_transform(camera);
    const float determinant = transform.a * transform.d - transform.b * transform.c;
    if (determinant > -0.000001f && determinant < 0.000001f) {
        return result;
    }
    const float x = position.x - transform.tx;
    const float y = position.y - transform.ty;
    result.x = (transform.d * x - transform.c * y) / determinant;
    result.y = (-transform.b * x + transform.a * y) / determinant;
    return result;
}

static const SodiumColor kSodiumGridColor = {120, 126, 145, 255};
static const float kSodiumNoSpecular[3] = {0.0f, 0.0f, 0.0f};

static int sodium_vec3_finite(SodiumVec3 v) {
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z);
}

static uint32_t sodium_texture3d_id(SodiumTexture texture) {
    if (texture.id == 0) {
        return SODIUM_WHITE_TEXTURE_ID;
    }
    return sodium_get_texture(texture) != NULL ? texture.id : SODIUM_WHITE_TEXTURE_ID;
}

static SodiumVec3 sodium_vec3_right(SodiumVec3 forward, SodiumVec3 up) {
    SodiumVec3 right = SodiumVec3Normalize(SodiumVec3Cross(forward, up));
    if (SodiumVec3Dot(right, right) < SODIUM_MIN_LENGTH) {
        const SodiumVec3 fallback =
            fabsf(forward.x) < 0.9f ? (SodiumVec3){1.0f, 0.0f, 0.0f}
                                    : (SodiumVec3){0.0f, 1.0f, 0.0f};
        right = SodiumVec3Normalize(SodiumVec3Cross(forward, fallback));
    }
    return right;
}

static void sodium_mat4_multiply(const float a[16], const float b[16], float out[16]) {
    for (uint32_t column = 0; column < 4; column++) {
        for (uint32_t row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (uint32_t index = 0; index < 4; index++) {
                sum += a[index * 4 + row] * b[column * 4 + index];
            }
            out[column * 4 + row] = sum;
        }
    }
}

static void sodium_look_at(SodiumVec3 eye, SodiumVec3 target, SodiumVec3 up, float out[16]) {
    const SodiumVec3 forward = SodiumVec3Normalize(SodiumVec3Subtract(target, eye));
    const SodiumVec3 side = sodium_vec3_right(forward, up);
    const SodiumVec3 upward = SodiumVec3Cross(side, forward);

    out[0] = side.x;
    out[1] = upward.x;
    out[2] = -forward.x;
    out[3] = 0.0f;
    out[4] = side.y;
    out[5] = upward.y;
    out[6] = -forward.y;
    out[7] = 0.0f;
    out[8] = side.z;
    out[9] = upward.z;
    out[10] = -forward.z;
    out[11] = 0.0f;
    out[12] = -SodiumVec3Dot(side, eye);
    out[13] = -SodiumVec3Dot(upward, eye);
    out[14] = SodiumVec3Dot(forward, eye);
    out[15] = 1.0f;
}

static void sodium_perspective(float fovyRadians, float aspect, float nearPlane, float farPlane,
                               float out[16]) {
    memset(out, 0, sizeof(float) * 16);
    const float focal = 1.0f / tanf(fovyRadians * 0.5f);
    out[0] = focal / aspect;
    out[5] = -focal;
    out[10] = farPlane / (nearPlane - farPlane);
    out[11] = -1.0f;
    out[14] = farPlane * nearPlane / (nearPlane - farPlane);
}

static void sodium_orthographic(float width, float height, float nearPlane, float farPlane,
                                float out[16]) {
    memset(out, 0, sizeof(float) * 16);
    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;
    out[0] = 1.0f / halfWidth;
    out[5] = -1.0f / halfHeight;
    out[10] = 1.0f / (nearPlane - farPlane);
    out[14] = nearPlane / (nearPlane - farPlane);
    out[15] = 1.0f;
}

static void sodium_build_scene3d(const SodiumCamera3D* camera, SodiumScene3D* scene) {
    VkExtent2D extent = ctx.extent;
    if (ctx.passCount > 0 && ctx.currentPass < ctx.passCount) {
        extent = ctx.passes[ctx.currentPass].extent;
    }
    float aspect = 1.0f;
    if (extent.height > 0) {
        aspect = (float)extent.width / (float)extent.height;
    }

    float fovy = camera->fovy;
    if (!(fovy > 0.0f) || !isfinite(fovy)) {
        fovy = SODIUM_DEFAULT_FOVY;
    }

    SodiumVec3 up = camera->up;
    if (SodiumVec3Dot(up, up) < SODIUM_MIN_LENGTH) {
        const SodiumVec3 defaultUp = {0.0f, 1.0f, 0.0f};
        up = defaultUp;
    }

    float view[16];
    float projection[16];
    sodium_look_at(camera->position, camera->target, up, view);
    if (camera->projection == SODIUM_PROJECTION_ORTHOGRAPHIC) {
        const float height = fovy;
        sodium_orthographic(height * aspect, height, SODIUM_NEAR3D, SODIUM_FAR3D, projection);
    } else {
        sodium_perspective(fovy * SODIUM_DEGREES_TO_RADIANS, aspect, SODIUM_NEAR3D,
                           SODIUM_FAR3D, projection);
    }
    sodium_mat4_multiply(projection, view, scene->viewProjection);
    scene->camera[0] = camera->position.x;
    scene->camera[1] = camera->position.y;
    scene->camera[2] = camera->position.z;
    scene->camera[3] = 1.0f;
}

static void sodium_model_mesh_release(SodiumModelMesh* mesh) {
    for (uint32_t frame = 0; frame < SODIUM_FRAMES_IN_FLIGHT && ctx.device != VK_NULL_HANDLE;
         frame++) {
        if (mesh->vertexMapped[frame] != NULL) {
            vkUnmapMemory(ctx.device, mesh->vertexMemories[frame]);
            mesh->vertexMapped[frame] = NULL;
        }
        if (mesh->vertexBuffers[frame] != VK_NULL_HANDLE) {
            sodium_retire_model_buffer(mesh->vertexBuffers[frame], mesh->vertexMemories[frame]);
            mesh->vertexBuffers[frame] = VK_NULL_HANDLE;
            mesh->vertexMemories[frame] = VK_NULL_HANDLE;
        }
    }
    free(mesh->vertices);
    free(mesh->jointIndices);
    free(mesh->jointWeights);
    free(mesh->morphDeltas);
    free(mesh->morphWeights);
    memset(mesh, 0, sizeof *mesh);
}

static void sodium_model_free(SodiumModelData* model) {
    if (model == NULL) {
        return;
    }
    for (uint32_t index = 0; index < model->meshCount; index++) {
        sodium_model_mesh_release(&model->meshes[index]);
    }
    free(model->meshes);

    for (uint32_t index = 0; index < model->skinCount; index++) {
        free(model->skins[index].joints);
        free(model->skins[index].inverseBindMatrices);
        free(model->skins[index].jointMatrices);
    }
    free(model->skins);
    free(model->nodes);
    for (uint32_t index = 0; index < model->animationCount; index++) {
        SodiumModelAnimationClip* clip = &model->animations[index];
        free(clip->name);
        for (uint32_t sampler = 0; sampler < clip->samplerCount; sampler++) {
            free(clip->samplers[sampler].times);
            free(clip->samplers[sampler].values);
        }
        free(clip->samplers);
        free(clip->channels);
    }
    free(model->animations);

    int hasTextures = 0;
    for (uint32_t index = 0; index < model->materialCount; index++) {
        const SodiumModelMaterial* material = &model->materials[index];
        if ((material->ownsTexture && material->texture.id != 0) ||
            (material->ownsNormalTexture && material->normalTexture.id != 0)) {
            hasTextures = 1;
            break;
        }
    }
    if (hasTextures && ctx.initialized && !ctx.frameActive) {
        vkDeviceWaitIdle(ctx.device);
    }
    for (uint32_t index = 0; index < model->materialCount; index++) {
        SodiumModelMaterial* material = &model->materials[index];
        if (material->ownsTexture && material->texture.id != 0) {
            if (ctx.frameActive) {
                SodiumUnloadTexture(material->texture);
            } else if (ctx.initialized) {
                sodium_destroy_texture(material->texture.id - 1u);
            }
            material->texture.id = 0;
        }
        if (material->ownsNormalTexture && material->normalTexture.id != 0) {
            if (ctx.frameActive) {
                SodiumUnloadTexture(material->normalTexture);
            } else if (ctx.initialized) {
                sodium_destroy_texture(material->normalTexture.id - 1u);
            }
            material->normalTexture.id = 0;
        }
        free(material->name);
    }
    free(model->materials);
    memset(model, 0, sizeof *model);
}

static int sodium_model_add_mesh(SodiumModelData* model, uint32_t material) {
    const uint32_t slot = model->meshCount;
    if (!sodium_reserve((void**)&model->meshes, &model->meshCapacity, slot + 1,
                        sizeof(SodiumModelMesh))) {
        return 0;
    }
    SodiumModelMesh* mesh = &model->meshes[slot];
    memset(mesh, 0, sizeof *mesh);
    mesh->material = material;
    mesh->skin = UINT32_MAX;
    mesh->node = UINT32_MAX;
    mesh->tint = (SodiumColor){255, 255, 255, 255};
    model->meshCount = slot + 1;
    return 1;
}

static int sodium_model_reserve_vertices(SodiumModelMesh* mesh, uint32_t count) {
    if (count > UINT32_MAX - mesh->vertexCount) {
        return sodium_fail("model is too large");
    }
    return sodium_reserve((void**)&mesh->vertices, &mesh->vertexCapacity,
                          mesh->vertexCount + count, sizeof(SodiumVertex3D));
}

static SodiumVertex3D sodium_obj_vertex(SodiumVec3 position, SodiumVec3 normal, SodiumVec2 uv) {
    SodiumVertex3D vertex;
    vertex.x = position.x;
    vertex.y = position.y;
    vertex.z = position.z;
    vertex.nx = normal.x;
    vertex.ny = normal.y;
    vertex.nz = normal.z;
    vertex.unlit = 0.0f;
    vertex.u = uv.x;
    vertex.v = uv.y;
    vertex.r = 1.0f;
    vertex.g = 1.0f;
    vertex.b = 1.0f;
    vertex.a = 1.0f;
    vertex.tx = 0.0f;
    vertex.ty = 0.0f;
    vertex.tz = 0.0f;
    vertex.tw = 0.0f;
    return vertex;
}

static int sodium_obj_index(long value, uint32_t count, uint32_t* out) {
    if (value > 0) {
        if ((uint64_t)value > (uint64_t)count) {
            return 0;
        }
        *out = (uint32_t)value - 1u;
        return 1;
    }
    if (value < 0) {
        const int64_t resolved = (int64_t)count + (int64_t)value;
        if (resolved < 0) {
            return 0;
        }
        *out = (uint32_t)resolved;
        return 1;
    }
    return 0;
}

typedef enum SodiumJsonType {
    SODIUM_JSON_NULL,
    SODIUM_JSON_BOOL,
    SODIUM_JSON_NUMBER,
    SODIUM_JSON_STRING,
    SODIUM_JSON_ARRAY,
    SODIUM_JSON_OBJECT
} SodiumJsonType;

typedef struct SodiumJsonValue {
    SodiumJsonType type;
    double number;
    int boolean;
    char* string;
    struct SodiumJsonValue** items;
    char** keys;
    uint32_t count;
} SodiumJsonValue;

typedef struct SodiumJsonParser {
    const char* cursor;
    const char* end;
    int ok;
    int depth;
} SodiumJsonParser;

static void sodium_json_free(SodiumJsonValue* value) {
    if (value == NULL) {
        return;
    }
    free(value->string);
    for (uint32_t index = 0; index < value->count; index++) {
        free(value->keys != NULL ? value->keys[index] : NULL);
        sodium_json_free(value->items[index]);
    }
    free(value->keys);
    free(value->items);
    free(value);
}

static SodiumJsonValue* sodium_json_new(SodiumJsonType type) {
    SodiumJsonValue* value = calloc(1, sizeof *value);
    if (value != NULL) {
        value->type = type;
    }
    return value;
}

static void sodium_json_skip(SodiumJsonParser* parser) {
    while (parser->cursor < parser->end) {
        const char character = *parser->cursor;
        if (character != ' ' && character != '\t' && character != '\n' &&
            character != '\r') {
            break;
        }
        parser->cursor++;
    }
}

static int sodium_json_append(char** buffer, size_t* length, size_t* capacity,
                              const char* text, size_t textLength) {
    if (*length + textLength + 1 > *capacity) {
        size_t newCapacity = *capacity > 0 ? *capacity : 32;
        while (newCapacity < *length + textLength + 1) {
            if (newCapacity > SIZE_MAX / 2) {
                return 0;
            }
            newCapacity *= 2;
        }
        char* resized = realloc(*buffer, newCapacity);
        if (resized == NULL) {
            return 0;
        }
        *buffer = resized;
        *capacity = newCapacity;
    }
    memcpy(*buffer + *length, text, textLength);
    *length += textLength;
    (*buffer)[*length] = '\0';
    return 1;
}

static int sodium_json_hex(char character) {
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

static int sodium_json_append_codepoint(char** buffer, size_t* length, size_t* capacity,
                                        uint32_t codepoint) {
    char encoded[4];
    size_t encodedLength = 0;
    if (codepoint < 0x80u) {
        encoded[0] = (char)codepoint;
        encodedLength = 1;
    } else if (codepoint < 0x800u) {
        encoded[0] = (char)(0xC0u | (codepoint >> 6));
        encoded[1] = (char)(0x80u | (codepoint & 0x3Fu));
        encodedLength = 2;
    } else if (codepoint < 0x10000u) {
        encoded[0] = (char)(0xE0u | (codepoint >> 12));
        encoded[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        encoded[2] = (char)(0x80u | (codepoint & 0x3Fu));
        encodedLength = 3;
    } else {
        encoded[0] = (char)(0xF0u | (codepoint >> 18));
        encoded[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
        encoded[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        encoded[3] = (char)(0x80u | (codepoint & 0x3Fu));
        encodedLength = 4;
    }
    return sodium_json_append(buffer, length, capacity, encoded, encodedLength);
}

static char* sodium_json_parse_string(SodiumJsonParser* parser) {
    if (parser->cursor >= parser->end || *parser->cursor != '"') {
        parser->ok = 0;
        return NULL;
    }
    parser->cursor++;
    char* buffer = NULL;
    size_t length = 0;
    size_t capacity = 0;
    while (parser->cursor < parser->end) {
        const unsigned char character = (unsigned char)*parser->cursor++;
        if (character == '"') {
            if (buffer == NULL) {
                buffer = malloc(1);
                if (buffer == NULL) {
                    parser->ok = 0;
                    return NULL;
                }
                buffer[0] = '\0';
            }
            return buffer;
        }
        if (character == '\\') {
            if (parser->cursor >= parser->end) {
                break;
            }
            const char escape = *parser->cursor++;
            char decoded = 0;
            switch (escape) {
                case '"':
                    decoded = '"';
                    break;
                case '\\':
                    decoded = '\\';
                    break;
                case '/':
                    decoded = '/';
                    break;
                case 'b':
                    decoded = '\b';
                    break;
                case 'f':
                    decoded = '\f';
                    break;
                case 'n':
                    decoded = '\n';
                    break;
                case 'r':
                    decoded = '\r';
                    break;
                case 't':
                    decoded = '\t';
                    break;
                case 'u': {
                    if (parser->end - parser->cursor < 4) {
                        parser->ok = 0;
                        free(buffer);
                        return NULL;
                    }
                    uint32_t codepoint = 0;
                    for (int index = 0; index < 4; index++) {
                        const int digit = sodium_json_hex(*parser->cursor++);
                        if (digit < 0) {
                            parser->ok = 0;
                            free(buffer);
                            return NULL;
                        }
                        codepoint = codepoint * 16u + (uint32_t)digit;
                    }
                    if (codepoint >= 0xD800u && codepoint <= 0xDBFFu) {
                        if (parser->end - parser->cursor < 6 || parser->cursor[0] != '\\' ||
                            parser->cursor[1] != 'u') {
                            parser->ok = 0;
                            free(buffer);
                            return NULL;
                        }
                        parser->cursor += 2;
                        uint32_t low = 0;
                        for (int index = 0; index < 4; index++) {
                            const int digit = sodium_json_hex(*parser->cursor++);
                            if (digit < 0) {
                                parser->ok = 0;
                                free(buffer);
                                return NULL;
                            }
                            low = low * 16u + (uint32_t)digit;
                        }
                        if (low < 0xDC00u || low > 0xDFFFu) {
                            parser->ok = 0;
                            free(buffer);
                            return NULL;
                        }
                        codepoint = 0x10000u + ((codepoint - 0xD800u) << 10) +
                                    (low - 0xDC00u);
                    }
                    if (!sodium_json_append_codepoint(&buffer, &length, &capacity, codepoint)) {
                        parser->ok = 0;
                        free(buffer);
                        return NULL;
                    }
                    continue;
                }
                default:
                    parser->ok = 0;
                    free(buffer);
                    return NULL;
            }
            if (!sodium_json_append(&buffer, &length, &capacity, &decoded, 1)) {
                parser->ok = 0;
                free(buffer);
                return NULL;
            }
            continue;
        }
        if (character < 0x20u) {
            parser->ok = 0;
            free(buffer);
            return NULL;
        }
        const char raw = (char)character;
        if (!sodium_json_append(&buffer, &length, &capacity, &raw, 1)) {
            parser->ok = 0;
            free(buffer);
            return NULL;
        }
    }
    parser->ok = 0;
    free(buffer);
    return NULL;
}

static SodiumJsonValue* sodium_json_parse_value(SodiumJsonParser* parser);

static SodiumJsonValue* sodium_json_parse_array(SodiumJsonParser* parser) {
    SodiumJsonValue* value = sodium_json_new(SODIUM_JSON_ARRAY);
    if (value == NULL) {
        parser->ok = 0;
        return NULL;
    }
    parser->cursor++;
    sodium_json_skip(parser);
    if (parser->cursor < parser->end && *parser->cursor == ']') {
        parser->cursor++;
        return value;
    }
    for (;;) {
        SodiumJsonValue* item = sodium_json_parse_value(parser);
        if (item == NULL) {
            sodium_json_free(value);
            return NULL;
        }
        SodiumJsonValue** resized =
            realloc(value->items, (size_t)(value->count + 1) * sizeof *resized);
        if (resized == NULL) {
            sodium_json_free(item);
            sodium_json_free(value);
            parser->ok = 0;
            return NULL;
        }
        value->items = resized;
        value->items[value->count++] = item;
        sodium_json_skip(parser);
        if (parser->cursor < parser->end && *parser->cursor == ',') {
            parser->cursor++;
            sodium_json_skip(parser);
            continue;
        }
        if (parser->cursor < parser->end && *parser->cursor == ']') {
            parser->cursor++;
            return value;
        }
        parser->ok = 0;
        sodium_json_free(value);
        return NULL;
    }
}

static SodiumJsonValue* sodium_json_parse_object(SodiumJsonParser* parser) {
    SodiumJsonValue* value = sodium_json_new(SODIUM_JSON_OBJECT);
    if (value == NULL) {
        parser->ok = 0;
        return NULL;
    }
    parser->cursor++;
    sodium_json_skip(parser);
    if (parser->cursor < parser->end && *parser->cursor == '}') {
        parser->cursor++;
        return value;
    }
    for (;;) {
        sodium_json_skip(parser);
        char* key = sodium_json_parse_string(parser);
        if (key == NULL) {
            sodium_json_free(value);
            return NULL;
        }
        sodium_json_skip(parser);
        if (parser->cursor >= parser->end || *parser->cursor != ':') {
            free(key);
            sodium_json_free(value);
            parser->ok = 0;
            return NULL;
        }
        parser->cursor++;
        SodiumJsonValue* item = sodium_json_parse_value(parser);
        if (item == NULL) {
            free(key);
            sodium_json_free(value);
            return NULL;
        }
        SodiumJsonValue** resizedItems =
            realloc(value->items, (size_t)(value->count + 1) * sizeof *resizedItems);
        if (resizedItems == NULL) {
            free(key);
            sodium_json_free(item);
            sodium_json_free(value);
            parser->ok = 0;
            return NULL;
        }
        value->items = resizedItems;
        char** resizedKeys = realloc(value->keys, (size_t)(value->count + 1) * sizeof *resizedKeys);
        if (resizedKeys == NULL) {
            free(key);
            sodium_json_free(item);
            sodium_json_free(value);
            parser->ok = 0;
            return NULL;
        }
        value->keys = resizedKeys;
        value->keys[value->count] = key;
        value->items[value->count++] = item;
        sodium_json_skip(parser);
        if (parser->cursor < parser->end && *parser->cursor == ',') {
            parser->cursor++;
            continue;
        }
        if (parser->cursor < parser->end && *parser->cursor == '}') {
            parser->cursor++;
            return value;
        }
        parser->ok = 0;
        sodium_json_free(value);
        return NULL;
    }
}

static SodiumJsonValue* sodium_json_parse_value(SodiumJsonParser* parser) {
    sodium_json_skip(parser);
    if (parser->cursor >= parser->end || parser->depth >= 64) {
        parser->ok = 0;
        return NULL;
    }
    const char character = *parser->cursor;
    if (character == '{') {
        parser->depth++;
        SodiumJsonValue* value = sodium_json_parse_object(parser);
        parser->depth--;
        return value;
    }
    if (character == '[') {
        parser->depth++;
        SodiumJsonValue* value = sodium_json_parse_array(parser);
        parser->depth--;
        return value;
    }
    if (character == '"') {
        SodiumJsonValue* value = sodium_json_new(SODIUM_JSON_STRING);
        if (value == NULL) {
            parser->ok = 0;
            return NULL;
        }
        value->string = sodium_json_parse_string(parser);
        if (value->string == NULL) {
            free(value);
            return NULL;
        }
        return value;
    }
    if (character == 't' && parser->end - parser->cursor >= 4 &&
        strncmp(parser->cursor, "true", 4) == 0) {
        parser->cursor += 4;
        SodiumJsonValue* value = sodium_json_new(SODIUM_JSON_BOOL);
        if (value != NULL) {
            value->boolean = 1;
        } else {
            parser->ok = 0;
        }
        return value;
    }
    if (character == 'f' && parser->end - parser->cursor >= 5 &&
        strncmp(parser->cursor, "false", 5) == 0) {
        parser->cursor += 5;
        return sodium_json_new(SODIUM_JSON_BOOL);
    }
    if (character == 'n' && parser->end - parser->cursor >= 4 &&
        strncmp(parser->cursor, "null", 4) == 0) {
        parser->cursor += 4;
        return sodium_json_new(SODIUM_JSON_NULL);
    }
    char* end = NULL;
    const double number = strtod(parser->cursor, &end);
    if (end == parser->cursor) {
        parser->ok = 0;
        return NULL;
    }
    parser->cursor = end;
    SodiumJsonValue* value = sodium_json_new(SODIUM_JSON_NUMBER);
    if (value == NULL) {
        parser->ok = 0;
        return NULL;
    }
    value->number = number;
    return value;
}

static const SodiumJsonValue* sodium_json_get(const SodiumJsonValue* value, const char* key) {
    if (value == NULL || value->type != SODIUM_JSON_OBJECT) {
        return NULL;
    }
    for (uint32_t index = 0; index < value->count; index++) {
        if (strcmp(value->keys[index], key) == 0) {
            return value->items[index];
        }
    }
    return NULL;
}

static const SodiumJsonValue* sodium_json_at(const SodiumJsonValue* value, uint32_t index) {
    if (value == NULL || value->type != SODIUM_JSON_ARRAY || index >= value->count) {
        return NULL;
    }
    return value->items[index];
}

static uint32_t sodium_json_count(const SodiumJsonValue* value) {
    return value != NULL && value->type == SODIUM_JSON_ARRAY ? value->count : 0;
}

static int sodium_json_number(const SodiumJsonValue* value, double* out) {
    if (value == NULL || value->type != SODIUM_JSON_NUMBER) {
        return 0;
    }
    *out = value->number;
    return 1;
}

static const char* sodium_json_string(const SodiumJsonValue* value) {
    return value != NULL && value->type == SODIUM_JSON_STRING ? value->string : NULL;
}

static SodiumJsonValue* sodium_json_parse(const char* text, size_t length) {
    if (length >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF) {
        text += 3;
        length -= 3;
    }
    SodiumJsonParser parser;
    parser.cursor = text;
    parser.end = text + length;
    parser.ok = 1;
    parser.depth = 0;
    SodiumJsonValue* value = sodium_json_parse_value(&parser);
    if (!parser.ok || value == NULL) {
        sodium_json_free(value);
        return NULL;
    }
    sodium_json_skip(&parser);
    if (parser.cursor != parser.end) {
        sodium_json_free(value);
        return NULL;
    }
    return value;
}

static char* sodium_read_file_all(const char* fileName, size_t* size) {
    SDL_IOStream* stream = SDL_IOFromFile(fileName, "rb");
    if (stream == NULL) {
        return NULL;
    }
    const Sint64 length = SDL_GetIOSize(stream);
    char* data = NULL;
    if (length >= 0 && (uint64_t)length < SIZE_MAX) {
        data = malloc((size_t)length + 1);
        if (data != NULL) {
            if (SDL_ReadIO(stream, data, (size_t)length) != (size_t)length) {
                free(data);
                data = NULL;
            } else {
                data[length] = '\0';
                if (size != NULL) {
                    *size = (size_t)length;
                }
            }
        }
    }
    SDL_CloseIO(stream);
    return data;
}

static int sodium_base64_value(char character) {
    if (character >= 'A' && character <= 'Z') {
        return character - 'A';
    }
    if (character >= 'a' && character <= 'z') {
        return character - 'a' + 26;
    }
    if (character >= '0' && character <= '9') {
        return character - '0' + 52;
    }
    if (character == '+') {
        return 62;
    }
    if (character == '/') {
        return 63;
    }
    return -1;
}

static unsigned char* sodium_base64_decode(const char* text, size_t* outSize) {
    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == '=' || text[length - 1] == '\n' ||
                          text[length - 1] == '\r')) {
        length--;
    }
    unsigned char* data = malloc(length / 4 * 3 + 3);
    if (data == NULL) {
        return NULL;
    }
    size_t write = 0;
    uint32_t accumulator = 0;
    int bits = 0;
    for (size_t index = 0; index < length; index++) {
        const char character = text[index];
        if (character == '\n' || character == '\r' || character == ' ' || character == '\t') {
            continue;
        }
        const int value = sodium_base64_value(character);
        if (value < 0) {
            free(data);
            return NULL;
        }
        accumulator = (accumulator << 6) | (uint32_t)value;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            data[write++] = (unsigned char)((accumulator >> bits) & 0xFFu);
        }
    }
    *outSize = write;
    return data;
}

static char* sodium_uri_decode(const char* text) {
    const size_t length = strlen(text);
    char* output = malloc(length + 1);
    if (output == NULL) {
        return NULL;
    }
    size_t write = 0;
    for (size_t index = 0; index < length; index++) {
        if (text[index] == '%' && index + 2 < length) {
            const int high = sodium_json_hex(text[index + 1]);
            const int low = sodium_json_hex(text[index + 2]);
            if (high >= 0 && low >= 0) {
                output[write++] = (char)((high << 4) | low);
                index += 2;
                continue;
            }
        }
        output[write++] = text[index];
    }
    output[write] = '\0';
    return output;
}

static unsigned char* sodium_uri_bytes(const char* uri, size_t* outSize) {
    if (strncmp(uri, "data:", 5) == 0) {
        const char* marker = strstr(uri, "base64,");
        if (marker == NULL) {
            return NULL;
        }
        return sodium_base64_decode(marker + 7, outSize);
    }
    char* path = sodium_uri_decode(uri);
    if (path == NULL) {
        return NULL;
    }
    size_t size = 0;
    char* data = sodium_read_file_all(path, &size);
    free(path);
    if (data == NULL) {
        return NULL;
    }
    *outSize = size;
    return (unsigned char*)data;
}

static int sodium_obj_is_space(char character) {
    return character == ' ' || character == '\t';
}

static SodiumVec3 sodium_obj_resolve_normal(const SodiumVec3* normals, const SodiumObjRef* ref,
                                            SodiumVec3 faceNormal) {
    if (!ref->hasNormal) {
        return faceNormal;
    }
    const SodiumVec3 normal = SodiumVec3Normalize(normals[ref->normal]);
    if (SodiumVec3Dot(normal, normal) < SODIUM_MIN_LENGTH) {
        return faceNormal;
    }
    return normal;
}

static char* sodium_string_copy(const char* text) {
    return sodium_common_dup(text, malloc);
}

static char* sodium_trim_text(char* text) {
    while (*text == ' ' || *text == '\t') {
        text++;
    }
    size_t length = strlen(text);
    while (length > 0) {
        const char last = text[length - 1];
        if (last != ' ' && last != '\t' && last != '\r' && last != '\n') {
            break;
        }
        text[--length] = '\0';
    }
    return text;
}

static int sodium_path_is_absolute(const char* path) {
    if (path[0] == '/' || path[0] == '\\') {
        return 1;
    }
    const int letter = (path[0] >= 'A' && path[0] <= 'Z') ||
                       (path[0] >= 'a' && path[0] <= 'z');
    return letter && path[1] == ':';
}

static char* sodium_path_directory(const char* path) {
    const char* lastSeparator = NULL;
    for (const char* cursor = path; *cursor != '\0'; cursor++) {
        if (*cursor == '/' || *cursor == '\\') {
            lastSeparator = cursor;
        }
    }
    if (lastSeparator == NULL) {
        return sodium_string_copy(".");
    }
    size_t length = (size_t)(lastSeparator - path);
    if (length == 0) {
        length = 1;
    }
    char* directory = malloc(length + 1);
    if (directory == NULL) {
        return NULL;
    }
    memcpy(directory, path, length);
    directory[length] = '\0';
    return directory;
}

static char* sodium_path_join(const char* directory, const char* name) {
    if (sodium_path_is_absolute(name)) {
        return sodium_string_copy(name);
    }
    const size_t directoryLength = strlen(directory);
    const size_t nameLength = strlen(name);
    const int needsSeparator =
        directoryLength > 0 && directory[directoryLength - 1] != '/' &&
        directory[directoryLength - 1] != '\\';
    if (directoryLength + (size_t)needsSeparator > SIZE_MAX - nameLength - 1) {
        return NULL;
    }
    char* path = malloc(directoryLength + (size_t)needsSeparator + nameLength + 1);
    if (path == NULL) {
        return NULL;
    }
    memcpy(path, directory, directoryLength);
    size_t offset = directoryLength;
    if (needsSeparator) {
        path[offset++] = '/';
    }
    memcpy(path + offset, name, nameLength + 1);
    return path;
}

static uint32_t sodium_model_find_material(const SodiumModelData* model, const char* name) {
    for (uint32_t index = 0; index < model->materialCount; index++) {
        if (model->materials[index].name != NULL &&
            strcmp(model->materials[index].name, name) == 0) {
            return index;
        }
    }
    return UINT32_MAX;
}

static int sodium_model_add_material(SodiumModelData* model, const char* name,
                                     uint32_t* index) {
    const uint32_t existing = sodium_model_find_material(model, name);
    if (existing != UINT32_MAX) {
        *index = existing;
        return 1;
    }
    const uint32_t slot = model->materialCount;
    if (!sodium_reserve((void**)&model->materials, &model->materialCapacity, slot + 1,
                        sizeof(SodiumModelMaterial))) {
        return 0;
    }
    SodiumModelMaterial* material = &model->materials[slot];
    memset(material, 0, sizeof *material);
    material->name = sodium_string_copy(name);
    if (material->name == NULL) {
        return sodium_fail("out of memory");
    }
    material->diffuse = (SodiumColor){255, 255, 255, 255};
    material->specular = (SodiumColor){0, 0, 0, 255};
    material->shininess = SODIUM_DEFAULT_SHININESS;
    material->normalScale = 1.0f;
    model->materialCount = slot + 1;
    *index = slot;
    return 1;
}

static int sodium_parse_mtl(const char* fileName, SodiumModelData* model) {
    SodiumTextFile* file = sodium_text_open(fileName);
    if (file == NULL) {
        return 0;
    }
    char* directory = sodium_path_directory(fileName);
    if (directory == NULL) {
        sodium_text_close(file);
        return -1;
    }

    uint32_t current = UINT32_MAX;
    int ok = 1;
    char line[SODIUM_OBJ_LINE_SIZE] = {0};
    while (ok && sodium_text_gets(line, sizeof line, file) != NULL) {
        if (strchr(line, '\n') == NULL && !sodium_text_eof(file)) {
            int character = 0;
            while ((character = sodium_text_getc(file)) != '\n' && character != EOF) {
            }
            continue;
        }
        char* cursor = line;
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '\n' || *cursor == '\r' || *cursor == '#') {
            continue;
        }

        if (strncmp(cursor, "newmtl", 6) == 0 && sodium_obj_is_space(cursor[6])) {
            char* name = sodium_trim_text(cursor + 6);
            if (*name == '\0') {
                current = UINT32_MAX;
                continue;
            }
            if (!sodium_model_add_material(model, name, &current)) {
                ok = 0;
            }
        } else if (strncmp(cursor, "Kd", 2) == 0 && sodium_obj_is_space(cursor[2])) {
            float red = 0.0f;
            float green = 0.0f;
            float blue = 0.0f;
            if (current != UINT32_MAX &&
                sscanf(cursor + 2, "%f %f %f", &red, &green, &blue) == 3 &&
                isfinite(red) && isfinite(green) && isfinite(blue)) {
                if (red < 0.0f) {
                    red = 0.0f;
                }
                if (red > 1.0f) {
                    red = 1.0f;
                }
                if (green < 0.0f) {
                    green = 0.0f;
                }
                if (green > 1.0f) {
                    green = 1.0f;
                }
                if (blue < 0.0f) {
                    blue = 0.0f;
                }
                if (blue > 1.0f) {
                    blue = 1.0f;
                }
                SodiumModelMaterial* material = &model->materials[current];
                material->diffuse.r = (unsigned char)(red * SODIUM_COLOR_SCALE + 0.5f);
                material->diffuse.g = (unsigned char)(green * SODIUM_COLOR_SCALE + 0.5f);
                material->diffuse.b = (unsigned char)(blue * SODIUM_COLOR_SCALE + 0.5f);
            }
        } else if (strncmp(cursor, "Ks", 2) == 0 && sodium_obj_is_space(cursor[2])) {
            float red = 0.0f;
            float green = 0.0f;
            float blue = 0.0f;
            if (current != UINT32_MAX &&
                sscanf(cursor + 2, "%f %f %f", &red, &green, &blue) == 3 &&
                isfinite(red) && isfinite(green) && isfinite(blue)) {
                if (red < 0.0f) {
                    red = 0.0f;
                }
                if (red > 1.0f) {
                    red = 1.0f;
                }
                if (green < 0.0f) {
                    green = 0.0f;
                }
                if (green > 1.0f) {
                    green = 1.0f;
                }
                if (blue < 0.0f) {
                    blue = 0.0f;
                }
                if (blue > 1.0f) {
                    blue = 1.0f;
                }
                SodiumModelMaterial* material = &model->materials[current];
                material->specular.r = (unsigned char)(red * SODIUM_COLOR_SCALE + 0.5f);
                material->specular.g = (unsigned char)(green * SODIUM_COLOR_SCALE + 0.5f);
                material->specular.b = (unsigned char)(blue * SODIUM_COLOR_SCALE + 0.5f);
            }
        } else if (strncmp(cursor, "Ns", 2) == 0 && sodium_obj_is_space(cursor[2])) {
            float shininess = 0.0f;
            if (current != UINT32_MAX && sscanf(cursor + 2, "%f", &shininess) == 1 &&
                isfinite(shininess)) {
                if (shininess < 1.0f) {
                    shininess = 1.0f;
                }
                if (shininess > SODIUM_MAX_SHININESS) {
                    shininess = SODIUM_MAX_SHININESS;
                }
                model->materials[current].shininess = shininess;
            }
        } else if (strncmp(cursor, "map_Kd", 6) == 0 && sodium_obj_is_space(cursor[6])) {
            char* name = sodium_trim_text(cursor + 6);
            if (current != UINT32_MAX && *name != '\0') {
                char* path = sodium_path_join(directory, name);
                if (path == NULL) {
                    ok = 0;
                } else {
                    SodiumTexture texture = SodiumLoadTexture(path);
                    free(path);
                    if (texture.id == 0) {
                        SodiumTraceLog(SODIUM_LOG_WARNING, "model texture failed: %s",
                                       SodiumGetLastError());
                    } else {
                        SodiumModelMaterial* material = &model->materials[current];
                        if (material->texture.id != 0) {
                            SodiumUnloadTexture(material->texture);
                        }
                        material->texture = texture;
                        material->ownsTexture = 1;
                    }
                }
            }
        }
    }

    free(directory);
    sodium_text_close(file);
    return ok ? 1 : -1;
}

static int sodium_parse_obj(const char* fileName, SodiumModelData* model) {
    SodiumTextFile* file = sodium_text_open(fileName);
    if (file == NULL) {
        sodium_set_error("cannot open model file");
        return 0;
    }
    char* objDirectory = sodium_path_directory(fileName);
    if (objDirectory == NULL) {
        sodium_set_error("out of memory");
        sodium_text_close(file);
        return 0;
    }

    SodiumVec3* positions = NULL;
    uint32_t positionCount = 0;
    uint32_t positionCapacity = 0;
    SodiumVec3* normals = NULL;
    uint32_t normalCount = 0;
    uint32_t normalCapacity = 0;
    SodiumVec2* texcoords = NULL;
    uint32_t texcoordCount = 0;
    uint32_t texcoordCapacity = 0;

    uint32_t defaultMaterial = 0;
    int ok = sodium_model_add_material(model, "", &defaultMaterial);
    uint32_t currentMaterial = defaultMaterial;
    int newGroup = 1;
    char line[SODIUM_OBJ_LINE_SIZE] = {0};
    while (ok && sodium_text_gets(line, sizeof line, file) != NULL) {
        if (strchr(line, '\n') == NULL && !sodium_text_eof(file)) {
            int character = 0;
            while ((character = sodium_text_getc(file)) != '\n' && character != EOF) {
            }
            continue;
        }

        const char* cursor = line;
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '\n' || *cursor == '\r' || *cursor == '#') {
            continue;
        }

        if (cursor[0] == 'v' && sodium_obj_is_space(cursor[1])) {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sscanf(cursor + 2, "%f %f %f", &x, &y, &z) == 3) {
                if (!isfinite(x) || !isfinite(y) || !isfinite(z)) {
                    sodium_set_error("model has non-finite values");
                    ok = 0;
                    break;
                }
                if (!sodium_reserve((void**)&positions, &positionCapacity, positionCount + 1,
                                    sizeof(SodiumVec3))) {
                    ok = 0;
                    break;
                }
                positions[positionCount].x = x;
                positions[positionCount].y = y;
                positions[positionCount].z = z;
                positionCount++;
            }
        } else if (cursor[0] == 'v' && cursor[1] == 'n' && sodium_obj_is_space(cursor[2])) {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sscanf(cursor + 3, "%f %f %f", &x, &y, &z) == 3) {
                if (!isfinite(x) || !isfinite(y) || !isfinite(z)) {
                    sodium_set_error("model has non-finite values");
                    ok = 0;
                    break;
                }
                if (!sodium_reserve((void**)&normals, &normalCapacity, normalCount + 1,
                                    sizeof(SodiumVec3))) {
                    ok = 0;
                    break;
                }
                normals[normalCount].x = x;
                normals[normalCount].y = y;
                normals[normalCount].z = z;
                normalCount++;
            }
        } else if (cursor[0] == 'v' && cursor[1] == 't' && sodium_obj_is_space(cursor[2])) {
            float u = 0.0f;
            float v = 0.0f;
            if (sscanf(cursor + 3, "%f %f", &u, &v) == 2) {
                if (!isfinite(u) || !isfinite(v)) {
                    sodium_set_error("model has non-finite values");
                    ok = 0;
                    break;
                }
                if (!sodium_reserve((void**)&texcoords, &texcoordCapacity, texcoordCount + 1,
                                    sizeof(SodiumVec2))) {
                    ok = 0;
                    break;
                }
                texcoords[texcoordCount].x = u;
                texcoords[texcoordCount].y = v;
                texcoordCount++;
            }
        } else if (cursor[0] == 'f' && sodium_obj_is_space(cursor[1])) {
            if (newGroup || model->meshCount == 0) {
                if (!sodium_model_add_mesh(model, currentMaterial)) {
                    ok = 0;
                    break;
                }
                newGroup = 0;
            }

            SodiumObjRef refs[SODIUM_OBJ_FACE_VERTICES];
            uint32_t refCount = 0;
            int valid = 1;
            const char* token = cursor + 1;
            for (;;) {
                while (*token == ' ' || *token == '\t') {
                    token++;
                }
                if (*token == '\0' || *token == '\n' || *token == '\r') {
                    break;
                }

                char* end = NULL;
                const long positionIndex = strtol(token, &end, 10);
                if (end == token) {
                    valid = 0;
                    break;
                }
                token = end;

                long texcoordIndex = 0;
                long normalIndex = 0;
                int hasTexcoord = 0;
                int hasNormal = 0;
                if (*token == '/') {
                    token++;
                    if (*token != '/') {
                        texcoordIndex = strtol(token, &end, 10);
                        if (end != token) {
                            hasTexcoord = 1;
                            token = end;
                        }
                    }
                    if (*token == '/') {
                        token++;
                        normalIndex = strtol(token, &end, 10);
                        if (end != token) {
                            hasNormal = 1;
                            token = end;
                        }
                    }
                }

                if (refCount == SODIUM_OBJ_FACE_VERTICES) {
                    valid = 0;
                    break;
                }
                SodiumObjRef* ref = &refs[refCount];
                memset(ref, 0, sizeof *ref);
                if (!sodium_obj_index(positionIndex, positionCount, &ref->position)) {
                    valid = 0;
                    break;
                }
                if (hasTexcoord && sodium_obj_index(texcoordIndex, texcoordCount,
                                                     &ref->texcoord)) {
                    ref->hasTexcoord = 1;
                }
                if (hasNormal && sodium_obj_index(normalIndex, normalCount, &ref->normal)) {
                    ref->hasNormal = 1;
                }
                refCount++;
            }

            if (!valid || refCount < 3) {
                continue;
            }

            SodiumModelMesh* mesh = &model->meshes[model->meshCount - 1];
            const uint32_t triangleCount = refCount - 2;
            if (!sodium_model_reserve_vertices(mesh, triangleCount * 3)) {
                ok = 0;
                break;
            }

            for (uint32_t index = 2; index < refCount; index++) {
                const SodiumObjRef* ref0 = &refs[0];
                const SodiumObjRef* ref1 = &refs[index - 1];
                const SodiumObjRef* ref2 = &refs[index];
                const SodiumVec3 point0 = positions[ref0->position];
                const SodiumVec3 point1 = positions[ref1->position];
                const SodiumVec3 point2 = positions[ref2->position];
                const SodiumVec3 edge1 = SodiumVec3Subtract(point1, point0);
                const SodiumVec3 edge2 = SodiumVec3Subtract(point2, point0);
                SodiumVec3 faceNormal = SodiumVec3Normalize(SodiumVec3Cross(edge1, edge2));
                if (SodiumVec3Dot(faceNormal, faceNormal) < SODIUM_MIN_LENGTH) {
                    const SodiumVec3 fallback = {0.0f, 1.0f, 0.0f};
                    faceNormal = fallback;
                }
                const SodiumVec3 normal0 =
                    sodium_obj_resolve_normal(normals, ref0, faceNormal);
                const SodiumVec3 normal1 =
                    sodium_obj_resolve_normal(normals, ref1, faceNormal);
                const SodiumVec3 normal2 =
                    sodium_obj_resolve_normal(normals, ref2, faceNormal);
                const SodiumVec2 uv0 =
                    ref0->hasTexcoord ? texcoords[ref0->texcoord] : (SodiumVec2){0.5f, 0.5f};
                const SodiumVec2 uv1 =
                    ref1->hasTexcoord ? texcoords[ref1->texcoord] : (SodiumVec2){0.5f, 0.5f};
                const SodiumVec2 uv2 =
                    ref2->hasTexcoord ? texcoords[ref2->texcoord] : (SodiumVec2){0.5f, 0.5f};
                mesh->vertices[mesh->vertexCount++] = sodium_obj_vertex(point0, normal0, uv0);
                mesh->vertices[mesh->vertexCount++] = sodium_obj_vertex(point1, normal1, uv1);
                mesh->vertices[mesh->vertexCount++] = sodium_obj_vertex(point2, normal2, uv2);
            }
        } else if (strncmp(cursor, "mtllib", 6) == 0 && sodium_obj_is_space(cursor[6])) {
            char* token = (char*)cursor + 6;
            while (*token != '\0') {
                while (*token == ' ' || *token == '\t') {
                    token++;
                }
                if (*token == '\0' || *token == '\r' || *token == '\n') {
                    break;
                }
                char* end = token;
                while (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\r' &&
                       *end != '\n') {
                    end++;
                }
                const char saved = *end;
                *end = '\0';
                char* path = sodium_path_join(objDirectory, token);
                if (path == NULL) {
                    ok = 0;
                    break;
                }
                const int materialResult = sodium_parse_mtl(path, model);
                free(path);
                if (materialResult < 0) {
                    ok = 0;
                    break;
                }
                if (materialResult == 0) {
                    SodiumTraceLog(SODIUM_LOG_WARNING, "cannot open material file: %s", token);
                }
                if (saved == '\0') {
                    break;
                }
                token = end + 1;
            }
        } else if (strncmp(cursor, "usemtl", 6) == 0 && sodium_obj_is_space(cursor[6])) {
            char* name = sodium_trim_text((char*)cursor + 6);
            uint32_t material = 0;
            if (!sodium_model_add_material(model, name, &material)) {
                ok = 0;
            } else if (material != currentMaterial) {
                currentMaterial = material;
                newGroup = 1;
            }
        } else if ((cursor[0] == 'o' || cursor[0] == 'g') && sodium_obj_is_space(cursor[1])) {
            newGroup = 1;
        }
    }
    free(objDirectory);
    sodium_text_close(file);

    free(positions);
    free(normals);
    free(texcoords);

    if (ok) {
        uint32_t write = 0;
        for (uint32_t read = 0; read < model->meshCount; read++) {
            if (model->meshes[read].vertexCount == 0) {
                free(model->meshes[read].vertices);
                model->meshes[read].vertices = NULL;
                continue;
            }
            if (write != read) {
                model->meshes[write] = model->meshes[read];
            }
            write++;
        }
        model->meshCount = write;
        if (write == 0) {
            sodium_set_error("model has no faces");
            ok = 0;
        }
    }

    if (!ok) {
        sodium_model_free(model);
        return 0;
    }
    return 1;
}

typedef struct SodiumGltfBuffer {
    unsigned char* data;
    size_t size;
} SodiumGltfBuffer;

typedef struct SodiumGltfView {
    uint32_t buffer;
    size_t offset;
    size_t length;
    size_t stride;
} SodiumGltfView;

typedef struct SodiumGltfAccessor {
    uint32_t view;
    size_t offset;
    uint32_t componentType;
    uint32_t count;
    uint32_t components;
    int normalized;
    float* dense;
} SodiumGltfAccessor;

typedef struct SodiumGltfPrimitive {
    int32_t position;
    int32_t normal;
    int32_t tangent;
    int32_t texcoord;
    int32_t indices;
    int32_t material;
    int32_t joints;
    int32_t weights;
    uint32_t targetCount;
    int32_t* targetPositions;
    int32_t* targetNormals;
} SodiumGltfPrimitive;

typedef struct SodiumGltfMesh {
    SodiumGltfPrimitive* primitives;
    uint32_t count;
    float* weights;
    uint32_t weightCount;
} SodiumGltfMesh;

typedef struct SodiumGltfNode {
    float matrix[16];
    float translation[3];
    float rotation[4];
    float scale[3];
    uint32_t mesh;
    int32_t skin;
    int32_t parent;
    int hasMatrix;
    uint32_t* children;
    uint32_t childCount;
    float* weights;
    uint32_t weightCount;
} SodiumGltfNode;

typedef struct SodiumGltfImage {
    const char* uri;
    uint32_t view;
    int hasView;
} SodiumGltfImage;

typedef struct SodiumGltfSampler {
    SodiumTextureFilter filter;
    SodiumTextureWrap wrap;
    SodiumTextureWrap wrapV;
} SodiumGltfSampler;

typedef struct SodiumGltfTexture {
    int32_t source;
    int32_t sampler;
} SodiumGltfTexture;

static unsigned char sodium_linear_to_srgb_byte(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value > 1.0f) {
        value = 1.0f;
    }
    const float encoded = value <= 0.0031308f
                              ? value * 12.92f
                              : 1.055f * powf(value, 1.0f / 2.4f) - 0.055f;
    return (unsigned char)(encoded * 255.0f + 0.5f);
}

static void sodium_mat4_identity(float matrix[16]) {
    memset(matrix, 0, sizeof(float) * 16);
    matrix[0] = 1.0f;
    matrix[5] = 1.0f;
    matrix[10] = 1.0f;
    matrix[15] = 1.0f;
}

static void sodium_mat4_multiply4(float out[16], const float a[16], const float b[16]) {
    float result[16];
    for (uint32_t column = 0; column < 4; column++) {
        for (uint32_t row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (uint32_t index = 0; index < 4; index++) {
                sum += a[index * 4 + row] * b[column * 4 + index];
            }
            result[column * 4 + row] = sum;
        }
    }
    memcpy(out, result, sizeof result);
}

static int sodium_json_float_array3(const SodiumJsonValue* value, float out[3]) {
    if (value == NULL || value->type != SODIUM_JSON_ARRAY || value->count < 3) {
        return 0;
    }
    for (uint32_t index = 0; index < 3; index++) {
        double number = 0.0;
        if (!sodium_json_number(value->items[index], &number)) {
            return 0;
        }
        out[index] = (float)number;
    }
    return 1;
}

static void sodium_trs_matrix(const float translation[3], const float rotation[4],
                              const float scale[3], float out[16]) {
    const float length = sqrtf(rotation[0] * rotation[0] + rotation[1] * rotation[1] +
                               rotation[2] * rotation[2] + rotation[3] * rotation[3]);
    float normalized[4];
    if (length > SODIUM_MIN_LENGTH) {
        for (uint32_t index = 0; index < 4; index++) {
            normalized[index] = rotation[index] / length;
        }
    } else {
        normalized[0] = 0.0f;
        normalized[1] = 0.0f;
        normalized[2] = 0.0f;
        normalized[3] = 1.0f;
    }
    const float x = normalized[0];
    const float y = normalized[1];
    const float z = normalized[2];
    const float w = normalized[3];
    out[0] = (1.0f - 2.0f * (y * y + z * z)) * scale[0];
    out[1] = (2.0f * (x * y + z * w)) * scale[0];
    out[2] = (2.0f * (x * z - y * w)) * scale[0];
    out[3] = 0.0f;
    out[4] = (2.0f * (x * y - z * w)) * scale[1];
    out[5] = (1.0f - 2.0f * (x * x + z * z)) * scale[1];
    out[6] = (2.0f * (y * z + x * w)) * scale[1];
    out[7] = 0.0f;
    out[8] = (2.0f * (x * z + y * w)) * scale[2];
    out[9] = (2.0f * (y * z - x * w)) * scale[2];
    out[10] = (1.0f - 2.0f * (x * x + y * y)) * scale[2];
    out[11] = 0.0f;
    out[12] = translation[0];
    out[13] = translation[1];
    out[14] = translation[2];
    out[15] = 1.0f;
}

static int sodium_gltf_node_transform(const SodiumJsonValue* node, SodiumGltfNode* out) {
    out->hasMatrix = 0;
    out->translation[0] = 0.0f;
    out->translation[1] = 0.0f;
    out->translation[2] = 0.0f;
    out->rotation[0] = 0.0f;
    out->rotation[1] = 0.0f;
    out->rotation[2] = 0.0f;
    out->rotation[3] = 1.0f;
    out->scale[0] = 1.0f;
    out->scale[1] = 1.0f;
    out->scale[2] = 1.0f;

    const SodiumJsonValue* matrix = sodium_json_get(node, "matrix");
    if (matrix != NULL) {
        if (matrix->type != SODIUM_JSON_ARRAY || matrix->count < 16) {
            return 0;
        }
        for (uint32_t index = 0; index < 16; index++) {
            double number = 0.0;
            if (!sodium_json_number(matrix->items[index], &number) || !isfinite(number)) {
                return 0;
            }
            out->matrix[index] = (float)number;
        }
        out->hasMatrix = 1;
        return 1;
    }

    sodium_json_float_array3(sodium_json_get(node, "translation"), out->translation);
    sodium_json_float_array3(sodium_json_get(node, "scale"), out->scale);
    const SodiumJsonValue* rotationValue = sodium_json_get(node, "rotation");
    if (rotationValue != NULL && rotationValue->type == SODIUM_JSON_ARRAY &&
        rotationValue->count >= 4) {
        for (uint32_t index = 0; index < 4; index++) {
            double number = 0.0;
            if (sodium_json_number(rotationValue->items[index], &number)) {
                out->rotation[index] = (float)number;
            }
        }
    }
    for (uint32_t index = 0; index < 3; index++) {
        if (!isfinite(out->translation[index]) || !isfinite(out->scale[index])) {
            return 0;
        }
    }
    for (uint32_t index = 0; index < 4; index++) {
        if (!isfinite(out->rotation[index])) {
            return 0;
        }
    }
    sodium_trs_matrix(out->translation, out->rotation, out->scale, out->matrix);
    return 1;
}

static SodiumVec3 sodium_gltf_transform_point(const float matrix[16], SodiumVec3 point) {
    const SodiumVec3 result = {
        matrix[0] * point.x + matrix[4] * point.y + matrix[8] * point.z + matrix[12],
        matrix[1] * point.x + matrix[5] * point.y + matrix[9] * point.z + matrix[13],
        matrix[2] * point.x + matrix[6] * point.y + matrix[10] * point.z + matrix[14]};
    return result;
}

static SodiumVec3 sodium_gltf_transform_normal(const float matrix[16], SodiumVec3 normal) {
    const float a = matrix[0];
    const float b = matrix[4];
    const float c = matrix[8];
    const float d = matrix[1];
    const float e = matrix[5];
    const float f = matrix[9];
    const float g = matrix[2];
    const float h = matrix[6];
    const float i = matrix[10];
    const float determinant = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    if (fabsf(determinant) <= SODIUM_MIN_LENGTH) {
        return SodiumVec3Normalize(
            (SodiumVec3){a * normal.x + b * normal.y + c * normal.z,
                         d * normal.x + e * normal.y + f * normal.z,
                         g * normal.x + h * normal.y + i * normal.z});
    }
    const float inverse = 1.0f / determinant;
    const float m0 = (e * i - f * h) * inverse;
    const float m1 = (f * g - d * i) * inverse;
    const float m2 = (d * h - e * g) * inverse;
    const float m3 = (c * h - b * i) * inverse;
    const float m4 = (a * i - c * g) * inverse;
    const float m5 = (b * g - a * h) * inverse;
    const float m6 = (b * f - c * e) * inverse;
    const float m7 = (c * d - a * f) * inverse;
    const float m8 = (a * e - b * d) * inverse;
    return SodiumVec3Normalize(
        (SodiumVec3){m0 * normal.x + m3 * normal.y + m6 * normal.z,
                     m1 * normal.x + m4 * normal.y + m7 * normal.z,
                     m2 * normal.x + m5 * normal.y + m8 * normal.z});
}

static int sodium_mat4_is_identity(const float matrix[16]) {
    for (uint32_t index = 0; index < 16; index++) {
        const float expected = (index % 5u == 0u) ? 1.0f : 0.0f;
        if (matrix[index] != expected) {
            return 0;
        }
    }
    return 1;
}

static float sodium_mat4_det3(const float matrix[16]) {
    return matrix[0] * (matrix[5] * matrix[10] - matrix[9] * matrix[6]) -
           matrix[4] * (matrix[1] * matrix[10] - matrix[9] * matrix[2]) +
           matrix[8] * (matrix[1] * matrix[6] - matrix[5] * matrix[2]);
}

static int sodium_gltf_read_float(const SodiumGltfAccessor* accessors, uint32_t accessorCount,
                                  const SodiumGltfView* views, uint32_t viewCount,
                                  const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                  int32_t accessorIndex, uint32_t vertex, uint32_t component,
                                  float* out) {
    if (accessorIndex < 0 || (uint32_t)accessorIndex >= accessorCount) {
        return 0;
    }
    const SodiumGltfAccessor* accessor = &accessors[accessorIndex];
    if (accessor->dense != NULL) {
        if (component >= accessor->components || vertex >= accessor->count) {
            return 0;
        }
        *out = accessor->dense[(size_t)vertex * accessor->components + component];
        return 1;
    }
    if (accessor->componentType != 5126u || component >= accessor->components ||
        vertex >= accessor->count || accessor->view >= viewCount) {
        return 0;
    }
    const SodiumGltfView* view = &views[accessor->view];
    if (view->buffer >= bufferCount) {
        return 0;
    }
    const SodiumGltfBuffer* buffer = &buffers[view->buffer];
    const size_t stride = view->stride > 0 ? view->stride : (size_t)accessor->components * 4u;
    const size_t offset = view->offset + accessor->offset + (size_t)vertex * stride +
                          (size_t)component * 4u;
    if (offset + 4u > view->offset + view->length || offset + 4u > buffer->size) {
        return 0;
    }
    memcpy(out, buffer->data + offset, sizeof *out);
    return 1;
}

static int sodium_gltf_read_uint(const SodiumGltfAccessor* accessors, uint32_t accessorCount,
                                 const SodiumGltfView* views, uint32_t viewCount,
                                 const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                 int32_t accessorIndex, uint32_t vertex, uint32_t component,
                                 uint32_t* out) {
    if (accessorIndex < 0 || (uint32_t)accessorIndex >= accessorCount) {
        return 0;
    }
    const SodiumGltfAccessor* accessor = &accessors[accessorIndex];
    if (accessor->dense != NULL) {
        if (component >= accessor->components || vertex >= accessor->count) {
            return 0;
        }
        *out = (uint32_t)accessor->dense[(size_t)vertex * accessor->components + component];
        return 1;
    }
    if (component >= accessor->components || vertex >= accessor->count ||
        accessor->view >= viewCount) {
        return 0;
    }
    size_t componentSize = 0;
    if (accessor->componentType == 5121u) {
        componentSize = 1;
    } else if (accessor->componentType == 5123u) {
        componentSize = 2;
    } else if (accessor->componentType == 5125u) {
        componentSize = 4;
    } else {
        return 0;
    }
    const SodiumGltfView* view = &views[accessor->view];
    if (view->buffer >= bufferCount) {
        return 0;
    }
    const SodiumGltfBuffer* buffer = &buffers[view->buffer];
    const size_t stride =
        view->stride > 0 ? view->stride : (size_t)accessor->components * componentSize;
    const size_t offset = view->offset + accessor->offset + (size_t)vertex * stride +
                          (size_t)component * componentSize;
    if (offset + componentSize > view->offset + view->length ||
        offset + componentSize > buffer->size) {
        return 0;
    }
    if (componentSize == 1) {
        *out = buffer->data[offset];
    } else if (componentSize == 2) {
        uint16_t value = 0;
        memcpy(&value, buffer->data + offset, sizeof value);
        *out = value;
    } else {
        memcpy(out, buffer->data + offset, sizeof *out);
    }
    return 1;
}

static int sodium_gltf_read_weight(const SodiumGltfAccessor* accessors, uint32_t accessorCount,
                                   const SodiumGltfView* views, uint32_t viewCount,
                                   const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                   int32_t accessorIndex, uint32_t vertex, uint32_t component,
                                   float* out) {
    if (accessorIndex < 0 || (uint32_t)accessorIndex >= accessorCount) {
        return 0;
    }
    const SodiumGltfAccessor* accessor = &accessors[accessorIndex];
    if (accessor->dense != NULL) {
        if (component >= accessor->components || vertex >= accessor->count) {
            return 0;
        }
        *out = accessor->dense[(size_t)vertex * accessor->components + component];
        return 1;
    }
    if (accessor->componentType == 5126u) {
        return sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                      bufferCount, accessorIndex, vertex, component, out);
    }
    if (!accessor->normalized) {
        return 0;
    }
    uint32_t value = 0;
    if (!sodium_gltf_read_uint(accessors, accessorCount, views, viewCount, buffers, bufferCount,
                               accessorIndex, vertex, component, &value)) {
        return 0;
    }
    if (accessor->componentType == 5121u) {
        *out = (float)value / 255.0f;
        return 1;
    }
    if (accessor->componentType == 5123u) {
        *out = (float)value / 65535.0f;
        return 1;
    }
    return 0;
}

static int sodium_gltf_read_index(const SodiumGltfAccessor* accessors, uint32_t accessorCount,
                                  const SodiumGltfView* views, uint32_t viewCount,
                                  const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                  int32_t accessorIndex, uint32_t vertex, uint32_t* out) {
    if (accessorIndex < 0 || (uint32_t)accessorIndex >= accessorCount) {
        return 0;
    }
    const SodiumGltfAccessor* accessor = &accessors[accessorIndex];
    if (accessor->dense != NULL) {
        if (accessor->components != 1u || vertex >= accessor->count) {
            return 0;
        }
        *out = (uint32_t)accessor->dense[vertex];
        return 1;
    }
    if (accessor->components != 1u || vertex >= accessor->count || accessor->view >= viewCount) {
        return 0;
    }
    size_t componentSize = 0;
    if (accessor->componentType == 5121u) {
        componentSize = 1;
    } else if (accessor->componentType == 5123u) {
        componentSize = 2;
    } else if (accessor->componentType == 5125u) {
        componentSize = 4;
    } else {
        return 0;
    }
    const SodiumGltfView* view = &views[accessor->view];
    if (view->buffer >= bufferCount) {
        return 0;
    }
    const SodiumGltfBuffer* buffer = &buffers[view->buffer];
    const size_t stride = componentSize;
    const size_t offset = view->offset + accessor->offset + (size_t)vertex * stride;
    if (offset + componentSize > view->offset + view->length ||
        offset + componentSize > buffer->size) {
        return 0;
    }
    if (componentSize == 1) {
        *out = buffer->data[offset];
    } else if (componentSize == 2) {
        uint16_t value = 0;
        memcpy(&value, buffer->data + offset, sizeof value);
        *out = value;
    } else {
        memcpy(out, buffer->data + offset, sizeof *out);
    }
    return 1;
}

enum {
    SODIUM_GLTF_FILTER_NEAREST = 9728,    SODIUM_GLTF_FILTER_LINEAR = 9729,
    SODIUM_GLTF_FILTER_NEAREST_MIPMAP_NEAREST = 9984,
    SODIUM_GLTF_FILTER_LINEAR_MIPMAP_NEAREST = 9985,
    SODIUM_GLTF_FILTER_NEAREST_MIPMAP_LINEAR = 9986,
    SODIUM_GLTF_FILTER_LINEAR_MIPMAP_LINEAR = 9987,
    SODIUM_GLTF_WRAP_REPEAT = 10497,
    SODIUM_GLTF_WRAP_CLAMP = 33071,
    SODIUM_GLTF_WRAP_MIRROR = 33648,
};

static int sodium_gltf_parse_filter(int magFilter, int minFilter, SodiumTextureFilter* out) {
    int magNearest = 0;
    int minNearest = 0;
    switch (magFilter) {
        case 0:
        case SODIUM_GLTF_FILTER_LINEAR:
            break;
        case SODIUM_GLTF_FILTER_NEAREST:
            magNearest = 1;
            break;
        default:
            return 0;
    }
    switch (minFilter) {
        case 0:
        case SODIUM_GLTF_FILTER_LINEAR:
        case SODIUM_GLTF_FILTER_LINEAR_MIPMAP_NEAREST:
        case SODIUM_GLTF_FILTER_LINEAR_MIPMAP_LINEAR:
            break;
        case SODIUM_GLTF_FILTER_NEAREST:
        case SODIUM_GLTF_FILTER_NEAREST_MIPMAP_NEAREST:
        case SODIUM_GLTF_FILTER_NEAREST_MIPMAP_LINEAR:
            minNearest = 1;
            break;
        default:
            return 0;
    }
    *out = magNearest && minNearest ? SODIUM_TEXTURE_FILTER_POINT
                                    : SODIUM_TEXTURE_FILTER_LINEAR;
    return 1;
}

static int sodium_gltf_parse_wrap(int value, SodiumTextureWrap* out) {
    switch (value) {
        case 0:
        case SODIUM_GLTF_WRAP_REPEAT:
            *out = SODIUM_TEXTURE_WRAP_REPEAT;
            return 1;
        case SODIUM_GLTF_WRAP_CLAMP:
            *out = SODIUM_TEXTURE_WRAP_CLAMP;
            return 1;
        case SODIUM_GLTF_WRAP_MIRROR:
            *out = SODIUM_TEXTURE_WRAP_MIRROR;
            return 1;
        default:
            return 0;
    }
}

static SodiumTexture sodium_gltf_load_image(const SodiumGltfImage* images, uint32_t imageCount,
                                            const SodiumGltfBuffer* buffers,
                                            uint32_t bufferCount, const SodiumGltfView* views,
                                            uint32_t viewCount, const char* directory,
                                            int32_t imageIndex, int linear) {
    SodiumTexture empty;
    empty.id = 0;
    const VkFormat format = linear ? VK_FORMAT_R8G8B8A8_UNORM : VK_FORMAT_R8G8B8A8_SRGB;
    if (imageIndex < 0 || (uint32_t)imageIndex >= imageCount) {
        return empty;
    }
    const SodiumGltfImage* image = &images[imageIndex];
    if (image->hasView) {
        if (image->view >= viewCount) {
            return empty;
        }
        const SodiumGltfView* view = &views[image->view];
        if (view->buffer < bufferCount) {
            const SodiumGltfBuffer* buffer = &buffers[view->buffer];
            if (view->offset + view->length <= buffer->size) {
                return sodium_load_texture_from_encoded_format(buffer->data + view->offset,
                                                               view->length, format);
            }
        }
        return empty;
    }
    if (image->uri == NULL) {
        return empty;
    }
    if (strncmp(image->uri, "data:", 5) == 0) {
        size_t size = 0;
        unsigned char* data = sodium_uri_bytes(image->uri, &size);
        if (data == NULL) {
            return empty;
        }
        const SodiumTexture texture =
            sodium_load_texture_from_encoded_format(data, size, format);
        free(data);
        return texture;
    }
    char* decoded = sodium_uri_decode(image->uri);
    if (decoded == NULL) {
        return empty;
    }
    char* path = sodium_path_join(directory, decoded);
    free(decoded);
    if (path == NULL) {
        return empty;
    }
    const SodiumTexture texture = sodium_load_texture_file_format(path, format);
    free(path);
    return texture;
}

static int sodium_gltf_parse_weights(const SodiumJsonValue* value, float** out, uint32_t* count) {
    *out = NULL;
    *count = 0;
    if (value == NULL) {
        return 1;
    }
    if (value->type != SODIUM_JSON_ARRAY) {
        return 0;
    }
    const uint32_t weightCount = sodium_json_count(value);
    if (weightCount == 0) {
        return 1;
    }
    float* weights = malloc((size_t)weightCount * sizeof(float));
    if (weights == NULL) {
        return 0;
    }
    for (uint32_t index = 0; index < weightCount; index++) {
        double number = 0.0;
        if (!sodium_json_number(value->items[index], &number) || !isfinite(number)) {
            free(weights);
            return 0;
        }
        weights[index] = (float)number;
    }
    *out = weights;
    *count = weightCount;
    return 1;
}

static void sodium_gltf_free(SodiumGltfBuffer* buffers, uint32_t bufferCount,
                             SodiumGltfMesh* meshes, uint32_t meshCount,
                             SodiumGltfNode* nodes, uint32_t nodeCount) {
    for (uint32_t index = 0; buffers != NULL && index < bufferCount; index++) {
        free(buffers[index].data);
    }
    free(buffers);
    for (uint32_t index = 0; meshes != NULL && index < meshCount; index++) {
        for (uint32_t primitive = 0; primitive < meshes[index].count; primitive++) {
            free(meshes[index].primitives[primitive].targetPositions);
            free(meshes[index].primitives[primitive].targetNormals);
        }
        free(meshes[index].primitives);
        free(meshes[index].weights);
    }
    free(meshes);
    for (uint32_t index = 0; nodes != NULL && index < nodeCount; index++) {
        free(nodes[index].children);
        free(nodes[index].weights);
    }
    free(nodes);
}

static int sodium_gltf_add_primitive(SodiumModelData* model, const SodiumGltfPrimitive* primitive,
                                     uint32_t nodeIndex, const SodiumGltfAccessor* accessors,
                                     uint32_t accessorCount, const SodiumGltfView* views,
                                     uint32_t viewCount, const SodiumGltfBuffer* buffers,
                                     uint32_t bufferCount, int32_t skin, uint32_t materialCount,
                                     const float* morphWeights, uint32_t morphWeightCount) {
    if (primitive->position < 0) {
        return 0;
    }
    if ((uint32_t)primitive->position >= accessorCount) {
        return 0;
    }
    const SodiumGltfAccessor* positionAccessor = &accessors[primitive->position];
    uint32_t indexCount = positionAccessor->count;
    if (primitive->indices >= 0) {
        if ((uint32_t)primitive->indices >= accessorCount) {
            return 0;
        }
        indexCount = accessors[primitive->indices].count;
    }
    if (indexCount % 3u != 0u) {
        return 0;
    }
    if (indexCount == 0) {
        return 1;
    }

    uint32_t material = 0;
    if (primitive->material >= 0) {
        material = (uint32_t)primitive->material + 1u;
        if (material >= materialCount) {
            return 0;
        }
    }

    const int skinned = skin >= 0;
    if (skinned) {
        if ((uint32_t)skin >= model->skinCount || primitive->joints < 0 ||
            primitive->weights < 0) {
            return 0;
        }
        if ((uint32_t)primitive->joints >= accessorCount ||
            (uint32_t)primitive->weights >= accessorCount) {
            return 0;
        }
        const SodiumGltfAccessor* jointsAccessor = &accessors[primitive->joints];
        const SodiumGltfAccessor* weightsAccessor = &accessors[primitive->weights];
        if (jointsAccessor->components < 4 || weightsAccessor->components < 4 ||
            jointsAccessor->count < positionAccessor->count ||
            weightsAccessor->count < positionAccessor->count) {
            return 0;
        }
    }

    if (morphWeightCount != 0 && morphWeightCount != primitive->targetCount) {
        return 0;
    }
    if (primitive->targetCount > 0) {
        for (uint32_t target = 0; target < primitive->targetCount; target++) {
            if (primitive->targetPositions[target] >= 0) {
                const SodiumGltfAccessor* targetAccessor =
                    &accessors[primitive->targetPositions[target]];
                if (targetAccessor->componentType != 5126u || targetAccessor->components != 3u ||
                    targetAccessor->count < positionAccessor->count) {
                    return 0;
                }
            }
            if (primitive->targetNormals[target] >= 0) {
                const SodiumGltfAccessor* targetAccessor =
                    &accessors[primitive->targetNormals[target]];
                if (targetAccessor->componentType != 5126u || targetAccessor->components != 3u ||
                    targetAccessor->count < positionAccessor->count) {
                    return 0;
                }
            }
        }
    }

    if (!sodium_model_add_mesh(model, material)) {
        return 0;
    }
    SodiumModelMesh* mesh = &model->meshes[model->meshCount - 1];
    if (!sodium_model_reserve_vertices(mesh, indexCount)) {
        return 0;
    }
    mesh->node = nodeIndex;
    if (skinned) {
        mesh->jointIndices = malloc((size_t)indexCount * 4u * sizeof(uint32_t));
        mesh->jointWeights = malloc((size_t)indexCount * 4u * sizeof(float));
        if (mesh->jointIndices == NULL || mesh->jointWeights == NULL) {
            return 0;
        }
        mesh->skin = (uint32_t)skin;
    }
    if (primitive->targetCount > 0) {
        if ((size_t)indexCount > SIZE_MAX / 6u / primitive->targetCount) {
            return 0;
        }
        const size_t deltaCount = (size_t)indexCount * primitive->targetCount * 6u;
        if (deltaCount > SIZE_MAX / sizeof(float)) {
            return 0;
        }
        mesh->morphTargetCount = primitive->targetCount;
        mesh->morphDeltas = calloc(deltaCount, sizeof(float));
        mesh->morphWeights = calloc(primitive->targetCount, sizeof(float));
        if (mesh->morphDeltas == NULL || mesh->morphWeights == NULL) {
            return 0;
        }
        for (uint32_t target = 0; target < primitive->targetCount; target++) {
            mesh->morphWeights[target] = morphWeightCount > 0 ? morphWeights[target] : 0.0f;
        }
    }

    for (uint32_t triangle = 0; triangle < indexCount / 3u; triangle++) {
        SodiumVec3 points[3];
        SodiumVec3 normals[3];
        SodiumVec2 uvs[3];
        float tangents[3][4];
        for (uint32_t corner = 0; corner < 3; corner++) {
            const uint32_t output = triangle * 3u + corner;
            uint32_t vertex = output;
            if (primitive->indices >= 0 &&
                !sodium_gltf_read_index(accessors, accessorCount, views, viewCount, buffers,
                                        bufferCount, primitive->indices, output, &vertex)) {
                return 0;
            }
            if (vertex >= positionAccessor->count) {
                return 0;
            }
            SodiumVec3 point = {0.0f, 0.0f, 0.0f};
            if (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                        bufferCount, primitive->position, vertex, 0, &point.x) ||
                !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                        bufferCount, primitive->position, vertex, 1, &point.y) ||
                !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                        bufferCount, primitive->position, vertex, 2, &point.z) ||
                !sodium_vec3_finite(point)) {
                return 0;
            }
            points[corner] = point;
            if (!sodium_vec3_finite(points[corner])) {
                return 0;
            }
            uvs[corner] = (SodiumVec2){0.5f, 0.5f};
            if (primitive->texcoord >= 0) {
                if (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, primitive->texcoord, vertex, 0,
                                            &uvs[corner].x) ||
                    !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, primitive->texcoord, vertex, 1,
                                            &uvs[corner].y) ||
                    !isfinite(uvs[corner].x) || !isfinite(uvs[corner].y)) {
                    return 0;
                }
            }
            normals[corner] = (SodiumVec3){0.0f, 0.0f, 0.0f};
            if (primitive->normal >= 0) {
                SodiumVec3 normal = {0.0f, 0.0f, 0.0f};
                if (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, primitive->normal, vertex, 0, &normal.x) ||
                    !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, primitive->normal, vertex, 1, &normal.y) ||
                    !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, primitive->normal, vertex, 2, &normal.z)) {
                    return 0;
                }
                normals[corner] = normal;
            }
            tangents[corner][0] = 0.0f;
            tangents[corner][1] = 0.0f;
            tangents[corner][2] = 0.0f;
            tangents[corner][3] = 0.0f;
            if (primitive->tangent >= 0 &&
                (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                         bufferCount, primitive->tangent, vertex, 0,
                                         &tangents[corner][0]) ||
                 !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                         bufferCount, primitive->tangent, vertex, 1,
                                         &tangents[corner][1]) ||
                 !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                         bufferCount, primitive->tangent, vertex, 2,
                                         &tangents[corner][2]) ||
                 !sodium_gltf_read_float(accessors, accessorCount, views, viewCount, buffers,
                                         bufferCount, primitive->tangent, vertex, 3,
                                         &tangents[corner][3]))) {
                return 0;
            }
            for (uint32_t component = 0; component < 4; component++) {
                if (!isfinite(tangents[corner][component])) {
                    return 0;
                }
            }
            for (uint32_t target = 0; target < primitive->targetCount; target++) {
                float* delta = &mesh->morphDeltas[((size_t)output * primitive->targetCount +
                                                   target) * 6u];
                if (primitive->targetPositions[target] >= 0 &&
                    (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetPositions[target], vertex, 0,
                                             &delta[0]) ||
                     !sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetPositions[target], vertex, 1,
                                             &delta[1]) ||
                     !sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetPositions[target], vertex, 2,
                                             &delta[2]))) {
                    return 0;
                }
                if (primitive->targetNormals[target] >= 0 &&
                    (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetNormals[target], vertex, 0,
                                             &delta[3]) ||
                     !sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetNormals[target], vertex, 1,
                                             &delta[4]) ||
                     !sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                             buffers, bufferCount,
                                             primitive->targetNormals[target], vertex, 2,
                                             &delta[5]))) {
                    return 0;
                }
                for (uint32_t component = 0; component < 6; component++) {
                    if (!isfinite(delta[component])) {
                        return 0;
                    }
                }
            }
            if (skinned) {
                for (uint32_t influence = 0; influence < 4; influence++) {
                    uint32_t joint = 0;
                    float weight = 0.0f;
                    if (!sodium_gltf_read_uint(accessors, accessorCount, views, viewCount,
                                               buffers, bufferCount, primitive->joints, vertex,
                                               influence, &joint) ||
                        !sodium_gltf_read_weight(accessors, accessorCount, views, viewCount,
                                                 buffers, bufferCount, primitive->weights,
                                                 vertex, influence, &weight)) {
                        return 0;
                    }
                    mesh->jointIndices[output * 4u + influence] = joint;
                    mesh->jointWeights[output * 4u + influence] = weight;
                }
            }
        }
        if (primitive->normal < 0) {
            SodiumVec3 face = SodiumVec3Normalize(SodiumVec3Cross(
                SodiumVec3Subtract(points[1], points[0]), SodiumVec3Subtract(points[2], points[0])));
            if (SodiumVec3Dot(face, face) < SODIUM_MIN_LENGTH) {
                face = (SodiumVec3){0.0f, 1.0f, 0.0f};
            }
            normals[0] = face;
            normals[1] = face;
            normals[2] = face;
        }
        for (uint32_t corner = 0; corner < 3; corner++) {
            SodiumVertex3D vertex =
                sodium_obj_vertex(points[corner], normals[corner], uvs[corner]);
            vertex.tx = tangents[corner][0];
            vertex.ty = tangents[corner][1];
            vertex.tz = tangents[corner][2];
            vertex.tw = tangents[corner][3];
            mesh->vertices[mesh->vertexCount++] = vertex;
        }
    }
    return 1;
}

static int sodium_gltf_visit_node(SodiumModelData* model, const SodiumGltfNode* nodes,
                                  uint32_t nodeCount, uint32_t nodeIndex, int depth,
                                  const SodiumGltfMesh* meshes, uint32_t meshCount,
                                  const SodiumGltfAccessor* accessors, uint32_t accessorCount,
                                  const SodiumGltfView* views, uint32_t viewCount,
                                  const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                  uint32_t materialCount) {
    if (nodeIndex >= nodeCount) {
        sodium_set_error("glTF node index is out of range");
        return 0;
    }
    if (depth >= SODIUM_MAX_NODE_DEPTH) {
        sodium_set_error("glTF node hierarchy is too deep or cyclic");
        return 0;
    }
    if (nodes[nodeIndex].mesh < meshCount) {
        const SodiumGltfMesh* mesh = &meshes[nodes[nodeIndex].mesh];
        const float* weights =
            nodes[nodeIndex].weightCount > 0 ? nodes[nodeIndex].weights : mesh->weights;
        const uint32_t weightCount = nodes[nodeIndex].weightCount > 0
                                         ? nodes[nodeIndex].weightCount
                                         : mesh->weightCount;
        for (uint32_t index = 0; index < mesh->count; index++) {
            if (!sodium_gltf_add_primitive(model, &mesh->primitives[index], nodeIndex, accessors,
                                           accessorCount, views, viewCount, buffers, bufferCount,
                                           nodes[nodeIndex].skin, materialCount, weights,
                                           weightCount)) {
                sodium_set_error("glTF primitive is invalid or unsupported");
                return 0;
            }
        }
    }
    for (uint32_t index = 0; index < nodes[nodeIndex].childCount; index++) {
        if (!sodium_gltf_visit_node(model, nodes, nodeCount, nodes[nodeIndex].children[index],
                                    depth + 1, meshes, meshCount, accessors, accessorCount, views,
                                    viewCount, buffers, bufferCount, materialCount)) {
            return 0;
        }
    }
    return 1;
}

static int sodium_json_int(const SodiumJsonValue* value, int32_t* out) {
    double number = 0.0;
    if (!sodium_json_number(value, &number) || !isfinite(number) ||
        number < (double)INT32_MIN || number > (double)INT32_MAX) {
        return 0;
    }
    *out = (int32_t)number;
    return 1;
}

static int sodium_json_float(const SodiumJsonValue* value, float* out) {
    double number = 0.0;
    if (!sodium_json_number(value, &number)) {
        return 0;
    }
    *out = (float)number;
    return 1;
}

static void sodium_model_node_local(const SodiumModelNode* node, float out[16]) {
    if (node->hasMatrix) {
        memcpy(out, node->matrix, sizeof(float) * 16);
    } else {
        sodium_trs_matrix(node->translation, node->rotation, node->scale, out);
    }
}

static int sodium_model_build_pose(SodiumModelData* model) {
    for (uint32_t index = 0; index < model->nodeCount; index++) {
        int stack[SODIUM_MAX_NODE_DEPTH];
        int stackCount = 0;
        int32_t current = (int32_t)index;
        while (current >= 0 && stackCount < SODIUM_MAX_NODE_DEPTH) {
            stack[stackCount++] = current;
            current = model->nodes[current].parent;
        }
        if (current >= 0) {
            return 0;
        }
        float matrix[16];
        sodium_mat4_identity(matrix);
        for (int stackIndex = stackCount - 1; stackIndex >= 0; stackIndex--) {
            float local[16];
            sodium_model_node_local(&model->nodes[stack[stackIndex]], local);
            float combined[16];
            sodium_mat4_multiply4(combined, matrix, local);
            memcpy(matrix, combined, sizeof matrix);
        }
        memcpy(model->nodes[index].global, matrix, sizeof matrix);
    }

    for (uint32_t skinIndex = 0; skinIndex < model->skinCount; skinIndex++) {
        SodiumModelSkin* skin = &model->skins[skinIndex];
        for (uint32_t joint = 0; joint < skin->jointCount; joint++) {
            const uint32_t node = skin->joints[joint];
            if (node >= model->nodeCount) {
                return 0;
            }
            sodium_mat4_multiply4(skin->jointMatrices + (size_t)joint * 16u,
                                  model->nodes[node].global,
                                  skin->inverseBindMatrices + (size_t)joint * 16u);
        }
    }
    return 1;
}

static int sodium_model_reset_pose(SodiumModelData* model) {
    for (uint32_t index = 0; index < model->nodeCount; index++) {
        SodiumModelNode* node = &model->nodes[index];
        memcpy(node->translation, node->restTranslation, sizeof node->translation);
        memcpy(node->rotation, node->restRotation, sizeof node->rotation);
        memcpy(node->scale, node->restScale, sizeof node->scale);
    }
    model->animationClip = -1;
    model->animationTime = 0.0f;
    return sodium_model_build_pose(model);
}

static uint32_t sodium_read_u32le(const unsigned char* data) {
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static uint32_t sodium_gltf_component_size(uint32_t componentType) {
    switch (componentType) {
        case 5120u:
        case 5121u:
            return 1;
        case 5122u:
        case 5123u:
            return 2;
        case 5125u:
        case 5126u:
            return 4;
        default:
            return 0;
    }
}

static int sodium_gltf_read_component(const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                      const SodiumGltfView* views, uint32_t viewCount,
                                      uint32_t view, size_t offset, uint32_t componentType,
                                      int normalized, float* out) {
    if (view >= viewCount) {
        return 0;
    }
    const SodiumGltfView* v = &views[view];
    if (v->buffer >= bufferCount) {
        return 0;
    }
    const uint32_t size = sodium_gltf_component_size(componentType);
    if (size == 0 || offset > SIZE_MAX - v->offset) {
        return 0;
    }
    const size_t absolute = v->offset + offset;
    const SodiumGltfBuffer* buffer = &buffers[v->buffer];
    if (absolute + size > v->offset + v->length || absolute + size > buffer->size) {
        return 0;
    }
    const unsigned char* data = buffer->data + absolute;
    switch (componentType) {
        case 5120u: {
            const int value = (int)(int8_t)data[0];
            if (normalized) {
                const float scaled = (float)value / 127.0f;
                *out = scaled < -1.0f ? -1.0f : scaled;
            } else {
                *out = (float)value;
            }
            return 1;
        }
        case 5121u: {
            const unsigned int value = data[0];
            *out = normalized ? (float)value / 255.0f : (float)value;
            return 1;
        }
        case 5122u: {
            int16_t value = 0;
            memcpy(&value, data, sizeof value);
            if (normalized) {
                const float scaled = (float)value / 32767.0f;
                *out = scaled < -1.0f ? -1.0f : scaled;
            } else {
                *out = (float)value;
            }
            return 1;
        }
        case 5123u: {
            uint16_t value = 0;
            memcpy(&value, data, sizeof value);
            *out = normalized ? (float)value / 65535.0f : (float)value;
            return 1;
        }
        case 5125u: {
            uint32_t value = 0;
            memcpy(&value, data, sizeof value);
            *out = normalized ? (float)value / 4294967295.0f : (float)value;
            return 1;
        }
        case 5126u: {
            float value = 0.0f;
            memcpy(&value, data, sizeof value);
            *out = value;
            return 1;
        }
        default:
            return 0;
    }
}

static int sodium_gltf_read_component_index(const SodiumGltfBuffer* buffers, uint32_t bufferCount,
                                            const SodiumGltfView* views, uint32_t viewCount,
                                            uint32_t view, size_t offset, uint32_t componentType,
                                            uint32_t* out) {
    if (view >= viewCount) {
        return 0;
    }
    const SodiumGltfView* v = &views[view];
    if (v->buffer >= bufferCount) {
        return 0;
    }
    const uint32_t size = sodium_gltf_component_size(componentType);
    if ((componentType != 5121u && componentType != 5123u && componentType != 5125u) ||
        offset > SIZE_MAX - v->offset) {
        return 0;
    }
    const size_t absolute = v->offset + offset;
    const SodiumGltfBuffer* buffer = &buffers[v->buffer];
    if (absolute + size > v->offset + v->length || absolute + size > buffer->size) {
        return 0;
    }
    const unsigned char* data = buffer->data + absolute;
    if (componentType == 5121u) {
        *out = data[0];
    } else if (componentType == 5123u) {
        uint16_t value = 0;
        memcpy(&value, data, sizeof value);
        *out = value;
    } else {
        memcpy(out, data, sizeof *out);
    }
    return 1;
}

static SodiumTexture sodium_gltf_texture_slot(
    int32_t textureIndex, const SodiumGltfTexture* textures, uint32_t textureCount,
    const SodiumGltfSampler* samplers, uint32_t samplerCount, const SodiumGltfImage* images,
    uint32_t imageCount, const SodiumGltfBuffer* buffers, uint32_t bufferCount,
    const SodiumGltfView* views, uint32_t viewCount, SodiumTexture* cache,
    unsigned char* state, const char* directory, int linear) {
    SodiumTexture empty;
    empty.id = 0;
    if (textureIndex < 0 || (uint32_t)textureIndex >= textureCount) {
        return empty;
    }
    const uint32_t slot = (uint32_t)textureIndex;
    if (state[slot] == 2) {
        return empty;
    }
    if (state[slot] == 0) {
        int32_t samplerIndex = textures[slot].sampler;
        SodiumGltfSampler sampler;
        sampler.filter = SODIUM_TEXTURE_FILTER_LINEAR;
        sampler.wrap = SODIUM_TEXTURE_WRAP_REPEAT;
        sampler.wrapV = SODIUM_TEXTURE_WRAP_REPEAT;
        if (samplerIndex >= 0 && (uint32_t)samplerIndex < samplerCount) {
            sampler = samplers[samplerIndex];
        }
        const SodiumTexture texture =
            sodium_gltf_load_image(images, imageCount, buffers, bufferCount, views, viewCount,
                                   directory, textures[slot].source, linear);
        if (texture.id == 0) {
            SodiumTraceLog(SODIUM_LOG_WARNING, "glTF texture failed: %s",
                           SodiumGetLastError());
            state[slot] = 2;
            return empty;
        }
        SodiumTextureData* textureData = sodium_get_texture(texture);
        if (textureData == NULL ||
            !sodium_apply_texture_sampler(textureData, sampler.filter, sampler.wrap,
                                          sampler.wrapV)) {
            SodiumUnloadTexture(texture);
            state[slot] = 2;
            return empty;
        }
        cache[slot] = texture;
        state[slot] = 1;
    }
    return cache[slot];
}

static int sodium_parse_gltf(const char* fileName, SodiumModelData* model) {
    size_t fileSize = 0;
    char* fileText = sodium_read_file_all(fileName, &fileSize);
    if (fileText == NULL) {
        sodium_set_error("cannot open glTF file");
        return 0;
    }
    const char* jsonText = fileText;
    size_t jsonSize = fileSize;
    unsigned char* binData = NULL;
    size_t binSize = 0;
    if (fileSize >= 4 && memcmp(fileText, "glTF", 4) == 0) {
        const unsigned char* bytes = (const unsigned char*)fileText;
        if (fileSize < 12) {
            sodium_set_error("GLB header is truncated");
            free(fileText);
            return 0;
        }
        const uint32_t version = sodium_read_u32le(bytes + 4);
        const uint32_t declaredLength = sodium_read_u32le(bytes + 8);
        if (version != 2 || declaredLength > fileSize) {
            sodium_set_error("GLB header is invalid");
            free(fileText);
            return 0;
        }
        size_t offset = 12;
        int hasJson = 0;
        while (offset + 8 <= declaredLength) {
            const uint32_t chunkLength = sodium_read_u32le(bytes + offset);
            const uint32_t chunkType = sodium_read_u32le(bytes + offset + 4);
            if (chunkLength > declaredLength - offset - 8) {
                sodium_set_error("GLB chunk is truncated");
                free(binData);
                free(fileText);
                return 0;
            }
            if (chunkType == SODIUM_GLB_JSON_CHUNK) {
                jsonText = (const char*)bytes + offset + 8;
                jsonSize = chunkLength;
                hasJson = 1;
            } else if (chunkType == SODIUM_GLB_BIN_CHUNK && binData == NULL) {
                binData = malloc(chunkLength > 0 ? chunkLength : 1);
                if (binData == NULL) {
                    free(fileText);
                    return 0;
                }
                memcpy(binData, bytes + offset + 8, chunkLength);
                binSize = chunkLength;
            }
            offset += 8 + chunkLength;
        }
        if (!hasJson) {
            sodium_set_error("GLB has no JSON chunk");
            free(binData);
            free(fileText);
            return 0;
        }
    }
    SodiumJsonValue* root = sodium_json_parse(jsonText, jsonSize);
    free(fileText);
    if (root == NULL) {
        free(binData);
        sodium_set_error("invalid glTF JSON");
        return 0;
    }

    int ok = 1;
    const SodiumJsonValue* asset = sodium_json_get(root, "asset");
    const char* version = sodium_json_string(sodium_json_get(asset, "version"));
    if (version == NULL || strncmp(version, "2.", 2) != 0) {
        sodium_set_error("only glTF 2.0 files are supported");
        ok = 0;
    }
    if (sodium_json_count(sodium_json_get(root, "extensionsRequired")) > 0) {
        sodium_set_error("glTF extensions are not supported");
        ok = 0;
    }

    char* directory = sodium_path_directory(fileName);
    if (directory == NULL) {
        sodium_set_error("out of memory");
        ok = 0;
    }

    const SodiumJsonValue* buffersJson = sodium_json_get(root, "buffers");
    const uint32_t bufferCount = sodium_json_count(buffersJson);
    SodiumGltfBuffer* buffers = calloc(bufferCount > 0 ? bufferCount : 1, sizeof *buffers);
    if (buffers == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < bufferCount; index++) {
        const SodiumJsonValue* bufferJson = sodium_json_at(buffersJson, index);
        const char* uri = sodium_json_string(sodium_json_get(bufferJson, "uri"));
        size_t size = 0;
        unsigned char* data = NULL;
        if (uri == NULL) {
            if (index == 0 && binData != NULL) {
                data = binData;
                size = binSize;
                binData = NULL;
            } else {
                sodium_set_error("glTF buffer has no uri");
                ok = 0;
                break;
            }
        } else if (strncmp(uri, "data:", 5) == 0) {
            data = sodium_uri_bytes(uri, &size);
        } else {
            char* decoded = sodium_uri_decode(uri);
            char* path = decoded != NULL ? sodium_path_join(directory, decoded) : NULL;
            free(decoded);
            if (path != NULL) {
                data = (unsigned char*)sodium_read_file_all(path, &size);
                free(path);
            }
        }
        if (data == NULL) {
            sodium_set_error("cannot read glTF buffer");
            ok = 0;
            break;
        }
        double byteLength = 0.0;
        if (sodium_json_number(sodium_json_get(bufferJson, "byteLength"), &byteLength) &&
            size < (size_t)byteLength) {
            free(data);
            sodium_set_error("glTF buffer is shorter than byteLength");
            ok = 0;
            break;
        }
        buffers[index].data = data;
        buffers[index].size = size;
    }

    const SodiumJsonValue* viewsJson = sodium_json_get(root, "bufferViews");
    const uint32_t viewCount = sodium_json_count(viewsJson);
    SodiumGltfView* views = calloc(viewCount > 0 ? viewCount : 1, sizeof *views);
    if (views == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < viewCount; index++) {
        const SodiumJsonValue* viewJson = sodium_json_at(viewsJson, index);
        int32_t buffer = -1;
        int32_t offset = 0;
        int32_t length = 0;
        int32_t stride = 0;
        (void)sodium_json_int(sodium_json_get(viewJson, "buffer"), &buffer);
        (void)sodium_json_int(sodium_json_get(viewJson, "byteOffset"), &offset);
        (void)sodium_json_int(sodium_json_get(viewJson, "byteLength"), &length);
        (void)sodium_json_int(sodium_json_get(viewJson, "byteStride"), &stride);
        if (buffer < 0 || (uint32_t)buffer >= bufferCount || offset < 0 || length < 0) {
            sodium_set_error("invalid glTF bufferView");
            ok = 0;
            break;
        }
        views[index].buffer = (uint32_t)buffer;
        views[index].offset = (size_t)offset;
        views[index].length = (size_t)length;
        views[index].stride = stride > 0 ? (size_t)stride : 0;
    }

    const SodiumJsonValue* accessorsJson = sodium_json_get(root, "accessors");
    const uint32_t accessorCount = sodium_json_count(accessorsJson);
    SodiumGltfAccessor* accessors =
        calloc(accessorCount > 0 ? accessorCount : 1, sizeof *accessors);
    if (accessors == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < accessorCount; index++) {
        const SodiumJsonValue* accessorJson = sodium_json_at(accessorsJson, index);
        int32_t view = -1;
        int32_t offset = 0;
        int32_t componentType = 0;
        int32_t count = 0;
        (void)sodium_json_int(sodium_json_get(accessorJson, "bufferView"), &view);
        (void)sodium_json_int(sodium_json_get(accessorJson, "byteOffset"), &offset);
        (void)sodium_json_int(sodium_json_get(accessorJson, "componentType"), &componentType);
        (void)sodium_json_int(sodium_json_get(accessorJson, "count"), &count);
        const char* type = sodium_json_string(sodium_json_get(accessorJson, "type"));
        uint32_t components = 0;
        if (type != NULL) {
            if (strcmp(type, "SCALAR") == 0) {
                components = 1;
            } else if (strcmp(type, "VEC2") == 0) {
                components = 2;
            } else if (strcmp(type, "VEC3") == 0) {
                components = 3;
            } else if (strcmp(type, "VEC4") == 0) {
                components = 4;
            } else if (strcmp(type, "MAT4") == 0) {
                components = 16;
            }
        }
        const SodiumJsonValue* sparseJson = sodium_json_get(accessorJson, "sparse");
        const int hasSparse = sparseJson != NULL;
        if (count < 0 || components == 0 || offset < 0 ||
            sodium_gltf_component_size((uint32_t)componentType) == 0 ||
            (!hasSparse && view < 0) || (view >= 0 && (uint32_t)view >= viewCount)) {
            sodium_set_error("invalid glTF accessor");
            ok = 0;
            break;
        }
        const SodiumJsonValue* normalized = sodium_json_get(accessorJson, "normalized");
        SodiumGltfAccessor* accessor = &accessors[index];
        accessor->normalized =
            normalized != NULL && normalized->type == SODIUM_JSON_BOOL && normalized->boolean;
        accessor->view = view >= 0 ? (uint32_t)view : UINT32_MAX;
        accessor->offset = (size_t)offset;
        accessor->componentType = (uint32_t)componentType;
        accessor->count = (uint32_t)count;
        accessor->components = components;
        accessor->dense = NULL;
        if (!hasSparse) {
            continue;
        }

        int32_t sparseCount = 0;
        int32_t indexView = -1;
        int32_t indexOffset = 0;
        int32_t indexType = 0;
        int32_t valueView = -1;
        int32_t valueOffset = 0;
        const SodiumJsonValue* sparseIndices = sodium_json_get(sparseJson, "indices");
        const SodiumJsonValue* sparseValues = sodium_json_get(sparseJson, "values");
        (void)sodium_json_int(sodium_json_get(sparseJson, "count"), &sparseCount);
        (void)sodium_json_int(sodium_json_get(sparseIndices, "bufferView"), &indexView);
        (void)sodium_json_int(sodium_json_get(sparseIndices, "byteOffset"), &indexOffset);
        (void)sodium_json_int(sodium_json_get(sparseIndices, "componentType"), &indexType);
        (void)sodium_json_int(sodium_json_get(sparseValues, "bufferView"), &valueView);
        (void)sodium_json_int(sodium_json_get(sparseValues, "byteOffset"), &valueOffset);
        if (sparseCount < 0 || sparseCount > count || indexView < 0 ||
            (uint32_t)indexView >= viewCount || valueView < 0 ||
            (uint32_t)valueView >= viewCount || indexOffset < 0 || valueOffset < 0 ||
            (indexType != 5121 && indexType != 5123 && indexType != 5125)) {
            sodium_set_error("invalid glTF sparse accessor");
            ok = 0;
            break;
        }
        if ((size_t)count > SIZE_MAX / components / sizeof(float)) {
            sodium_set_error("glTF accessor is too large");
            ok = 0;
            break;
        }
        float* dense = calloc((size_t)count * components, sizeof(float));
        if (dense == NULL) {
            ok = 0;
            break;
        }
        const uint32_t componentSize = sodium_gltf_component_size((uint32_t)componentType);
        if (view >= 0) {
            const size_t stride = views[view].stride > 0
                                      ? views[view].stride
                                      : (size_t)components * componentSize;
            for (int32_t element = 0; element < count && ok; element++) {
                for (uint32_t component = 0; component < components; component++) {
                    const size_t elementOffset = (size_t)offset +
                                                 (size_t)element * stride +
                                                 (size_t)component * componentSize;
                    if (!sodium_gltf_read_component(
                            buffers, bufferCount, views, viewCount, (uint32_t)view,
                            elementOffset, (uint32_t)componentType, accessor->normalized,
                            &dense[(size_t)element * components + component])) {
                        sodium_set_error("glTF sparse base value is invalid");
                        ok = 0;
                        break;
                    }
                }
            }
        }
        const uint32_t indexSize = sodium_gltf_component_size((uint32_t)indexType);
        const size_t sparseValueSize = components * componentSize;
        for (int32_t sparseIndex = 0; sparseIndex < sparseCount && ok; sparseIndex++) {
            uint32_t element = 0;
            if (!sodium_gltf_read_component_index(
                    buffers, bufferCount, views, viewCount, (uint32_t)indexView,
                    (size_t)indexOffset + (size_t)sparseIndex * indexSize,
                    (uint32_t)indexType, &element) ||
                element >= (uint32_t)count) {
                sodium_set_error("glTF sparse index is invalid");
                ok = 0;
                break;
            }
            for (uint32_t component = 0; component < components; component++) {
                if (!sodium_gltf_read_component(
                        buffers, bufferCount, views, viewCount, (uint32_t)valueView,
                        (size_t)valueOffset + (size_t)sparseIndex * sparseValueSize +
                            (size_t)component * componentSize,
                        (uint32_t)componentType, accessor->normalized,
                        &dense[(size_t)element * components + component])) {
                    sodium_set_error("glTF sparse value is invalid");
                    ok = 0;
                    break;
                }
            }
        }
        if (!ok) {
            free(dense);
            break;
        }
        accessor->dense = dense;
    }

    const SodiumJsonValue* meshesJson = sodium_json_get(root, "meshes");
    const uint32_t meshCount = sodium_json_count(meshesJson);
    SodiumGltfMesh* meshes = calloc(meshCount > 0 ? meshCount : 1, sizeof *meshes);
    if (meshes == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < meshCount; index++) {
        const SodiumJsonValue* meshJson = sodium_json_at(meshesJson, index);
        const SodiumJsonValue* primitivesJson = sodium_json_get(meshJson, "primitives");
        const uint32_t primitiveCount = sodium_json_count(primitivesJson);
        meshes[index].primitives =
            calloc(primitiveCount > 0 ? primitiveCount : 1, sizeof(SodiumGltfPrimitive));
        if (meshes[index].primitives == NULL) {
            ok = 0;
            break;
        }
        meshes[index].count = primitiveCount;
        for (uint32_t primitiveIndex = 0; ok && primitiveIndex < primitiveCount;
             primitiveIndex++) {
            const SodiumJsonValue* primitiveJson = sodium_json_at(primitivesJson, primitiveIndex);
            int32_t mode = 4;
            (void)sodium_json_int(sodium_json_get(primitiveJson, "mode"), &mode);
            if (mode != 4) {
                sodium_set_error("glTF primitive mode is not supported");
                ok = 0;
                break;
            }
            SodiumGltfPrimitive* primitive = &meshes[index].primitives[primitiveIndex];
            primitive->position = -1;
            primitive->normal = -1;
            primitive->tangent = -1;
            primitive->texcoord = -1;
            primitive->indices = -1;
            primitive->material = -1;
            primitive->joints = -1;
            primitive->weights = -1;
            const SodiumJsonValue* attributes = sodium_json_get(primitiveJson, "attributes");
            int32_t value = 0;
            if (sodium_json_int(sodium_json_get(attributes, "POSITION"), &value)) {
                primitive->position = value;
            }
            if (sodium_json_int(sodium_json_get(attributes, "NORMAL"), &value)) {
                primitive->normal = value;
            }
            if (sodium_json_int(sodium_json_get(attributes, "TANGENT"), &value)) {
                primitive->tangent = value;
            }
            if (sodium_json_int(sodium_json_get(attributes, "TEXCOORD_0"), &value)) {
                primitive->texcoord = value;
            }
            if (sodium_json_int(sodium_json_get(attributes, "JOINTS_0"), &value)) {
                primitive->joints = value;
            }
            if (sodium_json_int(sodium_json_get(attributes, "WEIGHTS_0"), &value)) {
                primitive->weights = value;
            }
            if (sodium_json_int(sodium_json_get(primitiveJson, "indices"), &value)) {
                primitive->indices = value;
            }
            if (sodium_json_int(sodium_json_get(primitiveJson, "material"), &value)) {
                primitive->material = value;
            }

            const SodiumJsonValue* targetsJson = sodium_json_get(primitiveJson, "targets");
            if (targetsJson != NULL && targetsJson->type != SODIUM_JSON_ARRAY) {
                sodium_set_error("glTF morph targets are invalid");
                ok = 0;
                break;
            }
            const uint32_t targetCount = sodium_json_count(targetsJson);
            if (targetCount > SODIUM_MAX_MORPH_TARGETS) {
                sodium_set_error("glTF has too many morph targets");
                ok = 0;
                break;
            }
            if (targetCount > 0) {
                primitive->targetPositions = malloc((size_t)targetCount * sizeof(int32_t));
                primitive->targetNormals = malloc((size_t)targetCount * sizeof(int32_t));
                if (primitive->targetPositions == NULL || primitive->targetNormals == NULL) {
                    ok = 0;
                    break;
                }
                primitive->targetCount = targetCount;
                for (uint32_t target = 0; target < targetCount && ok; target++) {
                    const SodiumJsonValue* targetJson = sodium_json_at(targetsJson, target);
                    primitive->targetPositions[target] = -1;
                    primitive->targetNormals[target] = -1;
                    if (sodium_json_get(targetJson, "TEXCOORD_0") != NULL) {
                        sodium_set_error("glTF morph target attribute is not supported");
                        ok = 0;
                        break;
                    }
                    int32_t targetValue = -1;
                    if (sodium_json_int(sodium_json_get(targetJson, "POSITION"), &targetValue)) {
                        primitive->targetPositions[target] = targetValue;
                    }
                    if (sodium_json_int(sodium_json_get(targetJson, "NORMAL"), &targetValue)) {
                        primitive->targetNormals[target] = targetValue;
                    }
                    if ((primitive->targetPositions[target] < 0 &&
                         primitive->targetNormals[target] < 0) ||
                        (primitive->targetPositions[target] >= 0 &&
                         (uint32_t)primitive->targetPositions[target] >= accessorCount) ||
                        (primitive->targetNormals[target] >= 0 &&
                         (uint32_t)primitive->targetNormals[target] >= accessorCount)) {
                        sodium_set_error("glTF morph target accessor is invalid");
                        ok = 0;
                        break;
                    }
                }
            }
        }
        if (ok && !sodium_gltf_parse_weights(sodium_json_get(meshJson, "weights"),
                                             &meshes[index].weights,
                                             &meshes[index].weightCount)) {
            sodium_set_error("glTF morph weights are invalid");
            ok = 0;
        }
    }

    const SodiumJsonValue* imagesJson = sodium_json_get(root, "images");
    const uint32_t imageCount = sodium_json_count(imagesJson);
    SodiumGltfImage* images = calloc(imageCount > 0 ? imageCount : 1, sizeof *images);
    if (images == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < imageCount; index++) {
        const SodiumJsonValue* imageJson = sodium_json_at(imagesJson, index);
        images[index].uri = sodium_json_string(sodium_json_get(imageJson, "uri"));
        int32_t view = -1;
        if (sodium_json_int(sodium_json_get(imageJson, "bufferView"), &view)) {
            if (view < 0 || (uint32_t)view >= viewCount) {
                sodium_set_error("invalid glTF image bufferView");
                ok = 0;
                break;
            }
            images[index].view = (uint32_t)view;
            images[index].hasView = 1;
        } else if (images[index].uri == NULL) {
            sodium_set_error("glTF image has no uri or bufferView");
            ok = 0;
            break;
        }
    }

    const SodiumJsonValue* texturesJson = sodium_json_get(root, "textures");
    const uint32_t textureCount = sodium_json_count(texturesJson);
    SodiumGltfTexture* textures = calloc(textureCount > 0 ? textureCount : 1, sizeof *textures);
    if (textures == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < textureCount; index++) {
        textures[index].source = -1;
        textures[index].sampler = -1;
        int32_t source = -1;
        if (sodium_json_int(sodium_json_get(sodium_json_at(texturesJson, index), "source"),
                            &source)) {
            textures[index].source = source;
        }
        int32_t sampler = -1;
        if (sodium_json_int(sodium_json_get(sodium_json_at(texturesJson, index), "sampler"),
                            &sampler)) {
            textures[index].sampler = sampler;
        }
    }

    const SodiumJsonValue* samplersJson = sodium_json_get(root, "samplers");
    const uint32_t samplerCount = sodium_json_count(samplersJson);
    SodiumGltfSampler* samplers = calloc(samplerCount > 0 ? samplerCount : 1, sizeof *samplers);
    if (samplers == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < samplerCount; index++) {
        const SodiumJsonValue* samplerJson = sodium_json_at(samplersJson, index);
        int32_t magFilter = 0;
        int32_t minFilter = 0;
        int32_t wrapS = 0;
        int32_t wrapT = 0;
        (void)sodium_json_int(sodium_json_get(samplerJson, "magFilter"), &magFilter);
        (void)sodium_json_int(sodium_json_get(samplerJson, "minFilter"), &minFilter);
        (void)sodium_json_int(sodium_json_get(samplerJson, "wrapS"), &wrapS);
        (void)sodium_json_int(sodium_json_get(samplerJson, "wrapT"), &wrapT);
        if (!sodium_gltf_parse_filter(magFilter, minFilter, &samplers[index].filter) ||
            !sodium_gltf_parse_wrap(wrapS, &samplers[index].wrap) ||
            !sodium_gltf_parse_wrap(wrapT, &samplers[index].wrapV)) {
            sodium_set_error("glTF sampler state is invalid");
            ok = 0;
            break;
        }
    }
    for (uint32_t index = 0; ok && index < textureCount; index++) {
        if (textures[index].sampler >= 0 && (uint32_t)textures[index].sampler >= samplerCount) {
            sodium_set_error("glTF texture sampler is out of range");
            ok = 0;
        }
    }

    SodiumTexture* gltfTextures = calloc(textureCount > 0 ? textureCount : 1,
                                         sizeof *gltfTextures);
    unsigned char* gltfTextureState = calloc(textureCount > 0 ? textureCount : 1, 1);
    unsigned char* gltfTextureOwned = calloc(textureCount > 0 ? textureCount : 1, 1);
    SodiumTexture* gltfNormalTextures = calloc(textureCount > 0 ? textureCount : 1,
                                               sizeof *gltfNormalTextures);
    unsigned char* gltfNormalTextureState = calloc(textureCount > 0 ? textureCount : 1, 1);
    unsigned char* gltfNormalTextureOwned = calloc(textureCount > 0 ? textureCount : 1, 1);
    if (gltfTextures == NULL || gltfTextureState == NULL || gltfTextureOwned == NULL ||
        gltfNormalTextures == NULL || gltfNormalTextureState == NULL ||
        gltfNormalTextureOwned == NULL) {
        ok = 0;
    }

    uint32_t defaultMaterial = 0;
    if (ok && !sodium_model_add_material(model, "", &defaultMaterial)) {
        ok = 0;
    }
    const SodiumJsonValue* materialsJson = sodium_json_get(root, "materials");
    const uint32_t materialCount = ok ? sodium_json_count(materialsJson) : 0;
    for (uint32_t index = 0; ok && index < materialCount; index++) {
        const SodiumJsonValue* materialJson = sodium_json_at(materialsJson, index);
        const char* name = sodium_json_string(sodium_json_get(materialJson, "name"));
        char materialName[96];
        if (name == NULL || name[0] == '\0') {
            snprintf(materialName, sizeof materialName, "material %u", index);
        } else {
            snprintf(materialName, sizeof materialName, "%s#%u", name, index);
        }
        uint32_t materialIndex = 0;
        if (!sodium_model_add_material(model, materialName, &materialIndex)) {
            ok = 0;
            break;
        }
        SodiumModelMaterial* material = &model->materials[materialIndex];
        const SodiumJsonValue* pbr = sodium_json_get(materialJson, "pbrMetallicRoughness");
        const SodiumJsonValue* factor = sodium_json_get(pbr, "baseColorFactor");
        if (factor != NULL && factor->type == SODIUM_JSON_ARRAY && factor->count >= 4) {
            float values[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            for (uint32_t component = 0; component < 4; component++) {
                (void)sodium_json_float(factor->items[component], &values[component]);
            }
            material->diffuse.r = sodium_linear_to_srgb_byte(values[0]);
            material->diffuse.g = sodium_linear_to_srgb_byte(values[1]);
            material->diffuse.b = sodium_linear_to_srgb_byte(values[2]);
            float alpha = values[3];
            if (!(alpha > 0.0f)) {
                alpha = 0.0f;
            }
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            material->diffuse.a = (unsigned char)(alpha * 255.0f + 0.5f);
        }
        int32_t textureIndex = -1;
        if (sodium_json_int(
                sodium_json_get(sodium_json_get(pbr, "baseColorTexture"), "index"),
                &textureIndex) &&
            textureIndex >= 0 && (uint32_t)textureIndex < textureCount) {
            const uint32_t textureSlot = (uint32_t)textureIndex;
            material->texture =
                sodium_gltf_texture_slot(textureIndex, textures, textureCount, samplers,
                                         samplerCount, images, imageCount, buffers, bufferCount,
                                         views, viewCount, gltfTextures, gltfTextureState,
                                         directory, 0);
            if (material->texture.id != 0 && !gltfTextureOwned[textureSlot]) {
                gltfTextureOwned[textureSlot] = 1;
                material->ownsTexture = 1;
            }
        }
        const SodiumJsonValue* normalJson = sodium_json_get(materialJson, "normalTexture");
        int32_t normalIndex = -1;
        if (sodium_json_int(sodium_json_get(normalJson, "index"), &normalIndex) &&
            normalIndex >= 0 && (uint32_t)normalIndex < textureCount) {
            const uint32_t textureSlot = (uint32_t)normalIndex;
            material->normalTexture =
                sodium_gltf_texture_slot(normalIndex, textures, textureCount, samplers,
                                         samplerCount, images, imageCount, buffers, bufferCount,
                                         views, viewCount, gltfNormalTextures,
                                         gltfNormalTextureState, directory, 1);
            if (material->normalTexture.id != 0 && !gltfNormalTextureOwned[textureSlot]) {
                gltfNormalTextureOwned[textureSlot] = 1;
                material->ownsNormalTexture = 1;
            }
            float normalScale = 1.0f;
            if (sodium_json_float(sodium_json_get(normalJson, "scale"), &normalScale) &&
                isfinite(normalScale)) {
                material->normalScale = normalScale;
            }
        }
    }

    const SodiumJsonValue* nodesJson = sodium_json_get(root, "nodes");
    const uint32_t nodeCount = sodium_json_count(nodesJson);
    SodiumGltfNode* nodes = calloc(nodeCount > 0 ? nodeCount : 1, sizeof *nodes);
    if (nodes == NULL) {
        ok = 0;
    }
    for (uint32_t index = 0; ok && index < nodeCount; index++) {
        const SodiumJsonValue* nodeJson = sodium_json_at(nodesJson, index);
        if (!sodium_gltf_node_transform(nodeJson, &nodes[index])) {
            sodium_set_error("glTF node transform is invalid");
            ok = 0;
            break;
        }
        nodes[index].mesh = UINT32_MAX;
        nodes[index].skin = -1;
        nodes[index].parent = -1;
        int32_t mesh = -1;
        if (sodium_json_int(sodium_json_get(nodeJson, "mesh"), &mesh)) {
            if (mesh < 0 || (uint32_t)mesh >= meshCount) {
                sodium_set_error("glTF node mesh is out of range");
                ok = 0;
                break;
            }
            nodes[index].mesh = (uint32_t)mesh;
        }
        int32_t skin = -1;
        if (sodium_json_int(sodium_json_get(nodeJson, "skin"), &skin)) {
            nodes[index].skin = skin;
        }
        if (!sodium_gltf_parse_weights(sodium_json_get(nodeJson, "weights"),
                                       &nodes[index].weights,
                                       &nodes[index].weightCount)) {
            sodium_set_error("glTF node weights are invalid");
            ok = 0;
            break;
        }
        const SodiumJsonValue* children = sodium_json_get(nodeJson, "children");
        nodes[index].childCount = sodium_json_count(children);
        if (nodes[index].childCount > 0) {
            nodes[index].children =
                calloc(nodes[index].childCount, sizeof(uint32_t));
            if (nodes[index].children == NULL) {
                ok = 0;
                break;
            }
            for (uint32_t child = 0; ok && child < nodes[index].childCount; child++) {
                int32_t childIndex = -1;
                if (!sodium_json_int(children->items[child], &childIndex) || childIndex < 0 ||
                    (uint32_t)childIndex >= nodeCount) {
                    sodium_set_error("glTF node child is out of range");
                    ok = 0;
                    break;
                }
                nodes[index].children[child] = (uint32_t)childIndex;
            }
        }
    }

    if (ok && nodeCount > 0) {
        for (uint32_t index = 0; index < nodeCount; index++) {
            for (uint32_t child = 0; child < nodes[index].childCount; child++) {
                nodes[nodes[index].children[child]].parent = (int32_t)index;
            }
        }
        model->nodes = calloc(nodeCount, sizeof(SodiumModelNode));
        if (model->nodes == NULL) {
            ok = 0;
        } else {
            model->nodeCount = nodeCount;
            for (uint32_t index = 0; index < nodeCount; index++) {
                SodiumModelNode* node = &model->nodes[index];
                memcpy(node->restTranslation, nodes[index].translation,
                       sizeof node->restTranslation);
                memcpy(node->restRotation, nodes[index].rotation, sizeof node->restRotation);
                memcpy(node->restScale, nodes[index].scale, sizeof node->restScale);
                memcpy(node->translation, nodes[index].translation, sizeof node->translation);
                memcpy(node->rotation, nodes[index].rotation, sizeof node->rotation);
                memcpy(node->scale, nodes[index].scale, sizeof node->scale);
                memcpy(node->matrix, nodes[index].matrix, sizeof node->matrix);
                node->parent = nodes[index].parent;
                node->hasMatrix = nodes[index].hasMatrix;
            }
        }
    }

    if (ok) {
        const SodiumJsonValue* skinsJson = sodium_json_get(root, "skins");
        const uint32_t skinCount = sodium_json_count(skinsJson);
        if (skinCount > 0) {
            model->skins = calloc(skinCount, sizeof(SodiumModelSkin));
            if (model->skins == NULL) {
                ok = 0;
            } else {
                model->skinCount = skinCount;
            }
            for (uint32_t index = 0; ok && index < skinCount; index++) {
                const SodiumJsonValue* skinJson = sodium_json_at(skinsJson, index);
                const SodiumJsonValue* jointsJson = sodium_json_get(skinJson, "joints");
                const uint32_t jointCount = sodium_json_count(jointsJson);
                if (jointCount == 0) {
                    sodium_set_error("glTF skin has no joints");
                    ok = 0;
                    break;
                }
                SodiumModelSkin* skin = &model->skins[index];
                skin->joints = calloc(jointCount, sizeof(uint32_t));
                skin->inverseBindMatrices = calloc((size_t)jointCount * 16u, sizeof(float));
                skin->jointMatrices = calloc((size_t)jointCount * 16u, sizeof(float));
                if (skin->joints == NULL || skin->inverseBindMatrices == NULL ||
                    skin->jointMatrices == NULL) {
                    ok = 0;
                    break;
                }
                skin->jointCount = jointCount;
                for (uint32_t joint = 0; joint < jointCount; joint++) {
                    int32_t node = -1;
                    if (!sodium_json_int(jointsJson->items[joint], &node) || node < 0 ||
                        (uint32_t)node >= nodeCount) {
                        sodium_set_error("glTF skin joint is out of range");
                        ok = 0;
                        break;
                    }
                    skin->joints[joint] = (uint32_t)node;
                }
                if (!ok) {
                    break;
                }

                int32_t inverseBind = -1;
                const int hasInverseBind = sodium_json_int(
                    sodium_json_get(skinJson, "inverseBindMatrices"), &inverseBind);
                if (hasInverseBind) {
                    if (inverseBind < 0 || (uint32_t)inverseBind >= accessorCount) {
                        sodium_set_error("glTF skin inverse bind accessor is out of range");
                        ok = 0;
                        break;
                    }
                    const SodiumGltfAccessor* accessor = &accessors[inverseBind];
                    if (accessor->componentType != 5126u || accessor->components != 16u ||
                        accessor->count < jointCount) {
                        sodium_set_error("glTF skin inverse bind accessor is invalid");
                        ok = 0;
                        break;
                    }
                    for (uint32_t joint = 0; joint < jointCount && ok; joint++) {
                        for (uint32_t component = 0; component < 16; component++) {
                            if (!sodium_gltf_read_float(
                                    accessors, accessorCount, views, viewCount, buffers,
                                    bufferCount, inverseBind, joint, component,
                                    &skin->inverseBindMatrices[joint * 16u + component])) {
                                sodium_set_error("glTF skin inverse bind data is invalid");
                                ok = 0;
                                break;
                            }
                        }
                    }
                    if (!ok) {
                        break;
                    }
                } else {
                    for (uint32_t joint = 0; joint < jointCount; joint++) {
                        sodium_mat4_identity(skin->inverseBindMatrices + joint * 16u);
                    }
                }
            }
        }
    }

    if (ok) {
        const SodiumJsonValue* animationsJson = sodium_json_get(root, "animations");
        const uint32_t animationCount = sodium_json_count(animationsJson);
        if (animationCount > 0) {
            model->animations = calloc(animationCount, sizeof(SodiumModelAnimationClip));
            if (model->animations == NULL) {
                ok = 0;
            } else {
                model->animationCount = animationCount;
            }
        }
        for (uint32_t animationIndex = 0; ok && animationIndex < animationCount;
             animationIndex++) {
            const SodiumJsonValue* animationJson = sodium_json_at(animationsJson, animationIndex);
            SodiumModelAnimationClip* clip = &model->animations[animationIndex];
            const char* name = sodium_json_string(sodium_json_get(animationJson, "name"));
            clip->name = sodium_string_copy(name != NULL ? name : "");
            const SodiumJsonValue* samplersJson = sodium_json_get(animationJson, "samplers");
            const uint32_t samplerCount = sodium_json_count(samplersJson);
            clip->samplers = calloc(samplerCount > 0 ? samplerCount : 1,
                                    sizeof(SodiumModelAnimationSampler));
            if (clip->samplers == NULL || clip->name == NULL) {
                ok = 0;
                break;
            }
            clip->samplerCount = samplerCount;
            for (uint32_t samplerIndex = 0; samplerIndex < samplerCount && ok; samplerIndex++) {
                const SodiumJsonValue* samplerJson = sodium_json_at(samplersJson, samplerIndex);
                int32_t inputAccessor = -1;
                int32_t outputAccessor = -1;
                (void)sodium_json_int(sodium_json_get(samplerJson, "input"), &inputAccessor);
                (void)sodium_json_int(sodium_json_get(samplerJson, "output"), &outputAccessor);
                const char* interpolation =
                    sodium_json_string(sodium_json_get(samplerJson, "interpolation"));
                int interpolationMode = 0;
                if (interpolation != NULL) {
                    if (strcmp(interpolation, "LINEAR") == 0) {
                        interpolationMode = 0;
                    } else if (strcmp(interpolation, "STEP") == 0) {
                        interpolationMode = 1;
                    } else if (strcmp(interpolation, "CUBICSPLINE") == 0) {
                        interpolationMode = 2;
                    } else {
                        sodium_set_error("glTF animation interpolation is not supported");
                        ok = 0;
                        break;
                    }
                }
                if (inputAccessor < 0 || outputAccessor < 0 ||
                    (uint32_t)inputAccessor >= accessorCount ||
                    (uint32_t)outputAccessor >= accessorCount) {
                    sodium_set_error("glTF animation accessor is out of range");
                    ok = 0;
                    break;
                }
                const SodiumGltfAccessor* input = &accessors[inputAccessor];
                const SodiumGltfAccessor* output = &accessors[outputAccessor];
                const int scalarOutput = output->components == 1u;
                const uint32_t valueMultiplier = interpolationMode == 2 ? 3u : 1u;
                if (input->componentType != 5126u || input->components != 1u ||
                    input->count == 0 || output->componentType != 5126u ||
                    (output->components != 1u && output->components != 3u &&
                     output->components != 4u)) {
                    sodium_set_error("glTF animation accessor is invalid");
                    ok = 0;
                    break;
                }
                uint32_t countPerKey = output->components;
                if (scalarOutput) {
                    if (interpolationMode == 2) {
                        sodium_set_error("cubic spline weights are not supported");
                        ok = 0;
                        break;
                    }
                    if (output->count < input->count ||
                        output->count % input->count != 0) {
                        sodium_set_error("glTF animation weight count is invalid");
                        ok = 0;
                        break;
                    }
                    countPerKey = output->count / input->count;
                    if (countPerKey == 0 || countPerKey > SODIUM_MAX_MORPH_TARGETS) {
                        sodium_set_error("glTF animation weight count is invalid");
                        ok = 0;
                        break;
                    }
                } else if (input->count > UINT32_MAX / valueMultiplier ||
                           output->count < input->count * valueMultiplier) {
                    sodium_set_error("glTF animation accessor is invalid");
                    ok = 0;
                    break;
                }
                SodiumModelAnimationSampler* sampler = &clip->samplers[samplerIndex];
                sampler->keyCount = input->count;
                sampler->components = countPerKey;
                sampler->interpolation = interpolationMode;
                sampler->scalar = scalarOutput;
                const uint32_t valueMultiplierAlloc = scalarOutput ? 1u : valueMultiplier;
                if (sampler->keyCount > SIZE_MAX / sizeof(float) / sampler->components /
                                          valueMultiplierAlloc) {
                    sodium_set_error("glTF animation accessor is too large");
                    ok = 0;
                    break;
                }
                sampler->times = malloc((size_t)sampler->keyCount * sizeof(float));
                sampler->values = malloc((size_t)sampler->keyCount * sampler->components *
                                         valueMultiplierAlloc * sizeof(float));
                if (sampler->times == NULL || sampler->values == NULL) {
                    ok = 0;
                    break;
                }
                for (uint32_t key = 0; key < sampler->keyCount && ok; key++) {
                    if (!sodium_gltf_read_float(accessors, accessorCount, views, viewCount,
                                                buffers, bufferCount, inputAccessor, key, 0,
                                                &sampler->times[key]) ||
                        !isfinite(sampler->times[key])) {
                        sodium_set_error("glTF animation time is invalid");
                        ok = 0;
                        break;
                    }
                    if (key > 0 && sampler->times[key] < sampler->times[key - 1]) {
                        sodium_set_error("glTF animation times are not sorted");
                        ok = 0;
                        break;
                    }
                    if (scalarOutput) {
                        for (uint32_t component = 0; component < sampler->components;
                             component++) {
                            float* value = &sampler->values[(size_t)key * sampler->components +
                                                           component];
                            if (!sodium_gltf_read_float(
                                    accessors, accessorCount, views, viewCount, buffers,
                                    bufferCount, outputAccessor,
                                    key * sampler->components + component, 0, value) ||
                                !isfinite(*value)) {
                                sodium_set_error("glTF animation value is invalid");
                                ok = 0;
                                break;
                            }
                        }
                    } else {
                        for (uint32_t element = 0; element < valueMultiplier && ok; element++) {
                            for (uint32_t component = 0; component < sampler->components;
                                 component++) {
                                float* value =
                                    &sampler->values[((size_t)key * valueMultiplier + element) *
                                                         sampler->components +
                                                     component];
                                if (!sodium_gltf_read_float(
                                        accessors, accessorCount, views, viewCount, buffers,
                                        bufferCount, outputAccessor,
                                        key * valueMultiplier + element, component, value) ||
                                    !isfinite(*value)) {
                                    sodium_set_error("glTF animation value is invalid");
                                    ok = 0;
                                    break;
                                }
                            }
                        }
                    }
                }
                if (ok && sampler->times[sampler->keyCount - 1] > clip->length) {
                    clip->length = sampler->times[sampler->keyCount - 1];
                }
            }
            if (!ok) {
                break;
            }

            const SodiumJsonValue* channelsJson = sodium_json_get(animationJson, "channels");
            const uint32_t channelCount = sodium_json_count(channelsJson);
            clip->channels = calloc(channelCount > 0 ? channelCount : 1,
                                    sizeof(SodiumModelAnimationChannel));
            if (clip->channels == NULL) {
                ok = 0;
                break;
            }
            clip->channelCount = channelCount;
            for (uint32_t channelIndex = 0; channelIndex < channelCount && ok; channelIndex++) {
                const SodiumJsonValue* channelJson = sodium_json_at(channelsJson, channelIndex);
                const SodiumJsonValue* target = sodium_json_get(channelJson, "target");
                int32_t node = -1;
                int32_t samplerIndex = -1;
                (void)sodium_json_int(sodium_json_get(channelJson, "sampler"), &samplerIndex);
                (void)sodium_json_int(sodium_json_get(target, "node"), &node);
                const char* path = sodium_json_string(sodium_json_get(target, "path"));
                uint32_t pathIndex = 0;
                uint32_t expectedComponents = 3;
                if (path != NULL && strcmp(path, "translation") == 0) {
                    pathIndex = 0;
                } else if (path != NULL && strcmp(path, "rotation") == 0) {
                    pathIndex = 1;
                    expectedComponents = 4;
                } else if (path != NULL && strcmp(path, "scale") == 0) {
                    pathIndex = 2;
                } else if (path != NULL && strcmp(path, "weights") == 0) {
                    pathIndex = 3;
                    expectedComponents = 0;
                } else {
                    sodium_set_error("glTF animation target path is not supported");
                    ok = 0;
                    break;
                }
                if (node < 0 || (uint32_t)node >= model->nodeCount || samplerIndex < 0 ||
                    (uint32_t)samplerIndex >= clip->samplerCount) {
                    sodium_set_error("glTF animation target is out of range");
                    ok = 0;
                    break;
                }
                if (model->nodes[node].hasMatrix) {
                    sodium_set_error("glTF cannot animate a node with a matrix");
                    ok = 0;
                    break;
                }
                const SodiumModelAnimationSampler* sampler =
                    &clip->samplers[samplerIndex];
                if (pathIndex == 3) {
                    if (!sampler->scalar) {
                        sodium_set_error("glTF animation weight sampler is invalid");
                        ok = 0;
                        break;
                    }
                } else if (sampler->scalar || sampler->components != expectedComponents) {
                    sodium_set_error("glTF animation component count is invalid");
                    ok = 0;
                    break;
                }
                clip->channels[channelIndex].node = (uint32_t)node;
                clip->channels[channelIndex].path = pathIndex;
                clip->channels[channelIndex].sampler = (uint32_t)samplerIndex;
            }
        }
    }

    if (ok && !sodium_model_reset_pose(model)) {
        sodium_set_error("glTF pose hierarchy is invalid");
        ok = 0;
    }

    if (ok) {
        const SodiumJsonValue* scenes = sodium_json_get(root, "scenes");
        const uint32_t sceneCount = sodium_json_count(scenes);
        int32_t sceneIndex = 0;
        (void)sodium_json_int(sodium_json_get(root, "scene"), &sceneIndex);
        if (sceneCount > 0 && sceneIndex >= 0 && (uint32_t)sceneIndex < sceneCount) {
            const SodiumJsonValue* roots =
                sodium_json_get(sodium_json_at(scenes, (uint32_t)sceneIndex), "nodes");
            for (uint32_t index = 0; ok && index < sodium_json_count(roots); index++) {
                int32_t nodeIndex = -1;
                if (!sodium_json_int(roots->items[index], &nodeIndex) || nodeIndex < 0 ||
                    (uint32_t)nodeIndex >= nodeCount) {
                    sodium_set_error("glTF scene node is out of range");
                    ok = 0;
                    break;
                }
                ok = sodium_gltf_visit_node(model, nodes, nodeCount, (uint32_t)nodeIndex, 0,
                                            meshes, meshCount, accessors, accessorCount, views,
                                            viewCount, buffers, bufferCount, model->materialCount);
            }
        } else {
            unsigned char* hasParent = calloc(nodeCount > 0 ? nodeCount : 1, sizeof(unsigned char));
            if (hasParent == NULL) {
                ok = 0;
            }
            for (uint32_t index = 0; ok && index < nodeCount; index++) {
                for (uint32_t child = 0; child < nodes[index].childCount; child++) {
                    hasParent[nodes[index].children[child]] = 1;
                }
            }
            for (uint32_t index = 0; ok && index < nodeCount; index++) {
                if (hasParent[index]) {
                    continue;
                }
                ok = sodium_gltf_visit_node(model, nodes, nodeCount, index, 0, meshes, meshCount,
                                            accessors, accessorCount, views, viewCount, buffers,
                                            bufferCount, model->materialCount);
            }
            free(hasParent);
        }
    }

    free(binData);
    sodium_gltf_free(buffers, bufferCount, meshes, meshCount, nodes, nodeCount);
    free(views);
    for (uint32_t index = 0; accessors != NULL && index < accessorCount; index++) {
        free(accessors[index].dense);
    }
    free(accessors);
    free(images);
    free(textures);
    free(samplers);
    free(gltfTextures);
    free(gltfTextureState);
    free(gltfTextureOwned);
    free(gltfNormalTextures);
    free(gltfNormalTextureState);
    free(gltfNormalTextureOwned);
    free(directory);
    sodium_json_free(root);

    if (ok && model->meshCount == 0) {
        sodium_set_error("glTF has no drawable meshes");
        ok = 0;
    }
    if (!ok) {
        sodium_model_free(model);
        return 0;
    }
    return 1;
}

static int sodium_acquire_model_slot(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.models, &ctx.modelCapacity,
                               sizeof(SodiumModelData), offsetof(SodiumModelData, used), slot,
                               NULL);
}

static SodiumModelData* sodium_get_model(SodiumModel model) {
    if (model.id == 0 || model.id > ctx.modelCapacity) {
        return NULL;
    }
    SodiumModelData* data = &ctx.models[model.id - 1];
    return data->used ? data : NULL;
}

static int sodium_path_extension_is(const char* path, const char* extension) {
    const char* dot = strrchr(path, '.');
    if (dot == NULL) {
        return 0;
    }
    dot++;
    while (*dot != '\0' && *extension != '\0') {
        char a = *dot;
        char b = *extension;
        if (a >= 'A' && a <= 'Z') {
            a = (char)(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = (char)(b - 'A' + 'a');
        }
        if (a != b) {
            return 0;
        }
        dot++;
        extension++;
    }
    return *dot == '\0' && *extension == '\0';
}

static int sodium_mesh_index_count(int64_t faceCount, int64_t* indexCount) {
    if (faceCount < 0 || faceCount > INT64_MAX / 6) {
        sodium_set_error("mesh is too large");
        return 0;
    }
    *indexCount = faceCount * 6;
    return 1;
}

static int sodium_mesh_allocate(SodiumMesh* mesh, int64_t vertexCount, int64_t indexCount) {
    memset(mesh, 0, sizeof *mesh);
    if (vertexCount <= 0 || vertexCount > INT_MAX || indexCount < 0 ||
        indexCount > INT_MAX || indexCount % 3 != 0) {
        sodium_set_error("invalid mesh size");
        return 0;
    }
    const size_t count = (size_t)vertexCount;
    if (count > SIZE_MAX / sizeof(SodiumVec3) || count > SIZE_MAX / sizeof(SodiumVec2)) {
        sodium_set_error("mesh is too large");
        return 0;
    }
    mesh->positions = malloc(count * sizeof(SodiumVec3));
    mesh->normals = malloc(count * sizeof(SodiumVec3));
    mesh->texcoords = malloc(count * sizeof(SodiumVec2));
    const size_t indexCapacity = (size_t)(indexCount > 0 ? indexCount : 1);
    if (indexCapacity > SIZE_MAX / sizeof(unsigned int)) {
        free(mesh->positions);
        free(mesh->normals);
        free(mesh->texcoords);
        memset(mesh, 0, sizeof *mesh);
        sodium_set_error("mesh is too large");
        return 0;
    }
    mesh->indices = malloc(indexCapacity * sizeof(unsigned int));
    if (mesh->positions == NULL || mesh->normals == NULL || mesh->texcoords == NULL ||
        mesh->indices == NULL) {
        free(mesh->positions);
        free(mesh->normals);
        free(mesh->texcoords);
        free(mesh->indices);
        memset(mesh, 0, sizeof *mesh);
        sodium_set_error("out of memory");
        return 0;
    }
    mesh->vertexCount = (int)vertexCount;
    mesh->indexCount = (int)indexCount;
    return 1;
}

static void sodium_mesh_set(SodiumMesh* mesh, int index, SodiumVec3 position, SodiumVec3 normal,
                            SodiumVec2 texcoord) {
    mesh->positions[index] = position;
    mesh->normals[index] = normal;
    mesh->texcoords[index] = texcoord;
}

SodiumMesh SodiumGenMeshCube(float width, float height, float length) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(width > 0.0f) || !(height > 0.0f) || !(length > 0.0f) || !isfinite(width) ||
        !isfinite(height) || !isfinite(length)) {
        return mesh;
    }
    if (!sodium_mesh_allocate(&mesh, 24, 36)) {
        return mesh;
    }
    const float hx = width * 0.5f;
    const float hy = height * 0.5f;
    const float hz = length * 0.5f;
    const SodiumVec3 normals[6] = {{0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, -1.0f},
                                   {1.0f, 0.0f, 0.0f},  {-1.0f, 0.0f, 0.0f},
                                   {0.0f, 1.0f, 0.0f},  {0.0f, -1.0f, 0.0f}};
    const SodiumVec3 corners[6][4] = {
        {{-hx, -hy, hz}, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz}},
        {{hx, -hy, -hz}, {-hx, -hy, -hz}, {-hx, hy, -hz}, {hx, hy, -hz}},
        {{hx, -hy, hz}, {hx, -hy, -hz}, {hx, hy, -hz}, {hx, hy, hz}},
        {{-hx, -hy, -hz}, {-hx, -hy, hz}, {-hx, hy, hz}, {-hx, hy, -hz}},
        {{-hx, hy, hz}, {hx, hy, hz}, {hx, hy, -hz}, {-hx, hy, -hz}},
        {{-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, -hy, hz}, {-hx, -hy, hz}}};
    const SodiumVec2 uvs[4] = {{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}};
    for (int face = 0; face < 6; face++) {
        for (int corner = 0; corner < 4; corner++) {
            sodium_mesh_set(&mesh, face * 4 + corner, corners[face][corner], normals[face],
                            uvs[corner]);
        }
        const int base = face * 4;
        const int index = face * 6;
        mesh.indices[index + 0] = (unsigned int)(base + 0);
        mesh.indices[index + 1] = (unsigned int)(base + 1);
        mesh.indices[index + 2] = (unsigned int)(base + 2);
        mesh.indices[index + 3] = (unsigned int)(base + 0);
        mesh.indices[index + 4] = (unsigned int)(base + 2);
        mesh.indices[index + 5] = (unsigned int)(base + 3);
    }
    return mesh;
}

SodiumMesh SodiumGenMeshSphere(float radius, int rings, int slices) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(radius > 0.0f) || !isfinite(radius) || rings < 2 || slices < 3) {
        return mesh;
    }
    const int64_t ringCount = (int64_t)rings + 1;
    const int64_t sliceCount = (int64_t)slices + 1;
    const int64_t vertexCount = ringCount * sliceCount;
    int64_t indexCount = 0;
    if (!sodium_mesh_index_count((int64_t)rings * slices, &indexCount)) {
        return mesh;
    }
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    for (int ring = 0; ring <= rings; ring++) {
        const float v = (float)ring / (float)rings;
        const float phi = v * SODIUM_PI;
        const float sinPhi = sinf(phi);
        const float cosPhi = cosf(phi);
        for (int slice = 0; slice <= slices; slice++) {
            const float u = (float)slice / (float)slices;
            const float theta = u * 2.0f * SODIUM_PI;
            const SodiumVec3 normal = {cosf(theta) * sinPhi, cosPhi, sinf(theta) * sinPhi};
            sodium_mesh_set(&mesh, ring * (slices + 1) + slice,
                            SodiumVec3Scale(normal, radius), normal, (SodiumVec2){u, v});
        }
    }
    int index = 0;
    for (int ring = 0; ring < rings; ring++) {
        for (int slice = 0; slice < slices; slice++) {
            const int a = ring * (slices + 1) + slice;
            const int b = (ring + 1) * (slices + 1) + slice;
            const int c = b + 1;
            const int d = a + 1;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)c;
            mesh.indices[index++] = (unsigned int)b;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)d;
            mesh.indices[index++] = (unsigned int)c;
        }
    }
    return mesh;
}

SodiumMesh SodiumGenMeshCylinder(float radius, float height, int slices) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(radius > 0.0f) || !(height > 0.0f) || !isfinite(radius) || !isfinite(height) ||
        slices < 3) {
        return mesh;
    }
    const int64_t sideVertices = (int64_t)2 * (slices + 1);
    const int64_t capVertices = (int64_t)2 * (slices + 2);
    const int64_t indexCount = (int64_t)slices * 12;
    if (!sodium_mesh_allocate(&mesh, sideVertices + capVertices, indexCount)) {
        return mesh;
    }
    const float halfHeight = height * 0.5f;
    for (int slice = 0; slice <= slices; slice++) {
        const float u = (float)slice / (float)slices;
        const float theta = u * 2.0f * SODIUM_PI;
        const SodiumVec3 normal = {cosf(theta), 0.0f, sinf(theta)};
        const SodiumVec3 top = {normal.x * radius, halfHeight, normal.z * radius};
        const SodiumVec3 bottom = {normal.x * radius, -halfHeight, normal.z * radius};
        sodium_mesh_set(&mesh, slice * 2, top, normal, (SodiumVec2){u, 0.0f});
        sodium_mesh_set(&mesh, slice * 2 + 1, bottom, normal, (SodiumVec2){u, 1.0f});
    }
    int index = 0;
    for (int slice = 0; slice < slices; slice++) {
        const int a = slice * 2;
        const int b = a + 1;
        const int c = a + 2;
        const int d = a + 3;
        mesh.indices[index++] = (unsigned int)a;
        mesh.indices[index++] = (unsigned int)c;
        mesh.indices[index++] = (unsigned int)d;
        mesh.indices[index++] = (unsigned int)a;
        mesh.indices[index++] = (unsigned int)d;
        mesh.indices[index++] = (unsigned int)b;
    }
    const int topCenter = (int)sideVertices;
    const int topRing = topCenter + 1;
    const int bottomCenter = topCenter + (slices + 2);
    const int bottomRing = bottomCenter + 1;
    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 down = {0.0f, -1.0f, 0.0f};
    sodium_mesh_set(&mesh, topCenter, (SodiumVec3){0.0f, halfHeight, 0.0f}, up,
                    (SodiumVec2){0.5f, 0.5f});
    sodium_mesh_set(&mesh, bottomCenter, (SodiumVec3){0.0f, -halfHeight, 0.0f}, down,
                    (SodiumVec2){0.5f, 0.5f});
    for (int slice = 0; slice <= slices; slice++) {
        const float u = (float)slice / (float)slices;
        const float theta = u * 2.0f * SODIUM_PI;
        const float x = cosf(theta) * radius;
        const float z = sinf(theta) * radius;
        sodium_mesh_set(&mesh, topRing + slice, (SodiumVec3){x, halfHeight, z}, up,
                        (SodiumVec2){0.5f + 0.5f * cosf(theta), 0.5f + 0.5f * sinf(theta)});
        sodium_mesh_set(&mesh, bottomRing + slice, (SodiumVec3){x, -halfHeight, z}, down,
                        (SodiumVec2){0.5f + 0.5f * cosf(theta), 0.5f + 0.5f * sinf(theta)});
    }
    for (int slice = 0; slice < slices; slice++) {
        mesh.indices[index++] = (unsigned int)topCenter;
        mesh.indices[index++] = (unsigned int)(topRing + slice + 1);
        mesh.indices[index++] = (unsigned int)(topRing + slice);
        mesh.indices[index++] = (unsigned int)bottomCenter;
        mesh.indices[index++] = (unsigned int)(bottomRing + slice);
        mesh.indices[index++] = (unsigned int)(bottomRing + slice + 1);
    }
    return mesh;
}

SodiumMesh SodiumGenMeshCone(float radius, float height, int slices) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(radius > 0.0f) || !(height > 0.0f) || !isfinite(radius) || !isfinite(height) ||
        slices < 3) {
        return mesh;
    }
    const int64_t vertexCount = (int64_t)slices * 4 + 2;
    const int64_t indexCount = (int64_t)slices * 6;
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    const SodiumVec3 apex = {0.0f, height, 0.0f};
    int vertex = 0;
    int index = 0;
    for (int slice = 0; slice < slices; slice++) {
        const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
        const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
        const SodiumVec3 a = {cosf(theta0) * radius, 0.0f, sinf(theta0) * radius};
        const SodiumVec3 b = {cosf(theta1) * radius, 0.0f, sinf(theta1) * radius};
        const SodiumVec3 normal =
            SodiumVec3Normalize(SodiumVec3Cross(SodiumVec3Subtract(apex, a),
                                                SodiumVec3Subtract(b, a)));
        sodium_mesh_set(&mesh, vertex++, a, normal, (SodiumVec2){(float)slice / (float)slices, 1.0f});
        sodium_mesh_set(&mesh, vertex++, b, normal,
                        (SodiumVec2){(float)(slice + 1) / (float)slices, 1.0f});
        sodium_mesh_set(&mesh, vertex++, apex, normal,
                        (SodiumVec2){(float)(2 * slice + 1) / (float)(2 * slices), 0.0f});
        mesh.indices[index++] = (unsigned int)(vertex - 3);
        mesh.indices[index++] = (unsigned int)(vertex - 1);
        mesh.indices[index++] = (unsigned int)(vertex - 2);
    }
    const int baseCenter = vertex;
    const SodiumVec3 down = {0.0f, -1.0f, 0.0f};
    sodium_mesh_set(&mesh, vertex++, (SodiumVec3){0.0f, 0.0f, 0.0f}, down,
                    (SodiumVec2){0.5f, 0.5f});
    const int baseRing = vertex;
    for (int slice = 0; slice <= slices; slice++) {
        const float theta = 2.0f * SODIUM_PI * (float)slice / (float)slices;
        const float x = cosf(theta) * radius;
        const float z = sinf(theta) * radius;
        sodium_mesh_set(&mesh, vertex++, (SodiumVec3){x, 0.0f, z}, down,
                        (SodiumVec2){0.5f + 0.5f * cosf(theta), 0.5f + 0.5f * sinf(theta)});
    }
    for (int slice = 0; slice < slices; slice++) {
        mesh.indices[index++] = (unsigned int)baseCenter;
        mesh.indices[index++] = (unsigned int)(baseRing + slice);
        mesh.indices[index++] = (unsigned int)(baseRing + slice + 1);
    }
    return mesh;
}

SodiumMesh SodiumGenMeshTorus(float radius, float size, int rings, int slices) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(radius > 0.0f) || !(size > 0.0f) || !isfinite(radius) || !isfinite(size) ||
        rings < 3 || slices < 3) {
        return mesh;
    }
    const int64_t ringCount = (int64_t)rings + 1;
    const int64_t sliceCount = (int64_t)slices + 1;
    const int64_t vertexCount = ringCount * sliceCount;
    int64_t indexCount = 0;
    if (!sodium_mesh_index_count((int64_t)rings * slices, &indexCount)) {
        return mesh;
    }
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    for (int ring = 0; ring <= rings; ring++) {
        const float u = (float)ring / (float)rings;
        const float theta = u * 2.0f * SODIUM_PI;
        for (int slice = 0; slice <= slices; slice++) {
            const float v = (float)slice / (float)slices;
            const float phi = v * 2.0f * SODIUM_PI;
            const float cosPhi = cosf(phi);
            const SodiumVec3 normal = {cosf(theta) * cosPhi, sinf(phi),
                                       sinf(theta) * cosPhi};
            const SodiumVec3 position = {
                (radius + size * cosPhi) * cosf(theta), size * sinf(phi),
                (radius + size * cosPhi) * sinf(theta)};
            sodium_mesh_set(&mesh, ring * (slices + 1) + slice, position, normal,
                            (SodiumVec2){u, v});
        }
    }
    int index = 0;
    for (int ring = 0; ring < rings; ring++) {
        for (int slice = 0; slice < slices; slice++) {
            const int a = ring * (slices + 1) + slice;
            const int b = (ring + 1) * (slices + 1) + slice;
            const int c = b + 1;
            const int d = a + 1;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)c;
            mesh.indices[index++] = (unsigned int)b;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)d;
            mesh.indices[index++] = (unsigned int)c;
        }
    }
    return mesh;
}

SodiumMesh SodiumGenMeshPlane(float width, float length, int resX, int resZ) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!(width > 0.0f) || !(length > 0.0f) || !isfinite(width) || !isfinite(length) ||
        resX < 1 || resZ < 1) {
        return mesh;
    }
    const int64_t xCount = (int64_t)resX + 1;
    const int64_t zCount = (int64_t)resZ + 1;
    const int64_t vertexCount = xCount * zCount;
    int64_t indexCount = 0;
    if (!sodium_mesh_index_count((int64_t)resX * resZ, &indexCount)) {
        return mesh;
    }
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    const SodiumVec3 normal = {0.0f, 1.0f, 0.0f};
    for (int z = 0; z <= resZ; z++) {
        const float v = (float)z / (float)resZ;
        for (int x = 0; x <= resX; x++) {
            const float u = (float)x / (float)resX;
            const SodiumVec3 position = {(u - 0.5f) * width, 0.0f, (v - 0.5f) * length};
            sodium_mesh_set(&mesh, z * (resX + 1) + x, position, normal, (SodiumVec2){u, v});
        }
    }
    int index = 0;
    for (int z = 0; z < resZ; z++) {
        for (int x = 0; x < resX; x++) {
            const int a = z * (resX + 1) + x;
            const int b = a + 1;
            const int c = a + resX + 2;
            const int d = a + resX + 1;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)c;
            mesh.indices[index++] = (unsigned int)b;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)d;
            mesh.indices[index++] = (unsigned int)c;
        }
    }
    return mesh;
}

static float sodium_heightmap_value(const SodiumImage* image, int x, int y) {
    const int px = x < 0 ? 0 : (x >= image->width ? image->width - 1 : x);
    const int py = y < 0 ? 0 : (y >= image->height ? image->height - 1 : y);
    const unsigned char* pixel = image->pixels + ((size_t)py * (size_t)image->width + (size_t)px) * 4;
    return (float)((unsigned int)pixel[0] + pixel[1] + pixel[2]) / (3.0f * 255.0f);
}

SodiumMesh SodiumGenMeshHeightmap(SodiumImage heightmap, SodiumVec3 size) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (heightmap.pixels == NULL || heightmap.width < 2 || heightmap.height < 2 ||
        !(size.x > 0.0f) || !(size.y > 0.0f) || !(size.z > 0.0f) || !isfinite(size.x) ||
        !isfinite(size.y) || !isfinite(size.z)) {
        return mesh;
    }
    const int width = heightmap.width;
    const int height = heightmap.height;
    const int64_t vertexCount = (int64_t)width * height;
    int64_t indexCount = 0;
    if (!sodium_mesh_index_count((int64_t)(width - 1) * (height - 1), &indexCount)) {
        return mesh;
    }
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    const float cellX = size.x / (float)(width - 1);
    const float cellZ = size.z / (float)(height - 1);
    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {
            const float h = sodium_heightmap_value(&heightmap, x, z);
            const SodiumVec3 position = {((float)x / (float)(width - 1) - 0.5f) * size.x,
                                         h * size.y,
                                         ((float)z / (float)(height - 1) - 0.5f) * size.z};
            const int left = x > 0 ? x - 1 : 0;
            const int right = x < width - 1 ? x + 1 : width - 1;
            const int back = z > 0 ? z - 1 : 0;
            const int front = z < height - 1 ? z + 1 : height - 1;
            const float leftHeight = sodium_heightmap_value(&heightmap, left, z);
            const float rightHeight = sodium_heightmap_value(&heightmap, right, z);
            const float backHeight = sodium_heightmap_value(&heightmap, x, back);
            const float frontHeight = sodium_heightmap_value(&heightmap, x, front);
            const float dx = (float)(right - left) * cellX;
            const float dz = (float)(front - back) * cellZ;
            const SodiumVec3 slope = {(rightHeight - leftHeight) / (dx > 0.0f ? dx : cellX), 1.0f,
                                      (frontHeight - backHeight) / (dz > 0.0f ? dz : cellZ)};
            SodiumVec3 normal = SodiumVec3Normalize(
                (SodiumVec3){-slope.x, slope.y, -slope.z});
            if (!(SodiumVec3Dot(normal, normal) > SODIUM_MIN_LENGTH)) {
                normal = (SodiumVec3){0.0f, 1.0f, 0.0f};
            }
            sodium_mesh_set(&mesh, z * width + x, position, normal,
                            (SodiumVec2){(float)x / (float)(width - 1),
                                         (float)z / (float)(height - 1)});
        }
    }
    int index = 0;
    for (int z = 0; z < height - 1; z++) {
        for (int x = 0; x < width - 1; x++) {
            const int a = z * width + x;
            const int b = a + 1;
            const int c = a + width + 1;
            const int d = a + width;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)c;
            mesh.indices[index++] = (unsigned int)b;
            mesh.indices[index++] = (unsigned int)a;
            mesh.indices[index++] = (unsigned int)d;
            mesh.indices[index++] = (unsigned int)c;
        }
    }
    return mesh;
}

static int sodium_cubicmap_filled(const SodiumImage* image, int x, int y) {
    if (x < 0 || y < 0 || x >= image->width || y >= image->height) {
        return 0;
    }
    const unsigned char* pixel =
        image->pixels + ((size_t)y * (size_t)image->width + (size_t)x) * 4u;
    return ((unsigned int)pixel[0] + pixel[1] + pixel[2]) / 3u >= 128u;
}

static void sodium_cubicmap_face(SodiumMesh* mesh, int* vertex, int* index,
                                 const SodiumVec3 corners[4], SodiumVec3 normal) {
    const SodiumVec2 uvs[4] = {{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}};
    const int base = *vertex;
    for (int corner = 0; corner < 4; corner++) {
        sodium_mesh_set(mesh, (*vertex)++, corners[corner], normal, uvs[corner]);
    }
    mesh->indices[(*index)++] = (unsigned int)base;
    mesh->indices[(*index)++] = (unsigned int)(base + 1);
    mesh->indices[(*index)++] = (unsigned int)(base + 2);
    mesh->indices[(*index)++] = (unsigned int)base;
    mesh->indices[(*index)++] = (unsigned int)(base + 2);
    mesh->indices[(*index)++] = (unsigned int)(base + 3);
}

SodiumMesh SodiumGenMeshCubicmap(SodiumImage cubicmap, SodiumVec3 cubeSize) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (!sodium_image_valid(&cubicmap) || !(cubeSize.x > 0.0f) || !(cubeSize.y > 0.0f) ||
        !(cubeSize.z > 0.0f) || !isfinite(cubeSize.x) || !isfinite(cubeSize.y) ||
        !isfinite(cubeSize.z)) {
        return mesh;
    }
    int64_t faceCount = 0;
    for (int y = 0; y < cubicmap.height; y++) {
        for (int x = 0; x < cubicmap.width; x++) {
            if (!sodium_cubicmap_filled(&cubicmap, x, y)) {
                continue;
            }
            faceCount++;
            if (!sodium_cubicmap_filled(&cubicmap, x + 1, y)) faceCount++;
            if (!sodium_cubicmap_filled(&cubicmap, x - 1, y)) faceCount++;
            if (!sodium_cubicmap_filled(&cubicmap, x, y + 1)) faceCount++;
            if (!sodium_cubicmap_filled(&cubicmap, x, y - 1)) faceCount++;
        }
    }
    if (faceCount == 0) {
        return mesh;
    }
    int64_t indexCount = 0;
    if (!sodium_mesh_index_count(faceCount, &indexCount)) {
        return mesh;
    }
    const int64_t vertexCount = faceCount * 4;
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    const float halfX = cubeSize.x * 0.5f;
    const float halfZ = cubeSize.z * 0.5f;
    const float top = cubeSize.y;
    int vertex = 0;
    int index = 0;
    for (int z = 0; z < cubicmap.height; z++) {
        for (int x = 0; x < cubicmap.width; x++) {
            if (!sodium_cubicmap_filled(&cubicmap, x, z)) {
                continue;
            }
            const float centerX = (float)x * cubeSize.x;
            const float centerZ = (float)z * cubeSize.z;
            const float left = centerX - halfX;
            const float right = centerX + halfX;
            const float back = centerZ - halfZ;
            const float front = centerZ + halfZ;
            {
                const SodiumVec3 corners[4] = {{left, top, front}, {right, top, front},
                                               {right, top, back}, {left, top, back}};
                sodium_cubicmap_face(&mesh, &vertex, &index, corners,
                                     (SodiumVec3){0.0f, 1.0f, 0.0f});
            }
            if (!sodium_cubicmap_filled(&cubicmap, x + 1, z)) {
                const SodiumVec3 corners[4] = {{right, 0.0f, front}, {right, 0.0f, back},
                                               {right, top, back}, {right, top, front}};
                sodium_cubicmap_face(&mesh, &vertex, &index, corners,
                                     (SodiumVec3){1.0f, 0.0f, 0.0f});
            }
            if (!sodium_cubicmap_filled(&cubicmap, x - 1, z)) {
                const SodiumVec3 corners[4] = {{left, 0.0f, back}, {left, 0.0f, front},
                                               {left, top, front}, {left, top, back}};
                sodium_cubicmap_face(&mesh, &vertex, &index, corners,
                                     (SodiumVec3){-1.0f, 0.0f, 0.0f});
            }
            if (!sodium_cubicmap_filled(&cubicmap, x, z + 1)) {
                const SodiumVec3 corners[4] = {{left, 0.0f, front}, {right, 0.0f, front},
                                               {right, top, front}, {left, top, front}};
                sodium_cubicmap_face(&mesh, &vertex, &index, corners,
                                     (SodiumVec3){0.0f, 0.0f, 1.0f});
            }
            if (!sodium_cubicmap_filled(&cubicmap, x, z - 1)) {
                const SodiumVec3 corners[4] = {{right, 0.0f, back}, {left, 0.0f, back},
                                               {left, top, back}, {right, top, back}};
                sodium_cubicmap_face(&mesh, &vertex, &index, corners,
                                     (SodiumVec3){0.0f, 0.0f, -1.0f});
            }
        }
    }
    return mesh;
}

SodiumMesh SodiumGenMeshPoly(int sides, float radius) {
    SodiumMesh mesh;
    memset(&mesh, 0, sizeof mesh);
    if (sides < 3 || !(radius > 0.0f) || !isfinite(radius)) {
        return mesh;
    }
    const int64_t vertexCount = (int64_t)sides + 1;
    const int64_t indexCount = (int64_t)sides * 3;
    if (!sodium_mesh_allocate(&mesh, vertexCount, indexCount)) {
        return mesh;
    }
    const SodiumVec3 normal = {0.0f, 0.0f, 1.0f};
    sodium_mesh_set(&mesh, 0, (SodiumVec3){0.0f, 0.0f, 0.0f}, normal,
                    (SodiumVec2){0.5f, 0.5f});
    for (int side = 0; side < sides; side++) {
        const float angle = (float)side / (float)sides * 2.0f * SODIUM_PI;
        const float x = cosf(angle);
        const float y = sinf(angle);
        sodium_mesh_set(&mesh, side + 1, (SodiumVec3){x * radius, y * radius, 0.0f}, normal,
                        (SodiumVec2){0.5f + 0.5f * x, 0.5f + 0.5f * y});
        const int index = side * 3;
        mesh.indices[index + 0] = 0;
        mesh.indices[index + 1] = (unsigned int)(side + 1);
        mesh.indices[index + 2] = (unsigned int)((side + 1) % sides + 1);
    }
    return mesh;
}

void SodiumUnloadMesh(SodiumMesh* mesh) {
    if (mesh == NULL) {
        return;
    }
    free(mesh->positions);
    free(mesh->normals);
    free(mesh->texcoords);
    free(mesh->tangents);
    free(mesh->indices);
    memset(mesh, 0, sizeof *mesh);
}

int SodiumGenMeshTangents(SodiumMesh* mesh) {
    if (mesh == NULL || mesh->vertexCount <= 0 || mesh->positions == NULL ||
        mesh->normals == NULL || mesh->texcoords == NULL || mesh->indexCount < 0 ||
        mesh->indexCount % 3 != 0 || (mesh->indexCount > 0 && mesh->indices == NULL)) {
        sodium_set_error("invalid mesh for tangents");
        return 0;
    }
    const int vertexCount = mesh->vertexCount;
    const int64_t triangleCount = mesh->indexCount > 0 ? mesh->indexCount / 3 : vertexCount / 3;
    if (mesh->indexCount == 0 && vertexCount % 3 != 0) {
        sodium_set_error("invalid mesh for tangents");
        return 0;
    }
    if ((size_t)vertexCount > SIZE_MAX / sizeof(SodiumVec3) ||
        (size_t)vertexCount > SIZE_MAX / sizeof(SodiumVec4)) {
        sodium_set_error("mesh is too large");
        return 0;
    }
    SodiumVec3* tangentSum = calloc((size_t)vertexCount, sizeof(SodiumVec3));
    SodiumVec3* bitangentSum = calloc((size_t)vertexCount, sizeof(SodiumVec3));
    SodiumVec4* tangents = malloc((size_t)vertexCount * sizeof(SodiumVec4));
    if (tangentSum == NULL || bitangentSum == NULL || tangents == NULL) {
        free(tangentSum);
        free(bitangentSum);
        free(tangents);
        sodium_set_error("out of memory");
        return 0;
    }
    for (int64_t triangle = 0; triangle < triangleCount; triangle++) {
        int i0;
        int i1;
        int i2;
        if (mesh->indexCount > 0) {
            i0 = (int)mesh->indices[triangle * 3 + 0];
            i1 = (int)mesh->indices[triangle * 3 + 1];
            i2 = (int)mesh->indices[triangle * 3 + 2];
        } else {
            i0 = (int)(triangle * 3 + 0);
            i1 = (int)(triangle * 3 + 1);
            i2 = (int)(triangle * 3 + 2);
        }
        if (i0 < 0 || i1 < 0 || i2 < 0 || i0 >= vertexCount || i1 >= vertexCount ||
            i2 >= vertexCount) {
            free(tangentSum);
            free(bitangentSum);
            free(tangents);
            sodium_set_error("mesh index is out of range");
            return 0;
        }
        const SodiumVec3 p0 = mesh->positions[i0];
        const SodiumVec3 p1 = mesh->positions[i1];
        const SodiumVec3 p2 = mesh->positions[i2];
        const SodiumVec2 uv0 = mesh->texcoords[i0];
        const SodiumVec2 uv1 = mesh->texcoords[i1];
        const SodiumVec2 uv2 = mesh->texcoords[i2];
        const SodiumVec3 edge1 = SodiumVec3Subtract(p1, p0);
        const SodiumVec3 edge2 = SodiumVec3Subtract(p2, p0);
        const SodiumVec2 delta1 = {uv1.x - uv0.x, uv1.y - uv0.y};
        const SodiumVec2 delta2 = {uv2.x - uv0.x, uv2.y - uv0.y};
        const float determinant = delta1.x * delta2.y - delta2.x * delta1.y;
        if (fabsf(determinant) < SODIUM_MIN_LENGTH) {
            continue;
        }
        const float inverse = 1.0f / determinant;
        const SodiumVec3 tangent = {
            (edge1.x * delta2.y - edge2.x * delta1.y) * inverse,
            (edge1.y * delta2.y - edge2.y * delta1.y) * inverse,
            (edge1.z * delta2.y - edge2.z * delta1.y) * inverse};
        const SodiumVec3 bitangent = {
            (edge2.x * delta1.x - edge1.x * delta2.x) * inverse,
            (edge2.y * delta1.x - edge1.y * delta2.x) * inverse,
            (edge2.z * delta1.x - edge1.z * delta2.x) * inverse};
        tangentSum[i0] = SodiumVec3Add(tangentSum[i0], tangent);
        tangentSum[i1] = SodiumVec3Add(tangentSum[i1], tangent);
        tangentSum[i2] = SodiumVec3Add(tangentSum[i2], tangent);
        bitangentSum[i0] = SodiumVec3Add(bitangentSum[i0], bitangent);
        bitangentSum[i1] = SodiumVec3Add(bitangentSum[i1], bitangent);
        bitangentSum[i2] = SodiumVec3Add(bitangentSum[i2], bitangent);
    }
    for (int index = 0; index < vertexCount; index++) {
        SodiumVec3 normal = SodiumVec3Normalize(mesh->normals[index]);
        if (!(SodiumVec3Dot(normal, normal) > SODIUM_MIN_LENGTH)) {
            normal = (SodiumVec3){0.0f, 1.0f, 0.0f};
        }
        SodiumVec3 tangent = tangentSum[index];
        const float projection = SodiumVec3Dot(normal, tangent);
        tangent = SodiumVec3Subtract(tangent, SodiumVec3Scale(normal, projection));
        tangent = SodiumVec3Normalize(tangent);
        if (!(SodiumVec3Dot(tangent, tangent) > SODIUM_MIN_LENGTH)) {
            tangent = SodiumVec3Perpendicular(normal);
        }
        const SodiumVec3 cross = SodiumVec3Cross(normal, tangent);
        const float sign = SodiumVec3Dot(cross, bitangentSum[index]) < 0.0f ? -1.0f : 1.0f;
        tangents[index] = (SodiumVec4){tangent.x, tangent.y, tangent.z, sign};
    }
    free(tangentSum);
    free(bitangentSum);
    free(mesh->tangents);
    mesh->tangents = tangents;
    return 1;
}

SodiumBoundingBox SodiumGetMeshBoundingBox(SodiumMesh mesh) {
    SodiumBoundingBox box = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    if (mesh.positions == NULL || mesh.vertexCount <= 0) {
        return box;
    }
    SodiumVec3 minimum = {INFINITY, INFINITY, INFINITY};
    SodiumVec3 maximum = {-INFINITY, -INFINITY, -INFINITY};
    int found = 0;
    for (int index = 0; index < mesh.vertexCount; index++) {
        const SodiumVec3 position = mesh.positions[index];
        if (!isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
            continue;
        }
        minimum = SodiumVec3Min(minimum, position);
        maximum = SodiumVec3Max(maximum, position);
        found = 1;
    }
    if (found) {
        box.min = minimum;
        box.max = maximum;
    }
    return box;
}

int SodiumExportMesh(SodiumMesh mesh, const char* fileName) {
    if (mesh.positions == NULL || mesh.vertexCount <= 0 || fileName == NULL) {
        sodium_set_error("invalid mesh export");
        return 0;
    }
    if (mesh.indexCount < 0 || mesh.indexCount % 3 != 0 ||
        (mesh.indexCount == 0 && mesh.vertexCount % 3 != 0) ||
        (mesh.indexCount > 0 && mesh.indices == NULL)) {
        sodium_set_error("invalid mesh export");
        return 0;
    }
    SDL_IOStream* stream = SDL_IOFromFile(fileName, "wb");
    if (stream == NULL) {
        sodium_set_sdl_error("SDL_IOFromFile");
        return 0;
    }
    SDL_IOprintf(stream, "# sodium mesh\n");
    for (int index = 0; index < mesh.vertexCount; index++) {
        const SodiumVec3 position = mesh.positions[index];
        SDL_IOprintf(stream, "v %g %g %g\n", position.x, position.y, position.z);
    }
    if (mesh.texcoords != NULL) {
        for (int index = 0; index < mesh.vertexCount; index++) {
            SDL_IOprintf(stream, "vt %g %g\n", mesh.texcoords[index].x,
                         mesh.texcoords[index].y);
        }
    }
    if (mesh.normals != NULL) {
        for (int index = 0; index < mesh.vertexCount; index++) {
            SDL_IOprintf(stream, "vn %g %g %g\n", mesh.normals[index].x,
                         mesh.normals[index].y, mesh.normals[index].z);
        }
    }
    const int triangleCount = mesh.indexCount > 0 ? mesh.indexCount / 3 : mesh.vertexCount / 3;
    for (int triangle = 0; triangle < triangleCount; triangle++) {
        unsigned int indices[3];
        for (int corner = 0; corner < 3; corner++) {
            indices[corner] = mesh.indexCount > 0
                                  ? mesh.indices[triangle * 3 + corner]
                                  : (unsigned int)(triangle * 3 + corner);
            if (indices[corner] >= (unsigned int)mesh.vertexCount) {
                SDL_CloseIO(stream);
                sodium_set_error("mesh index is out of range");
                return 0;
            }
        }
        if (mesh.normals != NULL && mesh.texcoords != NULL) {
            SDL_IOprintf(stream, "f %u/%u/%u %u/%u/%u %u/%u/%u\n", indices[0] + 1u,
                         indices[0] + 1u, indices[0] + 1u, indices[1] + 1u, indices[1] + 1u,
                         indices[1] + 1u, indices[2] + 1u, indices[2] + 1u, indices[2] + 1u);
        } else if (mesh.normals != NULL) {
            SDL_IOprintf(stream, "f %u//%u %u//%u %u//%u\n", indices[0] + 1u,
                         indices[0] + 1u, indices[1] + 1u, indices[1] + 1u, indices[2] + 1u,
                         indices[2] + 1u);
        } else if (mesh.texcoords != NULL) {
            SDL_IOprintf(stream, "f %u/%u %u/%u %u/%u\n", indices[0] + 1u, indices[0] + 1u,
                         indices[1] + 1u, indices[1] + 1u, indices[2] + 1u, indices[2] + 1u);
        } else {
            SDL_IOprintf(stream, "f %u %u %u\n", indices[0] + 1u, indices[1] + 1u,
                         indices[2] + 1u);
        }
    }
    const SDL_IOStatus status = SDL_GetIOStatus(stream);
    SDL_CloseIO(stream);
    if (status == SDL_IO_STATUS_ERROR) {
        sodium_set_error("mesh export write failed");
        return 0;
    }
    return 1;
}

static SodiumVec3 sodium_mesh_face_normal(SodiumVec3 a, SodiumVec3 b, SodiumVec3 c) {
    SodiumVec3 normal = SodiumVec3Cross(SodiumVec3Subtract(b, a), SodiumVec3Subtract(c, a));
    normal = SodiumVec3Normalize(normal);
    if (!(SodiumVec3Dot(normal, normal) > SODIUM_MIN_LENGTH)) {
        normal = (SodiumVec3){0.0f, 1.0f, 0.0f};
    }
    return normal;
}

static int sodium_mesh_build_vertices(const SodiumMesh* mesh, SodiumVertex3D** outVertices,
                                      uint32_t* outCount) {
    *outVertices = NULL;
    *outCount = 0;
    if (mesh == NULL || mesh->positions == NULL || mesh->vertexCount <= 0 ||
        mesh->indexCount < 0 || mesh->indexCount % 3 != 0) {
        sodium_set_error("invalid mesh");
        return 0;
    }
    if (mesh->indexCount == 0 && mesh->vertexCount % 3 != 0) {
        sodium_set_error("invalid mesh");
        return 0;
    }
    if (mesh->indexCount > 0 && mesh->indices == NULL) {
        sodium_set_error("invalid mesh");
        return 0;
    }
    const uint32_t total =
        mesh->indexCount > 0 ? (uint32_t)mesh->indexCount : (uint32_t)mesh->vertexCount;
    if (total > UINT32_MAX / sizeof(SodiumVertex3D)) {
        sodium_set_error("mesh is too large");
        return 0;
    }
    SodiumVertex3D* vertices = malloc((size_t)total * sizeof(SodiumVertex3D));
    if (vertices == NULL) {
        sodium_set_error("out of memory");
        return 0;
    }
    const uint32_t triangleCount = total / 3u;
    for (uint32_t triangle = 0; triangle < triangleCount; triangle++) {
        uint32_t source[3];
        for (uint32_t corner = 0; corner < 3; corner++) {
            const uint32_t offset = triangle * 3u + corner;
            if (mesh->indexCount > 0) {
                source[corner] = mesh->indices[offset];
            } else {
                source[corner] = offset;
            }
            if (source[corner] >= (uint32_t)mesh->vertexCount) {
                free(vertices);
                sodium_set_error("mesh index is out of range");
                return 0;
            }
        }
        const SodiumVec3 p0 = mesh->positions[source[0]];
        const SodiumVec3 p1 = mesh->positions[source[1]];
        const SodiumVec3 p2 = mesh->positions[source[2]];
        SodiumVec3 faceNormal = sodium_mesh_face_normal(p0, p1, p2);
        for (uint32_t corner = 0; corner < 3; corner++) {
            const uint32_t vertexIndex = triangle * 3u + corner;
            const uint32_t sourceIndex = source[corner];
            SodiumVec3 normal = faceNormal;
            if (mesh->normals != NULL) {
                normal = SodiumVec3Normalize(mesh->normals[sourceIndex]);
                if (!(SodiumVec3Dot(normal, normal) > SODIUM_MIN_LENGTH)) {
                    normal = faceNormal;
                }
            }
            SodiumVec2 texcoord = {0.0f, 0.0f};
            if (mesh->texcoords != NULL) {
                texcoord = mesh->texcoords[sourceIndex];
            }
            SodiumVec4 tangent = {0.0f, 0.0f, 0.0f, 0.0f};
            if (mesh->tangents != NULL) {
                tangent = mesh->tangents[sourceIndex];
            }
            SodiumVertex3D* target = &vertices[vertexIndex];
            target->x = mesh->positions[sourceIndex].x;
            target->y = mesh->positions[sourceIndex].y;
            target->z = mesh->positions[sourceIndex].z;
            target->nx = normal.x;
            target->ny = normal.y;
            target->nz = normal.z;
            target->unlit = 0.0f;
            target->u = texcoord.x;
            target->v = texcoord.y;
            target->r = 1.0f;
            target->g = 1.0f;
            target->b = 1.0f;
            target->a = 1.0f;
            target->tx = tangent.x;
            target->ty = tangent.y;
            target->tz = tangent.z;
            target->tw = tangent.w;
        }
    }
    *outVertices = vertices;
    *outCount = total;
    return 1;
}

SodiumModel SodiumLoadModelFromMesh(SodiumMesh mesh) {
    SodiumModel empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread()) {
        return empty;
    }
    SodiumVertex3D* vertices = NULL;
    uint32_t vertexCount = 0;
    if (!sodium_mesh_build_vertices(&mesh, &vertices, &vertexCount)) {
        return empty;
    }
    SodiumModelData parsed;
    memset(&parsed, 0, sizeof parsed);
    parsed.geometryVersion = 1;
    if (!sodium_model_add_mesh(&parsed, UINT32_MAX)) {
        free(vertices);
        return empty;
    }
    SodiumModelMesh* target = &parsed.meshes[0];
    target->vertices = vertices;
    target->vertexCount = vertexCount;
    target->vertexCapacity = vertexCount;
    uint32_t slot = 0;
    if (!sodium_acquire_model_slot(&slot)) {
        sodium_model_free(&parsed);
        return empty;
    }
    parsed.used = 1;
    ctx.models[slot] = parsed;
    SodiumModel model;
    model.id = slot + 1;
    return model;
}

int SodiumUploadMeshIndex(SodiumModel model, int mesh, SodiumMesh source) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return 0;
    }
    if (ctx.frameActive) {
        sodium_set_error("call SodiumUploadMeshIndex outside a frame");
        return 0;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || mesh < 0 || (uint32_t)mesh >= data->meshCount) {
        sodium_set_error("invalid model mesh");
        return 0;
    }
    SodiumVertex3D* vertices = NULL;
    uint32_t vertexCount = 0;
    if (!sodium_mesh_build_vertices(&source, &vertices, &vertexCount)) {
        return 0;
    }
    SodiumModelMesh* target = &data->meshes[mesh];
    const uint32_t material = target->material;
    const SodiumColor tint = target->tint;
    sodium_model_mesh_release(target);
    target->material = material;
    target->tint = tint;
    target->skin = UINT32_MAX;
    target->node = UINT32_MAX;
    target->vertices = vertices;
    target->vertexCount = vertexCount;
    target->vertexCapacity = vertexCount;
    data->geometryVersion++;
    return 1;
}

int SodiumUploadMesh(SodiumModel model, SodiumMesh mesh) {
    return SodiumUploadMeshIndex(model, 0, mesh);
}

SodiumModel SodiumLoadModel(const char* fileName) {
    SodiumModel empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || fileName == NULL || fileName[0] == '\0') {
        sodium_set_error("invalid model file");
        return empty;
    }
    SodiumModelData parsed;
    memset(&parsed, 0, sizeof parsed);
    parsed.geometryVersion = 1;
    const int isGltf = sodium_path_extension_is(fileName, "gltf") ||
                       sodium_path_extension_is(fileName, "glb");
    const int parsedOk = isGltf ? sodium_parse_gltf(fileName, &parsed)
                                : sodium_parse_obj(fileName, &parsed);
    if (!parsedOk) {
        return empty;
    }
    uint32_t slot = 0;
    if (!sodium_acquire_model_slot(&slot)) {
        sodium_model_free(&parsed);
        return empty;
    }
    parsed.used = 1;
    ctx.models[slot] = parsed;
    SodiumModel model;
    model.id = slot + 1;
    return model;
}

void SodiumUnloadModel(SodiumModel model) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data != NULL) {
        sodium_model_free(data);
    }
}

int SodiumIsModelReady(SodiumModel model) {
    return ctx.initialized && sodium_get_model(model) != NULL;
}

SodiumBoundingBox SodiumGetModelBoundingBox(SodiumModel model) {
    SodiumBoundingBox box = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL) {
        return box;
    }
    SodiumVec3 minimum = {INFINITY, INFINITY, INFINITY};
    SodiumVec3 maximum = {-INFINITY, -INFINITY, -INFINITY};
    int found = 0;
    for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
        const SodiumModelMesh* mesh = &data->meshes[meshIndex];
        const float* nodeMatrix =
            mesh->node < data->nodeCount ? data->nodes[mesh->node].global : NULL;
        for (uint32_t vertex = 0; vertex < mesh->vertexCount; vertex++) {
            const SodiumVertex3D* source = &mesh->vertices[vertex];
            SodiumVec3 point = {source->x, source->y, source->z};
            if (nodeMatrix != NULL) {
                point = sodium_gltf_transform_point(nodeMatrix, point);
            }
            if (!sodium_vec3_finite(point)) {
                continue;
            }
            minimum = SodiumVec3Min(minimum, point);
            maximum = SodiumVec3Max(maximum, point);
            found = 1;
        }
    }
    if (found) {
        box.min = minimum;
        box.max = maximum;
    }
    return box;
}

int SodiumRay3DModelHit(SodiumRay3D ray, SodiumModel model, float* distance) {
    if (distance != NULL) {
        *distance = 0.0f;
    }
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || !sodium_vec3_finite(ray.origin) ||
        !sodium_vec3_finite(ray.direction) ||
        SodiumVec3LengthSquared(ray.direction) <= SODIUM_MIN_LENGTH) {
        return 0;
    }
    float nearest = INFINITY;
    int hit = 0;
    for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
        const SodiumModelMesh* mesh = &data->meshes[meshIndex];
        const float* nodeMatrix =
            mesh->node < data->nodeCount ? data->nodes[mesh->node].global : NULL;
        for (uint32_t vertex = 0; vertex + 2 < mesh->vertexCount; vertex += 3) {
            SodiumVec3 points[3];
            for (int corner = 0; corner < 3; corner++) {
                const SodiumVertex3D* source = &mesh->vertices[vertex + (uint32_t)corner];
                points[corner] = (SodiumVec3){source->x, source->y, source->z};
                if (nodeMatrix != NULL) {
                    points[corner] = sodium_gltf_transform_point(nodeMatrix, points[corner]);
                }
            }
            float triangleDistance = 0.0f;
            if (SodiumRay3DTriangleHit(ray, points[0], points[1], points[2],
                                       &triangleDistance) &&
                triangleDistance < nearest) {
                nearest = triangleDistance;
                hit = 1;
            }
        }
    }
    if (hit && distance != NULL) {
        *distance = nearest;
    }
    return hit;
}

int SodiumGetModelMeshCount(SodiumModel model) {
    if (!ctx.initialized) {
        return 0;
    }
    const SodiumModelData* data = sodium_get_model(model);
    return data != NULL ? (int)data->meshCount : 0;
}

int SodiumGetModelSkinCount(SodiumModel model) {
    if (!ctx.initialized) {
        return 0;
    }
    const SodiumModelData* data = sodium_get_model(model);
    return data != NULL ? (int)data->skinCount : 0;
}

int SodiumGetModelJointCount(SodiumModel model, int skin) {
    if (!ctx.initialized || skin < 0) {
        return 0;
    }
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)skin >= data->skinCount) {
        return 0;
    }
    return (int)data->skins[skin].jointCount;
}

int SodiumGetModelMorphTargetCount(SodiumModel model, int mesh) {
    if (!ctx.initialized || mesh < 0) {
        return 0;
    }
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)mesh >= data->meshCount) {
        return 0;
    }
    return (int)data->meshes[mesh].morphTargetCount;
}

float SodiumGetModelMorphWeight(SodiumModel model, int mesh, int target) {
    if (!ctx.initialized || mesh < 0 || target < 0) {
        return 0.0f;
    }
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)mesh >= data->meshCount ||
        (uint32_t)target >= data->meshes[mesh].morphTargetCount) {
        return 0.0f;
    }
    return data->meshes[mesh].morphWeights[target];
}

int SodiumSetModelMorphWeight(SodiumModel model, int mesh, int target, float weight) {
    if (!ctx.initialized || !isfinite(weight) || mesh < 0 || target < 0) {
        return 0;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)mesh >= data->meshCount ||
        (uint32_t)target >= data->meshes[mesh].morphTargetCount) {
        return 0;
    }
    if (data->meshes[mesh].morphWeights[target] == weight) {
        return 1;
    }
    data->meshes[mesh].morphWeights[target] = weight;
    data->geometryVersion++;
    return 1;
}

static void sodium_animation_segment(const SodiumModelAnimationSampler* sampler, float time,
                                     uint32_t* low, uint32_t* high) {
    *low = 0;
    *high = sampler->keyCount - 1;
    while (*low + 1 < *high) {
        const uint32_t middle = (*low + *high) / 2;
        if (sampler->times[middle] <= time) {
            *low = middle;
        } else {
            *high = middle;
        }
    }
}

static void sodium_normalize_quaternion(float quaternion[4]) {
    const float length = sqrtf(quaternion[0] * quaternion[0] + quaternion[1] * quaternion[1] +
                               quaternion[2] * quaternion[2] + quaternion[3] * quaternion[3]);
    if (length > SODIUM_MIN_LENGTH) {
        for (uint32_t component = 0; component < 4; component++) {
            quaternion[component] /= length;
        }
    } else {
        quaternion[0] = 0.0f;
        quaternion[1] = 0.0f;
        quaternion[2] = 0.0f;
        quaternion[3] = 1.0f;
    }
}

static void sodium_model_animation_sample_cubic(const SodiumModelAnimationSampler* sampler,
                                                float time, int rotation, float* out) {
    const uint32_t last = sampler->keyCount - 1;
    const uint32_t components = sampler->components;
    if (time <= sampler->times[0]) {
        memcpy(out, sampler->values + components, components * sizeof(float));
        return;
    }
    if (time >= sampler->times[last]) {
        memcpy(out, sampler->values + ((size_t)last * 3u + 1u) * components,
               components * sizeof(float));
        return;
    }
    uint32_t low = 0;
    uint32_t high = last;
    sodium_animation_segment(sampler, time, &low, &high);
    const float duration = sampler->times[high] - sampler->times[low];
    if (duration <= 0.0f) {
        memcpy(out, sampler->values + ((size_t)low * 3u + 1u) * components,
               components * sizeof(float));
        return;
    }
    float amount = (time - sampler->times[low]) / duration;
    if (amount < 0.0f) {
        amount = 0.0f;
    }
    if (amount > 1.0f) {
        amount = 1.0f;
    }
    const float squared = amount * amount;
    const float cubed = squared * amount;
    const float h00 = 2.0f * cubed - 3.0f * squared + 1.0f;
    const float h10 = cubed - 2.0f * squared + amount;
    const float h01 = -2.0f * cubed + 3.0f * squared;
    const float h11 = cubed - squared;
    const float* firstValue = sampler->values + ((size_t)low * 3u + 1u) * components;
    const float* firstTangent = sampler->values + ((size_t)low * 3u + 2u) * components;
    const float* secondValue = sampler->values + ((size_t)high * 3u + 1u) * components;
    const float* secondTangent = sampler->values + (size_t)high * 3u * components;
    for (uint32_t component = 0; component < components; component++) {
        out[component] = h00 * firstValue[component] +
                         h10 * duration * firstTangent[component] +
                         h01 * secondValue[component] +
                         h11 * duration * secondTangent[component];
    }
    if (rotation && components == 4u) {
        sodium_normalize_quaternion(out);
    }
}

static void sodium_model_animation_sample(const SodiumModelAnimationSampler* sampler,
                                          float time, int rotation, float* out) {
    if (sampler->keyCount == 0) {
        return;
    }
    if (sampler->interpolation == 2) {
        sodium_model_animation_sample_cubic(sampler, time, rotation, out);
        return;
    }
    const uint32_t last = sampler->keyCount - 1;
    if (time <= sampler->times[0]) {
        memcpy(out, sampler->values, sampler->components * sizeof(float));
        return;
    }
    if (time >= sampler->times[last]) {
        memcpy(out, sampler->values + (size_t)last * sampler->components,
               sampler->components * sizeof(float));
        return;
    }
    uint32_t low = 0;
    uint32_t high = last;
    sodium_animation_segment(sampler, time, &low, &high);
    const float* first = sampler->values + (size_t)low * sampler->components;
    const float* second = sampler->values + (size_t)high * sampler->components;
    const float duration = sampler->times[high] - sampler->times[low];
    if (sampler->interpolation == 1 || duration <= 0.0f) {
        memcpy(out, first, sampler->components * sizeof(float));
        return;
    }
    float amount = (time - sampler->times[low]) / duration;
    if (amount < 0.0f) {
        amount = 0.0f;
    }
    if (amount > 1.0f) {
        amount = 1.0f;
    }
    if (!rotation || sampler->components != 4u) {
        for (uint32_t component = 0; component < sampler->components; component++) {
            out[component] = first[component] + (second[component] - first[component]) * amount;
        }
        return;
    }

    float q0[4];
    float q1[4];
    memcpy(q0, first, sizeof q0);
    memcpy(q1, second, sizeof q1);
    float dot = q0[0] * q1[0] + q0[1] * q1[1] + q0[2] * q1[2] + q0[3] * q1[3];
    if (dot < 0.0f) {
        for (uint32_t component = 0; component < 4; component++) {
            q1[component] = -q1[component];
        }
        dot = -dot;
    }
    if (dot > 0.9995f) {
        for (uint32_t component = 0; component < 4; component++) {
            out[component] = q0[component] + (q1[component] - q0[component]) * amount;
        }
    } else {
        const float theta = acosf(dot);
        const float sine = sinf(theta);
        const float weight0 = sinf((1.0f - amount) * theta) / sine;
        const float weight1 = sinf(amount * theta) / sine;
        for (uint32_t component = 0; component < 4; component++) {
            out[component] = q0[component] * weight0 + q1[component] * weight1;
        }
    }
    sodium_normalize_quaternion(out);
}

static void sodium_model_animation_sample_weights(
    const SodiumModelAnimationSampler* sampler, float time, float* out) {
    if (sampler->keyCount == 0) {
        return;
    }
    const uint32_t components = sampler->components;
    const uint32_t last = sampler->keyCount - 1;
    if (time <= sampler->times[0]) {
        memcpy(out, sampler->values, components * sizeof(float));
        return;
    }
    if (time >= sampler->times[last]) {
        memcpy(out, sampler->values + (size_t)last * components,
               components * sizeof(float));
        return;
    }
    uint32_t low = 0;
    uint32_t high = last;
    sodium_animation_segment(sampler, time, &low, &high);
    const float* first = sampler->values + (size_t)low * components;
    const float* second = sampler->values + (size_t)high * components;
    const float duration = sampler->times[high] - sampler->times[low];
    if (sampler->interpolation == 1 || duration <= 0.0f) {
        memcpy(out, first, components * sizeof(float));
        return;
    }
    float amount = (time - sampler->times[low]) / duration;
    if (amount < 0.0f) {
        amount = 0.0f;
    }
    if (amount > 1.0f) {
        amount = 1.0f;
    }
    for (uint32_t component = 0; component < components; component++) {
        out[component] =
            first[component] + (second[component] - first[component]) * amount;
    }
}

int SodiumGetModelAnimationCount(SodiumModel model) {
    if (!ctx.initialized) {
        return 0;
    }
    const SodiumModelData* data = sodium_get_model(model);
    return data != NULL ? (int)data->animationCount : 0;
}

float SodiumGetModelClipLength(SodiumModel model, int animation) {
    if (!ctx.initialized || animation < 0) {
        return 0.0f;
    }
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)animation >= data->animationCount) {
        return 0.0f;
    }
    return data->animations[animation].length;
}

int SodiumUpdateModelAnimation(SodiumModel model, int animation, float time) {
    if (!ctx.initialized || animation < 0 || !isfinite(time)) {
        return 0;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)animation >= data->animationCount) {
        return 0;
    }
    const SodiumModelAnimationClip* clip = &data->animations[animation];
    if (data->animationClip == animation && data->animationTime == time) {
        return 1;
    }
    for (uint32_t index = 0; index < data->nodeCount; index++) {
        SodiumModelNode* node = &data->nodes[index];
        memcpy(node->translation, node->restTranslation, sizeof node->translation);
        memcpy(node->rotation, node->restRotation, sizeof node->rotation);
        memcpy(node->scale, node->restScale, sizeof node->scale);
    }
    for (uint32_t channelIndex = 0; channelIndex < clip->channelCount; channelIndex++) {
        const SodiumModelAnimationChannel* channel = &clip->channels[channelIndex];
        const SodiumModelAnimationSampler* sampler = &clip->samplers[channel->sampler];
        if (channel->path == 3) {
            float weights[SODIUM_MAX_MORPH_TARGETS] = {0.0f};
            const uint32_t weightCount = sampler->components;
            if (weightCount > SODIUM_MAX_MORPH_TARGETS) {
                continue;
            }
            sodium_model_animation_sample_weights(sampler, time, weights);
            for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
                SodiumModelMesh* mesh = &data->meshes[meshIndex];
                if (mesh->node != channel->node) {
                    continue;
                }
                const uint32_t targetCount =
                    mesh->morphTargetCount < weightCount ? mesh->morphTargetCount : weightCount;
                for (uint32_t target = 0; target < targetCount; target++) {
                    mesh->morphWeights[target] = weights[target];
                }
            }
            continue;
        }
        float value[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        sodium_model_animation_sample(sampler, time, channel->path == 1, value);
        SodiumModelNode* node = &data->nodes[channel->node];
        if (channel->path == 0) {
            memcpy(node->translation, value, sizeof node->translation);
        } else if (channel->path == 1) {
            memcpy(node->rotation, value, sizeof node->rotation);
        } else if (channel->path == 2) {
            memcpy(node->scale, value, sizeof node->scale);
        }
    }
    if (!sodium_model_build_pose(data)) {
        return 0;
    }
    data->animationClip = animation;
    data->animationTime = time;
    data->geometryVersion++;
    return 1;
}

void SodiumResetModelAnimation(SodiumModel model) {
    if (!ctx.initialized) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data != NULL) {
        (void)sodium_model_reset_pose(data);
        data->geometryVersion++;
    }
}


void SodiumSetModelMeshTint(SodiumModel model, int mesh, SodiumColor tint) {
    if (!ctx.initialized || mesh < 0) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)mesh >= data->meshCount) {
        return;
    }
    const SodiumColor current = data->meshes[mesh].tint;
    if (current.r == tint.r && current.g == tint.g && current.b == tint.b &&
        current.a == tint.a) {
        return;
    }
    data->meshes[mesh].tint = tint;
    data->geometryVersion++;
}

void SodiumSetModelMeshSpecular(SodiumModel model, int mesh, SodiumColor specular,
                                float shininess) {
    if (!ctx.initialized || mesh < 0 || !isfinite(shininess) || shininess <= 0.0f) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || (uint32_t)mesh >= data->meshCount) {
        return;
    }
    const uint32_t materialIndex = data->meshes[mesh].material;
    if (materialIndex >= data->materialCount) {
        return;
    }
    if (shininess < 1.0f) {
        shininess = 1.0f;
    }
    if (shininess > SODIUM_MAX_SHININESS) {
        shininess = SODIUM_MAX_SHININESS;
    }
    data->materials[materialIndex].specular = specular;
    data->materials[materialIndex].shininess = shininess;
}

SodiumMaterial SodiumLoadMaterialDefault(void) {
    const SodiumMaterial material = {{0}, {0}, {255, 255, 255, 255}, {0, 0, 0, 255},
                                     SODIUM_DEFAULT_SHININESS, 1.0f};
    return material;
}

int SodiumGetModelMaterialCount(SodiumModel model) {
    const SodiumModelData* data = sodium_get_model(model);
    return data != NULL ? (int)data->materialCount : 0;
}

SodiumMaterial SodiumGetModelMaterial(SodiumModel model, int material) {
    const SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || material < 0 || (uint32_t)material >= data->materialCount) {
        return SodiumLoadMaterialDefault();
    }
    const SodiumModelMaterial* source = &data->materials[material];
    SodiumMaterial value;
    value.texture = source->texture;
    value.normalTexture = source->normalTexture;
    value.diffuse = source->diffuse;
    value.specular = source->specular;
    value.shininess = source->shininess;
    value.normalScale = source->normalScale;
    return value;
}

static float sodium_material_shininess(float shininess) {
    if (!isfinite(shininess) || shininess <= 0.0f) {
        return SODIUM_DEFAULT_SHININESS;
    }
    return shininess > SODIUM_MAX_SHININESS ? SODIUM_MAX_SHININESS : shininess;
}

static float sodium_material_normal_scale(float normalScale) {
    return isfinite(normalScale) && normalScale >= 0.0f ? normalScale : 1.0f;
}

int SodiumAddModelMaterial(SodiumModel model, SodiumMaterial material) {
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL) {
        return -1;
    }
    const uint32_t slot = data->materialCount;
    if (!sodium_reserve((void**)&data->materials, &data->materialCapacity, slot + 1,
                        sizeof(SodiumModelMaterial))) {
        return -1;
    }
    SodiumModelMaterial* target = &data->materials[slot];
    memset(target, 0, sizeof *target);
    target->texture = material.texture;
    target->normalTexture = material.normalTexture;
    target->diffuse = material.diffuse;
    target->specular = material.specular;
    target->shininess = sodium_material_shininess(material.shininess);
    target->normalScale = sodium_material_normal_scale(material.normalScale);
    data->materialCount = slot + 1;
    return (int)slot;
}

static void sodium_model_release_material_texture(SodiumModelData* data, uint32_t index,
                                                  SodiumTexture texture) {
    if (texture.id == 0) {
        return;
    }
    for (uint32_t other = 0; other < data->materialCount; other++) {
        if (other == index) {
            continue;
        }
        if (data->materials[other].texture.id == texture.id ||
            data->materials[other].normalTexture.id == texture.id) {
            return;
        }
    }
    if (ctx.frameActive) {
        SodiumUnloadTexture(texture);
    } else if (ctx.initialized) {
        sodium_destroy_texture(texture.id - 1u);
    }
}

int SodiumSetModelMaterial(SodiumModel model, int material, SodiumMaterial value) {
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || material < 0 || (uint32_t)material >= data->materialCount) {
        return 0;
    }
    SodiumModelMaterial* target = &data->materials[material];
    if (target->ownsTexture) {
        if (value.texture.id != target->texture.id && value.normalTexture.id != target->texture.id) {
            sodium_model_release_material_texture(data, (uint32_t)material, target->texture);
        }
        target->ownsTexture = 0;
    }
    if (target->ownsNormalTexture) {
        if (value.normalTexture.id != target->normalTexture.id &&
            value.texture.id != target->normalTexture.id) {
            sodium_model_release_material_texture(data, (uint32_t)material, target->normalTexture);
        }
        target->ownsNormalTexture = 0;
    }
    target->texture = value.texture;
    target->normalTexture = value.normalTexture;
    target->diffuse = value.diffuse;
    target->specular = value.specular;
    target->shininess = sodium_material_shininess(value.shininess);
    target->normalScale = sodium_material_normal_scale(value.normalScale);
    data->geometryVersion++;
    return 1;
}

int SodiumSetModelMeshMaterial(SodiumModel model, int mesh, int material) {
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || mesh < 0 || (uint32_t)mesh >= data->meshCount || material < 0 ||
        (uint32_t)material >= data->materialCount) {
        return 0;
    }
    data->meshes[mesh].material = (uint32_t)material;
    data->geometryVersion++;
    return 1;
}

static SodiumVec3 sodium_mat3_apply(const float matrix[9], SodiumVec3 vector) {
    const SodiumVec3 result = {
        matrix[0] * vector.x + matrix[1] * vector.y + matrix[2] * vector.z,
        matrix[3] * vector.x + matrix[4] * vector.y + matrix[5] * vector.z,
        matrix[6] * vector.x + matrix[7] * vector.y + matrix[8] * vector.z};
    return result;
}

static void sodium_mat3_multiply(const float a[9], const float b[9], float out[9]) {
    for (uint32_t row = 0; row < 3; row++) {
        for (uint32_t column = 0; column < 3; column++) {
            float sum = 0.0f;
            for (uint32_t index = 0; index < 3; index++) {
                sum += a[row * 3 + index] * b[index * 3 + column];
            }
            out[row * 3 + column] = sum;
        }
    }
}

static void sodium_rotation3d(SodiumVec3 axis, float angle, float out[9]) {
    out[0] = 1.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    out[3] = 0.0f;
    out[4] = 1.0f;
    out[5] = 0.0f;
    out[6] = 0.0f;
    out[7] = 0.0f;
    out[8] = 1.0f;
    const float axisLength = sqrtf(SodiumVec3Dot(axis, axis));
    if (axisLength <= SODIUM_MIN_LENGTH || angle == 0.0f) {
        return;
    }
    const SodiumVec3 normalized = SodiumVec3Scale(axis, 1.0f / axisLength);
    const float radians = angle * SODIUM_DEGREES_TO_RADIANS;
    const float cosine = cosf(radians);
    const float sine = sinf(radians);
    const float oneMinusCosine = 1.0f - cosine;
    const float x = normalized.x;
    const float y = normalized.y;
    const float z = normalized.z;
    out[0] = oneMinusCosine * x * x + cosine;
    out[1] = oneMinusCosine * x * y - sine * z;
    out[2] = oneMinusCosine * x * z + sine * y;
    out[3] = oneMinusCosine * x * y + sine * z;
    out[4] = oneMinusCosine * y * y + cosine;
    out[5] = oneMinusCosine * y * z - sine * x;
    out[6] = oneMinusCosine * x * z - sine * y;
    out[7] = oneMinusCosine * y * z + sine * x;
    out[8] = oneMinusCosine * z * z + cosine;
}

static void sodium_mesh_material_state(const SodiumModelData* data,
                                       const SodiumModelMesh* mesh, uint32_t* textureId,
                                       uint32_t* normalTextureId, float* normalScale,
                                       float specular[3], float* shininess) {
    const SodiumModelMaterial* material = NULL;
    if (mesh->material < data->materialCount) {
        material = &data->materials[mesh->material];
    }
    *textureId = SODIUM_WHITE_TEXTURE_ID;
    *normalTextureId = SODIUM_WHITE_TEXTURE_ID;
    *normalScale = 0.0f;
    specular[0] = 0.0f;
    specular[1] = 0.0f;
    specular[2] = 0.0f;
    *shininess = SODIUM_DEFAULT_SHININESS;
    if (material != NULL) {
        if (material->texture.id != 0) {
            *textureId = sodium_texture3d_id(material->texture);
        }
        if (material->normalTexture.id != 0 && material->normalScale != 0.0f) {
            *normalTextureId = sodium_texture3d_id(material->normalTexture);
            *normalScale = material->normalScale;
        }
        specular[0] = sodium_srgb_table[material->specular.r];
        specular[1] = sodium_srgb_table[material->specular.g];
        specular[2] = sodium_srgb_table[material->specular.b];
        if (material->shininess > 0.0f) {
            *shininess = material->shininess;
        }
    }
}

static void sodium_mesh_material_color(const SodiumModelData* data,
                                       const SodiumModelMesh* mesh, SodiumColor* color) {
    if (mesh->material < data->materialCount) {
        const SodiumModelMaterial* material = &data->materials[mesh->material];
        color->r = (unsigned char)((unsigned int)material->diffuse.r * mesh->tint.r / 255u);
        color->g = (unsigned char)((unsigned int)material->diffuse.g * mesh->tint.g / 255u);
        color->b = (unsigned char)((unsigned int)material->diffuse.b * mesh->tint.b / 255u);
        color->a = (unsigned char)((unsigned int)material->diffuse.a * mesh->tint.a / 255u);
        return;
    }
    *color = mesh->tint;
}

static void sodium_fill_mesh_vertices(const SodiumModelData* data, const SodiumModelMesh* mesh,
                                      SodiumVertex3D* vertices, SodiumVec3 position,
                                      const float rotation[9], float scale, SodiumColor tint,
                                      int applyTransform) {
    SodiumColor base;
    sodium_mesh_material_color(data, mesh, &base);
    const SodiumColor combined = {
        (unsigned char)((unsigned int)base.r * tint.r / 255u),
        (unsigned char)((unsigned int)base.g * tint.g / 255u),
        (unsigned char)((unsigned int)base.b * tint.b / 255u),
        (unsigned char)((unsigned int)base.a * tint.a / 255u)};
    const float red = sodium_srgb_table[combined.r];
    const float green = sodium_srgb_table[combined.g];
    const float blue = sodium_srgb_table[combined.b];
    const float alpha = (float)combined.a / SODIUM_COLOR_SCALE;
    const float normalSign = applyTransform && scale < 0.0f ? -1.0f : 1.0f;
    const SodiumModelSkin* skin = NULL;
    if (mesh->skin < data->skinCount) {
        skin = &data->skins[mesh->skin];
    }
    const int skinnedMesh = skin != NULL && mesh->jointIndices != NULL &&
                             mesh->jointWeights != NULL && skin->jointMatrices != NULL;
    const float* nodeMatrix =
        !skinnedMesh && mesh->node < data->nodeCount ? data->nodes[mesh->node].global : NULL;
    if (nodeMatrix != NULL && sodium_mat4_is_identity(nodeMatrix)) {
        nodeMatrix = NULL;
    }
    int rotate = 0;
    if (applyTransform) {
        for (uint32_t index = 0; index < 9; index++) {
            const float expected = (index % 4u == 0u) ? 1.0f : 0.0f;
            if (rotation[index] != expected) {
                rotate = 1;
                break;
            }
        }
    }
    for (uint32_t index = 0; index < mesh->vertexCount; index++) {
        const SodiumVertex3D* source = &mesh->vertices[index];
        SodiumVertex3D* target = &vertices[index];
        SodiumVec3 localPoint = {source->x, source->y, source->z};
        SodiumVec3 localNormal = {source->nx, source->ny, source->nz};
        SodiumVec3 localTangent = {source->tx, source->ty, source->tz};
        float tangentSign = source->tw;
        if (mesh->morphTargetCount > 0) {
            const float* delta = mesh->morphDeltas + (size_t)index * mesh->morphTargetCount * 6u;
            for (uint32_t targetIndex = 0; targetIndex < mesh->morphTargetCount; targetIndex++) {
                const float weight = mesh->morphWeights[targetIndex];
                if (weight == 0.0f) {
                    continue;
                }
                localPoint.x += delta[0] * weight;
                localPoint.y += delta[1] * weight;
                localPoint.z += delta[2] * weight;
                localNormal.x += delta[3] * weight;
                localNormal.y += delta[4] * weight;
                localNormal.z += delta[5] * weight;
                delta += 6u;
            }
            localNormal = SodiumVec3Normalize(localNormal);
        }
        if (skinnedMesh) {
            float blended[16] = {0};
            float weightSum = 0.0f;
            for (uint32_t influence = 0; influence < 4; influence++) {
                const float weight = mesh->jointWeights[index * 4u + influence];
                const uint32_t joint = mesh->jointIndices[index * 4u + influence];
                if (weight <= 0.0f || joint >= skin->jointCount) {
                    continue;
                }
                const float* jointMatrix = skin->jointMatrices + (size_t)joint * 16u;
                for (uint32_t component = 0; component < 16; component++) {
                    blended[component] += weight * jointMatrix[component];
                }
                weightSum += weight;
            }
            if (weightSum > SODIUM_MIN_LENGTH) {
                const float inverse = 1.0f / weightSum;
                for (uint32_t component = 0; component < 16; component++) {
                    blended[component] *= inverse;
                }
                const SodiumVec3 skinnedPoint = {
                    blended[0] * localPoint.x + blended[4] * localPoint.y +
                        blended[8] * localPoint.z + blended[12],
                    blended[1] * localPoint.x + blended[5] * localPoint.y +
                        blended[9] * localPoint.z + blended[13],
                    blended[2] * localPoint.x + blended[6] * localPoint.y +
                        blended[10] * localPoint.z + blended[14]};
                const SodiumVec3 skinnedNormal = {
                    blended[0] * localNormal.x + blended[4] * localNormal.y +
                        blended[8] * localNormal.z,
                    blended[1] * localNormal.x + blended[5] * localNormal.y +
                        blended[9] * localNormal.z,
                    blended[2] * localNormal.x + blended[6] * localNormal.y +
                        blended[10] * localNormal.z};
                const SodiumVec3 skinnedTangent = {
                    blended[0] * localTangent.x + blended[4] * localTangent.y +
                        blended[8] * localTangent.z,
                    blended[1] * localTangent.x + blended[5] * localTangent.y +
                        blended[9] * localTangent.z,
                    blended[2] * localTangent.x + blended[6] * localTangent.y +
                        blended[10] * localTangent.z};
                if (sodium_mat4_det3(blended) < 0.0f) {
                    tangentSign = -tangentSign;
                }
                localPoint = skinnedPoint;
                localNormal = SodiumVec3Normalize(skinnedNormal);
                localTangent = SodiumVec3Normalize(skinnedTangent);
            }
        }
        if (nodeMatrix != NULL) {
            const SodiumVec3 transformedTangent = {
                nodeMatrix[0] * localTangent.x + nodeMatrix[4] * localTangent.y +
                    nodeMatrix[8] * localTangent.z,
                nodeMatrix[1] * localTangent.x + nodeMatrix[5] * localTangent.y +
                    nodeMatrix[9] * localTangent.z,
                nodeMatrix[2] * localTangent.x + nodeMatrix[6] * localTangent.y +
                    nodeMatrix[10] * localTangent.z};
            if (sodium_mat4_det3(nodeMatrix) < 0.0f) {
                tangentSign = -tangentSign;
            }
            localPoint = sodium_gltf_transform_point(nodeMatrix, localPoint);
            localNormal = sodium_gltf_transform_normal(nodeMatrix, localNormal);
            localTangent = SodiumVec3Normalize(transformedTangent);
        }
        const SodiumVec3 point =
            !applyTransform ? localPoint
                            : (rotate ? sodium_mat3_apply(rotation, localPoint) : localPoint);
        const SodiumVec3 normal =
            !applyTransform ? localNormal
                            : (rotate ? sodium_mat3_apply(rotation, localNormal) : localNormal);
        const SodiumVec3 tangent =
            !applyTransform ? localTangent
                            : (rotate ? sodium_mat3_apply(rotation, localTangent)
                                      : localTangent);
        target->x = applyTransform ? position.x + point.x * scale : point.x;
        target->y = applyTransform ? position.y + point.y * scale : point.y;
        target->z = applyTransform ? position.z + point.z * scale : point.z;
        target->nx = normal.x * normalSign;
        target->ny = normal.y * normalSign;
        target->nz = normal.z * normalSign;
        target->unlit = 0.0f;
        target->u = source->u;
        target->v = source->v;
        target->r = red;
        target->g = green;
        target->b = blue;
        target->a = alpha;
        target->tx = tangent.x * normalSign;
        target->ty = tangent.y * normalSign;
        target->tz = tangent.z * normalSign;
        target->tw = tangentSign * normalSign;
    }
}

static int sodium_emit_model_mesh(const SodiumModelData* data, const SodiumModelMesh* mesh,
                                  SodiumVec3 position, const float rotation[9], float scale,
                                  SodiumColor tint, int instanced, uint32_t firstInstance,
                                  uint32_t instanceCount) {
    if (mesh->vertexCount == 0) {
        return 1;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    uint32_t normalTextureId = SODIUM_WHITE_TEXTURE_ID;
    float normalScale = 0.0f;
    float specular[3] = {0.0f, 0.0f, 0.0f};
    float shininess = SODIUM_DEFAULT_SHININESS;
    sodium_mesh_material_state(data, mesh, &textureId, &normalTextureId, &normalScale, specular,
                               &shininess);
    SodiumVertex3D* vertices;
    if (instanced) {
        vertices = sodium_allocate_vertices3D_instanced(
            mesh->vertexCount, SODIUM_RANGE_3D_TRIANGLES, textureId, normalTextureId,
            normalScale, specular, shininess, firstInstance, instanceCount);
    } else {
        vertices = sodium_allocate_vertices3D_instanced(
            mesh->vertexCount, SODIUM_RANGE_3D_TRIANGLES, textureId, normalTextureId,
            normalScale, specular, shininess, 0, 1);
    }
    if (vertices == NULL) {
        return 0;
    }
    sodium_fill_mesh_vertices(data, mesh, vertices, position, rotation, scale, tint,
                              !instanced);
    return 1;
}

static void sodium_instance_color(SodiumColor tint, float out[4]) {
    out[0] = sodium_srgb_table[tint.r];
    out[1] = sodium_srgb_table[tint.g];
    out[2] = sodium_srgb_table[tint.b];
    out[3] = (float)tint.a / SODIUM_COLOR_SCALE;
}

static void sodium_instance_matrix(SodiumVec3 position, const float rotation[9], float scale,
                                   float out[16]) {
    out[0] = rotation[0] * scale;
    out[1] = rotation[3] * scale;
    out[2] = rotation[6] * scale;
    out[3] = 0.0f;
    out[4] = rotation[1] * scale;
    out[5] = rotation[4] * scale;
    out[6] = rotation[7] * scale;
    out[7] = 0.0f;
    out[8] = rotation[2] * scale;
    out[9] = rotation[5] * scale;
    out[10] = rotation[8] * scale;
    out[11] = 0.0f;
    out[12] = position.x;
    out[13] = position.y;
    out[14] = position.z;
    out[15] = 1.0f;
}

static int sodium_append_instances(const SodiumInstanceData* instances, uint32_t count,
                                   uint32_t* first) {
    if (count == 0) {
        *first = ctx.instanceCount;
        return 1;
    }
    if ((uint64_t)ctx.instanceCount + count > UINT32_MAX) {
        return 0;
    }
    if (!sodium_reserve_instances(ctx.instanceCount + count)) {
        return 0;
    }
    *first = ctx.instanceCount;
    memcpy((SodiumInstanceData*)ctx.instanceMapped[ctx.currentFrame] + *first, instances,
           (size_t)count * sizeof(SodiumInstanceData));
    ctx.instanceCount += count;
    return 1;
}

static void sodium_write_instance2d(SodiumInstanceData* data, const SodiumInstance2D* instance,
                                   SodiumColor tint) {
    memset(data, 0, sizeof *data);
    const float radians = instance->rotation * SODIUM_DEGREES_TO_RADIANS;
    const float sine = sinf(radians);
    const float cosine = cosf(radians);
    data->transform[0] = cosine * instance->scale.x;
    data->transform[1] = sine * instance->scale.x;
    data->transform[4] = -sine * instance->scale.y;
    data->transform[5] = cosine * instance->scale.y;
    data->transform[10] = 1.0f;
    data->transform[12] = instance->position.x;
    data->transform[13] = instance->position.y;
    data->transform[15] = 1.0f;
    const SodiumColor color = {
        (unsigned char)((unsigned int)instance->tint.r * tint.r / 255u),
        (unsigned char)((unsigned int)instance->tint.g * tint.g / 255u),
        (unsigned char)((unsigned int)instance->tint.b * tint.b / 255u),
        (unsigned char)((unsigned int)instance->tint.a * tint.a / 255u)};
    data->color[0] = sodium_srgb_table[color.r];
    data->color[1] = sodium_srgb_table[color.g];
    data->color[2] = sodium_srgb_table[color.b];
    data->color[3] = (float)color.a / SODIUM_COLOR_SCALE;
    data->params[0] = 1.0f;
}

static VkBuffer sodium_update_mesh_cache(SodiumModelData* data, SodiumModelMesh* mesh) {
    if (mesh->vertexCount == 0) {
        return VK_NULL_HANDLE;
    }
    const uint32_t frame = ctx.currentFrame;
    if (mesh->vertexBuffers[frame] == VK_NULL_HANDLE) {
        const VkDeviceSize size = (VkDeviceSize)mesh->vertexCount * sizeof(SodiumVertex3D);
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        if (!sodium_create_buffer(size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                  &buffer, &memory)) {
            return VK_NULL_HANDLE;
        }
        void* mapped = NULL;
        const VkResult result = vkMapMemory(ctx.device, memory, 0, size, 0, &mapped);
        if (result != VK_SUCCESS) {
            vkDestroyBuffer(ctx.device, buffer, NULL);
            vkFreeMemory(ctx.device, memory, NULL);
            sodium_vk_fail("vkMapMemory", result);
            return VK_NULL_HANDLE;
        }
        mesh->vertexBuffers[frame] = buffer;
        mesh->vertexMemories[frame] = memory;
        mesh->vertexMapped[frame] = mapped;
    }
    if (mesh->cachedVersion[frame] != data->geometryVersion) {
        if (mesh->cachedFrame[frame] == ctx.frameSerial) {
            return VK_NULL_HANDLE;
        }
        const float identity[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        const SodiumColor white = {255, 255, 255, 255};
        sodium_fill_mesh_vertices(data, mesh, mesh->vertexMapped[frame],
                                  (SodiumVec3){0.0f, 0.0f, 0.0f}, identity, 1.0f, white, 0);
        mesh->cachedVersion[frame] = data->geometryVersion;
    }
    mesh->cachedFrame[frame] = ctx.frameSerial;
    return mesh->vertexBuffers[frame];
}

static int sodium_begin_cached_range3D(const SodiumModelData* data, const SodiumModelMesh* mesh,
                                       VkBuffer buffer, uint32_t firstInstance,
                                       uint32_t instanceCount) {
    if (mesh->vertexCount == 0) {
        return 1;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    uint32_t normalTextureId = SODIUM_WHITE_TEXTURE_ID;
    float normalScale = 0.0f;
    float specular[3] = {0.0f, 0.0f, 0.0f};
    float shininess = SODIUM_DEFAULT_SHININESS;
    sodium_mesh_material_state(data, mesh, &textureId, &normalTextureId, &normalScale, specular,
                               &shininess);
    if (ctx.rangeCount > 0) {
        SodiumRange* last = &ctx.ranges[ctx.rangeCount - 1];
        if (last->kind == SODIUM_RANGE_3D_TRIANGLES && last->scene == ctx.currentScene3D &&
            last->textureId == textureId && last->normalTextureId == normalTextureId &&
            last->normalScale == normalScale && last->pass == ctx.currentPass &&
            last->shaderId == ctx.currentShader3D && last->vertexBuffer == buffer &&
            last->shaderSequence == ctx.shaderValueSequence &&
            last->firstInstance + last->instanceCount == firstInstance &&
            last->blendMode == (uint32_t)ctx.blendMode3D &&
            last->depthTest == ctx.depthTest3D && last->depthWrite == ctx.depthWrite3D &&
            last->cullMode == (int)ctx.cullMode3D && last->specular[0] == specular[0] &&
            last->specular[1] == specular[1] && last->specular[2] == specular[2] &&
            last->shininess == shininess) {
            last->instanceCount += instanceCount;
            return 1;
        }
    }
    VkExtent2D extent = ctx.extent;
    if (ctx.passCount > 0 && ctx.currentPass < ctx.passCount) {
        extent = ctx.passes[ctx.currentPass].extent;
    }
    if (!sodium_reserve((void**)&ctx.ranges, &ctx.rangeCapacity, ctx.rangeCount + 1,
                        sizeof(SodiumRange))) {
        ctx.batchOverflowed = 1;
        return 0;
    }
    SodiumRange* range = &ctx.ranges[ctx.rangeCount];
    range->firstVertex = 0;
    range->vertexCount = mesh->vertexCount;
    range->vertexBuffer = buffer;
    range->firstInstance = firstInstance;
    range->instanceCount = instanceCount;
    range->textureId = textureId;
    range->normalTextureId = normalTextureId;
    range->normalScale = normalScale;
    range->shaderId = ctx.currentShader3D;
    range->shaderSequence = ctx.shaderValueSequence;
    range->blendMode = (uint32_t)ctx.blendMode3D;
    range->pass = ctx.currentPass;
    range->kind = SODIUM_RANGE_3D_TRIANGLES;
    range->scene = ctx.currentScene3D;
    range->specular[0] = specular[0];
    range->specular[1] = specular[1];
    range->specular[2] = specular[2];
    range->shininess = shininess;
    range->depthTest = ctx.depthTest3D;
    range->depthWrite = ctx.depthWrite3D;
    range->cullMode = (int)ctx.cullMode3D;
    range->scissor = (VkRect2D){0};
    range->scissor.extent = extent;
    memset(range->uniforms, 0, sizeof range->uniforms);
    if (ctx.currentShader3D != 0) {
        memcpy(range->uniforms[0], ctx.shaders[ctx.currentShader3D - 1].values[0],
               sizeof range->uniforms[0]);
    }
    ctx.rangeCount++;
    return 1;
}

static void sodium_draw_model(SodiumModel model, SodiumVec3 position, SodiumVec3 axis,
                              float angle, float scale, SodiumColor tint) {
    if (!ctx.initialized || !ctx.frameActive || !ctx.mode3D || !isfinite(scale) ||
        !sodium_vec3_finite(position) || !sodium_vec3_finite(axis) || !isfinite(angle)) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || data->meshCount == 0) {
        return;
    }
    const SodiumShaderData* shader =
        ctx.currentShader3D != 0 ? &ctx.shaders[ctx.currentShader3D - 1] : NULL;
    float rotation[9];
    sodium_rotation3d(axis, angle, rotation);
    if (shader != NULL && shader->customVertex) {
        for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
            if (!sodium_emit_model_mesh(data, &data->meshes[meshIndex], position, rotation,
                                        scale, tint, 0, 0, 1)) {
                return;
            }
        }
        return;
    }
    SodiumInstanceData instance = {0};
    sodium_instance_matrix(position, rotation, scale, instance.transform);
    sodium_instance_color(tint, instance.color);
    instance.params[0] = scale < 0.0f ? -1.0f : 1.0f;
    uint32_t firstInstance = 0;
    if (!sodium_append_instances(&instance, 1, &firstInstance)) {
        return;
    }
    for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
        SodiumModelMesh* mesh = &data->meshes[meshIndex];
        const VkBuffer buffer = sodium_update_mesh_cache(data, mesh);
        if (buffer == VK_NULL_HANDLE) {
            if (!sodium_emit_model_mesh(data, mesh, position, rotation, scale, tint, 0, 0, 1)) {
                return;
            }
        } else if (!sodium_begin_cached_range3D(data, mesh, buffer, firstInstance, 1)) {
            return;
        }
    }
}

void SodiumDrawModel(SodiumModel model, SodiumVec3 position, float scale, SodiumColor tint) {
    sodium_draw_model(model, position, (SodiumVec3){0.0f, 0.0f, 0.0f}, 0.0f, scale, tint);
}

void SodiumDrawModelEx(SodiumModel model, SodiumVec3 position, SodiumVec3 axis, float angle,
                       float scale, SodiumColor tint) {
    sodium_draw_model(model, position, axis, angle, scale, tint);
}

void SodiumDrawModelInstanced(SodiumModel model, const SodiumInstance3D* instances, int count) {
    if (!ctx.initialized || !ctx.frameActive || !ctx.mode3D || instances == NULL || count <= 0) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || data->meshCount == 0) {
        return;
    }
    for (int index = 0; index < count; index++) {
        const SodiumInstance3D* instance = &instances[index];
        if (!sodium_vec3_finite(instance->position) ||
            !sodium_vec3_finite(instance->rotationAxis) || !isfinite(instance->rotationAngle) ||
            !(instance->scale > 0.0f) || !isfinite(instance->scale)) {
            return;
        }
    }
    if ((uint64_t)ctx.instanceCount + (uint64_t)count > UINT32_MAX) {
        return;
    }
    if (!sodium_reserve_instances(ctx.instanceCount + (uint32_t)count)) {
        return;
    }
    const uint32_t firstInstance = ctx.instanceCount;
    SodiumInstanceData* target =
        (SodiumInstanceData*)ctx.instanceMapped[ctx.currentFrame] + firstInstance;
    for (int index = 0; index < count; index++) {
        const SodiumInstance3D* instance = &instances[index];
        float rotation[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        const float axisLength = sqrtf(SodiumVec3Dot(instance->rotationAxis,
                                                       instance->rotationAxis));
        if (axisLength > SODIUM_MIN_LENGTH && fabsf(instance->rotationAngle) > 0.0f) {
            const float radians = instance->rotationAngle * SODIUM_DEGREES_TO_RADIANS * 0.5f;
            const float sine = sinf(radians) / axisLength;
            rotation[0] = instance->rotationAxis.x * sine;
            rotation[1] = instance->rotationAxis.y * sine;
            rotation[2] = instance->rotationAxis.z * sine;
            rotation[3] = cosf(radians);
        }
        const float translation[3] = {instance->position.x, instance->position.y,
                                      instance->position.z};
        const float scale[3] = {instance->scale, instance->scale, instance->scale};
        sodium_trs_matrix(translation, rotation, scale, target[index].transform);
        sodium_instance_color(instance->tint, target[index].color);
        target[index].params[0] = 1.0f;
        target[index].params[1] = 0.0f;
        target[index].params[2] = 0.0f;
        target[index].params[3] = 0.0f;
    }
    ctx.instanceCount += (uint32_t)count;
    const float identity[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    const SodiumColor white = {255, 255, 255, 255};
    for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
        SodiumModelMesh* mesh = &data->meshes[meshIndex];
        const VkBuffer buffer = sodium_update_mesh_cache(data, mesh);
        if (buffer == VK_NULL_HANDLE) {
            if (!sodium_emit_model_mesh(data, mesh, (SodiumVec3){0.0f, 0.0f, 0.0f}, identity,
                                        1.0f, white, 1, firstInstance, (uint32_t)count)) {
                return;
            }
        } else if (!sodium_begin_cached_range3D(data, mesh, buffer, firstInstance,
                                                (uint32_t)count)) {
            return;
        }
    }
}

static void sodium_animation_free(SodiumModelAnimationData* animation) {
    if (animation == NULL) {
        return;
    }
    for (uint32_t index = 0; index < animation->trackCount; index++) {
        free(animation->tracks[index].keys);
    }
    free(animation->tracks);
    memset(animation, 0, sizeof *animation);
}

static int sodium_acquire_animation_slot(uint32_t* slot) {
    return sodium_acquire_slot((void**)&ctx.animations, &ctx.animationCapacity,
                               sizeof(SodiumModelAnimationData),
                               offsetof(SodiumModelAnimationData, used), slot, NULL);
}

static SodiumModelAnimationData* sodium_get_animation(SodiumModelAnimation animation) {
    if (animation.id == 0 || animation.id > ctx.animationCapacity) {
        return NULL;
    }
    SodiumModelAnimationData* data = &ctx.animations[animation.id - 1];
    return data->used ? data : NULL;
}

static SodiumAnimationTrack* sodium_animation_track(SodiumModelAnimationData* animation,
                                                   uint32_t mesh) {
    for (uint32_t index = 0; index < animation->trackCount; index++) {
        if (animation->tracks[index].mesh == mesh) {
            return &animation->tracks[index];
        }
    }
    const uint32_t slot = animation->trackCount;
    if (!sodium_reserve((void**)&animation->tracks, &animation->trackCapacity, slot + 1,
                        sizeof(SodiumAnimationTrack))) {
        return NULL;
    }
    SodiumAnimationTrack* track = &animation->tracks[slot];
    memset(track, 0, sizeof *track);
    track->mesh = mesh;
    animation->trackCount = slot + 1;
    return track;
}

static int sodium_animation_key_compare(const void* left, const void* right) {
    const SodiumAnimationKey* a = left;
    const SodiumAnimationKey* b = right;
    return (a->time > b->time) - (a->time < b->time);
}

static int sodium_parse_animation(const char* fileName, SodiumModel model,
                                  SodiumModelAnimationData* animation) {
    const SodiumModelData* modelData = sodium_get_model(model);
    if (modelData == NULL) {
        sodium_set_error("invalid model for animation");
        return 0;
    }

    SodiumTextFile* file = sodium_text_open(fileName);
    if (file == NULL) {
        sodium_set_error("cannot open animation file");
        return 0;
    }

    int ok = 1;
    uint32_t totalKeys = 0;
    SodiumAnimationTrack* currentTrack = NULL;
    char line[SODIUM_OBJ_LINE_SIZE] = {0};
    while (ok && sodium_text_gets(line, sizeof line, file) != NULL) {
        if (strchr(line, '\n') == NULL && !sodium_text_eof(file)) {
            int character = 0;
            while ((character = sodium_text_getc(file)) != '\n' && character != EOF) {
            }
            continue;
        }
        char* cursor = line;
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '\n' || *cursor == '\r' || *cursor == '#') {
            continue;
        }

        if (strncmp(cursor, "mesh", 4) == 0 && sodium_obj_is_space(cursor[4])) {
            int mesh = 0;
            if (sscanf(cursor + 4, "%d", &mesh) != 1 || mesh < 0 ||
                (uint32_t)mesh >= modelData->meshCount) {
                sodium_set_error("animation mesh is out of range");
                ok = 0;
                break;
            }
            currentTrack = sodium_animation_track(animation, (uint32_t)mesh);
            if (currentTrack == NULL) {
                ok = 0;
            }
        } else if (strncmp(cursor, "key", 3) == 0 && sodium_obj_is_space(cursor[3])) {
            if (currentTrack == NULL) {
                continue;
            }
            SodiumAnimationKey key;
            if (sscanf(cursor + 3, "%f %f %f %f %f %f %f %f %f", &key.time,
                       &key.translation.x, &key.translation.y, &key.translation.z, &key.axis.x,
                       &key.axis.y, &key.axis.z, &key.angle, &key.scale) != 9) {
                continue;
            }
            if (!isfinite(key.time) || key.time < 0.0f || !sodium_vec3_finite(key.translation) ||
                !sodium_vec3_finite(key.axis) || !isfinite(key.angle) ||
                !isfinite(key.scale)) {
                sodium_set_error("animation key has invalid values");
                ok = 0;
                break;
            }
            if (!sodium_reserve((void**)&currentTrack->keys, &currentTrack->keyCapacity,
                                currentTrack->keyCount + 1, sizeof(SodiumAnimationKey))) {
                ok = 0;
                break;
            }
            currentTrack->keys[currentTrack->keyCount++] = key;
            totalKeys++;
        }
    }
    sodium_text_close(file);

    if (ok && totalKeys == 0) {
        sodium_set_error("animation has no keys");
        ok = 0;
    }
    if (ok) {
        animation->length = 0.0f;
        for (uint32_t track = 0; track < animation->trackCount; track++) {
            SodiumAnimationTrack* current = &animation->tracks[track];
            if (current->keyCount > 1) {
                qsort(current->keys, current->keyCount, sizeof(SodiumAnimationKey),
                      sodium_animation_key_compare);
            }
            if (current->keyCount > 0) {
                const float last = current->keys[current->keyCount - 1].time;
                if (last > animation->length) {
                    animation->length = last;
                }
            }
        }
    }
    return ok;
}

SodiumModelAnimation SodiumLoadModelAnimation(const char* fileName, SodiumModel model) {
    SodiumModelAnimation empty;
    empty.id = 0;
    if (!ctx.initialized || !sodium_check_thread() || fileName == NULL ||
        fileName[0] == '\0') {
        sodium_set_error("invalid animation file");
        return empty;
    }

    SodiumModelAnimationData parsed;
    memset(&parsed, 0, sizeof parsed);
    if (!sodium_parse_animation(fileName, model, &parsed)) {
        sodium_animation_free(&parsed);
        return empty;
    }
    uint32_t slot = 0;
    if (!sodium_acquire_animation_slot(&slot)) {
        sodium_animation_free(&parsed);
        return empty;
    }
    parsed.used = 1;
    ctx.animations[slot] = parsed;
    SodiumModelAnimation animation;
    animation.id = slot + 1;
    return animation;
}

void SodiumUnloadModelAnimation(SodiumModelAnimation animation) {
    if (!ctx.initialized || !sodium_check_thread()) {
        return;
    }
    SodiumModelAnimationData* data = sodium_get_animation(animation);
    if (data != NULL) {
        sodium_animation_free(data);
    }
}

float SodiumGetModelAnimationLength(SodiumModelAnimation animation) {
    if (!ctx.initialized) {
        return 0.0f;
    }
    const SodiumModelAnimationData* data = sodium_get_animation(animation);
    return data != NULL ? data->length : 0.0f;
}

static SodiumAnimationKey sodium_animation_identity(void) {
    SodiumAnimationKey key;
    key.time = 0.0f;
    key.translation = (SodiumVec3){0.0f, 0.0f, 0.0f};
    key.axis = (SodiumVec3){0.0f, 1.0f, 0.0f};
    key.angle = 0.0f;
    key.scale = 1.0f;
    return key;
}

static SodiumAnimationKey sodium_animation_sample(const SodiumAnimationTrack* track, float time) {
    if (track == NULL || track->keyCount == 0) {
        return sodium_animation_identity();
    }
    if (time <= track->keys[0].time || track->keyCount == 1) {
        return track->keys[0];
    }
    const SodiumAnimationKey* last = &track->keys[track->keyCount - 1];
    if (time >= last->time) {
        return *last;
    }

    uint32_t low = 0;
    uint32_t high = track->keyCount - 1;
    while (low + 1 < high) {
        const uint32_t middle = (low + high) / 2;
        if (track->keys[middle].time <= time) {
            low = middle;
        } else {
            high = middle;
        }
    }
    const SodiumAnimationKey* first = &track->keys[low];
    const SodiumAnimationKey* second = &track->keys[high];
    const float duration = second->time - first->time;
    float amount = duration > 0.0f ? (time - first->time) / duration : 0.0f;
    if (amount < 0.0f) {
        amount = 0.0f;
    }
    if (amount > 1.0f) {
        amount = 1.0f;
    }

    SodiumAnimationKey key;
    key.time = time;
    key.translation.x = first->translation.x + (second->translation.x - first->translation.x) * amount;
    key.translation.y = first->translation.y + (second->translation.y - first->translation.y) * amount;
    key.translation.z = first->translation.z + (second->translation.z - first->translation.z) * amount;
    key.angle = first->angle + (second->angle - first->angle) * amount;
    key.scale = first->scale + (second->scale - first->scale) * amount;
    SodiumVec3 axis = {
        first->axis.x + (second->axis.x - first->axis.x) * amount,
        first->axis.y + (second->axis.y - first->axis.y) * amount,
        first->axis.z + (second->axis.z - first->axis.z) * amount};
    axis = SodiumVec3Normalize(axis);
    if (SodiumVec3Dot(axis, axis) < SODIUM_MIN_LENGTH) {
        axis = second->axis;
    }
    key.axis = axis;
    return key;
}

void SodiumDrawModelAnimated(SodiumModel model, SodiumModelAnimation animation, float time,
                             SodiumVec3 position, SodiumVec3 axis, float angle, float scale,
                             SodiumColor tint) {
    if (!ctx.initialized || !ctx.frameActive || !ctx.mode3D || !isfinite(scale) ||
        !isfinite(time) || !sodium_vec3_finite(position) || !sodium_vec3_finite(axis) ||
        !isfinite(angle)) {
        return;
    }
    SodiumModelData* data = sodium_get_model(model);
    if (data == NULL || data->meshCount == 0) {
        return;
    }
    const SodiumModelAnimationData* animationData = sodium_get_animation(animation);
    if (animationData == NULL) {
        sodium_draw_model(model, position, axis, angle, scale, tint);
        return;
    }

    float globalRotation[9];
    sodium_rotation3d(axis, angle, globalRotation);
    const SodiumShaderData* shader =
        ctx.currentShader3D != 0 ? &ctx.shaders[ctx.currentShader3D - 1] : NULL;
    const int customVertex = shader != NULL && shader->customVertex;
    for (uint32_t meshIndex = 0; meshIndex < data->meshCount; meshIndex++) {
        SodiumModelMesh* mesh = &data->meshes[meshIndex];
        const SodiumAnimationTrack* track = NULL;
        for (uint32_t index = 0; index < animationData->trackCount; index++) {
            if (animationData->tracks[index].mesh == meshIndex) {
                track = &animationData->tracks[index];
                break;
            }
        }
        const SodiumAnimationKey key = sodium_animation_sample(track, time);
        float localRotation[9];
        sodium_rotation3d(key.axis, key.angle, localRotation);
        float combinedRotation[9];
        sodium_mat3_multiply(globalRotation, localRotation, combinedRotation);
        const float combinedScale = scale * key.scale;
        const SodiumVec3 scaledTranslation =
            SodiumVec3Scale(key.translation, scale);
        const SodiumVec3 positionOffset =
            sodium_mat3_apply(globalRotation, scaledTranslation);
        const SodiumVec3 combinedPosition = SodiumVec3Add(position, positionOffset);
        if (customVertex) {
            if (!sodium_emit_model_mesh(data, mesh, combinedPosition, combinedRotation,
                                        combinedScale, tint, 0, 0, 1)) {
                return;
            }
            continue;
        }
        SodiumInstanceData instance = {0};
        sodium_instance_matrix(combinedPosition, combinedRotation, combinedScale,
                               instance.transform);
        sodium_instance_color(tint, instance.color);
        instance.params[0] = combinedScale < 0.0f ? -1.0f : 1.0f;
        uint32_t firstInstance = 0;
        if (!sodium_append_instances(&instance, 1, &firstInstance)) {
            return;
        }
        const VkBuffer buffer = sodium_update_mesh_cache(data, mesh);
        if (buffer == VK_NULL_HANDLE) {
            if (!sodium_emit_model_mesh(data, mesh, combinedPosition, combinedRotation,
                                        combinedScale, tint, 0, 0, 1)) {
                return;
            }
        } else if (!sodium_begin_cached_range3D(data, mesh, buffer, firstInstance, 1)) {
            return;
        }
    }
}

int SodiumSetLightDirection3D(SodiumVec3 direction) {
    if (!ctx.initialized) {
        sodium_set_error("call SodiumSetLightDirection3D after SodiumInitWindow");
        return 0;
    }
    if (!sodium_vec3_finite(direction) ||
        SodiumVec3Dot(direction, direction) < SODIUM_MIN_LENGTH) {
        sodium_set_error("light direction must be finite and non-zero");
        return 0;
    }
    ctx.lightDirection3D = direction;
    return 1;
}

SodiumVec3 SodiumGetLightDirection3D(void) {
    return ctx.lightDirection3D;
}

int SodiumSetLightAmbient3D(float ambient) {
    if (!ctx.initialized) {
        sodium_set_error("call SodiumSetLightAmbient3D after SodiumInitWindow");
        return 0;
    }
    if (!isfinite(ambient) || ambient < 0.0f || ambient > 1.0f) {
        sodium_set_error("light ambient must be between 0 and 1");
        return 0;
    }
    ctx.lightAmbient3D = ambient;
    return 1;
}

float SodiumGetLightAmbient3D(void) {
    return ctx.lightAmbient3D;
}

int SodiumSetLightEnabled3D(int enabled) {
    if (!ctx.initialized) {
        sodium_set_error("call SodiumSetLightEnabled3D after SodiumInitWindow");
        return 0;
    }
    ctx.lightEnabled3D = enabled != 0;
    return 1;
}

int SodiumIsLightEnabled3D(void) {
    return ctx.initialized ? ctx.lightEnabled3D : 0;
}

void SodiumResetLight3D(void) {
    if (!ctx.initialized) {
        return;
    }
    ctx.lightDirection3D = (SodiumVec3){SODIUM_DEFAULT_LIGHT_X, SODIUM_DEFAULT_LIGHT_Y,
                                        SODIUM_DEFAULT_LIGHT_Z};
    ctx.lightAmbient3D = SODIUM_DEFAULT_LIGHT_AMBIENT;
    ctx.lightEnabled3D = 1;
}

void SodiumBeginMode3D(SodiumCamera3D camera) {
    if (!ctx.initialized) {
        sodium_set_error("call SodiumBeginMode3D after SodiumInitWindow");
        return;
    }
    if (!ctx.frameActive) {
        sodium_set_error("call SodiumBeginMode3D inside BeginDrawing");
        return;
    }
    if (ctx.mode3DDepth >= SODIUM_MAX_MODE3D_DEPTH) {
        sodium_set_error("3D mode nesting is too deep");
        return;
    }
    if (!sodium_reserve((void**)&ctx.scenes3D, &ctx.sceneCapacity, ctx.sceneCount + 1,
                        sizeof(SodiumScene3D))) {
        return;
    }
    sodium_build_scene3d(&camera, &ctx.scenes3D[ctx.sceneCount]);
    ctx.scene3DStack[ctx.mode3DDepth] = ctx.sceneCount;
    ctx.currentScene3D = ctx.sceneCount;
    ctx.sceneCount++;
    ctx.mode3DDepth++;
    ctx.mode3D = 1;
}

void SodiumEndMode3D(void) {
    if (ctx.mode3DDepth > 0) {
        ctx.mode3DDepth--;
    }
    if (ctx.mode3DDepth > 0) {
        ctx.currentScene3D = ctx.scene3DStack[ctx.mode3DDepth - 1];
        ctx.mode3D = 1;
    } else {
        ctx.currentScene3D = 0;
        ctx.mode3D = 0;
    }
}

static SodiumVertex3D sodium_make_vertex3d_uv(SodiumVec3 position, SodiumVec3 normal,
                                              SodiumVec2 texCoord, SodiumColor color,
                                              int unlit) {
    SodiumVertex3D vertex;
    vertex.x = position.x;
    vertex.y = position.y;
    vertex.z = position.z;
    vertex.nx = normal.x;
    vertex.ny = normal.y;
    vertex.nz = normal.z;
    vertex.unlit = unlit ? 1.0f : 0.0f;
    vertex.u = texCoord.x;
    vertex.v = texCoord.y;
    vertex.r = sodium_srgb_table[color.r];
    vertex.g = sodium_srgb_table[color.g];
    vertex.b = sodium_srgb_table[color.b];
    vertex.a = (float)color.a / SODIUM_COLOR_SCALE;
    vertex.tx = 0.0f;
    vertex.ty = 0.0f;
    vertex.tz = 0.0f;
    vertex.tw = 0.0f;
    return vertex;
}

static SodiumVertex3D sodium_make_vertex3d(SodiumVec3 position, SodiumVec3 normal,
                                           SodiumColor color) {
    return sodium_make_vertex3d_uv(position, normal, (SodiumVec2){0.5f, 0.5f}, color, 0);
}

static void sodium_push_quad3d(SodiumVertex3D* vertices, SodiumVec3 a, SodiumVec3 b,
                               SodiumVec3 c, SodiumVec3 d, SodiumVec3 normal,
                               SodiumColor color) {
    vertices[0] = sodium_make_vertex3d(a, normal, color);
    vertices[1] = sodium_make_vertex3d(b, normal, color);
    vertices[2] = sodium_make_vertex3d(c, normal, color);
    vertices[3] = sodium_make_vertex3d(a, normal, color);
    vertices[4] = sodium_make_vertex3d(c, normal, color);
    vertices[5] = sodium_make_vertex3d(d, normal, color);
}

void SodiumDrawCube(SodiumVec3 center, float width, float height, float length,
                    SodiumColor color) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !(width > 0.0f) || !(height > 0.0f) || !(length > 0.0f) || !isfinite(width) ||
        !isfinite(height) || !isfinite(length)) {
        return;
    }
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(36, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
                                       kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;
    const float halfLength = length * 0.5f;
    const SodiumVec3 corner[8] = {
        {center.x - halfWidth, center.y - halfHeight, center.z - halfLength},
        {center.x + halfWidth, center.y - halfHeight, center.z - halfLength},
        {center.x + halfWidth, center.y + halfHeight, center.z - halfLength},
        {center.x - halfWidth, center.y + halfHeight, center.z - halfLength},
        {center.x - halfWidth, center.y - halfHeight, center.z + halfLength},
        {center.x + halfWidth, center.y - halfHeight, center.z + halfLength},
        {center.x + halfWidth, center.y + halfHeight, center.z + halfLength},
        {center.x - halfWidth, center.y + halfHeight, center.z + halfLength},
    };
    const SodiumVec3 negativeZ = {0.0f, 0.0f, -1.0f};
    const SodiumVec3 positiveZ = {0.0f, 0.0f, 1.0f};
    const SodiumVec3 negativeY = {0.0f, -1.0f, 0.0f};
    const SodiumVec3 positiveY = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 negativeX = {-1.0f, 0.0f, 0.0f};
    const SodiumVec3 positiveX = {1.0f, 0.0f, 0.0f};

    sodium_push_quad3d(vertices + 0, corner[0], corner[3], corner[2], corner[1], negativeZ,
                       color);
    sodium_push_quad3d(vertices + 6, corner[4], corner[5], corner[6], corner[7], positiveZ,
                       color);
    sodium_push_quad3d(vertices + 12, corner[0], corner[1], corner[5], corner[4], negativeY,
                       color);
    sodium_push_quad3d(vertices + 18, corner[3], corner[7], corner[6], corner[2], positiveY,
                       color);
    sodium_push_quad3d(vertices + 24, corner[0], corner[4], corner[7], corner[3], negativeX,
                       color);
    sodium_push_quad3d(vertices + 30, corner[1], corner[2], corner[6], corner[5], positiveX,
                       color);
}

void SodiumDrawCubeWires(SodiumVec3 center, float width, float height, float length,
                         SodiumColor color) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !(width > 0.0f) || !(height > 0.0f) || !(length > 0.0f) || !isfinite(width) ||
        !isfinite(height) || !isfinite(length)) {
        return;
    }
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(24, SODIUM_RANGE_3D_LINES, SODIUM_WHITE_TEXTURE_ID,
                                       kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;
    const float halfLength = length * 0.5f;
    const SodiumVec3 corner[8] = {
        {center.x - halfWidth, center.y - halfHeight, center.z - halfLength},
        {center.x + halfWidth, center.y - halfHeight, center.z - halfLength},
        {center.x + halfWidth, center.y + halfHeight, center.z - halfLength},
        {center.x - halfWidth, center.y + halfHeight, center.z - halfLength},
        {center.x - halfWidth, center.y - halfHeight, center.z + halfLength},
        {center.x + halfWidth, center.y - halfHeight, center.z + halfLength},
        {center.x + halfWidth, center.y + halfHeight, center.z + halfLength},
        {center.x - halfWidth, center.y + halfHeight, center.z + halfLength},
    };
    static const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                     {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    for (int index = 0; index < 12; index++) {
        vertices[index * 2] = sodium_make_vertex3d(corner[edges[index][0]], up, color);
        vertices[index * 2 + 1] = sodium_make_vertex3d(corner[edges[index][1]], up, color);
    }
}

static SodiumVec3 sodium_sphere_direction(float phi, float theta) {
    const SodiumVec3 direction = {sinf(phi) * cosf(theta), cosf(phi),
                                  sinf(phi) * sinf(theta)};
    return direction;
}

static SodiumVec3 sodium_sphere_position(SodiumVec3 center, float radius, float phi,
                                         float theta) {
    return SodiumVec3Add(center,
                           SodiumVec3Scale(sodium_sphere_direction(phi, theta), radius));
}

static SodiumVec3 sodium_sphere_point(SodiumVec3 center, float radius, float phi, float theta,
                                      SodiumVec3* normal) {
    *normal = sodium_sphere_direction(phi, theta);
    return sodium_sphere_position(center, radius, phi, theta);
}

void SodiumDrawSphere(SodiumVec3 center, float radius, SodiumColor color) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !(radius > 0.0f) || !isfinite(radius)) {
        return;
    }
    const uint32_t count = SODIUM_SPHERE_RINGS * SODIUM_SPHERE_SEGMENTS * 6;
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(count, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
                                       kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    uint32_t index = 0;
    for (uint32_t ring = 0; ring < SODIUM_SPHERE_RINGS; ring++) {
        const float phi0 = SODIUM_PI * (float)ring / (float)SODIUM_SPHERE_RINGS;
        const float phi1 = SODIUM_PI * (float)(ring + 1) / (float)SODIUM_SPHERE_RINGS;
        for (uint32_t segment = 0; segment < SODIUM_SPHERE_SEGMENTS; segment++) {
            const float theta0 =
                2.0f * SODIUM_PI * (float)segment / (float)SODIUM_SPHERE_SEGMENTS;
            const float theta1 =
                2.0f * SODIUM_PI * (float)(segment + 1) / (float)SODIUM_SPHERE_SEGMENTS;

            SodiumVec3 normal00;
            SodiumVec3 normal10;
            SodiumVec3 normal11;
            SodiumVec3 normal01;
            const SodiumVec3 point00 = sodium_sphere_point(center, radius, phi0, theta0, &normal00);
            const SodiumVec3 point10 = sodium_sphere_point(center, radius, phi1, theta0, &normal10);
            const SodiumVec3 point11 = sodium_sphere_point(center, radius, phi1, theta1, &normal11);
            const SodiumVec3 point01 = sodium_sphere_point(center, radius, phi0, theta1, &normal01);

            vertices[index++] = sodium_make_vertex3d(point00, normal00, color);
            vertices[index++] = sodium_make_vertex3d(point10, normal10, color);
            vertices[index++] = sodium_make_vertex3d(point11, normal11, color);
            vertices[index++] = sodium_make_vertex3d(point00, normal00, color);
            vertices[index++] = sodium_make_vertex3d(point11, normal11, color);
            vertices[index++] = sodium_make_vertex3d(point01, normal01, color);
        }
    }
}

void SodiumDrawSphereWires(SodiumVec3 center, float radius, int rings, int segments,
                           SodiumColor color) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !(radius > 0.0f) || !isfinite(radius) || rings < 3 || segments < 3) {
        return;
    }
    const uint64_t latitudeCount = (uint64_t)(rings - 1) * (uint64_t)segments * 2ull;
    const uint64_t meridianCount = (uint64_t)segments * (uint64_t)rings * 2ull;
    const uint64_t totalCount = latitudeCount + meridianCount;
    if (totalCount > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)totalCount, SODIUM_RANGE_3D_LINES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    uint32_t index = 0;
    for (int ring = 1; ring < rings; ring++) {
        const float phi = SODIUM_PI * (float)ring / (float)rings;
        for (int segment = 0; segment < segments; segment++) {
            const float theta0 = 2.0f * SODIUM_PI * (float)segment / (float)segments;
            const float theta1 = 2.0f * SODIUM_PI * (float)(segment + 1) / (float)segments;
            const SodiumVec3 point0 = sodium_sphere_position(center, radius, phi, theta0);
            const SodiumVec3 point1 = sodium_sphere_position(center, radius, phi, theta1);
            vertices[index++] = sodium_make_vertex3d(point0, up, color);
            vertices[index++] = sodium_make_vertex3d(point1, up, color);
        }
    }
    for (int segment = 0; segment < segments; segment++) {
        const float theta = 2.0f * SODIUM_PI * (float)segment / (float)segments;
        for (int ring = 0; ring < rings; ring++) {
            const float phi0 = SODIUM_PI * (float)ring / (float)rings;
            const float phi1 = SODIUM_PI * (float)(ring + 1) / (float)rings;
            const SodiumVec3 point0 = sodium_sphere_position(center, radius, phi0, theta);
            const SodiumVec3 point1 = sodium_sphere_position(center, radius, phi1, theta);
            vertices[index++] = sodium_make_vertex3d(point0, up, color);
            vertices[index++] = sodium_make_vertex3d(point1, up, color);
        }
    }
}

void SodiumDrawGrid(int slices, float spacing) {
    if (slices <= 0 || !(spacing > 0.0f) || !isfinite(spacing)) {
        return;
    }
    const uint32_t half = (uint32_t)slices / 2u;
    const uint64_t lineCount64 = 2ull * ((uint64_t)half * 2ull + 1ull);
    if (lineCount64 > UINT32_MAX / 2u) {
        return;
    }
    const uint32_t lineCount = (uint32_t)lineCount64;
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(lineCount * 2, SODIUM_RANGE_3D_LINES,
                                   SODIUM_WHITE_TEXTURE_ID, kSodiumNoSpecular,
                                   SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const float extent = (float)half * spacing;
    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    uint32_t index = 0;
    for (int line = -(int)half; line <= (int)half; line++) {
        const float offset = (float)line * spacing;
        const SodiumVec3 startX = {-extent, 0.0f, offset};
        const SodiumVec3 endX = {extent, 0.0f, offset};
        const SodiumVec3 startZ = {offset, 0.0f, -extent};
        const SodiumVec3 endZ = {offset, 0.0f, extent};
        vertices[index++] = sodium_make_vertex3d(startX, up, kSodiumGridColor);
        vertices[index++] = sodium_make_vertex3d(endX, up, kSodiumGridColor);
        vertices[index++] = sodium_make_vertex3d(startZ, up, kSodiumGridColor);
        vertices[index++] = sodium_make_vertex3d(endZ, up, kSodiumGridColor);
    }
}

static void sodium_push_quad3d_normals(SodiumVertex3D* vertices, SodiumVec3 a, SodiumVec3 b,
                                       SodiumVec3 c, SodiumVec3 d, SodiumVec3 na, SodiumVec3 nb,
                                       SodiumVec3 nc, SodiumVec3 nd, SodiumColor color) {
    vertices[0] = sodium_make_vertex3d(a, na, color);
    vertices[1] = sodium_make_vertex3d(b, nb, color);
    vertices[2] = sodium_make_vertex3d(c, nc, color);
    vertices[3] = sodium_make_vertex3d(a, na, color);
    vertices[4] = sodium_make_vertex3d(c, nc, color);
    vertices[5] = sodium_make_vertex3d(d, nd, color);
}

void SodiumDrawCubeV(SodiumVec3 center, SodiumVec3 size, SodiumColor color) {
    SodiumDrawCube(center, size.x, size.y, size.z, color);
}

void SodiumDrawCubeWiresV(SodiumVec3 center, SodiumVec3 size, SodiumColor color) {
    SodiumDrawCubeWires(center, size.x, size.y, size.z, color);
}

void SodiumDrawCylinder(SodiumVec3 position, float radiusTop, float radiusBottom, float height,
                        int slices, SodiumColor color) {
    if (!sodium_vec3_finite(position) || !(radiusTop >= 0.0f) || !(radiusBottom >= 0.0f) ||
        !isfinite(radiusTop) || !isfinite(radiusBottom) || !(height > 0.0f) ||
        !isfinite(height) || slices < 3) {
        return;
    }
    if (radiusTop <= 0.0f && radiusBottom <= 0.0f) {
        return;
    }
    const uint64_t sideCount = (uint64_t)slices * 6u;
    const uint64_t capCount = (uint64_t)slices * 3u *
                              ((radiusTop > 0.0f ? 1u : 0u) +
                               (radiusBottom > 0.0f ? 1u : 0u));
    const uint64_t total = sideCount + capCount;
    if (total > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)total, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    const float top = position.y + height;
    for (int slice = 0; slice < slices; slice++) {
        const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
        const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
        const SodiumVec3 normal0 = SodiumVec3Normalize(
            (SodiumVec3){height * cosf(theta0), radiusBottom - radiusTop, height * sinf(theta0)});
        const SodiumVec3 normal1 = SodiumVec3Normalize(
            (SodiumVec3){height * cosf(theta1), radiusBottom - radiusTop, height * sinf(theta1)});
        const SodiumVec3 bottom0 = {position.x + cosf(theta0) * radiusBottom, position.y,
                                    position.z + sinf(theta0) * radiusBottom};
        const SodiumVec3 bottom1 = {position.x + cosf(theta1) * radiusBottom, position.y,
                                    position.z + sinf(theta1) * radiusBottom};
        const SodiumVec3 top0 = {position.x + cosf(theta0) * radiusTop, top,
                                 position.z + sinf(theta0) * radiusTop};
        const SodiumVec3 top1 = {position.x + cosf(theta1) * radiusTop, top,
                                 position.z + sinf(theta1) * radiusTop};
        vertices[index++] = sodium_make_vertex3d(bottom0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(top1, normal1, color);
        vertices[index++] = sodium_make_vertex3d(bottom1, normal1, color);
        vertices[index++] = sodium_make_vertex3d(bottom0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(top0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(top1, normal1, color);
    }
    if (radiusTop > 0.0f) {
        const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
        for (int slice = 0; slice < slices; slice++) {
            const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
            const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
            vertices[index++] = sodium_make_vertex3d((SodiumVec3){position.x, top, position.z},
                                                     up, color);
            vertices[index++] = sodium_make_vertex3d(
                (SodiumVec3){position.x + cosf(theta1) * radiusTop, top,
                             position.z + sinf(theta1) * radiusTop},
                up, color);
            vertices[index++] = sodium_make_vertex3d(
                (SodiumVec3){position.x + cosf(theta0) * radiusTop, top,
                             position.z + sinf(theta0) * radiusTop},
                up, color);
        }
    }
    if (radiusBottom > 0.0f) {
        const SodiumVec3 down = {0.0f, -1.0f, 0.0f};
        for (int slice = 0; slice < slices; slice++) {
            const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
            const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
            vertices[index++] = sodium_make_vertex3d(
                (SodiumVec3){position.x, position.y, position.z}, down, color);
            vertices[index++] = sodium_make_vertex3d(
                (SodiumVec3){position.x + cosf(theta0) * radiusBottom, position.y,
                             position.z + sinf(theta0) * radiusBottom},
                down, color);
            vertices[index++] = sodium_make_vertex3d(
                (SodiumVec3){position.x + cosf(theta1) * radiusBottom, position.y,
                             position.z + sinf(theta1) * radiusBottom},
                down, color);
        }
    }
}

void SodiumDrawCone(SodiumVec3 position, float radius, float height, int slices,
                    SodiumColor color) {
    if (!sodium_vec3_finite(position) || !(radius > 0.0f) || !(height > 0.0f) ||
        !isfinite(radius) || !isfinite(height) || slices < 3) {
        return;
    }
    const uint64_t total = (uint64_t)slices * 6u;
    if (total > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)total, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    const SodiumVec3 apex = {position.x, position.y + height, position.z};
    for (int slice = 0; slice < slices; slice++) {
        const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
        const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
        const SodiumVec3 a = {position.x + cosf(theta0) * radius, position.y,
                              position.z + sinf(theta0) * radius};
        const SodiumVec3 b = {position.x + cosf(theta1) * radius, position.y,
                              position.z + sinf(theta1) * radius};
        const SodiumVec3 normal = SodiumVec3Normalize(
            SodiumVec3Cross(SodiumVec3Subtract(apex, a), SodiumVec3Subtract(b, a)));
        vertices[index++] = sodium_make_vertex3d(a, normal, color);
        vertices[index++] = sodium_make_vertex3d(apex, normal, color);
        vertices[index++] = sodium_make_vertex3d(b, normal, color);
        vertices[index++] = sodium_make_vertex3d(a, (SodiumVec3){0.0f, -1.0f, 0.0f}, color);
        vertices[index++] = sodium_make_vertex3d(b, (SodiumVec3){0.0f, -1.0f, 0.0f}, color);
        vertices[index++] = sodium_make_vertex3d(position, (SodiumVec3){0.0f, -1.0f, 0.0f},
                                                 color);
    }
}

void SodiumDrawTorus(SodiumVec3 center, float radius, float size, int rings, int slices,
                     SodiumColor color) {
    if (!sodium_vec3_finite(center) || !(radius > 0.0f) || !(size > 0.0f) ||
        !isfinite(radius) || !isfinite(size) || rings < 3 || slices < 3) {
        return;
    }
    const uint64_t total = (uint64_t)rings * (uint64_t)slices * 6u;
    if (total > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)total, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    for (int ring = 0; ring < rings; ring++) {
        const float theta0 = 2.0f * SODIUM_PI * (float)ring / (float)rings;
        const float theta1 = 2.0f * SODIUM_PI * (float)(ring + 1) / (float)rings;
        for (int slice = 0; slice < slices; slice++) {
            const float phi0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
            const float phi1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
            const float cosPhi0 = cosf(phi0);
            const float cosPhi1 = cosf(phi1);
            const SodiumVec3 normal00 = {cosf(theta0) * cosPhi0, sinf(phi0),
                                         sinf(theta0) * cosPhi0};
            const SodiumVec3 normal10 = {cosf(theta1) * cosPhi0, sinf(phi0),
                                         sinf(theta1) * cosPhi0};
            const SodiumVec3 normal11 = {cosf(theta1) * cosPhi1, sinf(phi1),
                                         sinf(theta1) * cosPhi1};
            const SodiumVec3 normal01 = {cosf(theta0) * cosPhi1, sinf(phi1),
                                         sinf(theta0) * cosPhi1};
            const SodiumVec3 middle0 = {(radius + size * cosPhi0) * cosf(theta0),
                                        size * sinf(phi0),
                                        (radius + size * cosPhi0) * sinf(theta0)};
            const SodiumVec3 middle1 = {(radius + size * cosPhi0) * cosf(theta1),
                                        size * sinf(phi0),
                                        (radius + size * cosPhi0) * sinf(theta1)};
            const SodiumVec3 middle2 = {(radius + size * cosPhi1) * cosf(theta1),
                                        size * sinf(phi1),
                                        (radius + size * cosPhi1) * sinf(theta1)};
            const SodiumVec3 middle3 = {(radius + size * cosPhi1) * cosf(theta0),
                                        size * sinf(phi1),
                                        (radius + size * cosPhi1) * sinf(theta0)};
            sodium_push_quad3d_normals(vertices + index,
                                       SodiumVec3Add(center, middle0),
                                       SodiumVec3Add(center, middle3),
                                       SodiumVec3Add(center, middle2),
                                       SodiumVec3Add(center, middle1), normal00, normal01,
                                       normal11, normal10, color);
            index += 6;
        }
    }
}

void SodiumDrawEllipsoid(SodiumVec3 center, float radiusX, float radiusY, float radiusZ,
                         SodiumColor color) {
    if (!sodium_vec3_finite(center) || !(radiusX > 0.0f) || !(radiusY > 0.0f) ||
        !(radiusZ > 0.0f) || !isfinite(radiusX) || !isfinite(radiusY) || !isfinite(radiusZ)) {
        return;
    }
    const uint64_t total = (uint64_t)SODIUM_SPHERE_RINGS * SODIUM_SPHERE_SEGMENTS * 6u;
    if (total > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)total, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    for (uint32_t ring = 0; ring < SODIUM_SPHERE_RINGS; ring++) {
        const float phi0 = SODIUM_PI * (float)ring / (float)SODIUM_SPHERE_RINGS;
        const float phi1 = SODIUM_PI * (float)(ring + 1) / (float)SODIUM_SPHERE_RINGS;
        for (uint32_t segment = 0; segment < SODIUM_SPHERE_SEGMENTS; segment++) {
            const float theta0 =
                2.0f * SODIUM_PI * (float)segment / (float)SODIUM_SPHERE_SEGMENTS;
            const float theta1 =
                2.0f * SODIUM_PI * (float)(segment + 1) / (float)SODIUM_SPHERE_SEGMENTS;
            const SodiumVec3 direction00 = sodium_sphere_direction(phi0, theta0);
            const SodiumVec3 direction10 = sodium_sphere_direction(phi1, theta0);
            const SodiumVec3 direction11 = sodium_sphere_direction(phi1, theta1);
            const SodiumVec3 direction01 = sodium_sphere_direction(phi0, theta1);
            const SodiumVec3 point00 = {center.x + direction00.x * radiusX,
                                        center.y + direction00.y * radiusY,
                                        center.z + direction00.z * radiusZ};
            const SodiumVec3 point10 = {center.x + direction10.x * radiusX,
                                        center.y + direction10.y * radiusY,
                                        center.z + direction10.z * radiusZ};
            const SodiumVec3 point11 = {center.x + direction11.x * radiusX,
                                        center.y + direction11.y * radiusY,
                                        center.z + direction11.z * radiusZ};
            const SodiumVec3 point01 = {center.x + direction01.x * radiusX,
                                        center.y + direction01.y * radiusY,
                                        center.z + direction01.z * radiusZ};
            const SodiumVec3 normal00 = SodiumVec3Normalize(
                (SodiumVec3){direction00.x / radiusX, direction00.y / radiusY,
                             direction00.z / radiusZ});
            const SodiumVec3 normal10 = SodiumVec3Normalize(
                (SodiumVec3){direction10.x / radiusX, direction10.y / radiusY,
                             direction10.z / radiusZ});
            const SodiumVec3 normal11 = SodiumVec3Normalize(
                (SodiumVec3){direction11.x / radiusX, direction11.y / radiusY,
                             direction11.z / radiusZ});
            const SodiumVec3 normal01 = SodiumVec3Normalize(
                (SodiumVec3){direction01.x / radiusX, direction01.y / radiusY,
                             direction01.z / radiusZ});
            sodium_push_quad3d_normals(vertices + index, point00, point01, point11, point10,
                                       normal00, normal01, normal11, normal10, color);
            index += 6;
        }
    }
}

void SodiumDrawCapsule(SodiumVec3 start, SodiumVec3 end, float radius, int rings, int slices,
                       SodiumColor color) {
    if (!sodium_vec3_finite(start) || !sodium_vec3_finite(end) || !(radius > 0.0f) ||
        !isfinite(radius) || rings < 2 || slices < 3) {
        return;
    }
    SodiumVec3 axis = SodiumVec3Subtract(end, start);
    const float length = SodiumVec3Length(axis);
    if (!(length > SODIUM_MIN_LENGTH)) {
        SodiumDrawSphere(start, radius, color);
        return;
    }
    axis = SodiumVec3Scale(axis, 1.0f / length);
    const SodiumVec3 fallbackUp =
        fabsf(axis.y) < 0.9f ? (SodiumVec3){0.0f, 1.0f, 0.0f} : (SodiumVec3){0.0f, 0.0f, 1.0f};
    const SodiumVec3 right = SodiumVec3Normalize(SodiumVec3Cross(axis, fallbackUp));
    const SodiumVec3 up = SodiumVec3Normalize(SodiumVec3Cross(right, axis));
    const uint64_t hemisphereCount = (uint64_t)rings * (uint64_t)slices * 6u;
    const uint64_t total = hemisphereCount * 2u + (uint64_t)slices * 6u;
    if (total > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)total, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    for (int hemisphere = 0; hemisphere < 2; hemisphere++) {
        const SodiumVec3 center = hemisphere == 0 ? end : start;
        const float directionSign = hemisphere == 0 ? 1.0f : -1.0f;
        for (int ring = 0; ring < rings; ring++) {
            const float phi0 = (0.5f * SODIUM_PI) * (float)ring / (float)rings;
            const float phi1 = (0.5f * SODIUM_PI) * (float)(ring + 1) / (float)rings;
            for (int slice = 0; slice < slices; slice++) {
                const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
                const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
                SodiumVec3 normals[4];
                SodiumVec3 points[4];
                const float phis[2] = {phi0, phi1};
                const float thetas[2] = {theta0, theta1};
                int corner = 0;
                for (int p = 0; p < 2; p++) {
                    for (int t = 0; t < 2; t++) {
                        const SodiumVec3 radial =
                            SodiumVec3Add(SodiumVec3Scale(right, cosf(thetas[t]) * sinf(phis[p])),
                                          SodiumVec3Scale(up, sinf(thetas[t]) * sinf(phis[p])));
                        normals[corner] = SodiumVec3Add(
                            SodiumVec3Scale(axis, directionSign * cosf(phis[p])), radial);
                        points[corner] = SodiumVec3Add(center, SodiumVec3Scale(normals[corner],
                                                                                radius));
                        corner++;
                    }
                }
                sodium_push_quad3d_normals(vertices + index, points[0], points[1], points[3],
                                           points[2], normals[0], normals[1], normals[3],
                                           normals[2], color);
                index += 6;
            }
        }
    }
    for (int slice = 0; slice < slices; slice++) {
        const float theta0 = 2.0f * SODIUM_PI * (float)slice / (float)slices;
        const float theta1 = 2.0f * SODIUM_PI * (float)(slice + 1) / (float)slices;
        const SodiumVec3 normal0 =
            SodiumVec3Add(SodiumVec3Scale(right, cosf(theta0)),
                          SodiumVec3Scale(up, sinf(theta0)));
        const SodiumVec3 normal1 =
            SodiumVec3Add(SodiumVec3Scale(right, cosf(theta1)),
                          SodiumVec3Scale(up, sinf(theta1)));
        const SodiumVec3 top0 = SodiumVec3Add(end, SodiumVec3Scale(normal0, radius));
        const SodiumVec3 top1 = SodiumVec3Add(end, SodiumVec3Scale(normal1, radius));
        const SodiumVec3 bottom0 = SodiumVec3Add(start, SodiumVec3Scale(normal0, radius));
        const SodiumVec3 bottom1 = SodiumVec3Add(start, SodiumVec3Scale(normal1, radius));
        vertices[index++] = sodium_make_vertex3d(bottom0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(top0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(bottom1, normal1, color);
        vertices[index++] = sodium_make_vertex3d(bottom1, normal1, color);
        vertices[index++] = sodium_make_vertex3d(top0, normal0, color);
        vertices[index++] = sodium_make_vertex3d(top1, normal1, color);
    }
}

void SodiumDrawTriangle3D(SodiumVec3 a, SodiumVec3 b, SodiumVec3 c, SodiumColor color) {
    if (!sodium_vec3_finite(a) || !sodium_vec3_finite(b) || !sodium_vec3_finite(c)) {
        return;
    }
    const SodiumVec3 cross = SodiumVec3Cross(SodiumVec3Subtract(b, a), SodiumVec3Subtract(c, a));
    if (!(SodiumVec3LengthSquared(cross) > SODIUM_MIN_LENGTH)) {
        return;
    }
    const SodiumVec3 normal = SodiumVec3Normalize(cross);
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        3, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID, kSodiumNoSpecular,
        SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    vertices[0] = sodium_make_vertex3d(a, normal, color);
    vertices[1] = sodium_make_vertex3d(b, normal, color);
    vertices[2] = sodium_make_vertex3d(c, normal, color);
}

void SodiumDrawTriangleStrip3D(const SodiumVec3* points, int count, SodiumColor color) {
    if (points == NULL || count < 3) {
        return;
    }
    const uint64_t vertexCount = (uint64_t)(count - 2) * 3u;
    if (vertexCount > UINT32_MAX) {
        return;
    }
    SodiumVertex3D* vertices = sodium_allocate_vertices3D(
        (uint32_t)vertexCount, SODIUM_RANGE_3D_TRIANGLES, SODIUM_WHITE_TEXTURE_ID,
        kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    uint32_t index = 0;
    for (int point = 0; point < count - 2; point++) {
        SodiumVec3 a = points[point];
        SodiumVec3 b = points[point + 1];
        SodiumVec3 c = points[point + 2];
        if (point % 2 != 0) {
            const SodiumVec3 temporary = b;
            b = c;
            c = temporary;
        }
        SodiumVec3 normal = {0.0f, 1.0f, 0.0f};
        if (sodium_vec3_finite(a) && sodium_vec3_finite(b) && sodium_vec3_finite(c)) {
            const SodiumVec3 cross =
                SodiumVec3Cross(SodiumVec3Subtract(b, a), SodiumVec3Subtract(c, a));
            if (SodiumVec3LengthSquared(cross) > SODIUM_MIN_LENGTH) {
                normal = SodiumVec3Normalize(cross);
            }
        }
        vertices[index++] = sodium_make_vertex3d(a, normal, color);
        vertices[index++] = sodium_make_vertex3d(b, normal, color);
        vertices[index++] = sodium_make_vertex3d(c, normal, color);
    }
}
void SodiumDrawLine3D(SodiumVec3 start, SodiumVec3 end, SodiumColor color) {
    if (!isfinite(start.x) || !isfinite(start.y) || !isfinite(start.z) || !isfinite(end.x) ||
        !isfinite(end.y) || !isfinite(end.z)) {
        return;
    }
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(2, SODIUM_RANGE_3D_LINES, SODIUM_WHITE_TEXTURE_ID,
                                       kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    vertices[0] = sodium_make_vertex3d(start, up, color);
    vertices[1] = sodium_make_vertex3d(end, up, color);
}

void SodiumDrawPoint3D(SodiumVec3 position, SodiumColor color) {
    if (!sodium_vec3_finite(position)) {
        return;
    }
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(6, SODIUM_RANGE_3D_LINES, SODIUM_WHITE_TEXTURE_ID,
                                       kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    const SodiumVec3 up = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 x = {SODIUM_POINT3D_RADIUS, 0.0f, 0.0f};
    const SodiumVec3 y = {0.0f, SODIUM_POINT3D_RADIUS, 0.0f};
    const SodiumVec3 z = {0.0f, 0.0f, SODIUM_POINT3D_RADIUS};
    vertices[0] = sodium_make_vertex3d(SodiumVec3Subtract(position, x), up, color);
    vertices[1] = sodium_make_vertex3d(SodiumVec3Add(position, x), up, color);
    vertices[2] = sodium_make_vertex3d(SodiumVec3Subtract(position, y), up, color);
    vertices[3] = sodium_make_vertex3d(SodiumVec3Add(position, y), up, color);
    vertices[4] = sodium_make_vertex3d(SodiumVec3Subtract(position, z), up, color);
    vertices[5] = sodium_make_vertex3d(SodiumVec3Add(position, z), up, color);
}

void SodiumDrawBoundingBox(SodiumBoundingBox box, SodiumColor color) {
    if (!sodium_vec3_finite(box.min) || !sodium_vec3_finite(box.max)) {
        return;
    }
    const SodiumVec3 minimum = SodiumVec3Min(box.min, box.max);
    const SodiumVec3 maximum = SodiumVec3Max(box.min, box.max);
    const SodiumVec3 corners[8] = {
        {minimum.x, minimum.y, minimum.z}, {maximum.x, minimum.y, minimum.z},
        {maximum.x, minimum.y, maximum.z}, {minimum.x, minimum.y, maximum.z},
        {minimum.x, maximum.y, minimum.z}, {maximum.x, maximum.y, minimum.z},
        {maximum.x, maximum.y, maximum.z}, {minimum.x, maximum.y, maximum.z}};
    static const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                     {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(24, SODIUM_RANGE_3D_LINES, SODIUM_WHITE_TEXTURE_ID,
                                   kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }
    for (int index = 0; index < 12; index++) {
        vertices[index * 2] =
            sodium_make_vertex3d(corners[edges[index][0]], (SodiumVec3){0.0f, 1.0f, 0.0f}, color);
        vertices[index * 2 + 1] =
            sodium_make_vertex3d(corners[edges[index][1]], (SodiumVec3){0.0f, 1.0f, 0.0f}, color);
    }
}

void SodiumDrawPlane3D(SodiumVec3 center, SodiumVec2 size, SodiumTexture texture,
                       SodiumColor tint) {
    if (!isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !(size.x > 0.0f) || !(size.y > 0.0f) || !isfinite(size.x) || !isfinite(size.y)) {
        return;
    }
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(6, SODIUM_RANGE_3D_TRIANGLES, sodium_texture3d_id(texture),
                                   kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const float halfWidth = size.x * 0.5f;
    const float halfLength = size.y * 0.5f;
    const SodiumVec3 normal = {0.0f, 1.0f, 0.0f};
    const SodiumVec3 a = {center.x - halfWidth, center.y, center.z - halfLength};
    const SodiumVec3 b = {center.x - halfWidth, center.y, center.z + halfLength};
    const SodiumVec3 c = {center.x + halfWidth, center.y, center.z + halfLength};
    const SodiumVec3 d = {center.x + halfWidth, center.y, center.z - halfLength};

    vertices[0] = sodium_make_vertex3d_uv(a, normal, (SodiumVec2){0.0f, 0.0f}, tint, 0);
    vertices[1] = sodium_make_vertex3d_uv(b, normal, (SodiumVec2){0.0f, 1.0f}, tint, 0);
    vertices[2] = sodium_make_vertex3d_uv(c, normal, (SodiumVec2){1.0f, 1.0f}, tint, 0);
    vertices[3] = sodium_make_vertex3d_uv(a, normal, (SodiumVec2){0.0f, 0.0f}, tint, 0);
    vertices[4] = sodium_make_vertex3d_uv(c, normal, (SodiumVec2){1.0f, 1.0f}, tint, 0);
    vertices[5] = sodium_make_vertex3d_uv(d, normal, (SodiumVec2){1.0f, 0.0f}, tint, 0);
}

void SodiumDrawBillboard(SodiumCamera3D camera, SodiumTexture texture, SodiumVec3 position,
                         float size, SodiumColor tint) {
    if (!(size > 0.0f) || !isfinite(size) || !isfinite(position.x) ||
        !isfinite(position.y) || !isfinite(position.z)) {
        return;
    }
    const SodiumVec3 forward =
        SodiumVec3Normalize(SodiumVec3Subtract(position, camera.position));
    if (SodiumVec3Dot(forward, forward) < SODIUM_MIN_LENGTH) {
        return;
    }
    SodiumVec3 up = SodiumVec3Normalize(camera.up);
    if (SodiumVec3Dot(up, up) < SODIUM_MIN_LENGTH) {
        const SodiumVec3 defaultUp = {0.0f, 1.0f, 0.0f};
        up = defaultUp;
    }
    const SodiumVec3 right = sodium_vec3_right(forward, up);
    const SodiumVec3 quadUp = SodiumVec3Cross(right, forward);
    SodiumVertex3D* vertices =
        sodium_allocate_vertices3D(6, SODIUM_RANGE_3D_TRIANGLES, sodium_texture3d_id(texture),
                                   kSodiumNoSpecular, SODIUM_DEFAULT_SHININESS);
    if (vertices == NULL) {
        return;
    }

    const SodiumVec3 offsetRight = SodiumVec3Scale(right, size * 0.5f);
    const SodiumVec3 offsetUp = SodiumVec3Scale(quadUp, size * 0.5f);
    const SodiumVec3 topLeft = SodiumVec3Subtract(SodiumVec3Add(position, offsetUp), offsetRight);
    const SodiumVec3 topRight = SodiumVec3Add(position, SodiumVec3Add(offsetUp, offsetRight));
    const SodiumVec3 bottomRight =
        SodiumVec3Subtract(position, SodiumVec3Subtract(offsetUp, offsetRight));
    const SodiumVec3 bottomLeft =
        SodiumVec3Subtract(position, SodiumVec3Add(offsetUp, offsetRight));

    vertices[0] =
        sodium_make_vertex3d_uv(topLeft, forward,
                                (SodiumVec2){0.0f, 0.0f}, tint, 1);
    vertices[1] =
        sodium_make_vertex3d_uv(topRight, forward,
                                (SodiumVec2){1.0f, 0.0f}, tint, 1);
    vertices[2] =
        sodium_make_vertex3d_uv(bottomRight, forward,
                                (SodiumVec2){1.0f, 1.0f}, tint, 1);
    vertices[3] =
        sodium_make_vertex3d_uv(topLeft, forward,
                                (SodiumVec2){0.0f, 0.0f}, tint, 1);
    vertices[4] =
        sodium_make_vertex3d_uv(bottomRight, forward,
                                (SodiumVec2){1.0f, 1.0f}, tint, 1);
    vertices[5] =
        sodium_make_vertex3d_uv(bottomLeft, forward,
                                (SodiumVec2){0.0f, 1.0f}, tint, 1);
}

SodiumRay3D SodiumGetScreenToWorldRay(SodiumVec2 position, SodiumCamera3D camera) {
    SodiumRay3D ray;
    ray.origin = camera.position;
    ray.direction = (SodiumVec3){0.0f, 0.0f, 0.0f};
    if (!ctx.initialized || !sodium_vec3_finite(camera.position) ||
        !sodium_vec3_finite(camera.target) || !isfinite(position.x) || !isfinite(position.y)) {
        return ray;
    }

    VkExtent2D extent = ctx.extent;
    if (ctx.passCount > 0 && ctx.currentPass < ctx.passCount) {
        extent = ctx.passes[ctx.currentPass].extent;
    }
    if (extent.width == 0 || extent.height == 0) {
        return ray;
    }

    const SodiumVec3 forward =
        SodiumVec3Normalize(SodiumVec3Subtract(camera.target, camera.position));
    if (SodiumVec3Dot(forward, forward) < SODIUM_MIN_LENGTH) {
        return ray;
    }
    SodiumVec3 up = SodiumVec3Normalize(camera.up);
    if (SodiumVec3Dot(up, up) < SODIUM_MIN_LENGTH) {
        const SodiumVec3 defaultUp = {0.0f, 1.0f, 0.0f};
        up = defaultUp;
    }
    const SodiumVec3 right = sodium_vec3_right(forward, up);
    const SodiumVec3 cameraUp = SodiumVec3Cross(right, forward);

    float fovy = camera.fovy;
    if (!(fovy > 0.0f) || !isfinite(fovy)) {
        fovy = SODIUM_DEFAULT_FOVY;
    }
    const float width = (float)extent.width;
    const float height = (float)extent.height;
    const float aspect = width / height;
    const float ndcX = position.x / width * 2.0f - 1.0f;
    const float ndcY = position.y / height * 2.0f - 1.0f;

    if (camera.projection == SODIUM_PROJECTION_ORTHOGRAPHIC) {
        const float halfHeight = fovy * 0.5f;
        const float halfWidth = halfHeight * aspect;
        ray.origin = SodiumVec3Add(
            SodiumVec3Add(camera.position, SodiumVec3Scale(right, ndcX * halfWidth)),
            SodiumVec3Scale(cameraUp, -ndcY * halfHeight));
        ray.direction = forward;
    } else {
        const float tanHalf = tanf(fovy * 0.5f * SODIUM_DEGREES_TO_RADIANS);
        const SodiumVec3 direction = SodiumVec3Add(
            SodiumVec3Add(forward, SodiumVec3Scale(right, ndcX * aspect * tanHalf)),
            SodiumVec3Scale(cameraUp, -ndcY * tanHalf));
        ray.direction = SodiumVec3Normalize(direction);
    }
    return ray;
}

void SodiumSetBlendMode(SodiumBlendMode mode) {
    if (mode < SODIUM_BLEND_ALPHA || mode >= SODIUM_BLEND_MODE_COUNT) {
        return;
    }
    ctx.blendMode = mode;
}

void SodiumSetBlendMode3D(SodiumBlendMode mode) {
    if (!ctx.initialized || mode < SODIUM_BLEND_ALPHA || mode >= SODIUM_BLEND_MODE_COUNT) {
        return;
    }
    ctx.blendMode3D = mode;
}

SodiumBlendMode SodiumGetBlendMode3D(void) {
    return ctx.initialized ? ctx.blendMode3D : SODIUM_BLEND_ALPHA;
}

void SodiumSetDepthTest3D(int enabled) {
    if (!ctx.initialized) {
        return;
    }
    ctx.depthTest3D = enabled != 0;
}

int SodiumIsDepthTest3D(void) {
    return ctx.initialized ? ctx.depthTest3D : 1;
}

void SodiumSetDepthWrite3D(int enabled) {
    if (!ctx.initialized) {
        return;
    }
    ctx.depthWrite3D = enabled != 0;
}

int SodiumIsDepthWrite3D(void) {
    return ctx.initialized ? ctx.depthWrite3D : 1;
}

void SodiumSetCullMode3D(SodiumCullMode3D mode) {
    if (!ctx.initialized || mode < SODIUM_CULL_NONE || mode > SODIUM_CULL_BACK) {
        return;
    }
    ctx.cullMode3D = mode;
}

SodiumCullMode3D SodiumGetCullMode3D(void) {
    return ctx.initialized ? ctx.cullMode3D : SODIUM_CULL_NONE;
}

void SodiumResetRenderState3D(void) {
    if (!ctx.initialized) {
        return;
    }
    ctx.depthTest3D = 1;
    ctx.depthWrite3D = 1;
    ctx.cullMode3D = SODIUM_CULL_NONE;
    ctx.blendMode3D = SODIUM_BLEND_ALPHA;
}

int SodiumTakeScreenshot(const char* fileName) {
    if (!ctx.initialized || fileName == NULL || fileName[0] == '\0' ||
        strlen(fileName) >= sizeof ctx.screenshotPath) {
        sodium_set_error("invalid screenshot path");
        return 0;
    }
    if (!ctx.frameActive) {
        sodium_set_error("screenshots must be requested during a frame");
        return 0;
    }
    if (!ctx.swapchainTransferSupported) {
        sodium_set_error("swapchain does not support transfer source usage");
        return 0;
    }
    snprintf(ctx.screenshotPath, sizeof ctx.screenshotPath, "%s", fileName);
    ctx.screenshotRequested = 1;
    return 1;
}

void SodiumDrawMesh(const SodiumMeshVertex* vertices, int count, SodiumTexture texture,
                    SodiumColor tint) {
    if (vertices == NULL || count <= 0 || count % 3 != 0) {
        return;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    if (texture.id != 0) {
        if (sodium_get_texture(texture) == NULL) {
            return;
        }
        textureId = texture.id;
    }
    if (!ctx.frameActive) {
        return;
    }

    SodiumVertex* target = sodium_allocate_vertices((uint32_t)count, textureId);
    if (target == NULL) {
        return;
    }

    for (int index = 0; index < count; index++) {
        const SodiumMeshVertex* source = &vertices[index];
        SodiumColor color;
        color.r = (unsigned char)((unsigned int)source->color.r * tint.r / 255u);
        color.g = (unsigned char)((unsigned int)source->color.g * tint.g / 255u);
        color.b = (unsigned char)((unsigned int)source->color.b * tint.b / 255u);
        color.a = (unsigned char)((unsigned int)source->color.a * tint.a / 255u);
        target[index] = sodium_make_vertex_uv(source->x, source->y, source->u, source->v, color);
    }
}

void SodiumSetMSAA(int samples) {
    if (!ctx.initialized) {
        sodium_set_error("call SodiumSetMSAA after SodiumInitWindow");
        return;
    }
    if (!sodium_check_thread()) {
        return;
    }
    if (ctx.frameActive) {
        sodium_set_error("call SodiumSetMSAA outside a frame");
        return;
    }
    if (samples < 1) {
        samples = 1;
    }
    if (samples != 1 && samples != 2 && samples != 4 && samples != 8) {
        sodium_set_error("unsupported MSAA sample count");
        return;
    }
    if ((uint32_t)samples == ctx.sampleCount) {
        return;
    }
    if (samples > 1 && !sodium_supports_sample_count((uint32_t)samples)) {
        sodium_set_error("MSAA sample count not supported by the device");
        return;
    }

    vkDeviceWaitIdle(ctx.device);
    ctx.sampleCount = (uint32_t)samples;
    sodium_destroy_swapchain();
    if (!sodium_create_swapchain() || !sodium_rebuild_render_target_msaa()) {
        ctx.running = 0;
    }
}

void SodiumBeginScissorWorld(float x, float y, float width, float height) {
    if (!ctx.initialized) {
        return;
    }
    if (ctx.transformCount == 0) {
        SodiumBeginScissor(x, y, width, height);
        return;
    }
    const SodiumTransform* transform = &ctx.transforms[ctx.transformCount - 1];
    const SodiumVec2 corners[4] = {
        sodium_transform_point(transform, x, y),
        sodium_transform_point(transform, x + width, y),
        sodium_transform_point(transform, x + width, y + height),
        sodium_transform_point(transform, x, y + height),
    };
    float minX = corners[0].x;
    float minY = corners[0].y;
    float maxX = corners[0].x;
    float maxY = corners[0].y;
    for (int index = 1; index < 4; index++) {
        if (corners[index].x < minX) minX = corners[index].x;
        if (corners[index].y < minY) minY = corners[index].y;
        if (corners[index].x > maxX) maxX = corners[index].x;
        if (corners[index].y > maxY) maxY = corners[index].y;
    }
    SodiumBeginScissor(minX, minY, maxX - minX, maxY - minY);
}

int SodiumSaveImage(const char* fileName, int width, int height, SodiumPixelFormat format,
                    const void* pixels) {
    if (!ctx.initialized || fileName == NULL || width <= 0 || height <= 0 || pixels == NULL) {
        sodium_set_error("invalid image request");
        return 0;
    }
    SDL_PixelFormat sdlFormat = SDL_PIXELFORMAT_UNKNOWN;
    int bytesPerPixel = 0;
    if (!sodium_pixel_format(format, &sdlFormat, &bytesPerPixel)) {
        sodium_set_error("unsupported pixel format");
        return 0;
    }
    return sodium_write_png(fileName, width, height, sdlFormat, bytesPerPixel, pixels);
}

int SodiumExportImage(SodiumImage image, const char* fileName) {
    if (!sodium_image_valid(&image) || fileName == NULL) {
        sodium_set_error("invalid image export");
        return 0;
    }
    return sodium_write_png(fileName, image.width, image.height, SDL_PIXELFORMAT_ABGR8888, 4,
                            image.pixels);
}

void SodiumDrawMeshInstanced(const SodiumMeshVertex* vertices, int count,
                             const SodiumInstance2D* instances, int instanceCount,
                             SodiumTexture texture, SodiumColor tint) {
    if (!ctx.initialized || !ctx.frameActive || vertices == NULL || count <= 0 ||
        count % 3 != 0 || instances == NULL || instanceCount <= 0 ||
        (uint64_t)count > UINT32_MAX || (uint64_t)instanceCount > UINT32_MAX) {
        return;
    }
    uint32_t textureId = SODIUM_WHITE_TEXTURE_ID;
    if (texture.id != 0) {
        if (sodium_get_texture(texture) == NULL) {
            return;
        }
        textureId = texture.id;
    }
    for (int index = 0; index < instanceCount; index++) {
        const SodiumInstance2D* instance = &instances[index];
        if (!isfinite(instance->position.x) || !isfinite(instance->position.y) ||
            !isfinite(instance->rotation) || !isfinite(instance->scale.x) ||
            !isfinite(instance->scale.y) || !(instance->scale.x > 0.0f) ||
            !(instance->scale.y > 0.0f)) {
            return;
        }
    }
    if ((size_t)instanceCount > SIZE_MAX / sizeof(SodiumInstanceData)) {
        return;
    }
    SodiumInstanceData* data = malloc((size_t)instanceCount * sizeof(SodiumInstanceData));
    if (data == NULL) {
        return;
    }
    for (int index = 0; index < instanceCount; index++) {
        sodium_write_instance2d(&data[index], &instances[index], tint);
    }
    uint32_t firstInstance = 0;
    const int appended = sodium_append_instances(data, (uint32_t)instanceCount, &firstInstance);
    free(data);
    if (!appended) {
        return;
    }
    SodiumVertex* target = sodium_allocate_vertices_instanced(
        (uint32_t)count, textureId, firstInstance, (uint32_t)instanceCount);
    if (target == NULL) {
        return;
    }
    for (int index = 0; index < count; index++) {
        const SodiumMeshVertex* source = &vertices[index];
        const SodiumColor color = {
            (unsigned char)((unsigned int)source->color.r * tint.r / 255u),
            (unsigned char)((unsigned int)source->color.g * tint.g / 255u),
            (unsigned char)((unsigned int)source->color.b * tint.b / 255u),
            (unsigned char)((unsigned int)source->color.a * tint.a / 255u)};
        target[index].x = source->x;
        target[index].y = source->y;
        target[index].u = source->u;
        target[index].v = source->v;
        target[index].r = sodium_srgb_table[color.r];
        target[index].g = sodium_srgb_table[color.g];
        target[index].b = sodium_srgb_table[color.b];
        target[index].a = (float)color.a / SODIUM_COLOR_SCALE;
    }
}

SodiumRectangle SodiumSpriteFrameRect(SodiumSpriteSheet sheet, int frame,
                                      SodiumTexture texture) {
    SodiumRectangle rectangle = {0};
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || sheet.columns <= 0 || sheet.rows <= 0 ||
        sheet.rows > INT_MAX / sheet.columns || frame < 0 ||
        frame >= sheet.columns * sheet.rows) {
        return rectangle;
    }
    rectangle.width = (float)data->width / (float)sheet.columns;
    rectangle.height = (float)data->height / (float)sheet.rows;
    rectangle.x = (float)(frame % sheet.columns) * rectangle.width;
    rectangle.y = (float)(frame / sheet.columns) * rectangle.height;
    return rectangle;
}

void SodiumDrawSprite(SodiumTexture texture, SodiumSpriteSheet sheet, int frame,
                      SodiumRectangle dest, SodiumVec2 origin, float rotation, int flipX,
                      int flipY, SodiumColor tint) {
    const SodiumRectangle source = SodiumSpriteFrameRect(sheet, frame, texture);
    if (source.width <= 0.0f || source.height <= 0.0f) {
        return;
    }
    SodiumDrawTextureEx(texture, source, dest, origin, rotation, flipX, flipY, tint);
}

static void sodium_play_sprite(SodiumSpritePlayer* player) {
    if (player == NULL) {
        return;
    }
    player->frame = 0;
    player->elapsed = 0.0f;
    player->playing = 1;
}

static void sodium_update_sprite(SodiumSpritePlayer* player, int frameCount, float frameTime,
                                 int loop, float deltaTime) {
    if (player == NULL || !player->playing) {
        return;
    }
    if (frameCount <= 1 || frameTime <= 0.0f) {
        player->frame = 0;
        return;
    }
    if (!(deltaTime >= 0.0f) || !isfinite(deltaTime)) {
        return;
    }
    if (player->frame < 0 || player->frame >= frameCount) {
        player->frame = 0;
    }
    const double total = (double)player->elapsed + (double)deltaTime;
    if (total < (double)frameTime) {
        player->elapsed = (float)total;
        return;
    }
    const double steps = floor(total / (double)frameTime);
    player->elapsed = (float)(total - steps * (double)frameTime);
    if (!loop) {
        if (steps >= (double)(frameCount - player->frame)) {
            player->frame = frameCount - 1;
            player->elapsed = 0.0f;
            player->playing = 0;
        } else {
            player->frame += (int)steps;
        }
    } else {
        const double advance = fmod(steps, (double)frameCount);
        player->frame = (int)fmod((double)player->frame + advance, (double)frameCount);
    }
}

void SodiumPlaySpriteAnimation(SodiumSpritePlayer* player,
                               const SodiumSpriteAnimation* animation) {
    if (player == NULL || animation == NULL) {
        return;
    }
    sodium_play_sprite(player);
}

void SodiumUpdateSpriteAnimation(SodiumSpritePlayer* player,
                                 const SodiumSpriteAnimation* animation, float deltaTime) {
    if (player == NULL || animation == NULL) {
        return;
    }
    sodium_update_sprite(player, animation->frameCount, animation->frameTime, animation->loop,
                         deltaTime);
}

void SodiumDrawSpriteAnimation(SodiumTexture texture, const SodiumSpriteAnimation* animation,
                               const SodiumSpritePlayer* player, SodiumRectangle dest,
                               SodiumVec2 origin, float rotation, int flipX, int flipY,
                               SodiumColor tint) {
    if (animation == NULL || player == NULL || animation->frameCount <= 0) {
        return;
    }
    int frame = player->frame;
    if (frame < 0) {
        frame = 0;
    }
    if (frame >= animation->frameCount) {
        frame = animation->frameCount - 1;
    }
    SodiumDrawSprite(texture, animation->sheet, animation->firstFrame + frame, dest, origin,
                     rotation, flipX, flipY, tint);
}

void SodiumUpdateParticles(SodiumParticle* particles, int count, SodiumVec2 gravity,
                           float drag, float deltaTime) {
    if (particles == NULL || count <= 0 || !(deltaTime > 0.0f) || !isfinite(deltaTime)) {
        return;
    }
    float damping = 1.0f;
    if (drag > 0.0f) {
        damping = powf(drag, deltaTime);
    }
    for (int index = 0; index < count; index++) {
        SodiumParticle* particle = &particles[index];
        if (particle->life <= 0.0f) {
            continue;
        }
        particle->life -= deltaTime;
        if (particle->life <= 0.0f) {
            particle->life = 0.0f;
            continue;
        }
        particle->velocity.x = (particle->velocity.x + gravity.x * deltaTime) * damping;
        particle->velocity.y = (particle->velocity.y + gravity.y * deltaTime) * damping;
        particle->position.x += particle->velocity.x * deltaTime;
        particle->position.y += particle->velocity.y * deltaTime;
    }
}

void SodiumDrawParticles(const SodiumParticle* particles, int count) {
    if (particles == NULL || count <= 0) {
        return;
    }
    for (int index = 0; index < count; index++) {
        const SodiumParticle* particle = &particles[index];
        if (particle->life <= 0.0f || particle->size <= 0.0f) {
            continue;
        }
        float ratio = 1.0f;
        if (particle->maxLife > 0.0f) {
            ratio = particle->life / particle->maxLife;
            if (ratio > 1.0f) {
                ratio = 1.0f;
            }
        }
        SodiumColor color = particle->color;
        color.a = (unsigned char)((float)color.a * ratio);
        const float radius = particle->size * (0.25f + 0.75f * ratio);
        SodiumDrawCircle(particle->position.x, particle->position.y, radius, color);
    }
}

void SodiumDrawNineSliceEx(SodiumTexture texture, SodiumRectangle source, SodiumRectangle dest,
                           float left, float top, float right, float bottom, SodiumVec2 origin,
                           float rotation, SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL || source.width <= 0.0f || source.height <= 0.0f || dest.width <= 0.0f ||
        dest.height <= 0.0f) {
        return;
    }
    if (left < 0.0f) {
        left = 0.0f;
    }
    if (top < 0.0f) {
        top = 0.0f;
    }
    if (right < 0.0f) {
        right = 0.0f;
    }
    if (bottom < 0.0f) {
        bottom = 0.0f;
    }
    if (left + right > source.width && left + right > 0.0f) {
        const float scale = source.width / (left + right);
        left *= scale;
        right *= scale;
    }
    if (top + bottom > source.height && top + bottom > 0.0f) {
        const float scale = source.height / (top + bottom);
        top *= scale;
        bottom *= scale;
    }

    float destLeft = left;
    float destRight = right;
    float destTop = top;
    float destBottom = bottom;
    if (destLeft + destRight > dest.width) {
        const float scale = dest.width / (destLeft + destRight);
        destLeft *= scale;
        destRight *= scale;
    }
    if (destTop + destBottom > dest.height) {
        const float scale = dest.height / (destTop + destBottom);
        destTop *= scale;
        destBottom *= scale;
    }

    const float sourceX[3] = {source.x, source.x + left, source.x + source.width - right};
    const float sourceY[3] = {source.y, source.y + top, source.y + source.height - bottom};
    const float sourceW[3] = {left, source.width - left - right, right};
    const float sourceH[3] = {top, source.height - top - bottom, bottom};
    const float destX[3] = {dest.x, dest.x + destLeft, dest.x + dest.width - destRight};
    const float destY[3] = {dest.y, dest.y + destTop, dest.y + dest.height - destBottom};
    const float destW[3] = {destLeft, dest.width - destLeft - destRight, destRight};
    const float destH[3] = {destTop, dest.height - destTop - destBottom, destBottom};
    const SodiumVec2 pivot = {dest.x + origin.x, dest.y + origin.y};

    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            if (sourceW[column] <= 0.0f || sourceH[row] <= 0.0f || destW[column] <= 0.0f ||
                destH[row] <= 0.0f) {
                continue;
            }
            const SodiumRectangle sourceRect = {sourceX[column], sourceY[row], sourceW[column],
                                                sourceH[row]};
            const SodiumRectangle destRect = {destX[column], destY[row], destW[column],
                                              destH[row]};
            const SodiumVec2 pieceOrigin = {pivot.x - destRect.x, pivot.y - destRect.y};
            SodiumDrawTextureEx(texture, sourceRect, destRect, pieceOrigin, rotation, 0, 0,
                                tint);
        }
    }
}

void SodiumDrawNineSlice(SodiumTexture texture, SodiumRectangle dest, float border,
                         SodiumColor tint) {
    const SodiumTextureData* data = sodium_get_texture(texture);
    if (data == NULL) {
        return;
    }
    const SodiumRectangle source = {0.0f, 0.0f, (float)data->width, (float)data->height};
    SodiumDrawNineSliceEx(texture, source, dest, border, border, border, border,
                          (SodiumVec2){0.0f, 0.0f}, 0.0f, tint);
}

void SodiumPlaySpriteClip(SodiumSpritePlayer* player, const SodiumSpriteClip* clip) {
    if (player == NULL || clip == NULL || clip->frames == NULL || clip->frameCount <= 0) {
        return;
    }
    sodium_play_sprite(player);
}

void SodiumUpdateSpriteClip(SodiumSpritePlayer* player, const SodiumSpriteClip* clip,
                            float deltaTime) {
    if (player == NULL || clip == NULL || clip->frames == NULL || clip->frameCount <= 0) {
        return;
    }
    sodium_update_sprite(player, clip->frameCount, clip->frameTime, clip->loop, deltaTime);
}

void SodiumDrawSpriteClip(SodiumTexture texture, const SodiumSpriteClip* clip,
                          const SodiumSpritePlayer* player, SodiumRectangle dest,
                          SodiumVec2 origin, float rotation, int flipX, int flipY,
                          SodiumColor tint) {
    if (clip == NULL || clip->frames == NULL || player == NULL || clip->frameCount <= 0) {
        return;
    }
    int frame = player->frame;
    if (frame < 0) {
        frame = 0;
    }
    if (frame >= clip->frameCount) {
        frame = clip->frameCount - 1;
    }
    const SodiumRectangle source = clip->frames[frame];
    if (source.width <= 0.0f || source.height <= 0.0f) {
        return;
    }
    SodiumDrawTextureEx(texture, source, dest, origin, rotation, flipX, flipY, tint);
}

struct SodiumParticleSystem {
    SodiumParticle* particles;
    int capacity;
    SodiumParticleEmitter emitter;
    SodiumVec2 gravity;
    float drag;
    float accumulator;
    unsigned int seed;
};

static float sodium_particle_random(SodiumParticleSystem* system, float low, float high) {
    system->seed = system->seed * 1664525u + 1013904223u;
    const float unit = (float)(system->seed >> 8) / 16777216.0f;
    return low + unit * (high - low);
}

SodiumParticleSystem* SodiumCreateParticleSystem(int capacity) {
    if (capacity <= 0 || (size_t)capacity > SIZE_MAX / sizeof(SodiumParticle)) {
        sodium_set_error("invalid particle capacity");
        return NULL;
    }
    SodiumParticleSystem* system = calloc(1, sizeof *system);
    if (system == NULL) {
        sodium_set_error("out of memory");
        return NULL;
    }
    system->particles = calloc((size_t)capacity, sizeof(SodiumParticle));
    if (system->particles == NULL) {
        free(system);
        sodium_set_error("out of memory");
        return NULL;
    }
    system->capacity = capacity;
    system->drag = 1.0f;
    system->emitter.lifeMin = 0.5f;
    system->emitter.lifeMax = 1.0f;
    system->emitter.sizeMin = 2.0f;
    system->emitter.sizeMax = 4.0f;
    system->emitter.color = (SodiumColor){255, 255, 255, 255};
    system->seed = (unsigned int)SDL_GetPerformanceCounter();
    return system;
}

void SodiumDestroyParticleSystem(SodiumParticleSystem* system) {
    if (system == NULL) {
        return;
    }
    free(system->particles);
    free(system);
}

void SodiumSetParticleEmitter(SodiumParticleSystem* system, SodiumParticleEmitter emitter) {
    if (system == NULL) {
        return;
    }
    system->emitter = emitter;
}

void SodiumSetParticlePhysics(SodiumParticleSystem* system, SodiumVec2 gravity, float drag) {
    if (system == NULL) {
        return;
    }
    system->gravity = gravity;
    system->drag = drag;
}

void SodiumEmitParticles(SodiumParticleSystem* system, int count) {
    if (system == NULL || count <= 0) {
        return;
    }
    SodiumParticleEmitter* emitter = &system->emitter;
    float lifeMin = emitter->lifeMin;
    float lifeMax = emitter->lifeMax;
    if (lifeMax < lifeMin) {
        const float swap = lifeMin;
        lifeMin = lifeMax;
        lifeMax = swap;
    }
    float sizeMin = emitter->sizeMin;
    float sizeMax = emitter->sizeMax;
    if (sizeMax < sizeMin) {
        const float swap = sizeMin;
        sizeMin = sizeMax;
        sizeMax = swap;
    }
    int emitted = 0;
    for (int index = 0; index < system->capacity && emitted < count; index++) {
        SodiumParticle* particle = &system->particles[index];
        if (particle->life > 0.0f) {
            continue;
        }
        particle->position = emitter->position;
        particle->velocity.x =
            emitter->velocity.x + sodium_particle_random(system, -emitter->spread.x,
                                                         emitter->spread.x);
        particle->velocity.y =
            emitter->velocity.y + sodium_particle_random(system, -emitter->spread.y,
                                                         emitter->spread.y);
        particle->color = emitter->color;
        particle->size = sodium_particle_random(system, sizeMin, sizeMax);
        particle->maxLife = sodium_particle_random(system, lifeMin, lifeMax);
        particle->life = particle->maxLife;
        emitted++;
    }
}

void SodiumUpdateParticleSystem(SodiumParticleSystem* system, float deltaTime) {
    if (system == NULL || !(deltaTime > 0.0f) || !isfinite(deltaTime)) {
        return;
    }
    if (system->emitter.rate > 0.0f) {
        system->accumulator += system->emitter.rate * deltaTime;
        if (system->accumulator > (float)system->capacity) {
            system->accumulator = (float)system->capacity;
        }
        int emit = (int)system->accumulator;
        if (emit > system->capacity) {
            emit = system->capacity;
        }
        if (emit > 0) {
            system->accumulator -= (float)emit;
            SodiumEmitParticles(system, emit);
        }
    }
    SodiumUpdateParticles(system->particles, system->capacity, system->gravity, system->drag,
                          deltaTime);
}

void SodiumDrawParticleSystem(const SodiumParticleSystem* system) {
    if (system == NULL) {
        return;
    }
    SodiumDrawParticles(system->particles, system->capacity);
}

int SodiumGetParticleCount(const SodiumParticleSystem* system) {
    if (system == NULL) {
        return 0;
    }
    int count = 0;
    for (int index = 0; index < system->capacity; index++) {
        if (system->particles[index].life > 0.0f) {
            count++;
        }
    }
    return count;
}
