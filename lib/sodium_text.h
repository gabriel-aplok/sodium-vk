#ifndef SODIUM_TEXT_H
#define SODIUM_TEXT_H

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>

#define SODIUM_TEXT_BUFFER_SIZE 4096

typedef struct SodiumTextFile {
    SDL_IOStream* stream;
    unsigned char buffer[SODIUM_TEXT_BUFFER_SIZE];
    size_t cursor;
    size_t length;
    int eof;
} SodiumTextFile;

static inline SodiumTextFile* sodium_text_open(const char* fileName) {
    SodiumTextFile* file = malloc(sizeof *file);
    if (file == NULL) {
        return NULL;
    }
    file->stream = SDL_IOFromFile(fileName, "rb");
    file->cursor = 0;
    file->length = 0;
    file->eof = 0;
    if (file->stream == NULL) {
        free(file);
        return NULL;
    }
    return file;
}

static inline void sodium_text_close(SodiumTextFile* file) {
    if (file == NULL) {
        return;
    }
    SDL_CloseIO(file->stream);
    free(file);
}

static inline int sodium_text_getc(SodiumTextFile* file) {
    if (file->cursor == file->length) {
        if (file->eof) {
            return EOF;
        }
        file->length = SDL_ReadIO(file->stream, file->buffer, sizeof file->buffer);
        file->cursor = 0;
        if (file->length == 0) {
            file->eof = 1;
            return EOF;
        }
    }
    return file->buffer[file->cursor++];
}

static inline int sodium_text_eof(const SodiumTextFile* file) {
    return file->eof;
}

static inline char* sodium_text_gets(char* line, int size, SodiumTextFile* file) {
    int length = 0;
    while (length + 1 < size) {
        const int character = sodium_text_getc(file);
        if (character == EOF) {
            break;
        }
        line[length++] = (char)character;
        if (character == '\n') {
            break;
        }
    }
    if (length == 0 && file->eof) {
        return NULL;
    }
    line[length] = '\0';
    return line;
}

#endif
