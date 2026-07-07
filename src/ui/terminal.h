#ifndef GTCPING_TERMINAL_H
#define GTCPING_TERMINAL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 终端颜色 */
typedef enum {
    COLOR_BLACK = 0,
    COLOR_RED = 1,
    COLOR_GREEN = 2,
    COLOR_YELLOW = 3,
    COLOR_BLUE = 4,
    COLOR_MAGENTA = 5,
    COLOR_CYAN = 6,
    COLOR_WHITE = 7,
    COLOR_DEFAULT = 9
} terminal_color_t;

/* 初始化终端 */
int terminal_init(void);

/* 清理终端 */
int terminal_cleanup(void);

/* 清屏 */
int terminal_clear(void);

/* 移动光标到(x, y) */
int terminal_move_cursor(int x, int y);

/* 隐藏光标 */
int terminal_hide_cursor(void);

/* 显示光标 */
int terminal_show_cursor(void);

/* 设置文本颜色 */
int terminal_set_color(terminal_color_t fg, terminal_color_t bg);

/* 重置颜色 */
int terminal_reset_color(void);

/* 输出文本 */
int terminal_write(const char *text);

/* 格式化输出 */
int terminal_printf(const char *fmt, ...);

/* 刷新缓冲区 */
int terminal_flush(void);

/* 获取终端宽度 */
int terminal_get_width(void);

/* 获取终端高度 */
int terminal_get_height(void);

/* 检查终端是否支持256色 */
int terminal_supports_256color(void);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_TERMINAL_H */
