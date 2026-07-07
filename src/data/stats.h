#ifndef GTCPING_STATS_H
#define GTCPING_STATS_H

#include "ringbuffer.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 统计数据结构 */
typedef struct {
    int64_t min_us;         /* 最小延迟（微秒） */
    int64_t max_us;         /* 最大延迟（微秒） */
    int64_t avg_us;         /* 平均延迟（微秒） */
    int64_t p95_us;         /* 95分位延迟（微秒） */
    int64_t jitter_us;      /* 抖动（微秒） */
    int64_t last_us;        /* 最后一次延迟（微秒） */
    uint32_t timeouts;      /* 超时次数 */
    uint32_t total_samples; /* 总样本数 */
} stats_t;

/* 从环形缓冲区计算统计信息 */
int stats_calculate(ringbuffer_t *rb, stats_t *out);

/* 格式化统计信息为字符串 */
int stats_format(const stats_t *stats, char *buf, size_t buflen);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_STATS_H */
