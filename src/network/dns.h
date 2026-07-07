#ifndef GTCPING_DNS_H
#define GTCPING_DNS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* DNS缓存统计 */
typedef struct {
    uint32_t total_queries;    /* 总查询数 */
    uint32_t cache_hits;       /* 缓存命中 */
    uint32_t cache_misses;     /* 缓存未命中 */
} dns_stats_t;

/* 获取DNS缓存统计 */
void dns_get_stats(dns_stats_t *stats);

/* 预解析主机名列表 */
int dns_prefetch(const char **hostnames, int count);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_DNS_H */
