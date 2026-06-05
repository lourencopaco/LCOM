#ifndef STACK_H
#define STACK_H

#include <stdint.h>
#include <stdbool.h>

#define STACK_MAX_SIZE 16

typedef struct {
    int data[STACK_MAX_SIZE];
    int top; // index do elemento do topo (-1 se vazia)
} game_stack_t;

void stack_init (game_stack_t *s);
bool stack_push (game_stack_t *s, int value);  // retorna falso se estiver cheia
bool stack_pop (game_stack_t *s);              // retorna falso se estiver vazia
int stack_peek (const game_stack_t *s);        // retorna -1 se estiver vazia
bool stack_empty (const game_stack_t *s);
int stack_size (const game_stack_t *s);

#endif // STACK_H

