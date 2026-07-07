#ifndef GTCPING_ARGS_H
#define GTCPING_ARGS_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 命令行参数结构 */
typedef struct {
    char **hosts;           /* 主机列表 */
    int host_count;         /* 主机数量 */
    uint16_t *ports;        /* 对应的端口号 */
    uint32_t watch_interval_ms;  /* 监测间隔（毫秒） */
    uint32_t buffer_seconds;     /* 缓冲区窗口（秒） */
    uint32_t timeout_ms;         /* 连接超时（毫秒） */
    int simple_graphics;    /* 是否使用简单图形 */
    int enable_colors;      /* 是否启用颜色 */
    int show_help;          /* 显示帮助 */
    int show_version;       /* 显示版本 */
} args_t;

/* 解析命令行参数 */
int args_parse(int argc, char **argv, args_t *args);

/* 打印帮助信息 */
void args_print_help(const char *prog_name);

/* 打印版本信息 */
void args_print_version(void);

/* 释放参数结构 */
void args_free(args_t *args);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_ARGS_H */
