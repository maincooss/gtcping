#ifndef GTCPING_RENDER_H
#define GTCPING_RENDER_H

#include "../data/stats.h"
#include "../data/ringbuffer.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 渲染器上下文 */
typedef struct renderer renderer_t;

/* 创建渲染器 */
renderer_t *renderer_create(int width, int height, int enable_colors);

/* 销毁渲染器 */
void renderer_destroy(renderer_t *renderer);

/* 渲染单个主机的图表 */
int renderer_draw_host(renderer_t *renderer, int host_id, const char *hostname,
                      ringbuffer_t *data, stats_t *stats, int color_idx);

/* 渲染完整的界面 */
int renderer_render(renderer_t *renderer);

/* 清屏 */
int renderer_clear(renderer_t *renderer);

#ifdef __cplusplus
}
#endif

#endif /* GTCPING_RENDER_H */
