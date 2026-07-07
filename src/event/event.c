#include "event.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef PLATFORM_LINUX
    #include <sys/epoll.h>
    #include <unistd.h>

struct event_loop {
    int epfd;                      /* epoll文件描述符 */
    struct epoll_event *events;    /* 事件缓冲 */
    int max_events;
    int should_stop;
};

event_loop_t *event_loop_create(int max_events) {
    if (max_events <= 0) return NULL;

    event_loop_t *loop = (event_loop_t *)malloc(sizeof(event_loop_t));
    if (!loop) return NULL;

    loop->epfd = epoll_create1(EPOLL_CLOEXEC);
    if (loop->epfd < 0) {
        free(loop);
        return NULL;
    }

    loop->events = (struct epoll_event *)malloc(max_events * sizeof(struct epoll_event));
    if (!loop->events) {
        close(loop->epfd);
        free(loop);
        return NULL;
    }

    loop->max_events = max_events;
    loop->should_stop = 0;

    return loop;
}

void event_loop_destroy(event_loop_t *loop) {
    if (!loop) return;
    if (loop->epfd >= 0) close(loop->epfd);
    free(loop->events);
    free(loop);
}

int event_loop_add(event_loop_t *loop, int host_id, socket_ctx_t *sock) {
    if (!loop || !sock) return -1;

    struct epoll_event ev;
    ev.events = EPOLLOUT | EPOLLERR;  /* 监听可写事件和错误 */
    ev.data.u32 = host_id;            /* 用data.u32存储host_id */

    return epoll_ctl(loop->epfd, EPOLL_CTL_ADD, socket_get_fd(sock), &ev);
}

int event_loop_remove(event_loop_t *loop, int host_id) {
    if (!loop) return -1;
    /* epoll_ctl(loop->epfd, EPOLL_CTL_DEL, fd, NULL); */
    /* 简化实现：在poll时跳过 */
    (void)host_id;
    return 0;
}

int event_loop_poll(event_loop_t *loop, event_callback_t callback, void *userdata, int timeout_ms) {
    if (!loop || !callback) return -1;

    int nfds = epoll_wait(loop->epfd, loop->events, loop->max_events, timeout_ms);
    if (nfds < 0) return -1;

    for (int i = 0; i < nfds; i++) {
        int host_id = loop->events[i].data.u32;
        uint32_t revents = loop->events[i].events;
        
        event_type_t etype;
        if (revents & EPOLLERR) {
            etype = EVENT_CONNECT_ERROR;
        } else if (revents & EPOLLOUT) {
            etype = EVENT_CONNECT_DONE;
        } else {
            continue;
        }

        callback(host_id, etype, NULL, userdata);
    }

    return nfds;
}

void event_loop_stop(event_loop_t *loop) {
    if (loop) loop->should_stop = 1;
}

#elif defined(PLATFORM_MACOS)
    #include <sys/event.h>
    #include <unistd.h>

struct event_loop {
    int kq;                         /* kqueue文件描述符 */
    struct kevent *events;          /* 事件缓冲 */
    int max_events;
    int should_stop;
};

event_loop_t *event_loop_create(int max_events) {
    if (max_events <= 0) return NULL;

    event_loop_t *loop = (event_loop_t *)malloc(sizeof(event_loop_t));
    if (!loop) return NULL;

    loop->kq = kqueue();
    if (loop->kq < 0) {
        free(loop);
        return NULL;
    }

    loop->events = (struct kevent *)malloc(max_events * sizeof(struct kevent));
    if (!loop->events) {
        close(loop->kq);
        free(loop);
        return NULL;
    }

    loop->max_events = max_events;
    loop->should_stop = 0;

    return loop;
}

void event_loop_destroy(event_loop_t *loop) {
    if (!loop) return;
    if (loop->kq >= 0) close(loop->kq);
    free(loop->events);
    free(loop);
}

int event_loop_add(event_loop_t *loop, int host_id, socket_ctx_t *sock) {
    if (!loop || !sock) return -1;

    int fd = socket_get_fd(sock);
    struct kevent kev;
    EV_SET(&kev, fd, EVFILT_WRITE, EV_ADD | EV_CLEAR, 0, 0, (void *)(intptr_t)host_id);

    return kevent(loop->kq, &kev, 1, NULL, 0, NULL);
}

int event_loop_remove(event_loop_t *loop, int host_id) {
    if (!loop) return -1;
    (void)host_id;
    return 0;
}

int event_loop_poll(event_loop_t *loop, event_callback_t callback, void *userdata, int timeout_ms) {
    if (!loop || !callback) return -1;

    struct timespec ts;
    ts.tv_sec = timeout_ms / 1000;
    ts.tv_nsec = (timeout_ms % 1000) * 1000000;

    int nfds = kevent(loop->kq, NULL, 0, loop->events, loop->max_events, &ts);
    if (nfds < 0) return -1;

    for (int i = 0; i < nfds; i++) {
        int host_id = (int)(intptr_t)loop->events[i].udata;
        
        event_type_t etype;
        if (loop->events[i].flags & EV_ERROR) {
            etype = EVENT_CONNECT_ERROR;
        } else {
            etype = EVENT_CONNECT_DONE;
        }

        callback(host_id, etype, NULL, userdata);
    }

    return nfds;
}

void event_loop_stop(event_loop_t *loop) {
    if (loop) loop->should_stop = 1;
}

#elif defined(PLATFORM_WINDOWS)
    #include <winsock2.h>

struct event_loop {
    fd_set write_fds;
    int max_fd;
    int should_stop;
    socket_ctx_t **sockets;  /* 存储socket指针 */
    int *host_ids;           /* 对应的host_id */
    int socket_count;
    int max_sockets;
};

event_loop_t *event_loop_create(int max_events) {
    if (max_events <= 0) return NULL;

    event_loop_t *loop = (event_loop_t *)malloc(sizeof(event_loop_t));
    if (!loop) return NULL;

    loop->sockets = (socket_ctx_t **)malloc(max_events * sizeof(socket_ctx_t *));
    if (!loop->sockets) {
        free(loop);
        return NULL;
    }

    loop->host_ids = (int *)malloc(max_events * sizeof(int));
    if (!loop->host_ids) {
        free(loop->sockets);
        free(loop);
        return NULL;
    }

    FD_ZERO(&loop->write_fds);
    loop->max_fd = 0;
    loop->should_stop = 0;
    loop->socket_count = 0;
    loop->max_sockets = max_events;

    return loop;
}

void event_loop_destroy(event_loop_t *loop) {
    if (!loop) return;
    free(loop->sockets);
    free(loop->host_ids);
    free(loop);
}

int event_loop_add(event_loop_t *loop, int host_id, socket_ctx_t *sock) {
    if (!loop || !sock || loop->socket_count >= loop->max_sockets) return -1;

    int fd = socket_get_fd(sock);
    FD_SET(fd, &loop->write_fds);
    loop->sockets[loop->socket_count] = sock;
    loop->host_ids[loop->socket_count] = host_id;
    loop->socket_count++;

    return 0;
}

int event_loop_remove(event_loop_t *loop, int host_id) {
    if (!loop) return -1;
    (void)host_id;
    return 0;
}

int event_loop_poll(event_loop_t *loop, event_callback_t callback, void *userdata, int timeout_ms) {
    if (!loop || !callback) return -1;

    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    fd_set write_fds = loop->write_fds;
    int ret = select(loop->max_fd + 1, NULL, &write_fds, NULL, &tv);
    if (ret <= 0) return ret;

    int event_count = 0;
    for (int i = 0; i < loop->socket_count; i++) {
        int fd = socket_get_fd(loop->sockets[i]);
        if (FD_ISSET(fd, &write_fds)) {
            callback(loop->host_ids[i], EVENT_CONNECT_DONE, loop->sockets[i], userdata);
            event_count++;
        }
    }

    return event_count;
}

void event_loop_stop(event_loop_t *loop) {
    if (loop) loop->should_stop = 1;
}

#endif
