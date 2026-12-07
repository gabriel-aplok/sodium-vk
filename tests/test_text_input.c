#include "test.h"

#include <sodium.h>

#include <limits.h>

int main(void) {
    char buffer[16];
    SodiumTextInput input;
    SodiumInitTextInput(&input, buffer, (int)sizeof buffer, 0);
    CHECK(input.length == 0);
    CHECK(input.caret == 0);
    CHECK(input.focused == 0);
    CHECK(SodiumUpdateTextInput(&input) == 0);

    SodiumSetTextInputFocus(&input, 1);
    CHECK(input.focused == 1);
    SodiumInsertTextInput(&input, "hello");
    CHECK(strcmp(buffer, "hello") == 0);
    CHECK(input.length == 5);
    CHECK(input.caret == 5);
    SodiumMoveTextInputCaret(&input, -2, 0);
    CHECK(input.caret == 3);
    SodiumInsertTextInput(&input, "X");
    CHECK(strcmp(buffer, "helXlo") == 0);
    SodiumBackspaceTextInput(&input);
    CHECK(strcmp(buffer, "hello") == 0);
    CHECK(input.caret == 3);
    SodiumDeleteTextInput(&input);
    CHECK(strcmp(buffer, "helo") == 0);
    CHECK(input.caret == 3);

    SodiumSelectAllTextInput(&input);
    CHECK(input.anchor == 0);
    CHECK(input.caret == input.length);
    SodiumInsertTextInput(&input, "áé");
    CHECK(strcmp(buffer, "áé") == 0);
    CHECK(input.length == 4);
    SodiumMoveTextInputCaret(&input, -1, 0);
    CHECK(input.caret == 2);
    SodiumBackspaceTextInput(&input);
    CHECK(strcmp(buffer, "é") == 0);
    CHECK(input.length == 2);
    SodiumMoveTextInputCaret(&input, -100, 0);
    CHECK(input.caret == 0);
    SodiumMoveTextInputCaret(&input, INT_MIN, 0);
    CHECK(input.caret == 0);
    SodiumMoveTextInputCaret(&input, 100, 0);
    CHECK(input.caret == input.length);

    SodiumSetTextInputText(&input, "a\r\nb");
    CHECK(strcmp(buffer, "a b") == 0);
    SodiumSetTextInputText(&input, "ab");
    SodiumMoveTextInputCaret(&input, -1, 0);
    SodiumInsertTextInput(&input, input.buffer);
    CHECK(strcmp(buffer, "aabb") == 0);
    SodiumSetTextInputText(&input, buffer);
    CHECK(strcmp(buffer, "aabb") == 0);

    SodiumSetTextInputText(&input, "abcdef");
    CHECK(strcmp(buffer, "abcdef") == 0);
    SodiumMoveTextInputCaret(&input, -1, 1);
    CHECK(input.anchor == 6);
    CHECK(input.caret == 5);
    SodiumBackspaceTextInput(&input);
    CHECK(strcmp(buffer, "abcde") == 0);
    CHECK(input.anchor == 5);
    CHECK(input.caret == 5);

    char smallBuffer[5];
    SodiumTextInput small;
    SodiumInitTextInput(&small, smallBuffer, (int)sizeof smallBuffer, 0);
    SodiumInsertTextInput(&small, "abcdef");
    CHECK(strcmp(smallBuffer, "abcd") == 0);
    CHECK(small.length == 4);

    char utf8Buffer[4];
    SodiumTextInput utf8;
    SodiumInitTextInput(&utf8, utf8Buffer, (int)sizeof utf8Buffer, 0);
    SodiumSetTextInputText(&utf8, "áé");
    CHECK(strcmp(utf8Buffer, "á") == 0);
    CHECK(utf8.length == 2);

    SodiumTextInput invalid;
    SodiumInitTextInput(&invalid, NULL, 8, 0);
    SodiumInsertTextInput(&invalid, "x");
    SodiumBackspaceTextInput(&invalid);
    SodiumDeleteTextInput(&invalid);
    SodiumMoveTextInputCaret(&invalid, 1, 0);
    SodiumSelectAllTextInput(&invalid);
    SodiumCopyTextInput(&invalid);
    SodiumCutTextInput(&invalid);
    SodiumPasteTextInput(&invalid);
    SodiumSetTextInputText(&invalid, "x");

    const SodiumFont builtin = {0};
    const float size = 16.0f;
    CHECK(SodiumGetTextInputLineHeight(builtin, size) > 0.0f);
    SodiumSetTextInputText(&input, "hello world");
    CHECK_NEAR(SodiumGetTextInputCaretX(&input, builtin, size),
               SodiumMeasureText("hello world", size).x, 0.01);
    CHECK(SodiumSetTextInputCaretAt(&input, builtin, size, 0.0f, 0.0f, 0));
    CHECK(input.caret == 0);
    CHECK(input.anchor == 0);
    CHECK(SodiumSetTextInputCaretAt(&input, builtin, size, 1000.0f, 0.0f, 0));
    CHECK(input.caret == input.length);
    SodiumSetTextInputCaretAt(&input, builtin, size, SodiumMeasureText("hel", size).x, 0.0f, 1);
    CHECK(input.anchor == input.length);
    CHECK(input.caret == 3);
    SodiumSetTextInputCaretAt(&input, builtin, size, 0.0f, -10.0f, 0);
    CHECK(input.caret == 0);

    SodiumSetTextInputText(&input, "abcdef");
    SodiumMoveTextInputCaret(&input, -1, 0);
    input.scrollX = 0.0f;
    SodiumScrollTextInputToCaret(&input, builtin, size, 10.0f, 30.0f);
    CHECK(input.scrollX > 0.0f);
    SodiumMoveTextInputCaret(&input, -100, 0);
    SodiumScrollTextInputToCaret(&input, builtin, size, 10.0f, 30.0f);
    CHECK(input.scrollX == 0.0f);

    SodiumTextInput lines;
    char lineBuffer[16];
    SodiumInitTextInput(&lines, lineBuffer, (int)sizeof lineBuffer, 1);
    SodiumSetTextInputText(&lines, "one\ntwo");
    const float lineHeight = SodiumGetTextInputLineHeight(builtin, size);
    CHECK(SodiumSetTextInputCaretAt(&lines, builtin, size, 0.0f, lineHeight + 1.0f, 0));
    CHECK(lines.caret == 4);
    CHECK_NEAR(SodiumGetTextInputCaretY(&lines, builtin, size), lineHeight, 0.01);
    SodiumSetTextInputText(&lines, "one\r\ntwo");
    CHECK(strcmp(lineBuffer, "one\ntwo") == 0);
    SodiumMoveTextInputCaret(&lines, -100, 0);
    CHECK(SodiumMoveTextInputCaretLine(&lines, builtin, size, 1, 0));
    CHECK(lines.caret == 4);
    CHECK(!SodiumMoveTextInputCaretLine(&lines, builtin, size, 1, 0));
    CHECK(SodiumMoveTextInputCaretLine(&lines, builtin, size, -1, 0));
    CHECK(lines.caret == 0);
    CHECK(!SodiumMoveTextInputCaretLine(&lines, builtin, size, -1, 0));
    CHECK(SodiumMoveTextInputCaretLine(&lines, builtin, size, 1, 1));
    CHECK(lines.anchor == 0);
    CHECK(lines.caret == 4);
    CHECK(!SodiumMoveTextInputCaretLine(&lines, builtin, size, 0, 0));
    CHECK(!SodiumMoveTextInputCaretLine(NULL, builtin, size, 1, 0));

    SodiumSetTextInputText(&lines, "a\nb\nc");
    SodiumScrollTextInputToCaret(&lines, builtin, size, 100.0f, lineHeight * 1.5f);
    CHECK(lines.scrollY > 0.0f);

    SodiumSetTextInputText(&input, "");
    CHECK(input.length == 0);
    CHECK(input.caret == 0);
    SodiumSetTextInputText(&input, NULL);
    CHECK(input.length == 0);

    char emptyBuffer[1];
    SodiumTextInput empty;
    SodiumInitTextInput(&empty, emptyBuffer, (int)sizeof emptyBuffer, 0);
    SodiumInsertTextInput(&empty, "a");
    CHECK(strcmp(emptyBuffer, "") == 0);
    SodiumSetTextInputFocus(&empty, 0);
    CHECK(SodiumUpdateTextInput(&empty) == 0);

    return test_finish("text_input");
}
