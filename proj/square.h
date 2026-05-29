#ifndef _SQUARE_H_
#define _SQUARE_H_

#include "animation.h"
#include "state.h"
#include <lcom/lcf.h>

state_t handle_menu(uint8_t scancode, bool was_two_byte, sprite_t *sp);
state_t handle_game(uint8_t scancode, bool was_two_byte, sprite_t *sp);
state_t handle_pause(uint8_t scancode, bool was_two_byte);

void update_player_physics(sprite_t *sp);

#endif


