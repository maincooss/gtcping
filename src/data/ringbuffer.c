#include "ringbuffer.h"
#include <stdlib.h>
#include <string.h>

struct ringbuffer {
    data_point_t *data;
    size_t capacity;
    size_t size;
    size_t write_idx;
    size_t read_idx;
};

ringbuffer_t *ringbuffer_create(size_t capacity) {
    if (capacity == 0) return NULL;

    ringbuffer_t *rb = (ringbuffer_t *)malloc(sizeof(ringbuffer_t));
    if (!rb) return NULL;

    rb->data = (data_point_t *)calloc(capacity, sizeof(data_point_t));
    if (!rb->data) {
        free(rb);
        return NULL;
    }

    rb->capacity = capacity;
    rb->size = 0;
    rb->write_idx = 0;
    rb->read_idx = 0;

    return rb;
}

void ringbuffer_destroy(ringbuffer_t *rb) {
    if (!rb) return;
    free(rb->data);
    free(rb);
}

int ringbuffer_push(ringbuffer_t *rb, const data_point_t *point) {
    if (!rb || !point) return -1;

    rb->data[rb->write_idx] = *point;
    rb->write_idx = (rb->write_idx + 1) % rb->capacity;

    if (rb->size < rb->capacity) {
        rb->size++;
    } else {
        rb->read_idx = (rb->read_idx + 1) % rb->capacity;
    }

    return 0;
}

size_t ringbuffer_size(ringbuffer_t *rb) {
    return rb ? rb->size : 0;
}

size_t ringbuffer_capacity(ringbuffer_t *rb) {
    return rb ? rb->capacity : 0;
}

int ringbuffer_get_all(ringbuffer_t *rb, data_point_t *out, size_t max_count) {
    if (!rb || !out || max_count == 0) return 0;

    size_t count = (rb->size < max_count) ? rb->size : max_count;
    size_t idx = rb->read_idx;

    for (size_t i = 0; i < count; i++) {
        out[i] = rb->data[idx];
        idx = (idx + 1) % rb->capacity;
    }

    return count;
}

void ringbuffer_clear(ringbuffer_t *rb) {
    if (!rb) return;
    rb->size = 0;
    rb->write_idx = 0;
    rb->read_idx = 0;
}

int ringbuffer_get_last(ringbuffer_t *rb, data_point_t *out, size_t count) {
    if (!rb || !out || count == 0) return 0;

    if (count > rb->size) count = rb->size;

    size_t start_idx = (rb->write_idx - count + rb->capacity) % rb->capacity;
    for (size_t i = 0; i < count; i++) {
        out[i] = rb->data[(start_idx + i) % rb->capacity];
    }

    return count;
}
