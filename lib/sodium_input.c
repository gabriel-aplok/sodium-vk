#include <sodium.h>

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct SodiumKeyBinding {
    int action;
    SodiumKey key;
} SodiumKeyBinding;

typedef struct SodiumButtonBinding {
    int action;
    SodiumGamepadButton button;
} SodiumButtonBinding;

typedef struct SodiumAxisBinding {
    int action;
    SodiumGamepadAxis axis;
    float deadzone;
    int wasActive;
    int pressed;
} SodiumAxisBinding;

struct SodiumInputMap {
    int actionCount;
    SodiumKeyBinding* keys;
    int keyCount;
    int keyCapacity;
    SodiumButtonBinding* buttons;
    int buttonCount;
    int buttonCapacity;
    SodiumAxisBinding* axes;
    int axisCount;
    int axisCapacity;
};

static int sodium_input_reserve(void** data, int* capacity, int needed, size_t elementSize) {
    if (needed <= *capacity) {
        return 1;
    }
    int newCapacity = *capacity > 0 ? *capacity : 8;
    while (newCapacity < needed) {
        if (newCapacity > INT_MAX / 2) {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2;
    }
    if ((size_t)newCapacity > SIZE_MAX / elementSize) {
        return 0;
    }
    void* resized = realloc(*data, (size_t)newCapacity * elementSize);
    if (resized == NULL) {
        return 0;
    }
    *data = resized;
    *capacity = newCapacity;
    return 1;
}

SodiumInputMap* SodiumCreateInputMap(int actionCount) {
    if (actionCount <= 0) {
        return NULL;
    }
    SodiumInputMap* map = calloc(1, sizeof *map);
    if (map == NULL) {
        return NULL;
    }
    map->actionCount = actionCount;
    return map;
}

void SodiumDestroyInputMap(SodiumInputMap* map) {
    if (map == NULL) {
        return;
    }
    free(map->keys);
    free(map->buttons);
    free(map->axes);
    free(map);
}

void SodiumClearInputMap(SodiumInputMap* map) {
    if (map == NULL) {
        return;
    }
    map->keyCount = 0;
    map->buttonCount = 0;
    map->axisCount = 0;
}

static int sodium_input_valid_action(const SodiumInputMap* map, int action) {
    return map != NULL && action >= 0 && action < map->actionCount;
}

int SodiumBindActionKey(SodiumInputMap* map, int action, SodiumKey key) {
    if (!sodium_input_valid_action(map, action) || key <= SODIUM_KEY_UNKNOWN ||
        key >= SODIUM_KEY_COUNT) {
        return 0;
    }
    if (!sodium_input_reserve((void**)&map->keys, &map->keyCapacity, map->keyCount + 1,
                              sizeof(SodiumKeyBinding))) {
        return 0;
    }
    map->keys[map->keyCount].action = action;
    map->keys[map->keyCount].key = key;
    map->keyCount++;
    return 1;
}

int SodiumBindActionButton(SodiumInputMap* map, int action, SodiumGamepadButton button) {
    if (!sodium_input_valid_action(map, action) || button < 0 ||
        button >= SODIUM_GAMEPAD_BUTTON_COUNT) {
        return 0;
    }
    if (!sodium_input_reserve((void**)&map->buttons, &map->buttonCapacity, map->buttonCount + 1,
                              sizeof(SodiumButtonBinding))) {
        return 0;
    }
    map->buttons[map->buttonCount].action = action;
    map->buttons[map->buttonCount].button = button;
    map->buttonCount++;
    return 1;
}

int SodiumBindActionAxis(SodiumInputMap* map, int action, SodiumGamepadAxis axis,
                         float deadzone) {
    if (!sodium_input_valid_action(map, action) || axis < 0 ||
        axis >= SODIUM_GAMEPAD_AXIS_COUNT) {
        return 0;
    }
    if (!(deadzone >= 0.0f) || !isfinite(deadzone)) {
        deadzone = 0.2f;
    }
    if (deadzone > 1.0f) {
        deadzone = 1.0f;
    }
    if (!sodium_input_reserve((void**)&map->axes, &map->axisCapacity, map->axisCount + 1,
                              sizeof(SodiumAxisBinding))) {
        return 0;
    }
    map->axes[map->axisCount].action = action;
    map->axes[map->axisCount].axis = axis;
    map->axes[map->axisCount].deadzone = deadzone;
    map->axes[map->axisCount].wasActive = 0;
    map->axes[map->axisCount].pressed = 0;
    map->axisCount++;
    return 1;
}

float SodiumGetActionValue(const SodiumInputMap* map, int action) {
    if (!sodium_input_valid_action(map, action)) {
        return 0.0f;
    }
    float result = 0.0f;
    for (int index = 0; index < map->keyCount; index++) {
        if (map->keys[index].action == action && SodiumIsKeyDown(map->keys[index].key)) {
            result = 1.0f;
        }
    }
    for (int index = 0; index < map->buttonCount; index++) {
        if (map->buttons[index].action == action &&
            SodiumIsGamepadButtonDown(map->buttons[index].button)) {
            result = 1.0f;
        }
    }
    for (int index = 0; index < map->axisCount; index++) {
        if (map->axes[index].action != action) {
            continue;
        }
        float value = SodiumGetGamepadAxis(map->axes[index].axis);
        if (fabsf(value) <= map->axes[index].deadzone) {
            value = 0.0f;
        }
        if (fabsf(value) > fabsf(result)) {
            result = value;
        }
    }
    return result;
}

void SodiumUpdateInputMap(SodiumInputMap* map) {
    if (map == NULL) {
        return;
    }
    for (int index = 0; index < map->axisCount; index++) {
        SodiumAxisBinding* binding = &map->axes[index];
        const float value = SodiumGetGamepadAxis(binding->axis);
        const int active = fabsf(value) > binding->deadzone;
        binding->pressed = active && !binding->wasActive;
        binding->wasActive = active;
    }
}

int SodiumIsActionDown(const SodiumInputMap* map, int action) {
    return SodiumGetActionValue(map, action) != 0.0f;
}

int SodiumIsActionPressed(const SodiumInputMap* map, int action) {
    if (!sodium_input_valid_action(map, action)) {
        return 0;
    }
    for (int index = 0; index < map->keyCount; index++) {
        if (map->keys[index].action == action && SodiumIsKeyPressed(map->keys[index].key)) {
            return 1;
        }
    }
    for (int index = 0; index < map->buttonCount; index++) {
        if (map->buttons[index].action == action &&
            SodiumIsGamepadButtonPressed(map->buttons[index].button)) {
            return 1;
        }
    }
    for (int index = 0; index < map->axisCount; index++) {
        if (map->axes[index].action == action && map->axes[index].pressed) {
            return 1;
        }
    }
    return 0;
}
