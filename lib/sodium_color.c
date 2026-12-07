#include "sodium.h"

#include <math.h>

#define SODIUM_COLOR_MAX 255.0f

static unsigned char sodium_color_byte(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= SODIUM_COLOR_MAX) {
        return 255;
    }
    return (unsigned char)(value + 0.5f);
}

static float sodium_color_unit(unsigned char value) {
    return (float)value / SODIUM_COLOR_MAX;
}

SodiumColor SodiumGetColor(unsigned int value) {
    const SodiumColor color = {(unsigned char)(value >> 24), (unsigned char)(value >> 16),
                               (unsigned char)(value >> 8), (unsigned char)value};
    return color;
}

unsigned int SodiumColorToInt(SodiumColor color) {
    return ((unsigned int)color.r << 24) | ((unsigned int)color.g << 16) |
           ((unsigned int)color.b << 8) | (unsigned int)color.a;
}

SodiumVec4 SodiumColorNormalize(SodiumColor color) {
    const SodiumVec4 result = {sodium_color_unit(color.r), sodium_color_unit(color.g),
                               sodium_color_unit(color.b), sodium_color_unit(color.a)};
    return result;
}

SodiumColor SodiumColorFromNormalized(SodiumVec4 normalized) {
    const SodiumColor color = {sodium_color_byte(normalized.x * SODIUM_COLOR_MAX),
                               sodium_color_byte(normalized.y * SODIUM_COLOR_MAX),
                               sodium_color_byte(normalized.z * SODIUM_COLOR_MAX),
                               sodium_color_byte(normalized.w * SODIUM_COLOR_MAX)};
    return color;
}

SodiumVec3 SodiumColorToHSV(SodiumColor color) {
    const float red = sodium_color_unit(color.r);
    const float green = sodium_color_unit(color.g);
    const float blue = sodium_color_unit(color.b);
    const float maximum = fmaxf(red, fmaxf(green, blue));
    const float minimum = fminf(red, fminf(green, blue));
    const float delta = maximum - minimum;
    float hue = 0.0f;
    if (delta > 0.0f) {
        if (maximum == red) {
            hue = fmodf((green - blue) / delta, 6.0f);
        } else if (maximum == green) {
            hue = (blue - red) / delta + 2.0f;
        } else {
            hue = (red - green) / delta + 4.0f;
        }
        hue *= 60.0f;
        if (hue < 0.0f) {
            hue += 360.0f;
        }
    }
    const float saturation = maximum > 0.0f ? delta / maximum : 0.0f;
    const SodiumVec3 result = {hue, saturation, maximum};
    return result;
}

SodiumColor SodiumColorFromHSV(float hue, float saturation, float value) {
    hue = fmodf(hue, 360.0f);
    if (hue < 0.0f) {
        hue += 360.0f;
    }
    saturation = SodiumClamp(saturation, 0.0f, 1.0f);
    value = SodiumClamp(value, 0.0f, 1.0f);
    const float chroma = value * saturation;
    const float section = hue / 60.0f;
    const float second = chroma * (1.0f - fabsf(fmodf(section, 2.0f) - 1.0f));
    float red = 0.0f;
    float green = 0.0f;
    float blue = 0.0f;
    if (section < 1.0f) {
        red = chroma;
        green = second;
    } else if (section < 2.0f) {
        red = second;
        green = chroma;
    } else if (section < 3.0f) {
        green = chroma;
        blue = second;
    } else if (section < 4.0f) {
        green = second;
        blue = chroma;
    } else if (section < 5.0f) {
        red = second;
        blue = chroma;
    } else {
        red = chroma;
        blue = second;
    }
    const float match = value - chroma;
    const SodiumColor color = {sodium_color_byte((red + match) * SODIUM_COLOR_MAX),
                               sodium_color_byte((green + match) * SODIUM_COLOR_MAX),
                               sodium_color_byte((blue + match) * SODIUM_COLOR_MAX), 255};
    return color;
}

SodiumColor SodiumColorTint(SodiumColor color, SodiumColor tint) {
    const SodiumColor result = {
        (unsigned char)((unsigned int)color.r * tint.r / 255u),
        (unsigned char)((unsigned int)color.g * tint.g / 255u),
        (unsigned char)((unsigned int)color.b * tint.b / 255u),
        (unsigned char)((unsigned int)color.a * tint.a / 255u)};
    return result;
}

SodiumColor SodiumColorAlpha(SodiumColor color, float alpha) {
    color.a = sodium_color_byte(SodiumClamp(alpha, 0.0f, 1.0f) * SODIUM_COLOR_MAX);
    return color;
}

SodiumColor SodiumColorAlphaBlend(SodiumColor destination, SodiumColor source,
                                  SodiumColor tint) {
    const SodiumColor tinted = SodiumColorTint(source, tint);
    const unsigned int alpha = tinted.a;
    if (alpha == 0u) {
        return destination;
    }
    if (alpha == 255u) {
        return tinted;
    }
    const unsigned int inverse = 255u - alpha;
    const SodiumColor result = {
        (unsigned char)(((unsigned int)tinted.r * alpha + (unsigned int)destination.r * inverse) /
                        255u),
        (unsigned char)(((unsigned int)tinted.g * alpha + (unsigned int)destination.g * inverse) /
                        255u),
        (unsigned char)(((unsigned int)tinted.b * alpha + (unsigned int)destination.b * inverse) /
                        255u),
        (unsigned char)(alpha +
                        (unsigned int)destination.a * inverse / 255u)};
    return result;
}

SodiumColor SodiumColorBrightness(SodiumColor color, float factor) {
    factor = SodiumClamp(factor, -1.0f, 1.0f);
    unsigned char channels[3] = {color.r, color.g, color.b};
    for (int index = 0; index < 3; index++) {
        const float value = (float)channels[index];
        const float adjusted =
            factor >= 0.0f ? value + (SODIUM_COLOR_MAX - value) * factor
                           : value * (1.0f + factor);
        channels[index] = sodium_color_byte(adjusted);
    }
    const SodiumColor result = {channels[0], channels[1], channels[2], color.a};
    return result;
}

SodiumColor SodiumColorContrast(SodiumColor color, float amount) {
    unsigned char channels[3] = {color.r, color.g, color.b};
    for (int index = 0; index < 3; index++) {
        const float value = (float)channels[index] / SODIUM_COLOR_MAX;
        channels[index] =
            sodium_color_byte(((value - 0.5f) * amount + 0.5f) * SODIUM_COLOR_MAX);
    }
    const SodiumColor result = {channels[0], channels[1], channels[2], color.a};
    return result;
}

SodiumColor SodiumColorLerp(SodiumColor from, SodiumColor to, float amount) {
    const SodiumColor result = {
        sodium_color_byte((float)from.r + ((float)to.r - (float)from.r) * amount),
        sodium_color_byte((float)from.g + ((float)to.g - (float)from.g) * amount),
        sodium_color_byte((float)from.b + ((float)to.b - (float)from.b) * amount),
        sodium_color_byte((float)from.a + ((float)to.a - (float)from.a) * amount)};
    return result;
}
