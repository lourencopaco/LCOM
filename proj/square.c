#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>

#include "square.h"
#include "keyboard.h"

#define W_MAKE_CODE 0x11
#define S_MAKE_CODE 0x1f
#define A_MAKE_CODE 0x1e
#define D_MAKE_CODE 0x20

#define W_BREAK_CODE 0x91
#define S_BREAK_CODE 0x9f
#define A_BREAK_CODE 0x9e
#define D_BREAK_CODE 0xa0

#define ARROW_UP_BREAK 0xc8
#define ARROW_DOWN_BREAK 0xd0
#define ARROW_LEFT_BREAK 0xcb
#define ARROW_RIGHT_BREAK 0xcd

bool move_up = false;
bool move_down = false;
bool move_left = false;
bool move_right = false;

state_t handle_menu(uint8_t scancode, bool was_two_byte, sprite_t *sp) {
  if (!was_two_byte && scancode == 0x1c) { 
    return STATE_GAME;
  }
  if (!was_two_byte && scancode == ESC_MAKE_CODE) {
    return STATE_EXIT;
  }
  return STATE_MENU;
}

state_t handle_game(uint8_t scancode, bool was_two_byte, sprite_t *sp) {
  if (!was_two_byte) {
    if (scancode == W_MAKE_CODE) move_up = true;
    if (scancode == S_MAKE_CODE) move_down = true;
    if (scancode == A_MAKE_CODE) move_left = true;
    if (scancode == D_MAKE_CODE) move_right = true;

    if (scancode == W_BREAK_CODE) move_up = false;
    if (scancode == S_BREAK_CODE) move_down = false;
    if (scancode == A_BREAK_CODE) move_left = false;
    if (scancode == D_BREAK_CODE) move_right = false;

    if (scancode == ESC_MAKE_CODE) {
      return STATE_PAUSE;
    }
  } else {
    if (scancode == ARROW_UP_MAKE) move_up = true;
    if (scancode == ARROW_DOWN_MAKE) move_down = true;
    if (scancode == ARROW_LEFT_MAKE) move_left = true;
    if (scancode == ARROW_RIGHT_MAKE) move_right = true;

    if (scancode == ARROW_UP_BREAK) move_up = false;
    if (scancode == ARROW_DOWN_BREAK) move_down = false;
    if (scancode == ARROW_LEFT_BREAK) move_left = false;
    if (scancode == ARROW_RIGHT_BREAK) move_right = false;
  }
  
  return STATE_GAME; 
}

state_t handle_pause(uint8_t scancode, bool was_two_byte) {
  if (!was_two_byte && scancode == ESC_MAKE_CODE) { 
    return STATE_GAME;
  }
  return STATE_PAUSE;
}






