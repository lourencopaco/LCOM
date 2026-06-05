#include "queue.h"
#include <stdlib.h>

void queue_init(queue_t *q) {
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
}

bool queue_enqueue(queue_t *q, obstacle_t obs) {
    if (q->count >= QUEUE_MAX_SIZE) return false;  // full
    q->data[q->tail] = obs;
    q->tail = (q->tail + 1) % QUEUE_MAX_SIZE;
    q->count++;
    return true;
}

bool queue_dequeue(queue_t *q) {
    if (q->count == 0) return false;  // empty
    q->head = (q->head + 1) % QUEUE_MAX_SIZE;
    q->count--;
    return true;
}

obstacle_t *queue_front(queue_t *q) {
    if (q->count == 0) return NULL;
    return &q->data[q->head];
}

bool queue_empty(const queue_t *q) {
    return q->count == 0;
}

bool queue_full(const queue_t *q) {
    return q->count >= QUEUE_MAX_SIZE;
}

int queue_size(const queue_t *q) {
    return q->count;
}

