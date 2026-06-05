#ifndef TIMER_MANAGER_H
#define TIMER_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

void timer_update();
uint32_t timer_get_ticks();
void my_timer_int_handler();
uint32_t timer_get_seconds();
bool timer_spawn_obstacle();
bool timer_increase_speed();


#endif
