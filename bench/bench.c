#include <sodium.h>

#include "../examples/particles.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define LIMIT_RECT 500.0
#define LIMIT_CIRCLE 500.0
#define LIMIT_RAY 1000.0
#define LIMIT_EASE 500.0
#define LIMIT_PARTICLE 100.0
#define LIMIT_TIMER 500.0
#define LIMIT_TWEEN 500.0

/* a baseline run is compared with a tolerance to absorb scheduler noise.
   CI sets SODIUM_BENCH_SLOW_FACTOR to relax it on shared runners. */
#define BASELINE_TOLERANCE 1.35
#define BASELINE_WARN_FACTOR 1.75
#define BASELINE_PATH "bench/baseline.txt"
#define BASELINE_LINE 128

static volatile float g_sink;

static Uint64 now(void) {
    return SDL_GetPerformanceCounter();
}

static double elapsedMs(Uint64 start, Uint64 end) {
    return (double)(end - start) * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

static int g_failures;
static int g_writeBaseline;
static int g_gate;
static FILE* g_baseline;
static const char* g_baselinePath = BASELINE_PATH;

/* the key is everything before the last '=' so names may contain spaces */
static double baseline_lookup(const char* name) {
    if (g_baseline == NULL) {
        return 0.0;
    }
    char line[BASELINE_LINE];
    rewind(g_baseline);
    while (fgets(line, sizeof line, g_baseline) != NULL) {
        char* separator = strrchr(line, '=');
        if (separator == NULL) {
            continue;
        }
        *separator = '\0';
        char* key = line;
        while (*key == ' ') {
            key++;
        }
        char* end = key + strlen(key);
        while (end > key && end[-1] == ' ') {
            *--end = '\0';
        }
        if (strcmp(key, name) != 0) {
            continue;
        }
        return atof(separator + 1);
    }
    return 0.0;
}

static void report(const char* name, int operations, double milliseconds, double limit) {
    const double nanoseconds = milliseconds * 1000000.0 / (double)operations;
    if (g_writeBaseline) {
        printf("%s = %.3f\n", name, nanoseconds);
        return;
    }
    printf("%-20s %10d ops  %9.3f ms  %8.2f ns/op", name, operations, milliseconds,
           nanoseconds);
    if (g_baseline != NULL) {
        const double baseline = baseline_lookup(name);
        if (baseline > 0.0) {
            double tolerance = BASELINE_TOLERANCE;
            const char* configured = getenv("SODIUM_BENCH_SLOW_FACTOR");
            if (configured != NULL) {
                const double value = atof(configured);
                if (value >= 1.0) {
                    tolerance = value;
                }
            }
            const double allowed = baseline * tolerance;
            const double warn = baseline * (tolerance > BASELINE_WARN_FACTOR
                                                 ? tolerance
                                                 : BASELINE_WARN_FACTOR);
            if (nanoseconds > allowed) {
                /* off-gate runs report the miss but never fail, so a busy
                   developer machine does not block the build */
                printf("  %s (baseline %.2f, allowed %.2f)", g_gate ? "FAIL" : "over",
                       baseline, allowed);
                if (g_gate) {
                    g_failures++;
                }
            } else if (nanoseconds > warn) {
                printf("  slow (baseline %.2f, %.1fx)", baseline, nanoseconds / baseline);
            } else {
                printf("  ok (baseline %.2f)", baseline);
            }
        }
    }
    if (limit > 0.0) {
        if (nanoseconds > limit) {
            printf("  %s (limit %.0f)", g_gate ? "FAIL" : "over", limit);
            if (g_gate) {
                g_failures++;
            }
        } else {
            printf("  ok (limit %.0f)", limit);
        }
    }
    printf("\n");
}

int main(int argc, char** argv) {
    int checkBaseline = 0;
    for (int index = 1; index < argc; index++) {
        if (strcmp(argv[index], "--write-baseline") == 0) {
            g_writeBaseline = 1;
        } else if (strcmp(argv[index], "--check-baseline") == 0) {
            checkBaseline = 1;
        } else if (strcmp(argv[index], "--baseline") == 0 && index + 1 < argc) {
            g_baselinePath = argv[++index];
        } else if (strcmp(argv[index], "--gate") == 0) {
            g_gate = 1;
        } else if (strcmp(argv[index], "--check") == 0) {
            /* legacy flag, kept for scripts */
        }
    }
    const int check = checkBaseline;
    if (checkBaseline) {
        g_baseline = fopen(g_baselinePath, "r");
        if (g_baseline == NULL) {
            fprintf(stderr, "cannot open baseline: %s\n", g_baselinePath);
            return 1;
        }
    }
    const double rectLimit = check ? LIMIT_RECT : 0.0;
    const double circleLimit = check ? LIMIT_CIRCLE : 0.0;
    const double rayLimit = check ? LIMIT_RAY : 0.0;
    const double easeLimit = check ? LIMIT_EASE : 0.0;
    const double particleLimit = check ? LIMIT_PARTICLE : 0.0;
    const double timerLimit = check ? LIMIT_TIMER : 0.0;
    const double tweenLimit = check ? LIMIT_TWEEN : 0.0;
    if (!SDL_Init(0)) {
        fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
        return 1;
    }

    const SodiumRectangle rectangle = {0.0f, 0.0f, 100.0f, 100.0f};
    const int overlapOperations = 5000000;
    Uint64 start = now();
    float accum = 0.0f;
    for (int index = 0; index < overlapOperations; index++) {
        const float offset = (float)(index % 200);
        const SodiumRectangle other = {offset, offset, 50.0f, 50.0f};
        accum += (float)SodiumRectsOverlap(rectangle, other);
    }
    Uint64 end = now();
    g_sink = accum;
    report("rect overlap", overlapOperations, elapsedMs(start, end), rectLimit);

    const int circleOperations = 5000000;
    start = now();
    accum = 0.0f;
    for (int index = 0; index < circleOperations; index++) {
        const float offset = (float)(index % 300);
        accum += (float)SodiumCirclesOverlap((SodiumVec2){0.0f, 0.0f}, 10.0f,
                                             (SodiumVec2){offset, 0.0f}, 10.0f);
    }
    end = now();
    g_sink = accum;
    report("circle overlap", circleOperations, elapsedMs(start, end), circleLimit);

    const int rayOperations = 2000000;
    start = now();
    accum = 0.0f;
    for (int index = 0; index < rayOperations; index++) {
        const SodiumRay ray = {{-50.0f, (float)(index % 100)}, {1.0f, 0.25f}};
        float distance = 0.0f;
        accum += (float)SodiumRayRectangleHit(ray, rectangle, &distance);
    }
    end = now();
    g_sink = accum;
    report("ray rectangle", rayOperations, elapsedMs(start, end), rayLimit);

    const int easeOperations = 5000000;
    start = now();
    accum = 0.0f;
    for (int index = 0; index < easeOperations; index++) {
        const float amount = (float)(index % 1000) / 999.0f;
        accum += SodiumEaseValue(SODIUM_EASE_IN_OUT_CUBIC, amount);
    }
    end = now();
    g_sink = accum;
    report("ease value", easeOperations, elapsedMs(start, end), easeLimit);

    ExampleParticle particles[256];
    for (int index = 0; index < 256; index++) {
        particles[index].position = (SodiumVec2){0.0f, 0.0f};
        particles[index].velocity = (SodiumVec2){10.0f, -20.0f};
        particles[index].size = 3.0f;
        particles[index].maxLife = 2.0f;
        particles[index].life = 2.0f;
    }
    const int particleBatches = 20000;
    start = now();
    for (int index = 0; index < particleBatches; index++) {
        example_update_particle_array(particles, 256, (SodiumVec2){0.0f, 50.0f}, 0.9f, 1.0f / 60.0f);
    }
    end = now();
    report("particles", particleBatches * 256, elapsedMs(start, end), particleLimit);

    SodiumTimer timer;
    SodiumStartTimer(&timer, 1000000.0, 1);
    const int timerOperations = 1000000;
    start = now();
    for (int index = 0; index < timerOperations; index++) {
        SodiumUpdateTimer(&timer, 0.5);
    }
    end = now();
    report("timer update", timerOperations, elapsedMs(start, end), timerLimit);

    SodiumTween tween;
    SodiumStartTween(&tween, 0.0f, 1.0f, 1000000.0f, SODIUM_EASE_IN_OUT_SINE);
    const int tweenOperations = 1000000;
    start = now();
    accum = 0.0f;
    for (int index = 0; index < tweenOperations; index++) {
        accum += SodiumUpdateTween(&tween, 0.5f);
    }
    end = now();
    g_sink = accum;
    report("tween update", tweenOperations, elapsedMs(start, end), tweenLimit);

    SDL_Quit();
    if (g_baseline != NULL) {
        fclose(g_baseline);
    }
    if (check && g_failures > 0) {
        printf("%d benchmark limit(s) exceeded\n", g_failures);
        return 1;
    }
    return 0;
}
