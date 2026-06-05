#include "stack.h"

void stack_init(game_stack_t *s) {
    s->top = -1;
}

bool stack_push(game_stack_t *s, int value) {
    if (s->top >= STACK_MAX_SIZE - 1) return false;
    s->data[++(s->top)] = value;
    return true;
}

bool stack_pop(game_stack_t *s) {
    if (s->top < 0) return false;
    s->top--;
    return true;
}

int stack_peek(const game_stack_t *s) {
    if (s->top < 0) return -1;
    return s->data[s->top];
}

bool stack_empty(const game_stack_t *s) {
    return s->top < 0;
}

int stack_size(const game_stack_t *s) {
    return s->top + 1;
}

