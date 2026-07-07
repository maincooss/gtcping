#ifndef GTCPING_SOCKET_POOL_H
#define GTCPING_SOCKET_POOL_H

#include "network.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Socket连接池 */
typedef struct socket_pool socket_pool_t;

/* 创建Socket池 */
socket_pool_t *socket_pool_create(size_t max_sockets);

/* 销毁Socket池 */
void socket_pool_destroy(socket_pool_t *pool);

/* 从池中获取Socket（新建或复用） */
socket_ctx_t *socket_pool_get(socket_pool_t *pool, const char *host, uint16_t port);

/* 归还Socket到池 */
void socket_pool_return(socket_pool_t *pool, socket_ctx_t *sock);

/* 获取池统计信息 */
void socket_pool_get_stats(socket_pool_t *pool, size_t *active, size_t *idle);

/* 清理过期连接 */
void socket_pool_cleanup(socket_pool_t *pool, uint64_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_SOCKET_POOL_H */
