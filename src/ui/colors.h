#ifndef GTCPING_COLORS_H
#define GTCPING_COLORS_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 颜色类型 */
typedef enum {
    CTYPE_16,       /* 16色 */
    CTYPE_256,      /* 256色 */
    CTYPE_RGB       /* RGB */
} color_type_t;

/* 颜色结构 */
typedef struct {
    color_type_t type;
    union {
        int index16;     /* 0-15 */
        int index256;    /* 0-255 */
        struct {
            uint8_t r, g, b;  /* RGB */
        } rgb;
    } value;
} color_t;

/* 从名称创建颜色 */
int color_from_name(const char *name, color_t *color);

/* 从#RRGGBB创建颜色 */
int color_from_hex(const char *hex, color_t *color);

/* 从颜色索引创建颜色 */
color_t color_from_index(int index);

/* 转换为ANSI转义码 */
int color_to_ansi(const color_t *color, char *buf, size_t buflen);

/* 获取预定义颜色 */
color_t color_get_predefined(int index);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_COLORS_H */
