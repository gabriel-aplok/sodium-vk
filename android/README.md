# Android test build

Minimal Android app that runs `examples/android_test.c` on a device, to check
that sodium works on Vulkan 1.3 hardware.

Requires Vulkan 1.3, `dynamicRendering`, and `maintenance4`. That excludes most
older phones. It is a test harness, not a supported target yet.

## Build

Everything is automated:

    ANDROID_NDK_HOME=$HOME/android-sdk/ndk/<version> scripts/build-android.sh

That downloads and builds SDL3, SDL3_image, SDL3_ttf, libogg, libvorbis, and the
sodium shared libraries, then stages them in `android/prebuilt` and
`android/app/libs/arm64-v8a`.

Then:

    cd android
    echo "sdk.dir=$ANDROID_HOME" > local.properties
    ./gradlew assembleDebug
    adb install -r app/build/outputs/apk/debug/app-debug.apk
    adb shell am start -n com.sodium.test/org.libsdl.app.SDLActivity

`app/src/main/cpp/CMakeLists.txt` builds `libmain.so` from
`examples/android_test.c` and links the prebuilt shared libraries.

## Notes

- `minSdkVersion 33`, because the NDK Vulkan stub before API 33 lacks the
  Vulkan 1.3 entry points.
- The manifest uses the full `org.libsdl.app.SDLActivity` class name.
- `SDL_main.h` is included under `__ANDROID__` so SDL can find the entry point.

## What the app checks

The HUD shows FPS, screen size, touch count, audio state, sound state, keyboard
state, resize count, and the last typed characters. It plays an embedded
`tone.wav`, so `audio ok` and `sound ok` confirm the audio device opened and the
sound loaded through the APK asset path.

Press a hardware key `K` to toggle text input. On Android that opens the
on-screen keyboard, and typed characters appear in the HUD.

When the app exits it writes `files/frametime.txt` under the app data directory.
Read it with:

    adb shell run-as com.sodium.test cat files/frametime.txt
