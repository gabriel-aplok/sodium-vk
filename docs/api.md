# API reference

Header in `include/sodium.h`, optional C++ wrapper in `include/sodium.hpp`,
implementation in `lib/sodium.c`, examples in `examples/`. Plain C11 with a
`Sodium` prefix.

The C# bindings expose the same surface. See [csharp.md](csharp.md).

## Function list

    SodiumInitWindow, SodiumCloseWindow, SodiumWindowShouldClose
    SodiumSetWindowTitle, SodiumSetWindowSize, SodiumSetWindowPosition,
    SodiumSetWindowFullscreen, SodiumToggleFullscreen, SodiumIsWindowFullscreen,
    SodiumMinimizeWindow, SodiumMaximizeWindow, SodiumRestoreWindow,
    SodiumIsWindowFocused, SodiumIsWindowMinimized, SodiumIsWindowMaximized,
    SodiumIsWindowReady, SodiumIsWindowResized, SodiumGetWindowPosition,
    SodiumGetWindowSafeArea, SodiumSetWindowMonitor,
    SodiumSetWindowIcon, SodiumSetWindowResizable, SodiumIsWindowResizable,
    SodiumSetWindowBorderless, SodiumIsWindowBorderless,
    SodiumSetWindowAlwaysOnTop, SodiumIsWindowAlwaysOnTop,
    SodiumSetWindowState, SodiumClearWindowState, SodiumGetWindowState,
    SodiumSetWindowOpacity, SodiumGetWindowOpacity,
    SodiumSetWindowMinimumSize, SodiumGetWindowMinimumSize,
    SodiumSetWindowMaximumSize, SodiumSetWindowFocused
    SodiumGetMonitorCount, SodiumGetMonitorBounds, SodiumGetMonitorScale,
    SodiumGetMonitorRefreshRate, SodiumGetMonitorName,
    SodiumGetCurrentMonitor, SodiumGetWindowScale
    SodiumSetClipboardText, SodiumGetClipboardText
    SodiumGetBasePath, SodiumGetPrefPath,
    SodiumLoadFileText, SodiumSaveFileText, SodiumFree,
    SodiumFileExists, SodiumDirectoryExists, SodiumIsFileExtension,
    SodiumGetFileExtension, SodiumGetFileName, SodiumGetFileNameWithoutExt,
    SodiumGetDirectoryPath, SodiumGetWorkingDirectory, SodiumMakeDirectory,
    SodiumGetFileLength, SodiumGetFileModTime, SodiumOpenURL,
    SodiumOpenFileDialog, SodiumSaveFileDialog,
    SodiumOpenDirectory, SodiumReadDirectory, SodiumCloseDirectory
    SodiumSetRandomSeed, SodiumGetRandomValue, SodiumGetRandomFloat,
    SodiumLoadRandomSequence, SodiumUnloadRandomSequence
    SodiumSetLogLevel, SodiumTraceLog, SodiumTraceLogV, SodiumTraceLogMessage
    SodiumShowCursor, SodiumHideCursor, SodiumIsCursorHidden,
    SodiumDisableCursor, SodiumIsCursorOnScreen,
    SodiumSetMousePosition
    SodiumGetColor, SodiumColorToInt, SodiumColorNormalize,
    SodiumColorFromNormalized, SodiumColorToHSV, SodiumColorFromHSV,
    SodiumColorTint, SodiumColorAlpha, SodiumColorAlphaBlend,
    SodiumColorBrightness, SodiumColorContrast, SodiumColorLerp
    SodiumCreateContext, SodiumDestroyContext, SodiumGetCurrentContext,
    SodiumSetCurrentContext
    SodiumBeginCamera, SodiumEndCamera, SodiumWorldToScreen,
    SodiumScreenToWorld, SodiumFollowCamera, SodiumPanCamera, SodiumZoomCamera,
    SodiumClampCamera, SodiumUpdateCameraFree, SodiumUpdateCameraFirstPerson,
    SodiumUpdateCameraThirdPerson, SodiumUpdateCameraOrbital, SodiumSetBlendMode,
    SodiumSetBlendMode3D, SodiumGetBlendMode3D,
    SodiumSetDepthTest3D, SodiumIsDepthTest3D, SodiumSetDepthWrite3D,
    SodiumIsDepthWrite3D, SodiumSetCullMode3D, SodiumGetCullMode3D,
    SodiumResetRenderState3D, SodiumSetMSAA, SodiumTakeScreenshot
    SodiumBeginMode3D, SodiumEndMode3D, SodiumGetScreenToWorldRay
    SodiumDrawCube, SodiumDrawSphere, SodiumDrawGrid, SodiumDrawLine3D,
    SodiumDrawCubeWires, SodiumDrawSphereWires, SodiumDrawPoint3D,
    SodiumDrawCubeV, SodiumDrawCubeWiresV, SodiumDrawCylinder, SodiumDrawCone,
    SodiumDrawTorus, SodiumDrawEllipsoid, SodiumDrawCapsule,
    SodiumDrawTriangle3D, SodiumDrawTriangleStrip3D,
    SodiumDrawPlane3D, SodiumDrawBillboard, SodiumDrawBoundingBox
    SodiumGenMeshCube, SodiumGenMeshSphere, SodiumGenMeshCylinder,
    SodiumGenMeshCone, SodiumGenMeshTorus, SodiumGenMeshPlane,
    SodiumGenMeshHeightmap, SodiumGenMeshCubicmap,
    SodiumGenMeshPoly, SodiumUnloadMesh, SodiumGenMeshTangents,
    SodiumGetMeshBoundingBox, SodiumExportMesh, SodiumLoadModelFromMesh,
    SodiumUploadMesh, SodiumUploadMeshIndex
    SodiumLoadModel, SodiumUnloadModel, SodiumIsModelReady,
    SodiumGetModelBoundingBox, SodiumRay3DModelHit, SodiumGetModelMeshCount,
    SodiumGetModelSkinCount, SodiumGetModelJointCount,
    SodiumGetModelAnimationCount, SodiumGetModelClipLength,
    SodiumUpdateModelAnimation, SodiumResetModelAnimation,
    SodiumGetModelMorphTargetCount, SodiumGetModelMorphWeight,
    SodiumSetModelMorphWeight,
    SodiumLoadMaterialDefault, SodiumGetModelMaterialCount,
    SodiumGetModelMaterial, SodiumAddModelMaterial, SodiumSetModelMaterial,
    SodiumSetModelMeshMaterial,
    SodiumSetModelMeshTint, SodiumSetModelMeshSpecular, SodiumDrawModel,
    SodiumDrawModelEx, SodiumDrawModelInstanced
    SodiumLoadModelAnimation, SodiumUnloadModelAnimation,
    SodiumGetModelAnimationLength, SodiumDrawModelAnimated
    SodiumSetLightDirection3D, SodiumGetLightDirection3D,
    SodiumSetLightAmbient3D, SodiumGetLightAmbient3D, SodiumSetLightEnabled3D,
    SodiumIsLightEnabled3D, SodiumResetLight3D
    SodiumRectsOverlap, SodiumCirclesOverlap, SodiumCircleRectangleOverlap,
    SodiumPointInRectangle, SodiumPointInCircle, SodiumPointInTriangle,
    SodiumPointNearLine, SodiumGetCollisionRectangle
    SodiumRayRectangleHit, SodiumRayCircleHit, SodiumSegmentRectangleHit,
    SodiumSegmentCircleHit, SodiumRay3DSphereHit, SodiumRay3DPlaneHit,
    SodiumRay3DBoxHit, SodiumRay3DTriangleHit, SodiumRay3DQuadHit,
    SodiumLerp, SodiumLerpVec2, SodiumEaseValue
    SodiumDegreesToRadians, SodiumRadiansToDegrees, SodiumClamp, SodiumNormalize,
    SodiumRemap, SodiumWrap, SodiumFloatEquals
    SodiumVec2Add, SodiumVec2Subtract, SodiumVec2Scale, SodiumVec2Multiply,
    SodiumVec2Negate, SodiumVec2Dot, SodiumVec2Length, SodiumVec2LengthSquared,
    SodiumVec2Distance, SodiumVec2Normalize, SodiumVec2Reflect, SodiumVec2Min,
    SodiumVec2Max, SodiumVec2MoveTowards, SodiumVec2Rotate, SodiumVec2LineAngle,
    SodiumVec2Transform
    SodiumVec3Add, SodiumVec3Subtract, SodiumVec3Scale, SodiumVec3Multiply,
    SodiumVec3Negate, SodiumVec3Dot, SodiumVec3Cross, SodiumVec3Length,
    SodiumVec3LengthSquared, SodiumVec3Distance, SodiumVec3Normalize, SodiumVec3Lerp,
    SodiumVec3Reflect, SodiumVec3Min, SodiumVec3Max, SodiumVec3MoveTowards,
    SodiumVec3Perpendicular, SodiumVec3OrthoNormalize, SodiumVec3Transform,
    SodiumVec3RotateByQuaternion
    SodiumVec4Add, SodiumVec4Subtract, SodiumVec4Scale, SodiumVec4Multiply,
    SodiumVec4Negate, SodiumVec4Dot, SodiumVec4Length, SodiumVec4LengthSquared,
    SodiumVec4Distance, SodiumVec4Normalize, SodiumVec4Lerp, SodiumVec4MoveTowards
    SodiumQuaternionIdentity, SodiumQuaternionAdd, SodiumQuaternionSubtract,
    SodiumQuaternionScale, SodiumQuaternionMultiply, SodiumQuaternionLength,
    SodiumQuaternionNormalize, SodiumQuaternionInvert, SodiumQuaternionLerp,
    SodiumQuaternionNlerp, SodiumQuaternionSlerp, SodiumQuaternionFromAxisAngle,
    SodiumQuaternionFromEuler, SodiumQuaternionFromMatrix, SodiumQuaternionToMatrix,
    SodiumQuaternionToEuler, SodiumQuaternionTransform
    SodiumMatrixIdentity, SodiumMatrixTranslate, SodiumMatrixRotate,
    SodiumMatrixRotateX, SodiumMatrixRotateY, SodiumMatrixRotateZ,
    SodiumMatrixRotateXYZ, SodiumMatrixRotateZYX, SodiumMatrixScale,
    SodiumMatrixMultiply, SodiumMatrixDeterminant, SodiumMatrixTrace,
    SodiumMatrixTranspose, SodiumMatrixInvert, SodiumMatrixDecompose,
    SodiumMatrixToFloatV, SodiumMatrixFromFloatV, SodiumMatrixLookAt,
    SodiumMatrixPerspective, SodiumMatrixOrthographic
    SodiumStartTween, SodiumUpdateTween, SodiumGetTweenValue,
    SodiumIsTweenDone, SodiumStartVec2Tween, SodiumUpdateVec2Tween,
    SodiumGetVec2TweenValue, SodiumIsVec2TweenDone
    SodiumStartTimer, SodiumStopTimer, SodiumUpdateTimer, SodiumIsTimerRunning,
    SodiumIsTimerDone, SodiumGetTimerProgress, SodiumGetTimerRemaining
    SodiumCollisionLayersMatch, SodiumCollisionBodiesOverlap,
    SodiumCreateSpatialGrid, SodiumDestroySpatialGrid, SodiumClearSpatialGrid,
    SodiumInsertSpatialItem, SodiumGetSpatialItemCount, SodiumGetSpatialItem,
    SodiumQuerySpatialGrid, SodiumQuerySpatialCircle
    SodiumBeginDrawing, SodiumClearBackground, SodiumEndDrawing
    SodiumDrawTriangle, SodiumDrawRectangle, SodiumDrawCircle, SodiumDrawLine
    SodiumDrawTrianglePro, SodiumDrawRectanglePro
    SodiumDrawRectangleLines, SodiumDrawCircleLines, SodiumDrawPolygon
    SodiumDrawRectangleRounded, SodiumDrawEllipse, SodiumDrawArc,
    SodiumDrawTriangleLines, SodiumDrawRectangleGradientVertical,
    SodiumDrawRectangleGradientHorizontal, SodiumDrawRectangleGradientEx,
    SodiumDrawCircleGradient, SodiumDrawRing, SodiumDrawCircleSector,
    SodiumDrawRingLines, SodiumDrawCircleSectorLines,
    SodiumDrawEllipseLines, SodiumDrawPolyLines, SodiumDrawRoundedRectLines
    SodiumDrawTriangleFan, SodiumDrawTriangleStrip
    SodiumDrawSplineLinear, SodiumDrawSplineCatmullRom,
    SodiumDrawSplineBezierQuadratic, SodiumDrawSplineBezierCubic,
    SodiumDrawSplineSegmentLinear, SodiumDrawSplineSegmentCatmullRom,
    SodiumDrawSplineSegmentBezierQuadratic, SodiumDrawSplineSegmentBezierCubic
    SodiumBeginScissor, SodiumBeginScissorWorld, SodiumEndScissor
    SodiumLoadTexture, SodiumLoadTextureFromMemory, SodiumReloadTexture,
    SodiumSetTextureFilter, SodiumSetTextureWrap, SodiumGetTextureFilter,
    SodiumGetTextureWrap, SodiumUnloadTexture, SodiumUpdateTexture,
    SodiumGenTextureMipmaps
    SodiumLoadImage, SodiumLoadImageFromMemory, SodiumLoadImageRaw,
    SodiumLoadImageAnim, SodiumExportImage, SodiumUnloadImage, SodiumImageCopy,
    SodiumImageFormat, SodiumImageToPOT, SodiumResizeImage, SodiumCropImage,
    SodiumFlipImage, SodiumRotateImage, SodiumTintImage,
    SodiumImageDrawPixel, SodiumImageDrawLine, SodiumImageDrawRectangle,
    SodiumImageDrawCircle, SodiumImageDrawRectangleRec,
    SodiumImageDrawRectangleLines, SodiumImageDrawText, SodiumImageText,
    SodiumImageAlphaMask, SodiumImageAlphaClear, SodiumImageAlphaCrop,
    SodiumImageAlphaBorder, SodiumImageAlphaPremultiply,
    SodiumImageColorReplace, SodiumImageColorInvert,
    SodiumImageColorGrayscale, SodiumImageFromImage, SodiumImageBlit,
    SodiumImageDraw, SodiumGetImageColor,
    SodiumImageResizeNearest, SodiumImageResizeCanvas, SodiumImageMipmaps,
    SodiumGenImageColor, SodiumGenImageGradientLinear,
    SodiumGenImageGradientRadial, SodiumGenImageGradientSquare,
    SodiumGenImageChecked, SodiumGenImageWhiteNoise, SodiumGenImagePerlinNoise,
    SodiumGenImageCellular, SodiumGenImageText,
    SodiumLoadImageFromTexture, SodiumLoadTextureFromImage
    SodiumDrawTexture, SodiumDrawTexturePro, SodiumDrawTextureEx,
    SodiumDrawTextureRec, SodiumDrawTextureTiled, SodiumDrawTexturePoly,
    SodiumDrawMesh, SodiumDrawMeshInstanced
    SodiumLoadAtlas, SodiumUnloadAtlas, SodiumAtlasTexture, SodiumGetAtlasFrame,
    SodiumGetAtlasFrameCount, SodiumGetAtlasFrameName, SodiumDrawAtlasFrame
    SodiumCreateAssetManager, SodiumDestroyAssetManager, SodiumGetTextureAsset,
    SodiumGetFontAsset, SodiumGetAtlasAsset, SodiumReleaseTextureAsset,
    SodiumReleaseFontAsset, SodiumReleaseAtlasAsset, SodiumReloadAssets,
    SodiumUpdateAssets
    SodiumSpriteFrameRect, SodiumDrawSprite, SodiumPlaySpriteAnimation,
    SodiumUpdateSpriteAnimation, SodiumDrawSpriteAnimation
    SodiumPlaySpriteClip, SodiumUpdateSpriteClip, SodiumDrawSpriteClip
    SodiumInitAnimationStateMachine, SodiumPlayAnimationState,
    SodiumUpdateAnimationStateMachine, SodiumGetAnimationStateName,
    SodiumIsAnimationStateFinished
    SodiumUpdateParticles, SodiumDrawParticles, SodiumCreateParticleSystem,
    SodiumDestroyParticleSystem, SodiumSetParticleEmitter, SodiumSetParticlePhysics,
    SodiumEmitParticles, SodiumUpdateParticleSystem, SodiumDrawParticleSystem,
    SodiumGetParticleCount, SodiumDrawNineSlice, SodiumDrawNineSliceEx
    SodiumLoadRenderTarget, SodiumLoadRenderTargetDepth, SodiumLoadRenderTargetEx,
    SodiumRenderTargetColorCount, SodiumRenderTargetColorTexture,
    SodiumUnloadRenderTarget, SodiumRenderTargetTexture,
    SodiumRenderTargetDepthTexture
    SodiumResizeRenderTarget, SodiumBeginRenderTarget,
    SodiumBeginRenderTargetEx, SodiumEndRenderTarget
    SodiumLoadFont, SodiumLoadFontFromMemory, SodiumLoadFontCodepoints,
    SodiumReloadFont, SodiumFontTexture, SodiumGetGlyphIndex, SodiumUnloadFont
    SodiumDrawTextFont, SodiumMeasureTextFont
    SodiumDrawTextFontStyle, SodiumMeasureTextFontStyle
    SodiumDrawText, SodiumMeasureText, SodiumDrawTextStyle, SodiumMeasureTextStyle,
    SodiumSetTextLineSpacing
    SodiumWrapText, SodiumWrapTextFont
    SodiumTextToUpper, SodiumTextToLower, SodiumTextToInteger,
    SodiumTextToFloat, SodiumTextSubtext, SodiumTextFindIndex,
    SodiumTextReplace, SodiumTextJoin, SodiumTextSplit, SodiumTextSplitFree,
    SodiumTextLength, SodiumTextIsEqual, SodiumTextFormat, SodiumTextFormatV,
    SodiumTextAppend, SodiumTextToPascal, SodiumTextToCamel, SodiumTextToSnake,
    SodiumDrawTextCodepoint, SodiumDrawTextCodepoints,
    SodiumGetCodepointCount, SodiumGetCodepoint, SodiumGetCodepointNext,
    SodiumGetCodepointPrevious, SodiumCodepointToUTF8, SodiumTextCodepointsToUTF8,
    SodiumLoadCodepoints, SodiumUnloadCodepoints
    SodiumCreateInputMap, SodiumDestroyInputMap, SodiumClearInputMap,
    SodiumBindActionKey, SodiumBindActionButton, SodiumBindActionAxis,
    SodiumUpdateInputMap, SodiumIsActionDown, SodiumIsActionPressed,
    SodiumGetActionValue
    SodiumCreateSettings, SodiumDestroySettings, SodiumLoadSettings,
    SodiumSaveSettings, SodiumSetSettingInt, SodiumSetSettingFloat,
    SodiumSetSettingString, SodiumGetSettingInt, SodiumGetSettingFloat,
    SodiumGetSettingString
    SodiumLoadShader, SodiumUnloadShader, SodiumBeginShaderMode,
    SodiumEndShaderMode, SodiumSetShaderValue, SodiumSetShaderTexture,
    SodiumLoadShader3D, SodiumBeginShaderMode3D, SodiumEndShaderMode3D
    SodiumIsMeshShaderSupported, SodiumLoadMeshShader,
    SodiumDrawMeshShaderTasks
    SodiumLoadComputeShader, SodiumUnloadComputeShader, SodiumLoadStorageBuffer,
    SodiumUnloadStorageBuffer, SodiumUpdateStorageBuffer,
    SodiumReadStorageBuffer, SodiumBindComputeStorageBuffer,
    SodiumSetComputeValue, SodiumDispatchCompute
    SodiumIsKeyDown, SodiumIsKeyPressed, SodiumIsKeyReleased,
    SodiumGetKeyPressed, SodiumGetCharPressed
    SodiumIsMouseButtonDown, SodiumIsMouseButtonPressed,
    SodiumIsMouseButtonReleased, SodiumGetMouseWheel, SodiumGetMouseDelta
    SodiumGetMousePosition, SodiumGetTouchCount, SodiumGetTouchPosition
    SodiumSetGesturesEnabled, SodiumGetGesturesEnabled,
    SodiumGetGestureDetected, SodiumIsGestureDetected,
    SodiumGetGestureHoldDuration, SodiumGetGestureDragVector,
    SodiumGetGestureDragAngle, SodiumGetGesturePinchVector,
    SodiumGetGesturePinchAngle
    SodiumCreateAutomationEventList, SodiumDestroyAutomationEventList,
    SodiumClearAutomationEventList, SodiumAddAutomationEvent,
    SodiumGetAutomationEventCount, SodiumGetAutomationEvent,
    SodiumReplayAutomationEvent
    SodiumSetMouseCursor, SodiumGetMouseCursor
    SodiumInitTextInput, SodiumSetTextInputText, SodiumSetTextInputFocus,
    SodiumUpdateTextInput, SodiumInsertTextInput, SodiumBackspaceTextInput,
    SodiumDeleteTextInput, SodiumMoveTextInputCaret, SodiumSelectAllTextInput,
    SodiumCopyTextInput, SodiumCutTextInput, SodiumPasteTextInput,
    SodiumMoveTextInputCaretLine
    SodiumStartTextInput, SodiumStopTextInput, SodiumIsTextInputActive,
    SodiumGetTextEditing
    SodiumIsGamepadAvailable, SodiumIsGamepadButtonDown,
    SodiumIsGamepadButtonPressed, SodiumGetGamepadAxis
    SodiumGetScreenWidth, SodiumGetScreenHeight, SodiumGetRenderWidth,
    SodiumGetRenderHeight, SodiumGetTime
    SodiumSetTargetFPS, SodiumGetFPS, SodiumGetFrameTime,
    SodiumGetDrawCallCount
    SodiumGetLastError

Coordinates are pixels with y pointing down. Colors are bytes and are converted
to linear so the sRGB swapchain shows the values you pass in. Pro draws take a
rotation in degrees and an origin. The rectangle origin is an offset inside the
rectangle. `SodiumDrawTextureEx` takes a source rectangle, a destination
rectangle, a rotation origin, and flip flags, so sprites can use atlases and spin.

Geometry is batched into one growable vertex buffer per frame. Each draw command
covers at most 65536 vertices. A texture, shader, scissor, or render pass change
ends the current range and starts another. Two frames are in flight. Growth
retires the old buffers and frees them after the owning frame fence, without a
full device wait. If buffer growth fails, the remaining draws are dropped and a
warning is printed.

`SodiumDrawRectangleGradientVertical` and
`SodiumDrawRectangleGradientHorizontal` fill a rectangle with a two-color
gradient, and `SodiumDrawRectangleGradientEx` takes one color per corner.
`SodiumDrawRing` fills an angular ring, and `SodiumDrawCircleSector` fills a pie
slice. `SodiumDrawRingLines` and `SodiumDrawCircleSectorLines` outline them.
`SodiumDrawEllipseLines`, `SodiumDrawPolyLines`, and `SodiumDrawRoundedRectLines`
draw outlines with a thickness. `SodiumDrawCircleGradient` fades from the center
to the rim.

`SodiumDrawSplineLinear`, `SodiumDrawSplineCatmullRom`,
`SodiumDrawSplineBezierQuadratic`, and `SodiumDrawSplineBezierCubic` expand
control points into thick line segments. Linear reads point pairs, Catmull-Rom
reads overlapping windows, and the Bezier functions read groups of three or
four. The segment variants take the control points directly.
`SodiumDrawTriangleFan` and `SodiumDrawTriangleStrip` fill from a point array.
`SodiumDrawTexturePoly` maps a triangle fan with one texture coordinate per
point plus one for the center.

Frame timing: `SodiumGetFrameTime` is the last frame delta in seconds,
`SodiumGetFPS` updates once per second, `SodiumSetTargetFPS` limits the loop with
a precise wait and 0 disables the limit.

## Window

`SodiumSetWindowTitle`, `SodiumSetWindowSize`, `SodiumSetWindowPosition`,
`SodiumSetWindowFullscreen`, and `SodiumToggleFullscreen` change the window.
`SodiumMinimizeWindow`, `SodiumMaximizeWindow`, and `SodiumRestoreWindow` change
its state. `SodiumIsWindowFullscreen`, `SodiumIsWindowFocused`,
`SodiumIsWindowMinimized`, `SodiumIsWindowMaximized`, and `SodiumIsWindowReady`
query it. `SodiumIsWindowResized` is set while a resize has occurred since the
last frame ended. Window calls must run on the context thread. Monitor and
clipboard calls do too. A resize is applied to the swapchain on the next frame.
`SodiumGetWindowPosition` returns the window position, and
`SodiumSetWindowMonitor` centers the window on a monitor index.
`SodiumSetWindowFocused` raises the window.

`SodiumSetWindowResizable`, `SodiumSetWindowBorderless`, and
`SodiumSetWindowAlwaysOnTop` change window flags. The `Is` variants query them.
`SodiumSetWindowState` and `SodiumClearWindowState` take a bitmask of
`SodiumWindowState` flags and apply or remove them together, and
`SodiumGetWindowState` returns the current mask.

`SodiumSetWindowOpacity` takes 0 to 1. `SodiumSetWindowMinimumSize` and
`SodiumSetWindowMaximumSize` limit the client area, and a zero size removes the
limit.

`SodiumGetMonitorCount`, `SodiumGetMonitorBounds`, `SodiumGetMonitorScale`,
`SodiumGetMonitorRefreshRate`, and `SodiumGetMonitorName` describe monitors by
index. `SodiumGetCurrentMonitor` returns the monitor holding the window.
`SodiumGetWindowScale` reports the display scale for the window.

`SodiumShowCursor`, `SodiumHideCursor`, and `SodiumIsCursorHidden` control the
cursor. `SodiumDisableCursor` hides it and locks the mouse to the window, and
`SodiumIsCursorOnScreen` reports whether the window has mouse focus.
`SodiumSetMouseCursor` selects a system cursor such as an I-beam, hand, or
resize arrow, and `SodiumGetMouseCursor` returns the current one.
`SodiumSetMousePosition` warps it inside the window. `SodiumSetWindowIcon`
loads a PNG or other SDL_image format by path.

`SodiumGetMouseDelta` reports pointer movement since the last frame.
`SodiumGetTouchCount` and `SodiumGetTouchPosition` return the active touch points
in window pixels.

`SodiumSetGesturesEnabled` enables gesture bits such as tap, double tap, hold,
drag, swipe in four directions, and pinch. `SodiumGetGestureDetected` and
`SodiumIsGestureDetected` report the current poll, and the drag and pinch
getters return vectors and angles in degrees. Gestures combine mouse and touch
input.

`SodiumAutomationEventList` stores synthetic key, mouse, wheel, touch, and text
events. `SodiumAddAutomationEvent` appends one, `SodiumGetAutomationEventCount`
and `SodiumGetAutomationEvent` read them, and `SodiumReplayAutomationEvent`
pushes one into the SDL queue for the next input poll. This allows scripted
input without a recorder.

`SodiumSetClipboardText` and `SodiumGetClipboardText` use the system clipboard.
The returned text is owned by the library and replaced on the next call.

## Camera

`SodiumBeginCamera` and `SodiumEndCamera` transform everything drawn inside them
with an offset, target, rotation, and zoom. Cameras nest. Scissors stay in screen
pixels. `SodiumScreenToWorld` and `SodiumWorldToScreen` convert points using a
camera value, so mouse picking works without an active camera.

`SodiumBeginMode3D` and `SodiumEndMode3D` draw with a depth buffer. The camera has
a position, target, up vector, field of view, and a perspective or orthographic
projection. `fovy` is in degrees for perspective and a world height for
orthographic. Start 3D mode after `SodiumBeginRenderTarget` when drawing into a
target, so the projection uses that target's aspect. `SodiumDrawCube`,
`SodiumDrawSphere`, `SodiumDrawGrid`, and `SodiumDrawLine3D` use flat vertex
colors with a fixed directional light.
`SodiumDrawCubeWires` and `SodiumDrawSphereWires` draw outlines, and
`SodiumDrawPoint3D` draws a small axis-aligned cross.
`SodiumDrawPlane3D` draws a textured quad on the xz plane and
`SodiumDrawBillboard` draws a textured quad that faces the camera and ignores
the directional light. A texture id of 0 or an invalid handle samples the white
texture, so flat tinted quads work. Draw 2D content after `SodiumEndMode3D` to
put it on top.

`SodiumGetScreenToWorldRay` builds a ray from a screen pixel and a 3D camera.
`SodiumRay3DSphereHit`, `SodiumRay3DPlaneHit`, `SodiumRay3DBoxHit`,
`SodiumRay3DTriangleHit`, `SodiumRay3DQuadHit`, and `SodiumRay3DModelHit` test
it against a sphere, a plane, an axis-aligned box, a triangle, a quad, and a
model. Distances are in ray direction lengths, so the direction does not need to
be normalized.

`SodiumFollowCamera` smooths a 2D camera target, `SodiumPanCamera` moves it, and
`SodiumZoomCamera` zooms around a screen point within a zoom range.
`SodiumClampCamera` keeps the visible world area inside a rectangle, accounting
for rotation.

The 3D update helpers take a `SodiumCamera3DInput` with a mouse delta, wheel,
three axes, and a boost flag. `SodiumUpdateCameraFree` flies along the view,
`SodiumUpdateCameraFirstPerson` walks on the ground plane, and
`SodiumUpdateCameraThirdPerson` moves the target while orbiting it.
`SodiumUpdateCameraOrbital` orbits a fixed target. Each helper returns a new
camera, so the caller owns the update loop. Wheel values move the free and first
person cameras forward and shorten the orbit distance.

`SodiumDrawCubeV` and `SodiumDrawCubeWiresV` take a size vector.
`SodiumDrawCylinder`, `SodiumDrawCone`, `SodiumDrawTorus`,
`SodiumDrawEllipsoid`, and `SodiumDrawCapsule` draw the extra 3D primitives.
`SodiumDrawTriangle3D` and `SodiumDrawTriangleStrip3D` draw flat triangles with
computed normals.

`SodiumMesh` holds CPU positions, normals, texture coordinates, optional
tangents, and optional indices. `SodiumGenMeshCube`, `SodiumGenMeshSphere`,
`SodiumGenMeshCylinder`, `SodiumGenMeshCone`, `SodiumGenMeshTorus`,
`SodiumGenMeshPlane`, `SodiumGenMeshHeightmap`, `SodiumGenMeshCubicmap`, and
`SodiumGenMeshPoly` build these arrays. Plane lies on the xz plane, cone and
cylinder base at y zero, poly is a flat fan on the xy plane facing +z, the
heightmap reads the red channel, and the cubicmap turns white pixels into cubes.
`SodiumGenMeshTangents` fills tangents from positions,
normals, and texture coordinates, and `SodiumGetMeshBoundingBox` returns the
axis-aligned bounds. `SodiumExportMesh` writes an OBJ file. `SodiumUnloadMesh`
frees the arrays.

`SodiumLoadModelFromMesh` copies the mesh into a one mesh model, so the caller
still owns and unloads the source mesh. `SodiumUploadMesh` replaces mesh 0 of a
model from new CPU data, and `SodiumUploadMeshIndex` replaces any model mesh.
Both must run outside a frame. `SodiumIsModelReady` and
`SodiumGetModelBoundingBox` query a model, and `SodiumRay3DModelHit` picks
against its triangles in model space. `SodiumDrawBoundingBox` draws the twelve
edges of a box.

`SodiumMaterial` holds a diffuse texture, a normal texture, diffuse and specular
colors, shininess, and normal scale. `SodiumLoadMaterialDefault` returns the
default white material. `SodiumGetModelMaterialCount`, `SodiumGetModelMaterial`,
`SodiumAddModelMaterial`, and `SodiumSetModelMaterial` manage the model material
array. `SodiumSetModelMeshMaterial` points a mesh at a material index. Textures
assigned through the material array are caller owned and are not unloaded with
the model. Replacing a material releases textures the model itself loaded when
no other material references them.

`SodiumLoadModel` reads OBJ files into one or more meshes. Faces are triangulated,groups become meshes, missing normals are computed per triangle, and missing
texture coordinates point at the center of the white texture. `mtllib` and
`usemtl` load MTL files: `Kd` sets the material color, `Ks` and `Ns` set the
specular color and exponent, and `map_Kd` loads a texture relative to the MTL
file. Missing material files and textures log a warning and leave the mesh
untextured. Other material and smoothing directives are ignored.
`SodiumSetModelMeshTint` multiplies the material color,
`SodiumSetModelMeshSpecular` overrides the specular color and exponent of the
mesh material, and `SodiumDrawModel` places the model with a position, a scale,
and a draw tint. `SodiumDrawModelEx` adds a rotation axis and an angle in degrees
before the scale. `SodiumDrawModelInstanced` draws many copies of the same model
with one draw per mesh. Each `SodiumInstance3D` carries a position, a rotation
axis and angle, a positive uniform scale, and a tint. The per-instance transform
runs in the 3D vertex shader, so the mesh vertices are uploaded once and reused
for every instance. Instances ignore the per-call model transform and tint, and
their tint multiplies the material color. Models draw inside
`SodiumBeginMode3D`, and their textures unload with the model.
`SodiumGetDrawCallCount` reports the draw calls submitted in the last finished
frame, which is useful to confirm batching.

Each mesh keeps a host-visible vertex buffer per frame in flight. The buffer
refreshes only when the animation pose, morph weights, or mesh tint changes. Draw
transforms and tints travel through the instance buffer, so unchanged meshes are
not re-uploaded. A custom 3D vertex shader does not apply instance transforms, so
models drawn with one use the transformed vertex stream instead of the cache.

`SodiumLoadModel` also reads `.gltf` and `.glb` files. The subset supports
scenes, node transforms, meshes and triangle primitives, materials with base
color factors, base color textures, normal textures with scale, and glTF
sampler filter and wrap state, embedded base64 buffers, external buffers and
images, and binary GLB buffers. It reads only the default scene and
`TEXCOORD_0`; a missing sampler uses glTF defaults, so textures repeat and
filter linearly. Sparse accessors are expanded at load. Skinned meshes are
supported through `JOINTS_0`, `WEIGHTS_0`, skins, and inverse bind matrices,
using four influences per vertex.
`SodiumGetModelSkinCount` and `SodiumGetModelJointCount` report the loaded
skeleton. `SodiumGetModelAnimationCount`, `SodiumGetModelClipLength`,
`SodiumUpdateModelAnimation`, and `SodiumResetModelAnimation` drive translation,
rotation, scale, and morph weight tracks with linear, step, and cubic spline
interpolation. Morph weights use linear or step interpolation.
Morph targets are supported through `POSITION` and `NORMAL` deltas, with mesh and
node weights. `SodiumGetModelMorphTargetCount`, `SodiumGetModelMorphWeight`, and
`SodiumSetModelMorphWeight` read and set weights per mesh. `TANGENT` data and
normal textures are applied, with a derivative tangent frame when a mesh has no
tangents. Normal maps are loaded as linear textures. Compressed extensions are
rejected with a clear error.

`examples/assets/cesiumman` contains the CesiumMan sample. Copyright 2017
Cesium, Creative Commons Attribution 4.0. See its `LICENSE.md`.

`SodiumLoadModelAnimation` reads keyframed mesh transforms. Each `mesh <index>`
line starts a track and each `key` line adds a key:

    key <time> <tx> <ty> <tz> <ax> <ay> <az> <angle> <scale>

Keys are sorted by time, values interpolate linearly, and
`SodiumDrawModelAnimated` applies the sampled transform under the model position,
rotation, and scale. Times outside the key range clamp to the nearest key. Axes
interpolate with the angle, so keep consecutive keys on the same axis for exact
spins. `SodiumGetModelAnimationLength` returns the last key time. The animation
data is separate from the model and unloads on its own. An invalid animation
draws the model without animation.

Three-dimensional lighting is one directional light plus ambient.
`SodiumSetLightDirection3D` sets the direction the light travels and
`SodiumSetLightAmbient3D` sets the ambient share from 0 to 1.
`SodiumSetLightEnabled3D(0)` draws base colors with no lighting,
`SodiumIsLightEnabled3D` reports the state, and `SodiumResetLight3D` restores the
default direction, ambient, and enabled state. Values apply to later
`SodiumBeginMode3D` calls. Billboards ignore the light.

## Text input

`SodiumTextInput` edits a caller-owned UTF-8 buffer. Call `SodiumInitTextInput`
with the buffer and its byte capacity, then `SodiumUpdateTextInput` while
focused. It handles typed codepoints, backspace, delete, arrows, home, end,
shift selection, select all, copy, cut, and paste. `SodiumUpdateTextInput`
returns 1 when Enter is pressed in single-line mode.

The struct exposes the buffer, caret, anchor, focus, and multiline state. The
library does not draw the field. Render the text, selection, and caret with your
own fonts and shapes, measuring with `SodiumMeasureText` or
`SodiumMeasureTextFont`. `SodiumMoveTextInputCaretLine` moves between lines in
multiline input while keeping the codepoint column.
`SodiumGetTextEditing` returns the IME composition string and cursor; it is owned
by the library and cleared on commit. Call `SodiumStartTextInput` when a field
gains focus and `SodiumStopTextInput` when it loses focus. Single-line input
turns line breaks into spaces, and multiline input normalizes CRLF to LF.

The editing functions are public, so text can also be changed programmatically
without a window. Caret and selection offsets are byte offsets on valid
codepoint boundaries.

## Input mapping and settings

`SodiumIsKeyDown`, `SodiumIsKeyPressed`, and `SodiumIsKeyReleased` report the
current key state. `SodiumGetKeyPressed` drains a queue of keys in the order they
were pressed. The mouse variants work the same way.

`SodiumKey` covers letters, digits, punctuation, function keys, keypad keys,
navigation keys, and both sides of the four modifier keys. Printable characters
come from `SodiumGetCharPressed`, not from the key state.

`SodiumInputMap` maps abstract action ids to keys, gamepad buttons, and gamepad
axes. An action can have multiple bindings. Axis bindings take a deadzone and
report a signed analog value. `SodiumGetActionValue` returns digital 1 for keys
and buttons and the strongest analog axis otherwise. `SodiumIsActionDown` checks
the combined value. Call `SodiumUpdateInputMap` once per frame before checking
`SodiumIsActionPressed`, which reports key and button edges and axis movement
beyond the binding deadzone.

`SodiumSettings` stores key-value entries for integers, floats, and strings.
`SodiumSaveSettings` writes them as text and `SodiumLoadSettings` reads the same
format. Blank lines and lines starting with `#` are ignored. Keys and values
escape backslashes, newlines, and carriage returns; keys also escape `=` and `#`,
so any non-empty key round-trips. Writes go to a temporary file and replace the
target with a rename.

## Files, logging, and random

`SodiumLoadFileText` returns a null-terminated copy of a file and `SodiumFree`
releases it. `SodiumSaveFileText` writes the text as raw bytes.

`SodiumGetBasePath` returns the directory of the running program, owned by the
library. `SodiumGetPrefPath` returns a per-user writable directory, creating it
when missing, and the caller frees it with `SodiumFree`. Both end with a
separator, so settings and save files land in the right place on each platform.
SDL resolves both paths.

`SodiumFileExists`, `SodiumDirectoryExists`, `SodiumGetFileLength`, and
`SodiumGetFileModTime` query a path. `SodiumMakeDirectory` creates a directory
and its parents and reports success when it already exists. `SodiumOpenURL`
hands a URL to the system browser or handler. `SodiumOpenFileDialog` and
`SodiumSaveFileDialog` show native blocking dialogs. They take a title, filter
name, a semicolon separated extension pattern, and a default path. The chosen
path is allocated and freed with `SodiumFree`, or NULL when canceled.

`SodiumGetFileName` and `SodiumGetFileExtension` point inside the input string.
`SodiumGetFileNameWithoutExt` and `SodiumGetDirectoryPath` allocate and are freed
with `SodiumFree`. `SodiumGetWorkingDirectory` also allocates. The path helpers
accept both `/` and `\` separators.

`SodiumOpenDirectory` returns an iterator. `SodiumReadDirectory` returns each
base name in strcmp order and NULL at the end. `SodiumCloseDirectory` releases
the iterator.

`SodiumSetRandomSeed` reseeds the generator. `SodiumGetRandomValue` returns an
inclusive integer and `SodiumGetRandomFloat` returns a float in the given range.
The default seed keeps runs reproducible until you reseed.
`SodiumLoadRandomSequence` returns `count` unique values in the inclusive range,
and `SodiumUnloadRandomSequence` frees the array.

`SodiumSetLogLevel` filters the trace functions. `SodiumTraceLog` uses printf
formatting, `SodiumTraceLogV` takes a `va_list`, and `SodiumTraceLogMessage`
logs a plain string. All three write to stderr.

## Gameplay helpers

`SodiumRectsOverlap`, `SodiumCirclesOverlap`, and
`SodiumCircleRectangleOverlap` test collisions. `SodiumPointInRectangle`,
`SodiumPointInCircle`, and `SodiumPointInTriangle` test a point, and
`SodiumPointNearLine` uses a threshold from the segment.
`SodiumGetCollisionRectangle` returns the shared rectangle or a zero rectangle.
Negative rectangle sizes are normalized first. Touching circles count as
overlapping, touching rectangle edges do not.

`SodiumRayRectangleHit` and `SodiumRayCircleHit` return the first hit distance
in direction lengths. `SodiumSegmentRectangleHit` and
`SodiumSegmentCircleHit` return a fraction from 0 to 1. All four take an
optional output pointer and return 0 on a miss.

`SodiumLerp` interpolates numbers and `SodiumLerpVec2` interpolates points.
`SodiumEaseValue` provides linear, quad, cubic, sine, and back easing.
`SodiumTween` stores a scalar transition, `SodiumVec2Tween` interpolates points,
and `SodiumTimer` handles one-shot or repeating countdowns with progress and
completed lap counts.

## Math

`SodiumVec2`, `SodiumVec3`, `SodiumVec4`, `SodiumQuaternion`, and `SodiumMatrix`
are plain structs. The vector helpers add, subtract, scale, take dot and cross
products, measure length and distance, normalize, lerp, reflect, clamp to a
minimum or maximum, move towards a target, and transform by a matrix. Vec2 adds
rotation and line angle, Vec3 adds perpendicular and orthonormalize.

`SodiumMatrix` is column-major, so translation lives in `m12`, `m13`, and `m14`.
`SodiumMatrixMultiply` composes two matrices, and `SodiumMatrixInvert` returns
the identity for a singular matrix. `SodiumMatrixDecompose` splits a transform
into translation, rotation, and scale and reports failure for a zero scale axis.
`SodiumMatrixToFloatV` and `SodiumMatrixFromFloatV` copy the 16 floats without
changing their order.

Quaternion angles are in radians. `SodiumQuaternionFromEuler` applies Z, Y, then
X, and `SodiumQuaternionToEuler` returns the same order. `SodiumMatrixPerspective`
takes the field of view in degrees and produces the Sodium renderer clip space,
with y pointing down. `SodiumMatrixOrthographic` and `SodiumMatrixLookAt` match
the renderer too.

`SodiumCollisionLayer` pairs a layer bit with a mask, and
`SodiumCollisionBodiesOverlap` combines the layer test with rectangle overlap.
`SodiumSpatialGrid` stores rectangle items in fixed cells. Clear it, insert items
with an id, then query a rectangle or circle. Queries deduplicate items that span
several cells and return item indices.

`SodiumAnimationStateMachine` maps names to sprite animations. A state names the
next state to play when a non-looping animation ends, so idle, walk, and attack
states can chain without user code.

## Text and fonts

The built-in font is an 8x8 bitmap with ASCII, real lowercase, digits, and
punctuation. `size` is the glyph height in pixels and the font scales.

`SodiumLoadFont` bakes a TTF into a glyph atlas with real metrics. It covers
ASCII, printable Latin-1, and common punctuation. Load one size per font.
`SodiumLoadFontFromMemory` does the same from a byte buffer and reads it only
during the call. `SodiumLoadFontCodepoints` takes a codepoint list for other
scripts, and both text paths decode UTF-8. Missing glyphs advance without
drawing. `SodiumGetGlyphIndex` returns the zero based index in the baked glyph
table, or -1 when the codepoint is absent.

`SodiumSetTextLineSpacing` adds pixels to the line height of the built-in and
loaded fonts. The value is global to the context and applies to style drawing
on top of `SodiumTextStyle.lineSpacing`.

`SodiumTextStyle` adds `maxWidth`, `lineSpacing`, and left, center, or right
alignment. `SodiumDrawTextStyle` and `SodiumDrawTextFontStyle` wrap at spaces and
honor explicit newlines. The measure variants return the used width and height,
not the box width.

`SodiumWrapText` and `SodiumWrapTextFont` write a wrapped copy with newlines at
word boundaries. Pass a NULL buffer to get the needed size, including the
terminator. `maxWidth` 0 copies the text unchanged.

`SodiumTextToUpper`, `SodiumTextToLower`, `SodiumTextSubtext`,
`SodiumTextReplace`, and `SodiumTextJoin` allocate a new string, freed with
`SodiumFree`. They change ASCII letters only and leave UTF-8 bytes alone.
`SodiumTextToInteger` and `SodiumTextToFloat` parse with `strtol` and `strtod`
semantics. `SodiumTextFindIndex` returns the byte index or -1.
`SodiumTextSplit` returns an allocated array of allocated strings, freed with
`SodiumTextSplitFree`. `SodiumTextLength` returns the byte count and
`SodiumTextIsEqual` compares two strings. `SodiumTextFormat` allocates a printf
formatted string, and `SodiumTextFormatV` takes a `va_list`.
`SodiumTextAppend` writes at a position in a caller buffer and advances the
position. `SodiumTextToPascal`, `SodiumTextToCamel`, and `SodiumTextToSnake`
allocate case-converted strings from words separated by non-alphanumeric bytes.
`SodiumDrawTextCodepoint` and `SodiumDrawTextCodepoints` draw selected
codepoints with the built-in font or a loaded font at the requested size.

`SodiumGetCodepointCount` counts UTF-8 codepoints. `SodiumGetCodepoint`,
`SodiumGetCodepointNext`, and `SodiumGetCodepointPrevious` decode one codepoint
and report its byte length. `SodiumCodepointToUTF8` encodes into a thread-local
buffer, and `SodiumTextCodepointsToUTF8` allocates the encoded string.
`SodiumLoadCodepoints` returns an allocated array for a UTF-8 string, freed with
`SodiumUnloadCodepoints`. Invalid sequences become `?` and consume one byte.

## Colors

`SodiumGetColor` and `SodiumColorToInt` convert between packed `0xRRGGBBAA` and
`SodiumColor`. `SodiumColorNormalize` and `SodiumColorFromNormalized` convert to
and from `SodiumVec4`. `SodiumColorToHSV` and `SodiumColorFromHSV` use hue in
degrees and saturation and value from 0 to 1. `SodiumColorTint`,
`SodiumColorAlpha`, and `SodiumColorAlphaBlend` combine colors.
`SodiumColorBrightness`, `SodiumColorContrast`, and `SodiumColorLerp` adjust or
mix them.

## Rendering extras

`SodiumSetBlendMode` selects alpha, additive, multiply, or replace blending for
subsequent 2D draws. A change starts a new draw range.

`SodiumSetDepthTest3D`, `SodiumSetDepthWrite3D`, and `SodiumSetCullMode3D`
control 3D and mesh draws. Defaults are depth test on, depth write on, and no
culling. Each draw captures the state when it is recorded, so changing the state
mid-frame affects later draws only. `SodiumResetRenderState3D` restores the
defaults. These use Vulkan dynamic state, so they add no pipelines.
`SodiumSetBlendMode3D` selects alpha, additive, multiply, or replace blending for
3D and mesh draws, default alpha, with a pipeline variant per mode.

`SodiumSetMSAA` sets the sample count to 1, 2, 4, or 8 and rebuilds the
swapchain, render targets, and pipelines. Call it outside a frame. Both the
window and render targets use a multisampled attachment with a resolve.

`SodiumTakeScreenshot` requests a PNG of the current frame during drawing and
writes it when the frame ends. It supports 8-bit BGRA and RGBA, the 10-bit
2101010 packed formats, and 16-bit RGBA swapchain formats. `SodiumSaveImage`
writes any of those pixel formats from memory.

`SodiumDrawMesh` draws a triangle list from position, uv, and color vertices with
an optional texture and tint. `SodiumDrawMeshInstanced` draws the same list once
per `SodiumInstance2D`, applying position, rotation in degrees, per-axis scale,
and tint on the GPU through a shared instance buffer with `SodiumDrawModelInstanced`.

`SodiumLoadImage` reads pixels as RGBA8. `SodiumLoadImageFromMemory` decodes an
encoded buffer, `SodiumLoadImageRaw` reads raw pixels with a byte header, and
`SodiumLoadImageAnim` returns the first frame and the frame count. `SodiumExportImage`
writes a PNG. `SodiumImageCopy` duplicates an image, and `SodiumImageToPOT`
extends it to power-of-two dimensions. `SodiumResizeImage` uses bilinear
sampling. `SodiumCropImage`, `SodiumFlipImage`, `SodiumRotateImage`, and
`SodiumTintImage` edit in place. `SodiumLoadTextureFromImage` uploads the pixels,
and `SodiumUnloadImage` releases them.

`SodiumImageDrawPixel`, `SodiumImageDrawLine`, `SodiumImageDrawRectangle`,
`SodiumImageDrawRectangleRec`, `SodiumImageDrawRectangleLines`, and
`SodiumImageDrawCircle` paint on the CPU. `SodiumImageDrawText` uses the built-in
8x8 font, and `SodiumImageText` builds a transparent image around text.
`SodiumImageAlphaMask` multiplies alpha by a same-size mask,
`SodiumImageAlphaClear` replaces pixels at or below a threshold,
`SodiumImageAlphaCrop` trims transparent borders, `SodiumImageAlphaBorder`
returns that border, and `SodiumImageAlphaPremultiply` multiplies color by alpha.
`SodiumImageColorReplace` swaps one exact color.
`SodiumImageColorInvert` and `SodiumImageColorGrayscale` recolor.
`SodiumImageFromImage` copies a sub-rectangle, `SodiumImageBlit` copies onto
another image, and `SodiumImageDraw` blends a tinted source onto another image.
`SodiumGetImageColor` reads one pixel. `SodiumImageFormat` accepts RGBA8 and
swaps BGRA8 input to RGBA8, because `SodiumImage` has no format field.
`SodiumImageResizeNearest` and `SodiumImageResizeCanvas` resize in place.
`SodiumImageMipmaps` returns a taller image with the mip chain stacked.

`SodiumGenImageColor`, the linear, radial, and square gradients,
`SodiumGenImageChecked`, `SodiumGenImageWhiteNoise`,
`SodiumGenImagePerlinNoise`, `SodiumGenImageCellular`, and
`SodiumGenImageText` create images from procedural patterns.

`SodiumUpdateTexture` uploads a tightly packed RGBA8 region into part of an
existing texture. When the texture has mipmaps, the chain is rebuilt after the
upload. `SodiumGenTextureMipmaps` builds the mip chain on the GPU and keeps the
handle, and must be called outside a frame. `SodiumDrawTextureRec` draws a source
rectangle at a position. `SodiumDrawTextureTiled` repeats the source across a
destination rectangle with rotation and scale.

`SodiumLoadImageFromTexture` reads a texture back as RGBA8. RGBA8, RGBA16F, R32F,
and depth textures are supported. Float values are converted to sRGB bytes and
clamped, and depth values become grayscale. It performs a transfer and a fence
wait, so call it outside a frame and do not use it in a hot loop.

`SodiumLoadRenderTarget` creates an offscreen texture. `SodiumResizeRenderTarget`
rebuilds its attachments at a new size and keeps the handle. Call it outside a
frame. `SodiumLoadRenderTargetDepth` creates a single sample target whose depth
attachment can be sampled. `SodiumRenderTargetDepthTexture` returns that depth
texture, or an empty handle for a regular target. Depth textures are point
filtered and cannot be unloaded or reloaded directly. The color and depth
attachments return to shader-readable layout after each target pass, so a later
pass can sample them with a custom shader. This is the setup for SSAO, post
passes, and shadow maps.

`SodiumBeginRenderTargetEx` takes `SodiumPassOptions` to choose whether the pass
clears color, whether it clears depth, the clear colors, and the depth clear
value. Disabling a clear loads the existing attachment contents. Use it for
accumulation passes or to preserve a depth buffer between passes. Multisampled
render targets store their color and depth, so loading works for them. The
swapchain multisample attachment is not stored and cannot be loaded.
`SodiumBeginRenderTarget` is the same with both clears enabled.

`SodiumLoadRenderTargetEx` adds RGBA16F and R32F targets. RGBA16F supports two
color attachments for position, normal, or HDR passes. Float targets are single
sample and have a regular depth attachment. `SodiumRenderTargetColorCount` and
`SodiumRenderTargetColorTexture` expose the attachments. A custom shader writes
one output per attachment. RGBA8 and RGBA16F targets are blended, R32F targets
are not, and R32F textures are point sampled.

`SodiumRenderTargetDesc.samples` selects MSAA per target. 0 follows the global
sample count, 1 disables MSAA, and 2, 4, or 8 request a fixed count. Fixed counts
must be supported by the device. `SodiumSetMSAA` only changes targets that
follow the global count.

Textures default to linear filtering and clamp-to-edge wrapping. Use
`SodiumSetTextureFilter` with point or linear, and `SodiumSetTextureWrap` with
clamp, repeat, or mirror. Call them outside a frame. Font textures are reachable
with `SodiumFontTexture`, so a TTF can use point filtering too. The built-in
font uses point filtering by default.

`SodiumDrawSprite` draws one cell from a uniform sprite sheet. A
`SodiumSpriteAnimation` adds a frame range, frame time, and looping, and a
`SodiumSpritePlayer` tracks the current frame. `SodiumSpriteClip` takes explicit
source rectangles instead, for atlases with non-uniform frames.
`SodiumDrawNineSlice` keeps a border at its source pixel size while the middle
stretches. `SodiumDrawNineSliceEx` takes a source rectangle, four border sizes,
a rotation origin, and a rotation.

`SodiumUpdateParticles` moves an array of particles with gravity and drag, and
`SodiumDrawParticles` draws them with the alpha and radius based on remaining
life. The array variant does not allocate. `SodiumCreateParticleSystem`
allocates a fixed capacity, emits at a rate from a `SodiumParticleEmitter`, and
handles spawning and recycling internally.

## Audio

`include/sodium_audio.h` and `lib/sodium_audio.c` build as a separate
`sodium_audio` library with no Vulkan dependency. It does not include or link
`sodium`. Audio-only programs link just `sodium_audio`, like SDL_mixer.

    SodiumSetAudioFormat, SodiumAudioInit, SodiumAudioShutdown,
    SodiumAudioGetLastError, SodiumSetAudioCallback
    SodiumLoadWave, SodiumLoadWaveFromMemory, SodiumIsWaveReady,
    SodiumUnloadWave, SodiumLoadSoundFromWave
    SodiumLoadSound, SodiumReloadSound, SodiumUnloadSound, SodiumPlaySound,
    SodiumStopSound
    SodiumSetSoundVolume, SodiumIsSoundPlaying, SodiumSetMasterVolume
    SodiumSetSoundLooping, SodiumIsSoundLooping, SodiumSetSoundPitch,
    SodiumGetSoundPitch, SodiumSeekSound, SodiumGetSoundTime,
    SodiumGetSoundTimeLength, SodiumGetSoundVoiceCount,
    SodiumGetSoundVoiceTime
    SodiumSetBusVolume, SodiumSetSoundPan, SodiumSetSoundFilter,
    SodiumSetSoundPosition, SodiumSetAudioListener, SodiumSetReverb
    SodiumLoadMusic, SodiumLoadMusicStreamFromMemory, SodiumReloadMusic,
    SodiumUnloadMusic, SodiumPlayMusic, SodiumStopMusic
    SodiumPauseMusic, SodiumResumeMusic, SodiumSetMusicVolume,
    SodiumSetMusicPan, SodiumSetMusicFilter, SodiumSetMusicPosition
    SodiumSetMusicLooping, SodiumSeekMusic, SodiumGetMusicTime,
    SodiumGetMusicTimeLength
    SodiumFadeMusicIn, SodiumFadeMusicOut, SodiumCrossfadeMusic,
    SodiumIsMusicPlaying
    SodiumLoadStreamSound, SodiumReloadStreamSound, SodiumUnloadStreamSound,
    SodiumPlayStreamSound
    SodiumStopStreamSound, SodiumSetStreamSoundVolume, SodiumSetStreamSoundPan,
    SodiumSetStreamSoundFilter, SodiumSetStreamSoundPosition,
    SodiumIsStreamSoundPlaying
    SodiumFadeStreamSoundIn, SodiumFadeStreamSoundOut, SodiumCrossfadeStreamSound,
    SodiumGetStreamSoundTime, SodiumGetStreamSoundTimeLength,
    SodiumGetStreamSoundVoiceCount, SodiumGetStreamSoundVoiceTime
    SodiumCreateAudioAssetManager, SodiumDestroyAudioAssetManager,
    SodiumGetSoundAsset, SodiumGetMusicAsset, SodiumGetStreamSoundAsset,
    SodiumReleaseSoundAsset, SodiumReleaseMusicAsset,
    SodiumReleaseStreamSoundAsset, SodiumReloadAudioAssets,
    SodiumUpdateAudioAssets

`SodiumSetAudioFormat` chooses the output format, sample rate, and channel count
before `SodiumAudioInit`. It accepts F32, S16, S32, or U8. The default is F32,
48 kHz, stereo. Mixing stays in F32 at the chosen rate and channel count, then
the callback converts to the output format. WAV and OGG sounds that already
match the mix format pass through without conversion, others are converted once
at load time or while streaming. Music and streamed effects read 8, 16, 24, and
32-bit PCM and 32-bit float WAV, plus OGG Vorbis. Sounds are mixed in software
with 64 voices.

`SodiumWave` owns decoded PCM in F32, S16, S32, or U8. `SodiumLoadWave` and
`SodiumLoadWaveFromMemory` read WAV and OGG, `SodiumIsWaveReady` validates one,
and `SodiumUnloadWave` frees it. `SodiumLoadSoundFromWave` converts a wave to the
mix format and creates a sound. `SodiumLoadMusicStreamFromMemory` copies encoded
WAV or OGG data into a streaming track. `SodiumSetAudioCallback` registers a
float-sample callback that runs after the built-in mix and can add or process
samples. Pass NULL to clear it.

Music has eight independent tracks, each with a background decoder, ring buffer,
pause, resume, seeking, fades, volume, and looping. Streamed sound effects
have 32 resource slots and up to eight decoder voices, so one effect handle can
overlap with itself. Unsupported files fail with an error in
`SodiumAudioGetLastError`.

`SodiumSetBusVolume` sets the effects or music bus. Sound effects, music, and
streamed effects all support pan, a one-pole low-pass filter, and a position with
linear distance falloff and automatic stereo pan. `SodiumSetAudioListener` places
the listener. `SodiumSetReverb` adds a mono/stereo reverb with wet, room, and
damping values from 0 to 1.

Sounds support looping and pitch. `SodiumSeekSound` moves every active voice,
and `SodiumGetSoundTimeLength` reports the clip length. `SodiumGetSoundVoiceCount`
and `SodiumGetSoundVoiceTime` describe each overlapping voice. Streamed effects
report the same information with the `StreamSound` variants.

`SodiumCrossfadeMusic` fades one track out while fading another in.
`SodiumFadeStreamSoundIn` and `SodiumFadeStreamSoundOut` fade the active voices
of a streamed effect, and `SodiumCrossfadeStreamSound` does both at once. A fade
in also applies to later plays.

`SodiumReloadSound`, `SodiumReloadMusic`, and `SodiumReloadStreamSound` replace
the file behind an existing handle. Handles and their volume, pan, filter, and
position settings stay valid. Music resumes at its current position. Streamed
sound reload keeps active voices on the old file and applies the new file to
later voices. `SodiumGetMusicTime` reports the current playback position.
`SodiumAudioAssetManager` adds reference counting and mtime hot reload for the
same three asset kinds. The graphics and audio managers are separate, so
audio-only apps do not link Vulkan and graphics-only apps do not link Vorbis.

## Atlases and assets

`SodiumLoadAtlas` reads the libGDX text atlas format with one image page. Frame
names map to source rectangles, and rotated frames are skipped. `SodiumDrawAtlasFrame`
draws a named frame.

`SodiumAssetManager` loads textures, fonts, and atlases by path and keeps a
reference count per entry. Get an asset to load or share it, release it to drop
one reference, and the manager unloads it at zero. `SodiumReloadAssets` reloads
every entry. `SodiumUpdateAssets` reloads entries whose file changed, including
the image page of an atlas. Reloads replace resources in place, so atlas
pointers plus texture and font handles stay valid. Reloads requested inside a
frame are deferred to the frame end. `SodiumReloadTexture` and `SodiumReloadFont`
expose the same in-place behavior without the manager.

## Shaders

`SodiumLoadShader(fragmentCode, vertexCode)` compiles GLSL at runtime with
shaderc. The vertex source may be NULL to use the default vertex shader. The
interface is:

- Vertex inputs: location 0 `vec2` position, location 1 `vec2` uv, location 2
  `vec4` color.
- Vertex outputs to the fragment: location 0 `vec2` uv, location 1 `vec4` color.
- Fragment inputs match those outputs, set 0 binding 0 is the `sampler2D`.
- Set 2 has four `sampler2D` bindings for extra inputs. Bind them with
  `SodiumSetShaderTexture(shader, slot, texture)` before drawing. Slot 0 is
  binding 0, slot 1 is binding 1, and so on.
- Fragment output: location 0 `vec4`.
- Push constants: `vec2 screen` at offset 0, `vec4 values[6]` at offset 16.

Set `values` with `SodiumSetShaderValue(shader, slot, x, y, z, w)`, then draw
between `SodiumBeginShaderMode` and `SodiumEndShaderMode`. A uniform change
applies to subsequent draws and starts a new draw range, so earlier draws in the
same frame keep the values they were drawn with.

`SodiumLoadShader3D(fragmentCode, vertexCode)` compiles a 3D pipeline. The vertex
source may be NULL to use the built-in 3D vertex shader. The interface is:

- Vertex inputs: location 0 `vec3` position, location 1 `vec4` normal with the
  unlit flag in `w`, location 2 `vec2` uv, location 3 `vec4` color, location 4
  `vec4` tangent with handedness in `w`.
- Vertex outputs: location 0 `vec3` world position, location 1 `vec3` normal,
  location 2 `vec2` uv, location 3 `vec4` color, location 4 `float` unlit,
  location 5 `vec4` tangent.
- Fragment inputs match those outputs. Set 0 binding 0 is the `sampler2D`, set 1
  binding 0 is the light block. Set 2 has the same four extra `sampler2D`
  bindings as the 2D shaders. The built-in 3D fragment shader uses set 2
  binding 0 as the normal texture. Set 3 binding 0 is the per-instance storage
  buffer used by the default vertex shader, so a custom 3D vertex shader may
  ignore it.
- Light block: `vec4 direction` with the enabled flag in `w`, and `vec4 ambient`
  with the ambient share in `x`.
- Push constants: `mat4 viewProjection` at 0, `vec4 cameraPosition` at 64,
  `vec4 specular` at 80, `vec4 params` at 96 with shininess in `x`, and
  `vec4 values` at 112.
- Set the `values` slot with `SodiumSetShaderValue(shader, 0, ...)`, then draw
  between `SodiumBeginShaderMode3D` and `SodiumEndShaderMode3D`.

A custom fragment must consume every vertex output. The compiler strips unused
varyings, and the pipeline fails the interface check when an output has no
matching input. Custom vertex shaders may use any subset of the documented input
locations, and the pipeline enables only the ones the compiled shader consumes.
A custom 3D vertex shader that ignores the instance buffer gets CPU-transformed
vertices for `SodiumDrawModel`, and must read set 3 for instanced draws.

### Compute shaders

`SodiumLoadComputeShader(code)` compiles a GLSL compute shader with shaderc.
The interface is set 0 with four storage buffer bindings and six `vec4` push
constant slots. Declare them as:

```glsl
layout(set = 0, binding = 0) buffer Data { float values[]; } data;
layout(push_constant) uniform Push { vec4 params[6]; } push;
```

Create buffers with `SodiumLoadStorageBuffer(size, data)`. A NULL `data`
zero-fills the buffer. Bind them with `SodiumBindComputeStorageBuffer(shader,
slot, buffer)` and set push values with `SodiumSetComputeValue`. Then call
`SodiumDispatchCompute(shader, groupsX, groupsY, groupsZ)`.

Inside a frame, dispatches are queued and run before drawing when
`SodiumEndDrawing` records the frame. Outside a frame, a dispatch runs at once
and waits. `SodiumReadStorageBuffer` copies the mapped buffer back and must be
called outside a frame. Buffers are host visible and coherent, so
`SodiumUpdateStorageBuffer` writes them directly.

### Mesh shaders

Mesh shaders are an optional path, enabled only when the device exposes
`VK_EXT_mesh_shader`. Call `SodiumIsMeshShaderSupported` after
`SodiumInitWindow` before loading one. `SodiumLoadMeshShader(meshCode,
fragmentCode)` compiles with shaderc. The mesh stage writes geometry with
`SetMeshOutputsEXT`, `gl_MeshVerticesEXT`, and
`gl_PrimitiveTriangleIndicesEXT`. Draw inside `SodiumBeginMode3D` with
`SodiumDrawMeshShaderTasks(shader, texture, groupsX, groupsY, groupsZ)`. The
texture is bound at set 0, or pass an empty handle for the white texture. The
push constant block, set 1 light block, set 2 extra textures, and set 3 instance
buffer match the 3D shaders. Mesh shaders do not replace instancing or the vertex
path, and task shaders are not exposed yet.

## Contexts

`SodiumCreateContext` returns an independent context with its own window, device,
and resources. Switch with `SodiumSetCurrentContext`. The default context is used
until you switch.

Each context is bound to the thread that creates its window. Drawing, input
polling, and closing from another thread reports an error and stops that
context. Separate contexts can live on separate threads, subject to the
platform's rules for window creation.

Each context polls the shared SDL event queue but only consumes events that
target its own window, so multiple windows get their own keyboard, mouse, and
text input. Events for other windows are requeued for their owner. Mouse
position is relative to the context's window whether or not it has focus, and
gamepad hotplug is polled by every context.

Errors are tracked per context, so `SodiumGetLastError` reports the context you
switched to.

## Behavior notes

- One window per context, bound to its creating thread.
- The window asks for a high-density backbuffer, and mouse and touch positions
  are converted to those pixels, so drawing and input share one coordinate space
  on scaled displays.
- Textures, render targets, fonts, shaders, geometry, draw ranges, and render
  passes grow on demand. The only fixed limits are memory and driver limits.
- Unload calls are safe anywhere. During a frame the resource is retired and
  destroyed after the frames that may still use it complete.
- A lost surface, for example after the window is recreated by the platform, is
  rebuilt from the window and the swapchain is recreated.
- A window resize that changes the surface format rebuilds the pipeline, shader
  pipelines, and all render targets. Target contents are copied across when the
  formats support blitting, otherwise the targets are recreated empty.
- The shaders that ship with the library are embedded at build time into
  `lib/sodium_spirv.h`, so the binary needs no shader files.
- Every pass clears a depth buffer. 2D drawing ignores depth, so 2D content
  covers 3D content drawn before it.
- 3D drawing uses the full pass extent and ignores screen scissors. 3D mode
  calls may nest, and drawing after an inner end returns to the outer camera.
- 3D primitives and lines sample the white texture. Textured planes and
  billboards bind their own texture. OBJ models are parsed on the CPU and
  streamed through the 3D batch on every draw, and their meshes sample the white
  texture.
- The directional light and ambient value live in a uniform buffer that updates
  once per frame. Light changes apply to the next frame and to later
  `SodiumBeginMode3D` calls.
- The depth format is chosen at init from D32, D32 with stencil, D24 with
  stencil, or D16, in that order.

## File access

Images, fonts, models, glTF buffers, animations, atlases, settings, and audio
open through SDL IO streams, so each platform applies its own path rules. On
Android, SDL falls back to the matching file in the app assets. Read-only assets
cannot report modification times, so asset hot reload skips them.
`SodiumSaveSettings` needs a writable path, for example one from
`SodiumGetPrefPath`. Android is not a tested target.

