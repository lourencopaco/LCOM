#include <lcom/lcf.h>
#include <lcom/timer.h>
#include "game_timer.h"
#include <stdbool.h>
#include <stdint.h>

/* Frequência do timer — deve coincidir com TIMER_FREQ em main.c */
#define GAME_HZ 60

static uint32_t timer_counter       = 0;

/* last_spawn inicializado para que o primeiro spawn ocorra imediatamente.
   Com aritmética unsigned: ticks(0) - (UINT32_MAX - GAME_HZ) = GAME_HZ + 1 >= 45 */
static uint32_t last_spawn         = (uint32_t)(-(GAME_HZ + 1));
static uint32_t last_speed_increase = 0;

void timer_update() {
    /* reservado para lógica futura */
}

void my_timer_int_handler() {
    timer_counter++;
}

/* Devolve segundos passados desde o início do jogo */
uint32_t timer_get_seconds() {
    return timer_counter / GAME_HZ;
}

uint32_t timer_get_ticks() {
    return timer_counter;
}

/* Retorna true a cada ~45 ticks (~0.75 s a 60 Hz) */
bool timer_spawn_obstacle() {
    if (timer_get_ticks() - last_spawn >= 25) {
        last_spawn = timer_get_ticks();
        return true;
    }
    return false;
}

/* Retorna true a cada 5 segundos — aumenta dificuldade */
bool timer_increase_speed() {
    if (timer_get_ticks() - last_speed_increase >= 5 * GAME_HZ) {
        last_speed_increase = timer_get_ticks();
        return true;
    }
    return false;
}
