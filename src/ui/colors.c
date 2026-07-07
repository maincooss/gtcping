#include "colors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char *color_names[] = {
    "black", "red", "green", "yellow", "blue", "magenta", "cyan", "white",
    "dark-gray", "light-red", "light-green", "light-yellow",
    "light-blue", "light-magenta", "light-cyan", "gray"
};

int color_from_name(const char *name, color_t *color) {
    if (!name || !color) return -1;

    for (int i = 0; i < 16; i++) {
        if (strcmp(name, color_names[i]) == 0) {
            color->type = CTYPE_16;
            color->value.index16 = i;
            return 0;
        }
    }
    return -1;
}

int color_from_hex(const char *hex, color_t *color) {
    if (!hex || !color || strlen(hex) != 7 || hex[0] != '#') return -1;

    uint8_t r, g, b;
    if (sscanf(hex, "#%02hhx%02hhx%02hhx", &r, &g, &b) != 3) return -1;

    color->type = CTYPE_RGB;
    color->value.rgb.r = r;
    color->value.rgb.g = g;
    color->value.rgb.b = b;
    return 0;
}

color_t color_from_index(int index) {
    color_t color;
    if (index < 16) {
        color.type = CTYPE_16;
        color.value.index16 = index;
    } else {
        color.type = CTYPE_256;
        color.value.index256 = index % 256;
    }
    return color;
}

int color_to_ansi(const color_t *color, char *buf, size_t buflen) {
    if (!color || !buf || buflen < 20) return -1;

    switch (color->type) {
        case CTYPE_16:
            return snprintf(buf, buflen, "\033[3%dm", color->value.index16 % 8);
        case CTYPE_256:
            return snprintf(buf, buflen, "\033[38;5;%dm", color->value.index256);
        case CTYPE_RGB:
            return snprintf(buf, buflen, "\033[38;2;%d;%d;%dm",
                color->value.rgb.r, color->value.rgb.g, color->value.rgb.b);
        default:
            return -1;
    }
}

color_t color_get_predefined(int index) {
    static color_t predefined[] = {
        {CTYPE_16, {.index16 = 1}},  /* 红 */
        {CTYPE_16, {.index16 = 2}},  /* 绿 */
        {CTYPE_16, {.index16 = 3}},  /* 黄 */
        {CTYPE_16, {.index16 = 4}},  /* 蓝 */
        {CTYPE_16, {.index16 = 5}},  /* 品红 */
        {CTYPE_16, {.index16 = 6}},  /* 青 */
        {CTYPE_256, {.index256 = 208}},  /* 橙 */
        {CTYPE_256, {.index256 = 199}},  /* 浅红 */
    };
    int count = sizeof(predefined) / sizeof(predefined[0]);
    return predefined[index % count];
}
