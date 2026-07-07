#include "args.h"
#include "config.h"
#include "util/string.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int args_parse(int argc, char **argv, args_t *args) {
    if (!argv || !args) return -1;

    memset(args, 0, sizeof(args_t));
    args->watch_interval_ms = DEFAULT_WATCH_INTERVAL_MS;
    args->buffer_seconds = DEFAULT_BUFFER_SECONDS;
    args->timeout_ms = DEFAULT_TIMEOUT_MS;
    args->enable_colors = 1;
    args->simple_graphics = 0;

    args->hosts = (char **)malloc(MAX_HOSTS * sizeof(char *));
    args->ports = (uint16_t *)malloc(MAX_HOSTS * sizeof(uint16_t));
    if (!args->hosts || !args->ports) return -1;

    int i = 1;
    while (i < argc) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            args->show_help = 1;
            return 0;
        }
        else if (strcmp(argv[i], "-V") == 0 || strcmp(argv[i], "--version") == 0) {
            args->show_version = 1;
            return 0;
        }
        else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--watch-interval") == 0) {
            if (++i < argc) {
                double interval = string_to_double(argv[i]);
                args->watch_interval_ms = (uint32_t)(interval * 1000);
                if (args->watch_interval_ms < MIN_WATCH_INTERVAL_MS)
                    args->watch_interval_ms = MIN_WATCH_INTERVAL_MS;
                if (args->watch_interval_ms > MAX_WATCH_INTERVAL_MS)
                    args->watch_interval_ms = MAX_WATCH_INTERVAL_MS;
            }
        }
        else if (strcmp(argv[i], "-b") == 0 || strcmp(argv[i], "--buffer") == 0) {
            if (++i < argc) {
                args->buffer_seconds = (uint32_t)string_to_long(argv[i], 10);
                if (args->buffer_seconds < MIN_BUFFER_SECONDS)
                    args->buffer_seconds = MIN_BUFFER_SECONDS;
                if (args->buffer_seconds > MAX_BUFFER_SECONDS)
                    args->buffer_seconds = MAX_BUFFER_SECONDS;
            }
        }
        else if (strcmp(argv[i], "--timeout") == 0) {
            if (++i < argc) {
                args->timeout_ms = (uint32_t)string_to_long(argv[i], 10);
            }
        }
        else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--simple-graphics") == 0) {
            args->simple_graphics = 1;
        }
        else if (strcmp(argv[i], "--no-colors") == 0) {
            args->enable_colors = 0;
        }
        else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return -1;
        }
        else {
            /* 主机名:端口号 */
            if (args->host_count >= MAX_HOSTS) {
                fprintf(stderr, "Too many hosts (max %d)\n", MAX_HOSTS);
                return -1;
            }

            char *host_str = argv[i];
            char *colon = strchr(host_str, ':');
            uint16_t port = DEFAULT_PORT;

            if (colon) {
                *colon = '\0';
                port = (uint16_t)string_to_long(colon + 1, 10);
                if (port == 0) port = DEFAULT_PORT;
            }

            args->hosts[args->host_count] = strdup(host_str);
            args->ports[args->host_count] = port;
            args->host_count++;
        }
        i++;
    }

    if (args->host_count == 0) {
        fprintf(stderr, "No hosts specified. Use -h for help.\n");
        return -1;
    }

    return 0;
}

void args_print_help(const char *prog_name) {
    printf(
        "Usage: %s [OPTIONS] [HOST[:PORT]]...\n\n"
        "A high-performance TCP connection latency monitor with real-time graphs.\n\n"
        "Arguments:\n"
        "  HOST[:PORT]...      Hosts to monitor (default port: 80)\n\n"
        "Options:\n"
        "  -h, --help          Show this help message\n"
        "  -V, --version       Show version information\n"
        "  -n, --watch-interval <N>  Monitoring interval in seconds (default: 0.2)\n"
        "  -b, --buffer <N>    Buffer window in seconds (default: 30)\n"
        "  -s, --simple-graphics   Use simple graphics instead of Braille\n"
        "  --no-colors         Disable colored output\n"
        "  --timeout <MS>      Connection timeout in milliseconds (default: 5000)\n\n"
        "Examples:\n"
        "  %s google.com\n"
        "  %s google.com:8080 baidu.com:443\n"
        "  %s -n 0.5 -b 60 example.com\n",
        prog_name, prog_name, prog_name, prog_name);
}

void args_print_version(void) {
    printf("gtcping v%s\n", GTCPING_VERSION);
}

void args_free(args_t *args) {
    if (!args) return;
    for (int i = 0; i < args->host_count; i++) {
        free(args->hosts[i]);
    }
    free(args->hosts);
    free(args->ports);
    memset(args, 0, sizeof(args_t));
}
