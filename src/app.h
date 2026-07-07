#ifndef GTCPING_APP_H
#define GTCPING_APP_H

#include "args.h"
#include "network/network.h"
#include "event/event.h"
#include "data/ringbuffer.h"
#include "data/stats.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 应用程序上下文 */
typedef struct {
    args_t args;
    event_loop_t *event_loop;
    
    /* 每个主机的数据 */
    socket_ctx_t **sockets;      /* Socket数组 */
    ringbuffer_t **data_buffers; /* 数据缓冲区 */
    stats_t *stats;              /* 统计信息 */
    
    int running;                 /* 运行状态 */
    int should_exit;             /* 退出标志 */
    
    int64_t last_update_ms;      /* 上次更新时间 */
} app_context_t;

/* 创建应用上下文 */
app_context_t *app_create(int argc, char **argv);

/* 销毁应用上下文 */
void app_destroy(app_context_t *app);

/* 初始化应用 */
int app_init(app_context_t *app);

/* 主事件循环 */
int app_run(app_context_t *app);

/* 更新单个主机的统计信息 */
int app_update_stats(app_context_t *app, int host_id);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_APP_H */
