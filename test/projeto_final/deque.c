#include <lcom/lcf.h>

#include "deque.h"
#include "obstacle.h"
#include <stdlib.h>
#include <string.h>

static void deque_resize(deque_t *d, size_t new_cap) {
    void *new_data = malloc(new_cap * d->elem_size);
    if (!new_data) return;

    // copiar elementos na ordem correta
    for (size_t i = 0; i < d->size; i++) {
        size_t idx = (d->front + i) % d->capacity;
        memcpy((char*)new_data + i * d->elem_size,
               (char*)d->data + idx * d->elem_size,
               d->elem_size);
    }

    free(d->data);
    d->data = new_data;
    d->capacity = new_cap;
    d->front = 0;
    d->back = d->size;
}

void deque_init(deque_t *d, size_t elem_size) {
    d->elem_size = elem_size;
    d->size = 0;
    d->capacity = sizeof(obstacle_t);
    d->front = 0;
    d->back = 0;
    d->data = malloc(d->capacity * elem_size);
}

void deque_free(deque_t *d) {
    free(d->data);
    d->data = NULL;
    d->size = 0;
    d->capacity = 0;
}

bool deque_push_back(deque_t *d, const void *elem) {
    if (d->size == d->capacity)
        deque_resize(d, d->capacity * 2);

    memcpy((char*)d->data + d->back * d->elem_size, elem, d->elem_size);
    d->back = (d->back + 1) % d->capacity;
    d->size++;
    return true;
}

bool deque_push_front(deque_t *d, const void *elem) {
    if (d->size == d->capacity)
        deque_resize(d, d->capacity * 2);

    d->front = (d->front == 0 ? d->capacity - 1 : d->front - 1);
    memcpy((char*)d->data + d->front * d->elem_size, elem, d->elem_size);
    d->size++;
    return true;
}

bool deque_pop_back(deque_t *d) {
    if (d->size == 0) return false;
    d->back = (d->back == 0 ? d->capacity - 1 : d->back - 1);
    d->size--;
    return true;
}

bool deque_pop_front(deque_t *d) {
    if (d->size == 0) return false;
    d->front = (d->front + 1) % d->capacity;
    d->size--;
    return true;
}

void *deque_get(deque_t *dq, size_t index) {
    if (index >= dq->size) return NULL;

    size_t pos = (dq->front + index) % dq->capacity;
    return (char*)dq->data + pos * dq->elem_size;
}

void *deque_front(deque_t *d) {
    if (d->size == 0) return NULL;
    return (char*)d->data + d->front * d->elem_size;
}

void *deque_back(deque_t *d) {
    if (d->size == 0) return NULL;
    size_t idx = (d->back == 0 ? d->capacity - 1 : d->back - 1);
    return (char*)d->data + idx * d->elem_size;
}

size_t deque_size(const deque_t *d) {
    return d->size;
}

bool deque_empty(const deque_t *d) {
    return d->size == 0;
}

