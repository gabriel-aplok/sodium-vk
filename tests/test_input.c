#include "test.h"

#include <sodium.h>

#include <limits.h>
#include <sys/stat.h>
#include <errno.h>

#define SETTINGS_FILE "sodium_test_settings.txt"

static void test_window_uninitialized(void) {
    SodiumSetWindowTitle("x");
    CHECK(!SodiumSetWindowSize(100, 100));
    CHECK(!SodiumSetWindowPosition(0, 0));
    CHECK(!SodiumSetWindowFullscreen(0));
    SodiumToggleFullscreen();
    CHECK(!SodiumIsWindowFullscreen());
    SodiumMinimizeWindow();
    SodiumMaximizeWindow();
    SodiumRestoreWindow();
    CHECK(!SodiumIsWindowFocused());
    CHECK(!SodiumIsWindowMinimized());
    CHECK(!SodiumIsWindowMaximized());
    CHECK(!SodiumIsWindowResizable());
    CHECK(!SodiumIsWindowBorderless());
    CHECK(!SodiumIsWindowAlwaysOnTop());
    CHECK(SodiumGetWindowState() == 0);
    CHECK(!SodiumSetWindowState(SODIUM_WINDOW_STATE_RESIZABLE));
    CHECK(!SodiumClearWindowState(SODIUM_WINDOW_STATE_RESIZABLE));
    CHECK(!SodiumSetWindowOpacity(0.5f));
    CHECK_NEAR(SodiumGetWindowOpacity(), 1.0, 0.001);
    CHECK(!SodiumSetWindowMinimumSize(200, 150));
    int minimumWidth = -1;
    int minimumHeight = -1;
    SodiumGetWindowMinimumSize(&minimumWidth, &minimumHeight);
    CHECK(minimumWidth == 0);
    CHECK(minimumHeight == 0);
    SodiumGetWindowMinimumSize(NULL, NULL);
    CHECK(!SodiumSetWindowIcon("sodium_missing_icon.png"));
    CHECK(SodiumOpenFileDialog("Open", "Files", "*", NULL) == NULL);
    CHECK(SodiumSaveFileDialog("Save", "Files", "*", NULL) == NULL);
    SodiumShowCursor();
    SodiumHideCursor();
    CHECK(!SodiumIsCursorHidden());
    SodiumSetMousePosition(1.0f, 1.0f);
    CHECK(!SodiumIsKeyReleased(SODIUM_KEY_A));
    CHECK(SodiumGetKeyPressed() == SODIUM_KEY_UNKNOWN);
    CHECK(!SodiumIsMouseButtonReleased(SODIUM_MOUSE_LEFT));
    const SodiumVec2 delta = SodiumGetMouseDelta();
    CHECK(delta.x == 0.0f);
    CHECK(delta.y == 0.0f);
    CHECK(!SodiumSetMouseCursor(SODIUM_MOUSE_CURSOR_HAND));
    CHECK(SodiumGetMouseCursor() == SODIUM_MOUSE_CURSOR_ARROW);
    CHECK(SodiumGetTouchCount() == 0);
    CHECK(SodiumGetTouchPosition(0).x == 0.0f);
    CHECK(SodiumGetTouchPosition(-1).y == 0.0f);
    CHECK(SodiumGetMonitorCount() == 0);
    const SodiumRectangle bounds = SodiumGetMonitorBounds(0);
    CHECK(bounds.width == 0.0f);
    CHECK(bounds.height == 0.0f);
    CHECK_NEAR(SodiumGetMonitorScale(0), 1.0, 0.001);
    CHECK(SodiumGetMonitorRefreshRate(0) == 0);
    CHECK(SodiumGetMonitorName(0) == NULL);
    CHECK(SodiumGetCurrentMonitor() == -1);
    CHECK_NEAR(SodiumGetWindowScale(), 1.0, 0.001);
    CHECK(!SodiumSetClipboardText("x"));
    CHECK(strcmp(SodiumGetClipboardText(), "") == 0);
}

static void test_input_map(void) {
    SodiumInputMap* map = SodiumCreateInputMap(3);
    CHECK(map != NULL);
    CHECK(SodiumCreateInputMap(0) == NULL);
    CHECK(SodiumBindActionKey(map, 0, SODIUM_KEY_A));
    CHECK(SodiumBindActionKey(map, 0, SODIUM_KEY_LEFT));
    CHECK(SodiumBindActionButton(map, 0, SODIUM_GAMEPAD_A));
    CHECK(SodiumBindActionAxis(map, 1, SODIUM_GAMEPAD_LEFT_X, 0.25f));
    CHECK(!SodiumBindActionKey(map, 3, SODIUM_KEY_A));
    CHECK(!SodiumBindActionKey(map, 0, SODIUM_KEY_COUNT));
    CHECK(!SodiumBindActionButton(map, -1, SODIUM_GAMEPAD_A));
    CHECK(!SodiumBindActionAxis(map, 1, SODIUM_GAMEPAD_AXIS_COUNT, 0.2f));
    SodiumUpdateInputMap(map);
    CHECK(SodiumGetActionValue(map, 0) == 0.0f);
    CHECK(SodiumGetActionValue(map, 1) == 0.0f);
    CHECK(!SodiumIsActionDown(map, 0));
    CHECK(!SodiumIsActionPressed(map, 0));
    CHECK(SodiumGetActionValue(NULL, 0) == 0.0f);
    CHECK(!SodiumIsActionDown(NULL, 0));
    CHECK(!SodiumBindActionKey(NULL, 0, SODIUM_KEY_A));
    SodiumClearInputMap(map);
    SodiumUpdateInputMap(map);
    CHECK(SodiumGetActionValue(map, 0) == 0.0f);
    SodiumDestroyInputMap(map);
    SodiumDestroyInputMap(NULL);
}

static void test_settings_round_trip(void) {
    remove(SETTINGS_FILE);
    SodiumSettings* settings = SodiumCreateSettings();
    CHECK(settings != NULL);
    SodiumSetSettingInt(settings, "width", 1280);
    SodiumSetSettingFloat(settings, "volume", 0.75f);
    SodiumSetSettingString(settings, "name", "hello world");
    SodiumSetSettingString(settings, "multi", "line one\nline two");
    SodiumSetSettingString(settings, "eq=key", "kept");
    SodiumSetSettingString(settings, "#hash", "kept");
    SodiumSetSettingString(settings, "line\nbreak", "kept");
    SodiumSetSettingString(settings, "back\\slash", "kept");
    SodiumSetSettingString(settings, "", "ignored");
    SodiumSetSettingString(settings, "notNumber", "nan");
    CHECK(SodiumSaveSettings(settings, SETTINGS_FILE));
    SodiumSetSettingInt(settings, "width", 1920);
    CHECK(SodiumGetSettingInt(settings, "width", 0) == 1920);
    CHECK(SodiumGetSettingInt(settings, "missing", 7) == 7);
    CHECK_NEAR(SodiumGetSettingFloat(settings, "volume", 0.0f), 0.75, 0.0001);
    CHECK(strcmp(SodiumGetSettingString(settings, "name", ""), "hello world") == 0);
    CHECK(strcmp(SodiumGetSettingString(settings, "missing", "fallback"), "fallback") == 0);
    CHECK(strcmp(SodiumGetSettingString(settings, "#hash", "fallback"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(settings, "eq=key", "fallback"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(settings, "line\nbreak", "fallback"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(settings, "back\\slash", "fallback"), "kept") == 0);
    CHECK_NEAR(SodiumGetSettingFloat(settings, "notNumber", 1.5f), 1.5, 0.0001);
    CHECK(SodiumSaveSettings(settings, SETTINGS_FILE));
    CHECK(access(SETTINGS_FILE ".tmp", F_OK) != 0);
    CHECK(!SodiumSaveSettings(settings, "sodium_missing_dir/settings.txt"));
    CHECK(access("sodium_missing_dir/settings.txt.tmp", F_OK) != 0);
    SodiumDestroySettings(settings);

    SodiumSettings* loaded = SodiumCreateSettings();
    CHECK(loaded != NULL);
    CHECK(SodiumLoadSettings(loaded, SETTINGS_FILE));
    CHECK(SodiumGetSettingInt(loaded, "width", 0) == 1920);
    CHECK_NEAR(SodiumGetSettingFloat(loaded, "volume", 0.0f), 0.75, 0.0001);
    CHECK(strcmp(SodiumGetSettingString(loaded, "name", ""), "hello world") == 0);
    CHECK(strcmp(SodiumGetSettingString(loaded, "multi", ""), "line one\nline two") == 0);
    CHECK(SodiumGetSettingInt(loaded, "name", 11) == 11);
    CHECK_NEAR(SodiumGetSettingFloat(loaded, "name", 2.5f), 2.5, 0.0001);
    CHECK(strcmp(SodiumGetSettingString(loaded, "eq=key", "none"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(loaded, "#hash", "none"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(loaded, "line\nbreak", "none"), "kept") == 0);
    CHECK(strcmp(SodiumGetSettingString(loaded, "back\\slash", "none"), "kept") == 0);

    CHECK(SodiumLoadSettings(loaded, "sodium_missing_settings.txt") == 0);
    CHECK(SodiumGetSettingInt(loaded, "width", 3) == 3);
    SodiumDestroySettings(loaded);

    FILE* file = fopen(SETTINGS_FILE, "wb");
    CHECK(file != NULL);
    if (file != NULL) {
        fputs("# comment\nbroken line\nint=5\npath=a=b\\\\c\n", file);
        fclose(file);
    }
    loaded = SodiumCreateSettings();
    CHECK(SodiumLoadSettings(loaded, SETTINGS_FILE));
    CHECK(SodiumGetSettingInt(loaded, "int", 0) == 5);
    CHECK(strcmp(SodiumGetSettingString(loaded, "path", ""), "a=b\\c") == 0);
    SodiumDestroySettings(loaded);

    file = fopen(SETTINGS_FILE, "wb");
    CHECK(file != NULL);
    if (file != NULL) {
        char longLine[1200];
        memset(longLine, 'x', sizeof longLine);
        longLine[sizeof longLine - 1] = '\0';
        fputs(longLine, file);
        fputs("\nok=1\n", file);
        fclose(file);
    }
    loaded = SodiumCreateSettings();
    CHECK(SodiumLoadSettings(loaded, SETTINGS_FILE));
    CHECK(SodiumGetSettingInt(loaded, "ok", 0) == 1);
    SodiumDestroySettings(loaded);

    CHECK(!SodiumLoadSettings(NULL, SETTINGS_FILE));
    CHECK(!SodiumSaveSettings(NULL, SETTINGS_FILE));
    CHECK(SodiumGetSettingString(NULL, "x", "fallback") != NULL);
    SodiumDestroySettings(NULL);
    remove(SETTINGS_FILE);
}

static void test_log(void) {
    const char* path = "sodium_test_log.txt";
    remove(path);
    fflush(stderr);
    const int saved = dup(STDERR_FILENO);
    CHECK(saved >= 0);
    FILE* file = fopen(path, "w");
    CHECK(file != NULL);
    if (file == NULL) {
        if (saved >= 0) {
            close(saved);
        }
        return;
    }
    dup2(fileno(file), STDERR_FILENO);
    fclose(file);

    SodiumSetLogLevel(SODIUM_LOG_WARNING);
    SodiumTraceLog(SODIUM_LOG_INFO, "hidden %d", 1);
    SodiumTraceLog(SODIUM_LOG_WARNING, "shown %d", 2);
    SodiumTraceLog(SODIUM_LOG_ERROR, "error %s", "line");
    SodiumTraceLog(SODIUM_LOG_INFO, NULL);
    SodiumSetLogLevel((SodiumLogLevel)99);
    SodiumTraceLog(SODIUM_LOG_WARNING, "still shown");
    fflush(stderr);

    dup2(saved, STDERR_FILENO);
    close(saved);
    SodiumSetLogLevel(SODIUM_LOG_INFO);

    FILE* read = fopen(path, "r");
    char content[512] = "";
    if (read != NULL) {
        const size_t size = fread(content, 1, sizeof content - 1, read);
        content[size] = '\0';
        fclose(read);
    }
    CHECK(strstr(content, "hidden") == NULL);
    CHECK(strstr(content, "shown 2") != NULL);
    CHECK(strstr(content, "error line") != NULL);
    CHECK(strstr(content, "still shown") != NULL);
    remove(path);
}

static void test_random(void) {
    SodiumSetRandomSeed(12345);
    int sawDifferent = 0;
    int first = SodiumGetRandomValue(0, 10);
    for (int index = 0; index < 1000; index++) {
        const int value = SodiumGetRandomValue(0, 10);
        CHECK(value >= 0 && value <= 10);
        if (value != first) {
            sawDifferent = 1;
        }
    }
    CHECK(sawDifferent);
    for (int index = 0; index < 1000; index++) {
        const int value = SodiumGetRandomValue(10, -5);
        CHECK(value >= -5 && value <= 10);
    }
    const int low = SodiumGetRandomValue(INT_MIN, INT_MAX);
    const int high = SodiumGetRandomValue(INT_MAX, INT_MIN);
    CHECK(low >= INT_MIN && low <= INT_MAX);
    CHECK(high >= INT_MIN && high <= INT_MAX);

    SodiumSetRandomSeed(99);
    const int seededFirst = SodiumGetRandomValue(-100, 100);
    const int seededSecond = SodiumGetRandomValue(0, 1000);
    SodiumSetRandomSeed(99);
    CHECK(SodiumGetRandomValue(-100, 100) == seededFirst);
    CHECK(SodiumGetRandomValue(0, 1000) == seededSecond);

    SodiumSetRandomSeed(0);
    for (int index = 0; index < 1000; index++) {
        const float value = SodiumGetRandomFloat(-1.5f, 2.5f);
        CHECK(isfinite(value));
        CHECK(value >= -1.5f && value <= 2.5f);
    }
    for (int index = 0; index < 100; index++) {
        const float value = SodiumGetRandomFloat(3.0f, -3.0f);
        CHECK(value >= -3.0f && value <= 3.0f);
    }
    CHECK(SodiumGetRandomFloat(NAN, 1.0f) == 0.0f);
    CHECK(SodiumGetRandomFloat(0.0f, INFINITY) == 0.0f);
}

static void test_file_text(void) {
    const char* path = "sodium_test_text.txt";
    remove(path);
    CHECK(SodiumLoadFileText("sodium_missing_text.txt") == NULL);
    CHECK(SodiumLoadFileText(NULL) == NULL);
    CHECK(!SodiumSaveFileText(NULL, "x"));
    CHECK(!SodiumSaveFileText(path, NULL));

    CHECK(SodiumSaveFileText(path, "line one\nline two"));
    char* text = SodiumLoadFileText(path);
    CHECK(text != NULL);
    if (text != NULL) {
        CHECK(strcmp(text, "line one\nline two") == 0);
        SodiumFree(text);
    }
    CHECK(SodiumSaveFileText(path, ""));
    text = SodiumLoadFileText(path);
    CHECK(text != NULL);
    if (text != NULL) {
        CHECK(text[0] == '\0');
        SodiumFree(text);
    }
    SodiumFree(NULL);
    remove(path);
}

static void test_paths(void) {
    const char* base = SodiumGetBasePath();
    CHECK(base != NULL);
    if (base != NULL) {
        const size_t length = strlen(base);
        CHECK(length > 0);
        CHECK(base[length - 1] == '/' || base[length - 1] == '\\');
    }
    CHECK(SodiumGetPrefPath(NULL, "sodium") == NULL);
    CHECK(SodiumGetPrefPath("sodium", NULL) == NULL);
}

static void test_files_and_paths(void) {
    const char* path = "sodium_test_path_file.txt";
    remove(path);
    CHECK(!SodiumFileExists(path));
    CHECK(!SodiumDirectoryExists("sodium_test_missing_dir"));
    CHECK(SodiumSaveFileText(path, "abc"));
    CHECK(SodiumFileExists(path));
    CHECK(SodiumGetFileLength(path) == 3);
    CHECK(SodiumGetFileModTime(path) > 0);
    CHECK(SodiumGetFileLength("sodium_test_missing.txt") == 0);
    CHECK(SodiumGetFileModTime("sodium_test_missing.txt") == 0);
    CHECK(!SodiumFileExists(NULL));
    CHECK(!SodiumDirectoryExists(NULL));

    CHECK(strcmp(SodiumGetFileName("dir/sub/name.txt"), "name.txt") == 0);
    CHECK(strcmp(SodiumGetFileName("dir\\sub\\name.txt"), "name.txt") == 0);
    CHECK(strcmp(SodiumGetFileName("name.txt"), "name.txt") == 0);
    CHECK(SodiumGetFileName(NULL) == NULL);
    CHECK(strcmp(SodiumGetFileExtension("dir/name.TXT"), "TXT") == 0);
    CHECK(SodiumGetFileExtension("dir/noext") == NULL);
    CHECK(SodiumGetFileExtension(NULL) == NULL);
    CHECK(SodiumIsFileExtension("a/b.PNG", "png"));
    CHECK(SodiumIsFileExtension("a/b.PNG", ".png"));
    CHECK(!SodiumIsFileExtension("a/b.PNG", "jpg"));
    CHECK(!SodiumIsFileExtension(NULL, "png"));
    CHECK(!SodiumIsFileExtension("a/b.png", NULL));

    char* noExt = SodiumGetFileNameWithoutExt("dir/name.txt");
    CHECK(noExt != NULL && strcmp(noExt, "name") == 0);
    SodiumFree(noExt);
    noExt = SodiumGetFileNameWithoutExt(".hidden");
    CHECK(noExt != NULL && strcmp(noExt, ".hidden") == 0);
    SodiumFree(noExt);
    char* directory = SodiumGetDirectoryPath("dir/sub/name.txt");
    CHECK(directory != NULL && strcmp(directory, "dir/sub") == 0);
    SodiumFree(directory);
    directory = SodiumGetDirectoryPath("dir/sub/");
    CHECK(directory != NULL && strcmp(directory, "dir/sub") == 0);
    SodiumFree(directory);
    directory = SodiumGetDirectoryPath("name.txt");
    CHECK(directory != NULL && strcmp(directory, ".") == 0);
    SodiumFree(directory);
    CHECK(SodiumGetFileNameWithoutExt(NULL) == NULL);
    CHECK(SodiumGetDirectoryPath(NULL) == NULL);

    char* working = SodiumGetWorkingDirectory();
    CHECK(working != NULL && working[0] != '\0');
    SodiumFree(working);

    rmdir("sodium_test_new_dir");
    CHECK(!SodiumDirectoryExists("sodium_test_new_dir"));
    CHECK(SodiumMakeDirectory("sodium_test_new_dir"));
    CHECK(SodiumDirectoryExists("sodium_test_new_dir"));
    CHECK(SodiumMakeDirectory("sodium_test_new_dir"));
    rmdir("sodium_test_new_dir");
    CHECK(!SodiumDirectoryExists("sodium_test_new_dir"));
    CHECK(!SodiumMakeDirectory(NULL));
    CHECK(!SodiumOpenURL(NULL));
    remove(path);
}

static void test_text_helpers(void) {
    char* upper = SodiumTextToUpper("aBc1");
    CHECK(upper != NULL && strcmp(upper, "ABC1") == 0);
    SodiumFree(upper);
    char* lower = SodiumTextToLower("AbC1");
    CHECK(lower != NULL && strcmp(lower, "abc1") == 0);
    SodiumFree(lower);
    CHECK(SodiumTextToUpper(NULL) == NULL);
    CHECK(SodiumTextToLower(NULL) == NULL);
    CHECK(SodiumTextToInteger(" -42px") == -42);
    CHECK(SodiumTextToInteger(NULL) == 0);
    CHECK_NEAR((double)SodiumTextToFloat("3.5x"), 3.5, 0.0001);
    CHECK(SodiumTextToFloat(NULL) == 0.0f);

    char* sub = SodiumTextSubtext("hello", 1, 3);
    CHECK(sub != NULL && strcmp(sub, "ell") == 0);
    SodiumFree(sub);
    sub = SodiumTextSubtext("hello", 10, 3);
    CHECK(sub != NULL && strcmp(sub, "") == 0);
    SodiumFree(sub);
    sub = SodiumTextSubtext("hello", -1, 2);
    CHECK(sub != NULL && strcmp(sub, "he") == 0);
    SodiumFree(sub);
    CHECK(SodiumTextSubtext(NULL, 0, 0) == NULL);

    CHECK(SodiumTextFindIndex("hello", "ll") == 2);
    CHECK(SodiumTextFindIndex("hello", "zz") == -1);
    CHECK(SodiumTextFindIndex("hello", "") == -1);
    CHECK(SodiumTextFindIndex(NULL, "x") == -1);

    char* replaced = SodiumTextReplace("a-b-a", "a", "xy");
    CHECK(replaced != NULL && strcmp(replaced, "xy-b-xy") == 0);
    SodiumFree(replaced);
    replaced = SodiumTextReplace("aaa", "aa", "b");
    CHECK(replaced != NULL && strcmp(replaced, "ba") == 0);
    SodiumFree(replaced);
    replaced = SodiumTextReplace("abc", "", "x");
    CHECK(replaced != NULL && strcmp(replaced, "abc") == 0);
    SodiumFree(replaced);
    CHECK(SodiumTextReplace(NULL, "a", "b") == NULL);

    const char* parts[3] = {"a", NULL, "c"};
    char* joined = SodiumTextJoin(parts, 3, "-");
    CHECK(joined != NULL && strcmp(joined, "a--c") == 0);
    SodiumFree(joined);
    joined = SodiumTextJoin(parts, 0, "-");
    CHECK(joined != NULL && strcmp(joined, "") == 0);
    SodiumFree(joined);
    CHECK(SodiumTextJoin(NULL, 1, "-") == NULL);

    int count = -1;
    char** split = SodiumTextSplit("a,b,,c", ',', &count);
    CHECK(split != NULL && count == 4);
    if (split != NULL) {
        CHECK(strcmp(split[0], "a") == 0);
        CHECK(strcmp(split[1], "b") == 0);
        CHECK(strcmp(split[2], "") == 0);
        CHECK(strcmp(split[3], "c") == 0);
        SodiumTextSplitFree(split, count);
    }
    CHECK(SodiumTextSplit("", ',', &count) == NULL && count == 0);
    CHECK(SodiumTextSplit(NULL, ',', &count) == NULL);
    CHECK(SodiumTextSplit("a", ',', NULL) == NULL);
    SodiumTextSplitFree(NULL, 0);
}

static void test_random_sequence(void) {
    int* sequence = SodiumLoadRandomSequence(5, 1, 5);
    CHECK(sequence != NULL);
    if (sequence != NULL) {
        int seen[6] = {0};
        for (int index = 0; index < 5; index++) {
            CHECK(sequence[index] >= 1 && sequence[index] <= 5);
            CHECK(!seen[sequence[index]]);
            seen[sequence[index]] = 1;
        }
        SodiumUnloadRandomSequence(sequence);
    }
    sequence = SodiumLoadRandomSequence(4, 5, 1);
    CHECK(sequence != NULL);
    if (sequence != NULL) {
        for (int index = 0; index < 4; index++) {
            CHECK(sequence[index] >= 1 && sequence[index] <= 5);
        }
        SodiumUnloadRandomSequence(sequence);
    }
    CHECK(SodiumLoadRandomSequence(6, 1, 5) == NULL);
    CHECK(SodiumLoadRandomSequence(0, 1, 5) == NULL);
    CHECK(SodiumLoadRandomSequence(-1, 1, 5) == NULL);
    SodiumUnloadRandomSequence(NULL);
}

static void test_directory(void) {
    const char* directory = "sodium_test_dir";
    remove("sodium_test_dir/a.txt");
    remove("sodium_test_dir/b.txt");
    rmdir(directory);
    CHECK(mkdir(directory, 0755) == 0 || errno == EEXIST);
    CHECK(SodiumSaveFileText("sodium_test_dir/b.txt", "b"));
    CHECK(SodiumSaveFileText("sodium_test_dir/a.txt", "a"));

    CHECK(SodiumOpenDirectory(NULL) == NULL);
    CHECK(SodiumOpenDirectory("sodium_missing_dir") == NULL);
    SodiumDir* dir = SodiumOpenDirectory(directory);
    CHECK(dir != NULL);
    if (dir != NULL) {
        const char* first = SodiumReadDirectory(dir);
        const char* second = SodiumReadDirectory(dir);
        CHECK(first != NULL && strcmp(first, "a.txt") == 0);
        CHECK(second != NULL && strcmp(second, "b.txt") == 0);
        CHECK(SodiumReadDirectory(dir) == NULL);
        SodiumCloseDirectory(dir);
    }
    SodiumCloseDirectory(NULL);

    remove("sodium_test_dir/a.txt");
    remove("sodium_test_dir/b.txt");
    rmdir(directory);
}

static void test_keyboard_events(void) {
    CHECK(SodiumInitWindow(160, 120, "sodium key test"));
    if (!SodiumIsWindowReady()) {
        return;
    }
    for (int key = SODIUM_KEY_APOSTROPHE; key < SODIUM_KEY_COUNT; key++) {
        SodiumAutomationEvent event;
        memset(&event, 0, sizeof event);
        event.type = SODIUM_AUTOMATION_KEY_DOWN;
        event.key = key;
        CHECK(SodiumReplayAutomationEvent(&event));
        (void)SodiumWindowShouldClose();
        CHECK(SodiumIsKeyPressed((SodiumKey)key));
        event.type = SODIUM_AUTOMATION_KEY_UP;
        CHECK(SodiumReplayAutomationEvent(&event));
        (void)SodiumWindowShouldClose();
        CHECK(!SodiumIsKeyDown((SodiumKey)key));
    }
    SodiumCloseWindow();
}

int main(void) {
    test_window_uninitialized();
    test_input_map();
    test_settings_round_trip();
    test_log();
    test_random();
    test_file_text();
    test_paths();
    test_files_and_paths();
    test_text_helpers();
    test_random_sequence();
    test_directory();
    test_keyboard_events();
    return test_finish("input");
}
