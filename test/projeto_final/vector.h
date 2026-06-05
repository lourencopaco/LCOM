#ifndef VECTOR_H
#define VECTOR_H

#include <lcom/lcf.h>

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void *data;
    size_t size;
    size_t capacity;
    size_t elem_size;
} vector_t;

void vector_init(vector_t *v, size_t elem_size);
void vector_free(vector_t *v);

void vector_push_back(vector_t *v, const void *elem);
void vector_pop_back(vector_t *v);
void vector_push_front(vector_t *v, const void *elem);

void vector_insert(vector_t *v, size_t index, const void *elem);
void vector_remove(vector_t *v, size_t index);
void vector_clear(vector_t *v);

void* vector_get(vector_t *v, size_t index);
size_t vector_size(vector_t *v);

#endif

