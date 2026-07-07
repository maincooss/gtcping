#ifndef GTCPING_NETWORK_H
#define GTCPING_NETWORK_H

#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Socket类型定义 */
typedef struct socket_context socket_ctx_t;

/* 连接状态 */
typedef enum {
    SOCK_CONNECTING,
    SOCK_CONNECTED,
    SOCK_DISCONNECTED,
    SOCK_ERROR
} socket_state_t;

/* DNS查询结果 */
typedef struct {
    char ip[46];        /* IPv4/IPv6地址 */
    int family;         /* AF_INET 或 AF_INET6 */
} dns_result_t;

/* 创建TCP socket（非阻塞） */
socket_ctx_t *socket_create_nonblocking(const char *host, uint16_t port);

/* 销毁socket */
void socket_destroy(socket_ctx_t *sock);

/* 获取socket文件描述符（用于epoll/kqueue） */
int socket_get_fd(socket_ctx_t *sock);

/* 获取连接状态 */
socket_state_t socket_get_state(socket_ctx_t *sock);

/* 设置socket状态 */
void socket_set_state(socket_ctx_t *sock, socket_state_t state);

/* 获取连接建立时间戳（毫秒） */
int64_t socket_get_connect_time_ms(socket_ctx_t *sock);

/* 检查连接是否成功（用于select/poll/epoll完成后） */
int socket_check_connect_result(socket_ctx_t *sock, int *error);

/* DNS解析（同步） */
int dns_resolve(const char *hostname, dns_result_t *result);

/* DNS解析（带缓存） */
int dns_resolve_cached(const char *hostname, dns_result_t *result);

/* 清空DNS缓存 */
void dns_cache_clear(void);

/* 获取当前连接延迟（毫秒） */
int64_t socket_get_latency_ms(socket_ctx_t *sock);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_NETWORK_H */
