#ifndef _SQUARE_H_
#define _SQUARE_H_

#include "animation.h"
#include "player.h"
#include "state.h"
#include <lcom/lcf.h>

state_t handle_menu(uint8_t scancode, bool was_two_byte, sprite_t *sp);
state_t handle_game(uint8_t scancode, bool was_two_byte, Player *player);
state_t handle_pause(uint8_t scancode, bool was_two_byte);
state_t handle_defeated(uint8_t scancode, bool was_two_byte);
state_t handle_victory(uint8_t scancode, bool was_two_byte);
extern bool key_up;
extern bool key_down;
extern bool key_left;
extern bool key_right;

#endif
