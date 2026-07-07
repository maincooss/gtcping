#include "app.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s [OPTIONS] HOST[:PORT]...\n", argv[0]);
        fprintf(stderr, "Use -h for help\n");
        return 1;
    }

    /* 创建应用上下文 */
    app_context_t *app = app_create(argc, argv);
    if (!app) {
        fprintf(stderr, "Failed to create application context\n");
        return 1;
    }

    /* 检查是否只是显示帮助或版本 */
    if (app->args.show_help || app->args.show_version) {
        app_destroy(app);
        return 0;
    }

    /* 初始化应用 */
    if (app_init(app) != 0) {
        fprintf(stderr, "Failed to initialize application\n");
        app_destroy(app);
        return 1;
    }

    /* 运行应用 */
    int ret = app_run(app);

    /* 清理资源 */
    app_destroy(app);

    return (ret == 0) ? 0 : 1;
}
