#ifndef GTCPING_RINGBUFFER_H
#define GTCPING_RINGBUFFER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 数据点 */
typedef struct {
    int64_t timestamp_ms;  /* 时间戳（毫秒） */
    int64_t latency_us;    /* 延迟（微秒），-1表示超时 */
} data_point_t;

/* 环形缓冲区 */
typedef struct ringbuffer ringbuffer_t;

/* 创建环形缓冲区 */
ringbuffer_t *ringbuffer_create(size_t capacity);

/* 销毁缓冲区 */
void ringbuffer_destroy(ringbuffer_t *rb);

/* 推送数据点 */
int ringbuffer_push(ringbuffer_t *rb, const data_point_t *point);

/* 获取元素个数 */
size_t ringbuffer_size(ringbuffer_t *rb);

/* 获取容量 */
size_t ringbuffer_capacity(ringbuffer_t *rb);

/* 读取所有数据点 */
int ringbuffer_get_all(ringbuffer_t *rb, data_point_t *out, size_t max_count);

/* 清空缓冲区 */
void ringbuffer_clear(ringbuffer_t *rb);

/* 获取最后N个数据点 */
int ringbuffer_get_last(ringbuffer_t *rb, data_point_t *out, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_RINGBUFFER_H */
