#include "socket_pool.h"
#include <stdlib.h>
#include <string.h>

#define MAX_POOL_SIZE 1024

struct socket_entry {
    socket_ctx_t *sock;
    char host[256];
    uint16_t port;
    int64_t idle_since_us;
    int in_use;
};

struct socket_pool {
    struct socket_entry *entries;
    size_t max_size;
    size_t current_size;
};

socket_pool_t *socket_pool_create(size_t max_sockets) {
    if (max_sockets == 0 || max_sockets > MAX_POOL_SIZE) return NULL;

    socket_pool_t *pool = (socket_pool_t *)malloc(sizeof(socket_pool_t));
    if (!pool) return NULL;

    pool->entries = (struct socket_entry *)calloc(max_sockets, sizeof(struct socket_entry));
    if (!pool->entries) {
        free(pool);
        return NULL;
    }

    pool->max_size = max_sockets;
    pool->current_size = 0;

    return pool;
}

void socket_pool_destroy(socket_pool_t *pool) {
    if (!pool) return;

    for (size_t i = 0; i < pool->current_size; i++) {
        if (pool->entries[i].sock) {
            socket_destroy(pool->entries[i].sock);
        }
    }
    free(pool->entries);
    free(pool);
}

socket_ctx_t *socket_pool_get(socket_pool_t *pool, const char *host, uint16_t port) {
    if (!pool || !host) return NULL;

    /* 尝试查找空闲连接 */
    for (size_t i = 0; i < pool->current_size; i++) {
        if (!pool->entries[i].in_use &&
            strcmp(pool->entries[i].host, host) == 0 &&
            pool->entries[i].port == port) {
            pool->entries[i].in_use = 1;
            return pool->entries[i].sock;
        }
    }

    /* 创建新连接 */
    if (pool->current_size < pool->max_size) {
        socket_ctx_t *new_sock = socket_create_nonblocking(host, port);
        if (new_sock) {
            pool->entries[pool->current_size].sock = new_sock;
            pool->entries[pool->current_size].in_use = 1;
            strncpy(pool->entries[pool->current_size].host, host, sizeof(pool->entries[pool->current_size].host) - 1);
            pool->entries[pool->current_size].port = port;
            pool->current_size++;
            return new_sock;
        }
    }

    return NULL;
}

void socket_pool_return(socket_pool_t *pool, socket_ctx_t *sock) {
    if (!pool || !sock) return;

    for (size_t i = 0; i < pool->current_size; i++) {
        if (pool->entries[i].sock == sock) {
            pool->entries[i].in_use = 0;
            break;
        }
    }
}

void socket_pool_get_stats(socket_pool_t *pool, size_t *active, size_t *idle) {
    if (!pool) return;

    size_t active_count = 0;
    size_t idle_count = 0;

    for (size_t i = 0; i < pool->current_size; i++) {
        if (pool->entries[i].in_use) {
            active_count++;
        } else {
            idle_count++;
        }
    }

    if (active) *active = active_count;
    if (idle) *idle = idle_count;
}

void socket_pool_cleanup(socket_pool_t *pool, uint64_t timeout_ms) {
    if (!pool) return;

    /* 简化实现：可扩展为实际清理 */
    (void)timeout_ms;
}
