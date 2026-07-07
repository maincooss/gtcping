#include "render.h"
#include "terminal.h"
#include "colors.h"
#include "braille.h"
#include "../util/string.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

struct renderer {
    int width;
    int height;
    int enable_colors;
    char *buffer;
    size_t buffer_size;
};

renderer_t *renderer_create(int width, int height, int enable_colors) {
    if (width <= 0 || height <= 0) return NULL;

    renderer_t *r = (renderer_t *)malloc(sizeof(renderer_t));
    if (!r) return NULL;

    r->width = width;
    r->height = height;
    r->enable_colors = enable_colors;
    r->buffer_size = width * height * 16;  /* 足够的缓冲 */
    r->buffer = (char *)malloc(r->buffer_size);

    if (!r->buffer) {
        free(r);
        return NULL;
    }

    return r;
}

void renderer_destroy(renderer_t *renderer) {
    if (!renderer) return;
    free(renderer->buffer);
    free(renderer);
}

int renderer_draw_host(renderer_t *renderer, int host_id, const char *hostname,
                      ringbuffer_t *data, stats_t *stats, int color_idx) {
    if (!renderer || !hostname || !data || !stats) return -1;

    /* 简化实现：输出统计信息 */
    char line[512];
    snprintf(line, sizeof(line),
        "[%d] %-20s | last: %ldms | min: %ldms | max: %ldms | avg: %ldms | p95: %ldms | jtr: %ldms | t/o: %u\n",
        host_id, hostname,
        stats->last_us / 1000,
        stats->min_us / 1000,
        stats->max_us / 1000,
        stats->avg_us / 1000,
        stats->p95_us / 1000,
        stats->jitter_us / 1000,
        stats->timeouts);

    terminal_printf("%s", line);
    return 0;
}

int renderer_render(renderer_t *renderer) {
    if (!renderer) return -1;
    terminal_flush();
    return 0;
}

int renderer_clear(renderer_t *renderer) {
    if (!renderer) return -1;
    return terminal_clear();
}
