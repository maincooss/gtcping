#ifndef GTCPING_EVENT_H
#define GTCPING_EVENT_H

#include <stdint.h>
#include "../network/network.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 事件循环类型 */
typedef struct event_loop event_loop_t;

/* 事件类型 */
typedef enum {
    EVENT_CONNECT_DONE,    /* 连接完成 */
    EVENT_CONNECT_ERROR,   /* 连接错误 */
    EVENT_TIMEOUT,         /* 连接超时 */
    EVENT_SHUTDOWN         /* 关闭事件 */
} event_type_t;

/* 事件回调函数 */
typedef void (*event_callback_t)(int host_id, event_type_t type, socket_ctx_t *sock, void *userdata);

/* 创建事件循环 */
event_loop_t *event_loop_create(int max_events);

/* 销毁事件循环 */
void event_loop_destroy(event_loop_t *loop);

/* 添加socket到事件循环 */
int event_loop_add(event_loop_t *loop, int host_id, socket_ctx_t *sock);

/* 移除socket */
int event_loop_remove(event_loop_t *loop, int host_id);

/* 执行一次事件轮询（阻塞timeout_ms毫秒） */
int event_loop_poll(event_loop_t *loop, event_callback_t callback, void *userdata, int timeout_ms);

/* 立即关闭事件循环 */
void event_loop_stop(event_loop_t *loop);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_EVENT_H */
