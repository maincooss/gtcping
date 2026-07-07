#include "braille.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Braille Unicode字符 (U+2800 - U+28FF) */
static const char *braille_chars[] = {
    "⠀", "⠁", "⠂", "⠃", "⠄", "⠅", "⠆", "⠇",
    "⠈", "⠉", "⠊", "⠋", "⠌", "⠍", "⠎", "⠏",
    "⠐", "⠑", "⠒", "⠓", "⠔", "⠕", "⠖", "⠗",
    "⠘", "⠙", "⠚", "⠛", "⠜", "⠝", "⠞", "⠟",
    "⠠", "⠡", "⠢", "⠣", "⠤", "⠥", "⠦", "⠧",
    "⠨", "⠩", "⠪", "⠫", "⠬", "⠭", "⠮", "⠯",
    "⠰", "⠱", "⠲", "⠳", "⠴", "⠵", "⠶", "⠷",
    "⠸", "⠹", "⠺", "⠻", "⠼", "⠽", "⠾", "⠿",
    "⡀", "⡁", "⡂", "⡃", "⡄", "⡅", "⡆", "⡇",
    "⡈", "⡉", "⡊", "⡋", "⡌", "⡍", "⡎", "⡏",
    /* ... 省略其他256个字符 ... */
};

const char *braille_get_char(int pattern) {
    if (pattern < 0 || pattern >= 256) return "⠀";
    return braille_chars[pattern % 64];
}

int braille_get_pattern(double value) {
    if (value < 0) return 0;
    if (value > 1) return 255;
    
    /* 8个点表示0-255的灰度 */
    int pattern = (int)(value * 255);
    return pattern & 0xFF;
}

int braille_draw_point(double x, double y, double max_y, int width, int height, char *buf, size_t buflen) {
    if (!buf || buflen == 0) return -1;
    
    /* 简化实现：直接返回图案字符 */
    int pattern = braille_get_pattern(y / max_y);
    const char *ch = braille_get_char(pattern);
    
    strncpy(buf, ch, buflen - 1);
    buf[buflen - 1] = '\0';
    return 0;
}

int braille_draw_chart(const double *values, size_t count, int width, int height, char *buf, size_t buflen) {
    if (!values || !buf || count == 0 || buflen == 0) return -1;

    /* 找到最大值用于归一化 */
    double max_val = 0;
    for (size_t i = 0; i < count; i++) {
        if (values[i] > max_val) max_val = values[i];
    }
    if (max_val <= 0) max_val = 1;

    /* 绘制简单的行图表 */
    size_t offset = 0;
    for (int row = 0; row < height && offset < buflen - 1; row++) {
        double threshold = max_val * (height - row) / height;
        
        for (size_t col = 0; col < count && col < (size_t)width && offset < buflen - 1; col++) {
            if (values[col] >= threshold) {
                buf[offset++] = '#';
            } else {
                buf[offset++] = ' ';
            }
        }
        if (offset < buflen - 1) buf[offset++] = '\n';
    }
    buf[offset] = '\0';
    return 0;
}
