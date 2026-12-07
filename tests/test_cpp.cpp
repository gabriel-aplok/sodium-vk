#include "test.h"

#include <sodium.hpp>

int main(void) {
    using namespace sodium;

    CHECK_NEAR(sodium::lerp(0.0f, 10.0f, 0.25f), 2.5, 0.0001);
    const Vec2 middle = lerpVec2({0.0f, 0.0f}, {10.0f, 20.0f}, 0.5f);
    CHECK_NEAR(middle.x, 5.0, 0.0001);
    CHECK_NEAR(middle.y, 10.0, 0.0001);
    CHECK_NEAR(easeValue(EaseLinear, 0.25f), 0.25, 0.0001);

    CHECK(rectsOverlap({0.0f, 0.0f, 10.0f, 10.0f}, {5.0f, 5.0f, 10.0f, 10.0f}));
    CHECK(!rectsOverlap({0.0f, 0.0f, 10.0f, 10.0f}, {20.0f, 20.0f, 5.0f, 5.0f}));
    CHECK(circlesOverlap({0.0f, 0.0f}, 5.0f, {6.0f, 0.0f}, 5.0f));
    CHECK(!circlesOverlap({0.0f, 0.0f}, 1.0f, {5.0f, 0.0f}, 1.0f));
    CHECK(circleRectangleOverlap({0.0f, 0.0f}, 5.0f, {3.0f, -1.0f, 2.0f, 2.0f}));
    CHECK(!circleRectangleOverlap({0.0f, 0.0f}, 1.0f, {5.0f, 5.0f, 1.0f, 1.0f}));

    Tween tween = {};
    startTween(&tween, 0.0f, 10.0f, 1.0f, EaseLinear);
    CHECK(!isTweenDone(&tween));
    CHECK_NEAR(updateTween(&tween, 0.5f), 5.0, 0.001);
    CHECK_NEAR(updateTween(&tween, 0.5f), 10.0, 0.001);
    CHECK(isTweenDone(&tween));
    CHECK_NEAR(tweenValue(&tween), 10.0, 0.001);

    Vec2Tween vecTween = {};
    startVec2Tween(&vecTween, {0.0f, 0.0f}, {10.0f, 20.0f}, 1.0f, EaseLinear);
    const Vec2 vecEnd = updateVec2Tween(&vecTween, 1.0f);
    CHECK_NEAR(vecEnd.x, 10.0, 0.001);
    CHECK_NEAR(vecEnd.y, 20.0, 0.001);
    CHECK(isVec2TweenDone(&vecTween));

    Timer timer = {};
    startTimer(&timer, 0.5, false);
    CHECK(isTimerRunning(&timer));
    updateTimer(&timer, 0.25);
    CHECK_NEAR(timerProgress(&timer), 0.5, 0.001);
    updateTimer(&timer, 0.25);
    CHECK(isTimerDone(&timer));
    CHECK_NEAR(timerRemaining(&timer), 0.0, 0.001);
    stopTimer(&timer);
    CHECK(!isTimerRunning(&timer));

    SpatialGrid* grid = createSpatialGrid({0.0f, 0.0f, 100.0f, 100.0f}, 10, 10);
    CHECK(grid != nullptr);
    CHECK(insertSpatialItem(grid, {10.0f, 10.0f, 5.0f, 5.0f}, 7) == 0);
    CHECK(insertSpatialItem(grid, {90.0f, 90.0f, 5.0f, 5.0f}, 9) == 1);
    CHECK(spatialItemCount(grid) == 2);
    int items[8];
    CHECK(querySpatialGrid(grid, {0.0f, 0.0f, 20.0f, 20.0f}, items, 8) == 1);
    CHECK(items[0] == 0);
    CHECK(querySpatialCircle(grid, {92.0f, 92.0f}, 5.0f, items, 8) == 1);
    CHECK(items[0] == 1);
    Rectangle rectangle;
    int id = 0;
    CHECK(spatialItem(grid, 0, &rectangle, &id));
    CHECK(id == 7);
    destroySpatialGrid(grid);

    char wrapped[64];
    const char* source = "alpha beta";
    const int bytes = wrapText(source, 12.0f, 0.0f, wrapped, (int)sizeof wrapped);
    CHECK(bytes == (int)strlen(source) + 1);
    CHECK(strcmp(wrapped, source) == 0);

    setRandomSeed(1234);
    const int first = randomValue(1, 6);
    setRandomSeed(1234);
    CHECK(randomValue(1, 6) == first);
    const float random = randomFloat(0.0f, 1.0f);
    CHECK(random >= 0.0f && random <= 1.0f);

    CHECK(saveFileText("sodium_cpp_test.txt", "cpp wrapper"));
    char* text = loadFileText("sodium_cpp_test.txt");
    CHECK(text != nullptr);
    if (text != nullptr) {
        CHECK(strcmp(text, "cpp wrapper") == 0);
        freeMemory(text);
    }
    remove("sodium_cpp_test.txt");

    Dir* dir = openDirectory(".");
    CHECK(dir != nullptr);
    if (dir != nullptr) {
        CHECK(readDirectory(dir) != nullptr);
        closeDirectory(dir);
    }

    CHECK(!setWindowState(WindowResizable));
    CHECK(!clearWindowState(WindowResizable));
    CHECK(windowState() == 0);
    CHECK_NEAR(windowOpacity(), 1.0, 0.0001);
    CHECK(!setWindowOpacity(0.5f));
    CHECK(!setWindowMinimumSize(320, 240));
    int minimumWidth = 0;
    int minimumHeight = 0;
    windowMinimumSize(&minimumWidth, &minimumHeight);
    CHECK(minimumWidth == 0 && minimumHeight == 0);
    CHECK(!setMouseCursor(CursorHand));
    CHECK(mouseCursor() == CursorArrow);
    CHECK(!isKeyReleased(SODIUM_KEY_SPACE));
    CHECK(keyPressed() == SODIUM_KEY_UNKNOWN);
    CHECK(!isMouseButtonReleased(SODIUM_MOUSE_LEFT));
    CHECK_NEAR(mouseWheel(), 0.0, 0.0001);
    const Vec2 mouseDeltaValue = mouseDelta();
    CHECK_NEAR(mouseDeltaValue.x, 0.0, 0.0001);
    CHECK(touchCount() == 0);
    const Vec2 touch = touchPosition(0);
    CHECK_NEAR(touch.x, 0.0, 0.0001);

    const Camera3D camera3D = {{0.0f, 2.0f, 5.0f}, {0.0f, 0.0f, 0.0f},
                               {0.0f, 1.0f, 0.0f}, 45.0f, ProjectionPerspective};
    beginMode3D(camera3D);
    drawCube({0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f, {255, 255, 255, 255});
    drawCubeWires({0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f, {255, 255, 255, 255});
    drawSphere({0.0f, 0.0f, 0.0f}, 1.0f, {255, 255, 255, 255});
    drawSphereWires({0.0f, 0.0f, 0.0f}, 1.0f, 8, 12, {255, 255, 255, 255});
    drawPoint3D({0.0f, 0.0f, 0.0f}, {255, 255, 255, 255});
    drawGrid(4, 1.0f);
    drawLine3D({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {255, 255, 255, 255});
    drawPlane3D({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, (Texture){0}, {255, 255, 255, 255});
    drawBillboard(camera3D, (Texture){0}, {0.0f, 0.0f, 0.0f}, 1.0f,
                  {255, 255, 255, 255});
    float rayDistance = 0.0f;
    CHECK(ray3DSphereHit({{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}},
                         {0.0f, 0.0f, 0.0f}, 1.0f, &rayDistance));
    CHECK_NEAR(rayDistance, 4.0, 0.001);
    CHECK(ray3DPlaneHit({{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}}, {0.0f, 0.0f, 0.0f},
                        {0.0f, 0.0f, 1.0f}, &rayDistance));
    CHECK_NEAR(rayDistance, 5.0, 0.001);
    const BoundingBox box = {{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    CHECK(ray3DBoxHit({{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}}, box, &rayDistance));
    CHECK_NEAR(rayDistance, 4.0, 0.001);
    const Ray3D noRay = getScreenToWorldRay({0.0f, 0.0f}, camera3D);
    CHECK_NEAR(noRay.direction.z, 0.0, 0.001);
    CHECK(!setLightDirection3D({1.0f, 0.0f, 0.0f}));
    CHECK(!setLightAmbient3D(0.5f));
    CHECK_NEAR(lightDirection3D().x, 0.0, 0.001);
    CHECK_NEAR(lightAmbient3D(), 0.0, 0.001);
    CHECK(!setLightEnabled3D(true));
    CHECK(!isLightEnabled3D());
    resetLight3D();
    CHECK(loadShader3D("void main() {}", nullptr).id == 0);
    CHECK(!isMeshShaderSupported());
    CHECK(loadMeshShader("void main() {}", "void main() {}").id == 0);
    drawMeshShaderTasks((Shader){0}, (Texture){0}, 1, 1, 1);
    CHECK(!setShaderTexture((Shader){0}, 0, (Texture){0}));
    CHECK(renderTargetDepthTexture((RenderTarget){0}).id == 0);
    CHECK(loadRenderTargetDepth(0, 0).id == 0);
    RenderTargetDesc missingDesc = {0, 0, SODIUM_TARGET_RGBA16F, 1, 0};
    CHECK(loadRenderTargetEx(missingDesc).id == 0);
    CHECK(renderTargetColorCount((RenderTarget){0}) == 0);
    CHECK(renderTargetColorTexture((RenderTarget){0}, 0).id == 0);
    Image invalidReadback = loadImageFromTexture((Texture){0});
    CHECK(invalidReadback.pixels == nullptr);
    setModelMeshSpecular((Model){0}, 0, {255, 255, 255, 255}, 32.0f);
    CHECK(loadModel("sodium_missing_model.obj").id == 0);
    CHECK(modelMeshCount((Model){0}) == 0);
    CHECK(modelSkinCount((Model){0}) == 0);
    CHECK(modelJointCount((Model){0}, 0) == 0);
    CHECK(modelAnimationCount((Model){0}) == 0);
    CHECK_NEAR(modelClipLength((Model){0}, 0), 0.0, 0.001);
    CHECK(!updateModelAnimation((Model){0}, 0, 0.0f));
    resetModelAnimation((Model){0});
    CHECK(modelMorphTargetCount((Model){0}, 0) == 0);
    CHECK_NEAR(modelMorphWeight((Model){0}, 0, 0), 0.0, 0.001);
    CHECK(!setModelMorphWeight((Model){0}, 0, 0, 1.0f));
    setModelMeshTint((Model){0}, 0, {255, 255, 255, 255});
    drawModel((Model){0}, {0.0f, 0.0f, 0.0f}, 1.0f, {255, 255, 255, 255});
    drawModelEx((Model){0}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 45.0f, 1.0f,
                {255, 255, 255, 255});
    drawModelInstanced((Model){0}, nullptr, 0);
    CHECK(drawCallCount() == 0);
    CHECK(depthTest3D());
    CHECK(depthWrite3D());
    CHECK(cullMode3D() == SODIUM_CULL_NONE);
    CHECK(blendMode3D() == SODIUM_BLEND_ALPHA);
    setDepthTest3D(false);
    setDepthWrite3D(false);
    setCullMode3D(SODIUM_CULL_BACK);
    setBlendMode3D(SODIUM_BLEND_ADDITIVE);
    resetRenderState3D();
    CHECK(loadModelAnimation("sodium_missing.anim", (Model){0}).id == 0);
    CHECK_NEAR(modelAnimationLength((ModelAnimation){0}), 0.0, 0.001);
    drawModelAnimated((Model){0}, (ModelAnimation){0}, 0.0f, {0.0f, 0.0f, 0.0f},
                      {0.0f, 1.0f, 0.0f}, 0.0f, 1.0f, {255, 255, 255, 255});
    unloadModelAnimation((ModelAnimation){0});
    unloadModel((Model){0});
    endMode3D();

    return test_finish("cpp");
}
