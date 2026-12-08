#ifndef SODIUM_EXAMPLE_PARTICLES_H
#define SODIUM_EXAMPLE_PARTICLES_H

#include <sodium.h>

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct ExampleParticle {
    SodiumVec2 position;
    SodiumVec2 velocity;
    SodiumColor color;
    float size;
    float life;
    float maxLife;
} ExampleParticle;

typedef struct ExampleParticleEmitter {
    SodiumVec2 position;
    SodiumVec2 velocity;
    SodiumVec2 spread;
    float rate;
    float lifeMin;
    float lifeMax;
    float sizeMin;
    float sizeMax;
    SodiumColor color;
} ExampleParticleEmitter;

typedef struct ExampleParticleSystem {
    ExampleParticle* particles;
    int capacity;
    ExampleParticleEmitter emitter;
    SodiumVec2 gravity;
    float drag;
    float accumulator;
    unsigned int seed;
} ExampleParticleSystem;

static inline float example_particle_random(ExampleParticleSystem* system, float low, float high) {
    system->seed = system->seed * 1664525u + 1013904223u;
    const float unit = (float)(system->seed >> 8) / 16777216.0f;
    return low + unit * (high - low);
}

static inline ExampleParticleSystem* example_create_particles(int capacity) {
    if (capacity <= 0 || (size_t)capacity > SIZE_MAX / sizeof(ExampleParticle)) {
        return NULL;
    }
    ExampleParticleSystem* system = calloc(1, sizeof *system);
    if (system == NULL) {
        return NULL;
    }
    system->particles = calloc((size_t)capacity, sizeof(ExampleParticle));
    if (system->particles == NULL) {
        free(system);
        return NULL;
    }
    system->capacity = capacity;
    system->drag = 1.0f;
    system->emitter.lifeMin = 0.5f;
    system->emitter.lifeMax = 1.0f;
    system->emitter.sizeMin = 2.0f;
    system->emitter.sizeMax = 4.0f;
    system->emitter.color = (SodiumColor){255, 255, 255, 255};
    system->seed = (unsigned int)(SodiumGetTime() * 1000.0);
    return system;
}

static inline void example_destroy_particles(ExampleParticleSystem* system) {
    if (system != NULL) {
        free(system->particles);
        free(system);
    }
}

static inline void example_set_particle_emitter(ExampleParticleSystem* system,
                                                ExampleParticleEmitter emitter) {
    if (system != NULL) {
        system->emitter = emitter;
    }
}

static inline void example_set_particle_physics(ExampleParticleSystem* system, SodiumVec2 gravity,
                                                float drag) {
    if (system != NULL) {
        system->gravity = gravity;
        system->drag = drag;
    }
}

static inline void example_emit_particles(ExampleParticleSystem* system, int count) {
    if (system == NULL || count <= 0) {
        return;
    }
    ExampleParticleEmitter* emitter = &system->emitter;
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
        ExampleParticle* particle = &system->particles[index];
        if (particle->life > 0.0f) {
            continue;
        }
        particle->position = emitter->position;
        particle->velocity.x = emitter->velocity.x + example_particle_random(
                                                         system, -emitter->spread.x,
                                                         emitter->spread.x);
        particle->velocity.y = emitter->velocity.y + example_particle_random(
                                                         system, -emitter->spread.y,
                                                         emitter->spread.y);
        particle->color = emitter->color;
        particle->size = example_particle_random(system, sizeMin, sizeMax);
        particle->maxLife = example_particle_random(system, lifeMin, lifeMax);
        particle->life = particle->maxLife;
        emitted++;
    }
}

static inline int example_particle_count(const ExampleParticleSystem* system) {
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

static inline void example_update_particle_array(ExampleParticle* particles, int count,
                                                 SodiumVec2 gravity, float drag,
                                                 float deltaTime) {
    if (particles == NULL || count <= 0 || !(deltaTime > 0.0f) || !isfinite(deltaTime)) {
        return;
    }
    float damping = 1.0f;
    if (drag > 0.0f) {
        damping = powf(drag, deltaTime);
    }
    for (int index = 0; index < count; index++) {
        ExampleParticle* particle = &particles[index];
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

static inline void example_update_particles(ExampleParticleSystem* system, float deltaTime) {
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
            example_emit_particles(system, emit);
        }
    }
    example_update_particle_array(system->particles, system->capacity, system->gravity,
                                  system->drag, deltaTime);
}

static inline void example_draw_particle_array(const ExampleParticle* particles, int count) {
    static const SodiumMeshVertex quad[6] = {
        {-1.0f, -1.0f, 0.0f, 0.0f, {255, 255, 255, 255}},
        {1.0f, -1.0f, 1.0f, 0.0f, {255, 255, 255, 255}},
        {1.0f, 1.0f, 1.0f, 1.0f, {255, 255, 255, 255}},
        {-1.0f, -1.0f, 0.0f, 0.0f, {255, 255, 255, 255}},
        {1.0f, 1.0f, 1.0f, 1.0f, {255, 255, 255, 255}},
        {-1.0f, 1.0f, 0.0f, 1.0f, {255, 255, 255, 255}},
    };
    if (particles == NULL || count <= 0 ||
        (size_t)count > SIZE_MAX / sizeof(SodiumInstance2D)) {
        return;
    }
    SodiumInstance2D* instances = malloc((size_t)count * sizeof(SodiumInstance2D));
    if (instances == NULL) {
        return;
    }
    int live = 0;
    for (int index = 0; index < count; index++) {
        const ExampleParticle* particle = &particles[index];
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
        const float radius = particle->size * (0.25f + 0.75f * ratio);
        instances[live].position = particle->position;
        instances[live].rotation = 0.0f;
        instances[live].scale = (SodiumVec2){radius, radius};
        instances[live].tint = particle->color;
        instances[live].tint.a = (unsigned char)((float)particle->color.a * ratio);
        live++;
    }
    if (live > 0) {
        SodiumDrawMeshInstanced(quad, 6, instances, live, (SodiumTexture){0},
                                (SodiumColor){255, 255, 255, 255});
    }
    free(instances);
}

static inline void example_draw_particles(const ExampleParticleSystem* system) {
    if (system == NULL) {
        return;
    }
    example_draw_particle_array(system->particles, system->capacity);
}

#endif
