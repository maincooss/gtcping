#include "network.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../util/time.h"

#ifdef PLATFORM_WINDOWS
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <fcntl.h>
    #include <unistd.h>
    #define INVALID_SOCKET -1
    #define closesocket close
#endif

struct socket_context {
    int fd;                     /* Socket文件描述符 */
    socket_state_t state;       /* 当前状态 */
    int64_t connect_start_us;   /* 连接开始时间（微秒） */
    int64_t connect_end_us;     /* 连接结束时间（微秒） */
    char host[256];
    uint16_t port;
};

/* DNS缓存结构 */
#define DNS_CACHE_SIZE 128
struct dns_cache_entry {
    char hostname[256];
    dns_result_t result;
    int64_t timestamp;  /* 缓存时间戳 */
};

static struct dns_cache_entry dns_cache[DNS_CACHE_SIZE];
static int dns_cache_count = 0;

socket_ctx_t *socket_create_nonblocking(const char *host, uint16_t port) {
    if (!host) return NULL;

    socket_ctx_t *sock = (socket_ctx_t *)malloc(sizeof(socket_ctx_t));
    if (!sock) return NULL;

    strncpy(sock->host, host, sizeof(sock->host) - 1);
    sock->port = port;
    sock->state = SOCK_CONNECTING;
    sock->connect_start_us = time_get_micros();
    sock->connect_end_us = 0;

    /* DNS解析 */
    dns_result_t dns_res;
    if (dns_resolve_cached(host, &dns_res) != 0) {
        free(sock);
        return NULL;
    }

    /* 创建socket */
    int family = (dns_res.family == AF_INET) ? AF_INET : AF_INET6;
    sock->fd = socket(family, SOCK_STREAM, IPPROTO_TCP);
    if (sock->fd == INVALID_SOCKET) {
        free(sock);
        return NULL;
    }

    /* 设置非阻塞模式 */
#ifdef PLATFORM_WINDOWS
    unsigned long mode = 1;
    ioctlsocket(sock->fd, FIONBIO, &mode);
#else
    int flags = fcntl(sock->fd, F_GETFL, 0);
    fcntl(sock->fd, F_SETFL, flags | O_NONBLOCK);
#endif

    /* 建立连接 */
    struct sockaddr_storage addr;
    socklen_t addrlen;

    if (family == AF_INET) {
        struct sockaddr_in *addr4 = (struct sockaddr_in *)&addr;
        memset(addr4, 0, sizeof(*addr4));
        addr4->sin_family = AF_INET;
        addr4->sin_port = htons(port);
        inet_pton(AF_INET, dns_res.ip, &addr4->sin_addr);
        addrlen = sizeof(*addr4);
    } else {
        struct sockaddr_in6 *addr6 = (struct sockaddr_in6 *)&addr;
        memset(addr6, 0, sizeof(*addr6));
        addr6->sin6_family = AF_INET6;
        addr6->sin6_port = htons(port);
        inet_pton(AF_INET6, dns_res.ip, &addr6->sin6_addr);
        addrlen = sizeof(*addr6);
    }

    int ret = connect(sock->fd, (struct sockaddr *)&addr, addrlen);
    if (ret != 0) {
#ifdef PLATFORM_WINDOWS
        if (WSAGetLastError() != WSAEWOULDBLOCK)
#else
        if (errno != EINPROGRESS)
#endif
        {
            closesocket(sock->fd);
            free(sock);
            return NULL;
        }
    } else {
        sock->state = SOCK_CONNECTED;
        sock->connect_end_us = time_get_micros();
    }

    return sock;
}

void socket_destroy(socket_ctx_t *sock) {
    if (!sock) return;
    if (sock->fd != INVALID_SOCKET) {
        closesocket(sock->fd);
    }
    free(sock);
}

int socket_get_fd(socket_ctx_t *sock) {
    return sock ? sock->fd : INVALID_SOCKET;
}

socket_state_t socket_get_state(socket_ctx_t *sock) {
    return sock ? sock->state : SOCK_ERROR;
}

void socket_set_state(socket_ctx_t *sock, socket_state_t state) {
    if (sock) {
        sock->state = state;
        if (state == SOCK_CONNECTED && sock->connect_end_us == 0) {
            sock->connect_end_us = time_get_micros();
        }
    }
}

int64_t socket_get_connect_time_ms(socket_ctx_t *sock) {
    if (!sock) return -1;
    return sock->connect_start_us / 1000;
}

int socket_check_connect_result(socket_ctx_t *sock, int *error) {
    if (!sock) return -1;

    int err = 0;
    socklen_t errlen = sizeof(err);
    if (getsockopt(sock->fd, SOL_SOCKET, SO_ERROR, (char *)&err, &errlen) < 0) {
        if (error) *error = errno;
        sock->state = SOCK_ERROR;
        return -1;
    }

    if (err != 0) {
        if (error) *error = err;
        sock->state = SOCK_ERROR;
        return -1;
    }

    sock->state = SOCK_CONNECTED;
    sock->connect_end_us = time_get_micros();
    return 0;
}

int dns_resolve(const char *hostname, dns_result_t *result) {
    if (!hostname || !result) return -1;

    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(hostname, NULL, &hints, &res) != 0) {
        return -1;
    }

    if (res->ai_family == AF_INET) {
        struct sockaddr_in *addr = (struct sockaddr_in *)res->ai_addr;
        inet_ntop(AF_INET, &addr->sin_addr, result->ip, sizeof(result->ip));
        result->family = AF_INET;
    } else if (res->ai_family == AF_INET6) {
        struct sockaddr_in6 *addr = (struct sockaddr_in6 *)res->ai_addr;
        inet_ntop(AF_INET6, &addr->sin6_addr, result->ip, sizeof(result->ip));
        result->family = AF_INET6;
    } else {
        freeaddrinfo(res);
        return -1;
    }

    freeaddrinfo(res);
    return 0;
}

int dns_resolve_cached(const char *hostname, dns_result_t *result) {
    if (!hostname || !result) return -1;

    /* 检查缓存 */
    int64_t now = time_get_millis();
    for (int i = 0; i < dns_cache_count; i++) {
        if (strcmp(dns_cache[i].hostname, hostname) == 0) {
            /* 缓存有效期5分钟 */
            if (now - dns_cache[i].timestamp < 300000) {
                *result = dns_cache[i].result;
                return 0;
            }
        }
    }

    /* 执行DNS解析 */
    if (dns_resolve(hostname, result) != 0) {
        return -1;
    }

    /* 存入缓存 */
    if (dns_cache_count < DNS_CACHE_SIZE) {
        strcpy(dns_cache[dns_cache_count].hostname, hostname);
        dns_cache[dns_cache_count].result = *result;
        dns_cache[dns_cache_count].timestamp = now;
        dns_cache_count++;
    }

    return 0;
}

void dns_cache_clear(void) {
    dns_cache_count = 0;
}

int64_t socket_get_latency_ms(socket_ctx_t *sock) {
    if (!sock || sock->connect_end_us == 0) return -1;
    return (sock->connect_end_us - sock->connect_start_us) / 1000;
}
