#include <sodium.h>

#include <SDL3/SDL.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int sodium_text_input_previous(const char* text, int offset) {
    if (offset <= 0) {
        return 0;
    }
    offset--;
    while (offset > 0 && ((unsigned char)text[offset] & 0xC0) == 0x80) {
        offset--;
    }
    return offset;
}

static int sodium_text_input_next(const char* text, int offset, int length) {
    if (offset >= length) {
        return length;
    }
    offset++;
    while (offset < length && ((unsigned char)text[offset] & 0xC0) == 0x80) {
        offset++;
    }
    return offset;
}

static int sodium_text_input_encode(uint32_t codepoint, char bytes[4]) {
    if (codepoint < 0x80) {
        bytes[0] = (char)codepoint;
        return 1;
    }
    if (codepoint < 0x800) {
        bytes[0] = (char)(0xC0 | (codepoint >> 6));
        bytes[1] = (char)(0x80 | (codepoint & 0x3F));
        return 2;
    }
    if (codepoint < 0x10000) {
        bytes[0] = (char)(0xE0 | (codepoint >> 12));
        bytes[1] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
        bytes[2] = (char)(0x80 | (codepoint & 0x3F));
        return 3;
    }
    bytes[0] = (char)(0xF0 | (codepoint >> 18));
    bytes[1] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
    bytes[2] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
    bytes[3] = (char)(0x80 | (codepoint & 0x3F));
    return 4;
}

static int sodium_text_input_needs_normalize(const char* text, int multiline) {
    for (const char* cursor = text; *cursor != '\0'; cursor++) {
        if (*cursor == '\r' || (!multiline && *cursor == '\n')) {
            return 1;
        }
    }
    return 0;
}

static char* sodium_text_input_normalize(const char* text, int multiline) {
    const size_t length = strlen(text);
    char* copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }
    char* write = copy;
    for (const char* read = text; *read != '\0'; read++) {
        const char character = *read;
        if (character == '\r') {
            *write++ = multiline ? '\n' : ' ';
            if (read[1] == '\n') {
                read++;
            }
        } else if (character == '\n') {
            *write++ = multiline ? '\n' : ' ';
        } else {
            *write++ = character;
        }
    }
    *write = '\0';
    return copy;
}

static void sodium_text_input_selection(const SodiumTextInput* input, int* start, int* end) {
    *start = input->anchor < input->caret ? input->anchor : input->caret;
    *end = input->anchor < input->caret ? input->caret : input->anchor;
}

static int sodium_text_input_delete_selection(SodiumTextInput* input) {
    int start;
    int end;
    sodium_text_input_selection(input, &start, &end);
    if (start == end) {
        return 0;
    }
    memmove(input->buffer + start, input->buffer + end, (size_t)(input->length - end + 1));
    input->length -= end - start;
    input->caret = start;
    input->anchor = start;
    return 1;
}

void SodiumInitTextInput(SodiumTextInput* input, char* buffer, int capacity, int multiline) {
    if (input == NULL) {
        return;
    }
    memset(input, 0, sizeof *input);
    if (buffer == NULL || capacity <= 0) {
        return;
    }
    buffer[0] = '\0';
    input->buffer = buffer;
    input->capacity = capacity;
    input->multiline = multiline != 0;
}

void SodiumSetTextInputText(SodiumTextInput* input, const char* text) {
    if (input == NULL || input->buffer == NULL || input->capacity <= 0) {
        return;
    }
    char* normalized = NULL;
    if (text != NULL && sodium_text_input_needs_normalize(text, input->multiline)) {
        normalized = sodium_text_input_normalize(text, input->multiline);
        if (normalized == NULL) {
            return;
        }
        text = normalized;
    }
    const size_t length = text != NULL ? strlen(text) : 0;
    const size_t maximum = (size_t)input->capacity - 1;
    size_t copied = length < maximum ? length : maximum;
    if (copied < length) {
        while (copied > 0 && ((unsigned char)text[copied] & 0xC0) == 0x80) {
            copied--;
        }
    }
    if (copied > 0) {
        memmove(input->buffer, text, copied);
    }
    input->buffer[copied] = '\0';
    input->length = (int)copied;
    input->caret = input->length;
    input->anchor = input->length;
    free(normalized);
}

void SodiumSetTextInputFocus(SodiumTextInput* input, int focused) {
    if (input != NULL) {
        input->focused = focused != 0;
    }
}

void SodiumInsertTextInput(SodiumTextInput* input, const char* text) {
    if (input == NULL || input->buffer == NULL || text == NULL || input->capacity <= 0) {
        return;
    }
    char* copy = NULL;
    if (sodium_text_input_needs_normalize(text, input->multiline)) {
        copy = sodium_text_input_normalize(text, input->multiline);
        if (copy == NULL) {
            return;
        }
        text = copy;
    } else {
        const uintptr_t bufferStart = (uintptr_t)input->buffer;
        const uintptr_t bufferEnd = bufferStart + (uintptr_t)input->capacity;
        const uintptr_t source = (uintptr_t)text;
        if (source >= bufferStart && source < bufferEnd) {
            const size_t length = strlen(text);
            copy = malloc(length + 1);
            if (copy == NULL) {
                return;
            }
            memcpy(copy, text, length + 1);
            text = copy;
        }
    }
    sodium_text_input_delete_selection(input);
    const size_t length = strlen(text);
    const int space = input->capacity - 1 - input->length;
    if (space <= 0 || length == 0) {
        free(copy);
        return;
    }
    int added = (int)(length < (size_t)space ? length : (size_t)space);
    if ((size_t)added < length) {
        while (added > 0 && ((unsigned char)text[added] & 0xC0) == 0x80) {
            added--;
        }
    }
    if (added <= 0) {
        free(copy);
        return;
    }
    memmove(input->buffer + input->caret + added, input->buffer + input->caret,
            (size_t)(input->length - input->caret + 1));
    memcpy(input->buffer + input->caret, text, (size_t)added);
    input->length += added;
    input->caret += added;
    input->anchor = input->caret;
    free(copy);
}

void SodiumBackspaceTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    if (sodium_text_input_delete_selection(input) || input->caret <= 0) {
        return;
    }
    const int previous = sodium_text_input_previous(input->buffer, input->caret);
    memmove(input->buffer + previous, input->buffer + input->caret,
            (size_t)(input->length - input->caret + 1));
    input->length -= input->caret - previous;
    input->caret = previous;
    input->anchor = previous;
}

void SodiumDeleteTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    if (sodium_text_input_delete_selection(input) || input->caret >= input->length) {
        return;
    }
    const int next = sodium_text_input_next(input->buffer, input->caret, input->length);
    memmove(input->buffer + input->caret, input->buffer + next,
            (size_t)(input->length - next + 1));
    input->length -= next - input->caret;
    input->anchor = input->caret;
}

void SodiumMoveTextInputCaret(SodiumTextInput* input, int codepoints, int select) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    int position = input->caret;
    const int64_t steps = codepoints < 0 ? -(int64_t)codepoints : codepoints;
    if (codepoints < 0) {
        for (int64_t index = 0; index < steps && position > 0; index++) {
            position = sodium_text_input_previous(input->buffer, position);
        }
    } else {
        for (int64_t index = 0; index < steps && position < input->length; index++) {
            position = sodium_text_input_next(input->buffer, position, input->length);
        }
    }
    input->caret = position;
    if (!select) {
        input->anchor = position;
    }
}

void SodiumSelectAllTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    input->anchor = 0;
    input->caret = input->length;
}

void SodiumCopyTextInput(const SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    int start;
    int end;
    sodium_text_input_selection(input, &start, &end);
    if (start == end) {
        return;
    }
    const size_t length = (size_t)(end - start);
    char* text = malloc(length + 1);
    if (text == NULL) {
        return;
    }
    memcpy(text, input->buffer + start, length);
    text[length] = '\0';
    SDL_SetClipboardText(text);
    free(text);
}

void SodiumCutTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    int start;
    int end;
    sodium_text_input_selection(input, &start, &end);
    if (start == end) {
        return;
    }
    SodiumCopyTextInput(input);
    sodium_text_input_delete_selection(input);
}

void SodiumPasteTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL) {
        return;
    }
    char* text = SDL_GetClipboardText();
    if (text == NULL) {
        return;
    }
    SodiumInsertTextInput(input, text);
    SDL_free(text);
}

static void sodium_text_input_move_arrow(SodiumTextInput* input, int direction, int select) {
    if (select) {
        SodiumMoveTextInputCaret(input, direction, 1);
        return;
    }
    int start;
    int end;
    sodium_text_input_selection(input, &start, &end);
    if (start != end) {
        input->caret = direction < 0 ? start : end;
        input->anchor = input->caret;
        return;
    }
    SodiumMoveTextInputCaret(input, direction, 0);
}

int SodiumUpdateTextInput(SodiumTextInput* input) {
    if (input == NULL || input->buffer == NULL || !input->focused) {
        return 0;
    }
    const int shift = SodiumIsKeyDown(SODIUM_KEY_LEFT_SHIFT);
    if (SodiumIsKeyDown(SODIUM_KEY_LEFT_CONTROL)) {
        if (SodiumIsKeyPressed(SODIUM_KEY_A)) {
            SodiumSelectAllTextInput(input);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_C)) {
            SodiumCopyTextInput(input);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_X)) {
            SodiumCutTextInput(input);
        }
        if (SodiumIsKeyPressed(SODIUM_KEY_V)) {
            SodiumPasteTextInput(input);
        }
        return 0;
    }

    if (SodiumIsKeyPressed(SODIUM_KEY_ENTER)) {
        if (!input->multiline) {
            return 1;
        }
        SodiumInsertTextInput(input, "\n");
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_BACKSPACE)) {
        SodiumBackspaceTextInput(input);
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_DELETE)) {
        SodiumDeleteTextInput(input);
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_LEFT)) {
        sodium_text_input_move_arrow(input, -1, shift);
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_RIGHT)) {
        sodium_text_input_move_arrow(input, 1, shift);
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_HOME)) {
        input->caret = 0;
        if (!shift) {
            input->anchor = 0;
        }
    }
    if (SodiumIsKeyPressed(SODIUM_KEY_END)) {
        input->caret = input->length;
        if (!shift) {
            input->anchor = input->length;
        }
    }

    int codepoint = 0;
    while ((codepoint = SodiumGetCharPressed()) != 0) {
        if (codepoint == '\r' || codepoint == '\n' || codepoint < 32 || codepoint == 127) {
            continue;
        }
        char bytes[4];
        const int length = sodium_text_input_encode((uint32_t)codepoint, bytes);
        char text[5];
        memcpy(text, bytes, (size_t)length);
        text[length] = '\0';
        SodiumInsertTextInput(input, text);
    }
    return 0;
}

static int sodium_text_input_line_start(const char* text, int offset) {
    while (offset > 0 && text[offset - 1] != '\n') {
        offset--;
    }
    return offset;
}

static int sodium_text_input_line_end(const char* text, int offset, int length) {
    while (offset < length && text[offset] != '\n') {
        offset++;
    }
    return offset;
}

static int sodium_text_input_line_count(const char* text, int length) {
    int lines = 1;
    for (int index = 0; index < length; index++) {
        if (text[index] == '\n') {
            lines++;
        }
    }
    return lines;
}

static int sodium_text_input_caret_line(const SodiumTextInput* input) {
    int caret = input->caret < input->length ? input->caret : input->length;
    if (caret < 0) {
        caret = 0;
    }
    int line = 0;
    for (int index = 0; index < caret; index++) {
        if (input->buffer[index] == '\n') {
            line++;
        }
    }
    return line;
}

int SodiumMoveTextInputCaretLine(SodiumTextInput* input, int direction, int select) {
    if (input == NULL || input->buffer == NULL || direction == 0) {
        return 0;
    }
    const int caret = input->caret < input->length ? input->caret : input->length;
    if (caret < 0) {
        return 0;
    }
    const int line = sodium_text_input_caret_line(input);
    const int lineCount = sodium_text_input_line_count(input->buffer, input->length);
    const int target = line + (direction < 0 ? -1 : 1);
    if (target < 0 || target >= lineCount) {
        return 0;
    }

    const int lineStart = sodium_text_input_line_start(input->buffer, caret);
    int column = 0;
    for (int offset = lineStart; offset < caret;) {
        offset = sodium_text_input_next(input->buffer, offset, caret);
        column++;
    }

    int start = 0;
    for (int current = 0; current < target; current++) {
        start = sodium_text_input_line_end(input->buffer, start, input->length) + 1;
    }
    const int end = sodium_text_input_line_end(input->buffer, start, input->length);
    int position = start;
    for (int index = 0; index < column && position < end; index++) {
        position = sodium_text_input_next(input->buffer, position, end);
    }
    input->caret = position;
    if (!select) {
        input->anchor = input->caret;
    }
    return 1;
}
