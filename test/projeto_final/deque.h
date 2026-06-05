#ifndef DEQUE_H
#define DEQUE_H

#include <lcom/lcf.h>

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void *data;        // buffer
    size_t elem_size;  // tamanho de cada elemento
    size_t size;       // nº de elementos usados
    size_t capacity;   // capacidade total
    size_t front;      // índice do primeiro elemento
    size_t back;       // índice do último elemento + 1
} deque_t;

void deque_init(deque_t *d, size_t elem_size);
void deque_free(deque_t *d);

bool deque_push_back(deque_t *d, const void *elem);
bool deque_push_front(deque_t *d, const void *elem);

bool deque_pop_back(deque_t *d);
bool deque_pop_front(deque_t *d);

void *deque_get(deque_t *dq, size_t index);

void *deque_front(deque_t *d);
void *deque_back(deque_t *d);

size_t deque_size(const deque_t *d);
bool deque_empty(const deque_t *d);

#endif

