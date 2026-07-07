#include "stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int stats_calculate(ringbuffer_t *rb, stats_t *out) {
    if (!rb || !out) return -1;

    memset(out, 0, sizeof(stats_t));

    size_t size = ringbuffer_size(rb);
    if (size == 0) return -1;

    /* 获取所有数据点 */
    data_point_t *points = (data_point_t *)malloc(size * sizeof(data_point_t));
    if (!points) return -1;

    ringbuffer_get_all(rb, points, size);

    /* 计算统计信息 */
    int64_t sum = 0;
    uint32_t timeouts = 0;
    int64_t min_val = INT64_MAX;
    int64_t max_val = 0;
    int64_t *valid_samples = (int64_t *)malloc(size * sizeof(int64_t));
    int valid_count = 0;

    for (size_t i = 0; i < size; i++) {
        if (points[i].latency_us >= 0) {
            sum += points[i].latency_us;
            if (points[i].latency_us < min_val) min_val = points[i].latency_us;
            if (points[i].latency_us > max_val) max_val = points[i].latency_us;
            valid_samples[valid_count++] = points[i].latency_us;
        } else {
            timeouts++;
        }
    }

    if (valid_count > 0) {
        out->min_us = min_val;
        out->max_us = max_val;
        out->avg_us = sum / valid_count;
        out->last_us = points[size - 1].latency_us;

        /* 计算P95 */
        int p95_idx = (int)(valid_count * 0.95f);
        if (p95_idx < valid_count && p95_idx >= 0) {
            out->p95_us = valid_samples[p95_idx];
        }

        /* 计算抖动（相邻样本差） */
        int64_t jitter_sum = 0;
        int jitter_count = 0;
        for (int i = 1; i < valid_count; i++) {
            int64_t diff = (valid_samples[i] - valid_samples[i - 1]);
            if (diff < 0) diff = -diff;
            jitter_sum += diff;
            jitter_count++;
        }
        if (jitter_count > 0) {
            out->jitter_us = jitter_sum / jitter_count;
        }
    }

    out->timeouts = timeouts;
    out->total_samples = size;

    free(valid_samples);
    free(points);
    return 0;
}

int stats_format(const stats_t *stats, char *buf, size_t buflen) {
    if (!stats || !buf || buflen < 100) return -1;

    return snprintf(buf, buflen,
        "min: %ldus avg: %ldus max: %ldus p95: %ldus jtr: %ldus t/o: %u",
        stats->min_us, stats->avg_us, stats->max_us, stats->p95_us,
        stats->jitter_us, stats->timeouts);
}
