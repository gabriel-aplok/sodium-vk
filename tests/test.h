#ifndef SODIUM_TEST_H
#define SODIUM_TEST_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int g_testFailures;
static int g_savedStderr = -1;
static char g_stderrPath[256];

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);            \
            g_testFailures++;                                                               \
        }                                                                                   \
    } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                                             \
    do {                                                                                    \
        const double checkActual = (double)(actual);                                        \
        const double checkExpected = (double)(expected);                                    \
        if (fabs(checkActual - checkExpected) > (double)(tolerance)) {                      \
            fprintf(stderr, "FAIL %s:%d: %s = %.3f, expected %.3f\n", __FILE__, __LINE__,   \
                    #actual, checkActual, checkExpected);                                   \
            g_testFailures++;                                                               \
        }                                                                                   \
    } while (0)

static inline void test_capture_stderr(const char* path) {
    snprintf(g_stderrPath, sizeof g_stderrPath, "%s", path);
    fflush(stderr);
    g_savedStderr = dup(STDERR_FILENO);
    FILE* file = fopen(path, "w");
    if (file != NULL) {
        dup2(fileno(file), STDERR_FILENO);
        fclose(file);
    }
}

static inline int test_finish(const char* name) {
    fflush(stderr);
    if (g_savedStderr >= 0) {
        dup2(g_savedStderr, STDERR_FILENO);
        close(g_savedStderr);
        g_savedStderr = -1;

        FILE* file = fopen(g_stderrPath, "r");
        if (file != NULL) {
            char line[512];
            int validationErrors = 0;
            while (fgets(line, sizeof line, file) != NULL) {
                if (strstr(line, "FAIL") != NULL) {
                    fprintf(stderr, "%s", line);
                }
                if (strstr(line, "sodium validation") != NULL) {
                    if (validationErrors < 3) {
                        fprintf(stderr, "%s", line);
                    }
                    validationErrors++;
                }
                if (strstr(line, "runtime error") != NULL) {
                    fprintf(stderr, "FAIL: undefined behavior reported\n");
                    validationErrors++;
                }
                if (strstr(line, "draw batch limit") != NULL) {
                    fprintf(stderr, "FAIL: the vertex batch dropped draws\n");
                    validationErrors++;
                }
            }
            fclose(file);
            if (validationErrors > 0) {
                fprintf(stderr, "FAIL: %d validation message(s)\n", validationErrors);
                g_testFailures += validationErrors;
            }
            remove(g_stderrPath);
        }
    }

    if (g_testFailures == 0) {
        printf("%s: ok\n", name);
        return 0;
    }
    printf("%s: %d failure(s)\n", name, g_testFailures);
    return 1;
}

#endif
