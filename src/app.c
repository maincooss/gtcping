#include "app.h"
#include "config.h"
#include "util/time.h"
#include "ui/render.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>

static volatile int g_should_exit = 0;

static void signal_handler(int sig) {
    (void)sig;
    g_should_exit = 1;
}

app_context_t *app_create(int argc, char **argv) {
    if (!argv) return NULL;

    app_context_t *app = (app_context_t *)malloc(sizeof(app_context_t));
    if (!app) return NULL;

    memset(app, 0, sizeof(app_context_t));

    /* 解析命令行参数 */
    if (args_parse(argc, argv, &app->args) != 0) {
        free(app);
        return NULL;
    }

    if (app->args.show_help) {
        args_print_help(argv[0]);
        free(app);
        return NULL;
    }

    if (app->args.show_version) {
        args_print_version();
        free(app);
        return NULL;
    }

    return app;
}

void app_destroy(app_context_t *app) {
    if (!app) return;

    if (app->event_loop) {
        event_loop_destroy(app->event_loop);
    }

    if (app->sockets) {
        for (int i = 0; i < app->args.host_count; i++) {
            if (app->sockets[i]) {
                socket_destroy(app->sockets[i]);
            }
        }
        free(app->sockets);
    }

    if (app->data_buffers) {
        for (int i = 0; i < app->args.host_count; i++) {
            if (app->data_buffers[i]) {
                ringbuffer_destroy(app->data_buffers[i]);
            }
        }
        free(app->data_buffers);
    }

    free(app->stats);
    args_free(&app->args);
    free(app);
}

int app_init(app_context_t *app) {
    if (!app) return -1;

    /* 初始化终端 */
    if (terminal_init() != 0) {
        fprintf(stderr, "Failed to initialize terminal\n");
        return -1;
    }

    terminal_hide_cursor();
    terminal_clear();

    /* 创建事件循环 */
    app->event_loop = event_loop_create(app->args.host_count);
    if (!app->event_loop) {
        fprintf(stderr, "Failed to create event loop\n");
        return -1;
    }

    /* 分配socket数组 */
    app->sockets = (socket_ctx_t **)calloc(app->args.host_count, sizeof(socket_ctx_t *));
    if (!app->sockets) return -1;

    /* 分配数据缓冲区 */
    app->data_buffers = (ringbuffer_t **)calloc(app->args.host_count, sizeof(ringbuffer_t *));
    if (!app->data_buffers) return -1;

    /* 分配统计信息 */
    app->stats = (stats_t *)calloc(app->args.host_count, sizeof(stats_t));
    if (!app->stats) return -1;

    /* 创建socket并添加到事件循环 */
    for (int i = 0; i < app->args.host_count; i++) {
        app->sockets[i] = socket_create_nonblocking(app->args.hosts[i], app->args.ports[i]);
        if (!app->sockets[i]) {
            fprintf(stderr, "Failed to create socket for %s:%u\n",
                    app->args.hosts[i], app->args.ports[i]);
            return -1;
        }

        /* 创建数据缓冲区 */
        size_t buffer_size = (app->args.buffer_seconds * 1000) / app->args.watch_interval_ms;
        if (buffer_size > RING_BUFFER_SIZE) buffer_size = RING_BUFFER_SIZE;
        
        app->data_buffers[i] = ringbuffer_create(buffer_size);
        if (!app->data_buffers[i]) return -1;

        /* 添加到事件循环 */
        if (event_loop_add(app->event_loop, i, app->sockets[i]) != 0) {
            fprintf(stderr, "Failed to add socket to event loop\n");
            return -1;
        }
    }

    app->running = 1;
    app->last_update_ms = time_get_millis();

    /* 注册信号处理器 */
    signal(SIGINT, signal_handler);
#ifndef PLATFORM_WINDOWS
    signal(SIGTERM, signal_handler);
#endif

    return 0;
}

static void event_callback(int host_id, event_type_t type, socket_ctx_t *sock, void *userdata) {
    if (!userdata) return;
    app_context_t *app = (app_context_t *)userdata;

    if (host_id < 0 || host_id >= app->args.host_count) return;

    switch (type) {
        case EVENT_CONNECT_DONE: {
            socket_state_t state = socket_get_state(app->sockets[host_id]);
            if (state == SOCK_CONNECTING) {
                int error;
                if (socket_check_connect_result(app->sockets[host_id], &error) == 0) {
                    int64_t latency = socket_get_latency_ms(app->sockets[host_id]);
                    data_point_t point = {
                        .timestamp_ms = time_get_millis(),
                        .latency_us = latency * 1000
                    };
                    ringbuffer_push(app->data_buffers[host_id], &point);
                } else {
                    /* 连接失败 */
                    data_point_t point = {
                        .timestamp_ms = time_get_millis(),
                        .latency_us = -1  /* 超时 */
                    };
                    ringbuffer_push(app->data_buffers[host_id], &point);
                }
            }
            break;
        }
        case EVENT_CONNECT_ERROR: {
            data_point_t point = {
                .timestamp_ms = time_get_millis(),
                .latency_us = -1
            };
            ringbuffer_push(app->data_buffers[host_id], &point);
            break;
        }
        case EVENT_TIMEOUT:
        case EVENT_SHUTDOWN:
            break;
    }
}

int app_update_stats(app_context_t *app, int host_id) {
    if (!app || host_id < 0 || host_id >= app->args.host_count) return -1;
    return stats_calculate(app->data_buffers[host_id], &app->stats[host_id]);
}

int app_run(app_context_t *app) {
    if (!app) return -1;

    renderer_t *renderer = renderer_create(terminal_get_width(), terminal_get_height(),
                                          app->args.enable_colors);
    if (!renderer) return -1;

    while (app->running && !g_should_exit) {
        int64_t now = time_get_millis();
        
        /* 执行事件循环 */
        int nfds = event_loop_poll(app->event_loop, event_callback, app,
                                   app->args.watch_interval_ms);
        if (nfds < 0) {
            break;
        }

        /* 定期渲染 */
        if (now - app->last_update_ms >= DEFAULT_RENDER_INTERVAL_MS) {
            terminal_clear();
            
            for (int i = 0; i < app->args.host_count; i++) {
                app_update_stats(app, i);
                renderer_draw_host(renderer, i, app->args.hosts[i],
                                  app->data_buffers[i], &app->stats[i], i);
            }
            
            renderer_render(renderer);
            app->last_update_ms = now;
        }
    }

    renderer_destroy(renderer);
    terminal_show_cursor();
    terminal_cleanup();

    return 0;
}
