#ifndef SCREEN_SETTINGS_H
#define SCREEN_SETTINGS_H

#include "game_state.h"

/*
 * Runs the settings screen loop.
 * Modifies g_settings in place (colour, background, volume).
 * Handles timer, keyboard and mouse interrupts internally.
 *
 * Returns the next game state:
 *   STATE_START — ESC pressed (back to start screen)
 */
game_state_t screen_settings_run(uint32_t irq_mouse, uint32_t irq_kbd);

#endif

