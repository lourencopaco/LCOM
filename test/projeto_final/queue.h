#ifndef QUEUE_H
#define QUEUE_H

#include <stdint.h>
#include <stdbool.h>

#define QUEUE_MAX_SIZE 32

typedef struct {
    int      x;
    int      lane;
    bool     active;
} obstacle_t;

typedef struct {
    obstacle_t data[QUEUE_MAX_SIZE];
    int        head;   // index do elemento da frente
    int        tail;   // index where next element will be written
    int        count;
} queue_t;

void        queue_init    (queue_t *q);
bool        queue_enqueue (queue_t *q, obstacle_t obs);  // false se cheia
bool        queue_dequeue (queue_t *q);                  // false se vazia
obstacle_t *queue_front   (queue_t *q);                  // NULL se vazia
bool        queue_empty   (const queue_t *q);
bool        queue_full    (const queue_t *q);
int         queue_size    (const queue_t *q);

#endif // QUEUE_H

