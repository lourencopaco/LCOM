#ifndef SCREEN_START_H
#define SCREEN_START_H
#include <lcom/lcf.h>

#include "game_state.h"

/*
 * Runs the start screen loop.
 * Handles timer, keyboard and mouse interrupts internally.
 *
 * Returns the next game state:
 *   STATE_PLAYING   — Space pressed or Single Player clicked
 *   STATE_MP_LOBBY  — Multiplayer clicked
 *   STATE_SETTINGS  — Menu clicked
 *   STATE_NONE      — ESC pressed (quit)
 */
game_state_t screen_start_run(xpm_image_t day_img, uint8_t *day_map,uint32_t irq_timer, uint32_t irq_mouse, uint32_t irq_kbd);

#endif

