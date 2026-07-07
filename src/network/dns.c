#include "dns.h"
#include "network.h"
#include <stdlib.h>
#include <string.h>

static dns_stats_t dns_stats = {0, 0, 0};

void dns_get_stats(dns_stats_t *stats) {
    if (stats) {
        *stats = dns_stats;
    }
}

int dns_prefetch(const char **hostnames, int count) {
    if (!hostnames || count <= 0) return -1;

    dns_result_t result;
    for (int i = 0; i < count; i++) {
        if (dns_resolve_cached(hostnames[i], &result) == 0) {
            dns_stats.total_queries++;
        } else {
            dns_stats.total_queries++;
            dns_stats.cache_misses++;
            return -1;  /* 某个主机名解析失败 */
        }
    }
    dns_stats.cache_hits = dns_stats.total_queries - dns_stats.cache_misses;
    return 0;
}
