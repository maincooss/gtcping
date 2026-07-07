#ifndef GTCPING_BRAILLE_H
#define GTCPING_BRAILLE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Braille字符索引 */
typedef enum {
    BRAILLE_EMPTY = 0,
    BRAILLE_DOT_1 = 0x01,
    BRAILLE_DOT_2 = 0x02,
    BRAILLE_DOT_3 = 0x04,
    BRAILLE_DOT_4 = 0x08,
    BRAILLE_DOT_5 = 0x10,
    BRAILLE_DOT_6 = 0x20,
    BRAILLE_DOT_7 = 0x40,
    BRAILLE_DOT_8 = 0x80,
    BRAILLE_FULL = 0xFF
} braille_pattern_t;

/* 获取Braille字符 */
const char *braille_get_char(int pattern);

/* 从浮点值(0-1)获取Braille图案 */
int braille_get_pattern(double value);

/* 绘制单个数据点 */
int braille_draw_point(double x, double y, double max_y, int width, int height, char *buf, size_t buflen);

/* 绘制图表 */
int braille_draw_chart(const double *values, size_t count, int width, int height, char *buf, size_t buflen);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_BRAILLE_H */
