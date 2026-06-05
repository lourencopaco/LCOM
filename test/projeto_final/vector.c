#include <lcom/lcf.h>

#include "vector.h"

void vector_init(vector_t *v, size_t elem_size) {
    v->size = 0;
    v->capacity = 4; // capacidade inicial pequena
    v->elem_size = elem_size;
    v->data = malloc(v->capacity * elem_size);
}

void vector_free(vector_t *v) {
    free(v->data);
    v->data = NULL;
    v->size = 0;
    v->capacity = 0;
}

static void vector_resize(vector_t *v, size_t new_capacity) {
    v->capacity = new_capacity;
    v->data = realloc(v->data, v->capacity * v->elem_size);
}

void vector_push_back(vector_t *v, const void *elem) {
    if (v->size == v->capacity) {
        vector_resize(v, v->capacity * 2);
    }
    memcpy((char*)v->data + v->size * v->elem_size, elem, v->elem_size);
    v->size++;
}

void vector_pop_back(vector_t *v) {
    if (v->size > 0) {
        v->size--;
    }
}

void vector_push_front(vector_t *v, const void *elem) {
    // 1. Se estiver cheio, aumentar capacidade
    if (v->size == v->capacity) {
        vector_resize(v, v->capacity * 2);
    }

    // 2. Deslocar todos os elementos uma posição para a direita
    memmove(
        (char*)v->data + v->elem_size,   // destino
        v->data,                         // origem
        v->size * v->elem_size           // bytes a mover
    );

    // 3. Copiar o novo elemento para a posição 0
    memcpy(v->data, elem, v->elem_size);

    // 4. Atualizar tamanho
    v->size++;
}

void vector_insert(vector_t *v, size_t index, const void *elem) {
    if (index > v->size) return; // inserir fora do range não faz nada

    // aumentar capacidade se necessário
    if (v->size == v->capacity) {
        vector_resize(v, v->capacity * 2);
    }

    // mover elementos para a direita
    memmove(
        (char*)v->data + (index + 1) * v->elem_size,
        (char*)v->data + index * v->elem_size,
        (v->size - index) * v->elem_size
    );

    // inserir novo elemento
    memcpy((char*)v->data + index * v->elem_size, elem, v->elem_size);

    v->size++;
}

void vector_remove(vector_t *v, size_t index) {
    if (index >= v->size) return; // fora do range

    // mover elementos para a esquerda
    memmove(
        (char*)v->data + index * v->elem_size,
        (char*)v->data + (index + 1) * v->elem_size,
        (v->size - index - 1) * v->elem_size
    );

    v->size--;
}

void vector_clear(vector_t *v) {
    v->size = 0;
}

void* vector_get(vector_t *v, size_t index) {
    if (index >= v->size) return NULL;
    return (char*)v->data + index * v->elem_size;
}

size_t vector_size(vector_t *v) {
    return v->size;
}

