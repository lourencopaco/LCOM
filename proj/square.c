#include "square.h"
#include "graphic.h"
#include "keyboard.h"
#include "mage.h"
#include "player.h"
#include "state.h"

#define SCREEN_W 1024
#define SCREEN_H 768

#define ARROW_UP_BREAK (ARROW_UP_MAKE | 0x80)
#define ARROW_DOWN_BREAK (ARROW_DOWN_MAKE | 0x80)
#define ARROW_LEFT_BREAK (ARROW_LEFT_MAKE | 0x80)
#define ARROW_RIGHT_BREAK (ARROW_RIGHT_MAKE | 0x80)

bool key_up = false;
bool key_down = false;
bool key_left = false;
bool key_right = false;

state_t handle_menu(uint8_t scancode, bool was_two_byte, sprite_t *sp) {
  if (was_two_byte)
    return STATE_MENU;
  if (scancode == ESC_BREAK_CODE)
    return STATE_EXIT;

  if (scancode == ENTER_BREAK_CODE) {
    free(sp->pixmap);
    sp->pixmap = xpm_load((xpm_map_t)mage, XPM_INDEXED, &sp->img);
    sprite_draw(sp);
    return STATE_GAME;
  }

  return STATE_MENU;
}

state_t handle_pause(uint8_t scancode, bool was_two_byte) {
  if (was_two_byte)
    return STATE_PAUSE;
  if (scancode == P_BREAK_CODE)
    return STATE_GAME;
  return STATE_PAUSE;
}

state_t handle_defeated(uint8_t scancode, bool was_two_byte) {
  if (was_two_byte)
    return STATE_DEFEATED;
  if (scancode == ENTER_BREAK_CODE)
    return STATE_MENU;
  return STATE_DEFEATED;
}

state_t handle_victory(uint8_t scancode, bool was_two_byte) {
  if (was_two_byte)
    return STATE_VICTORY;
  if (scancode == ENTER_BREAK_CODE)
    return STATE_MENU;
  return STATE_VICTORY;
}

state_t handle_game(uint8_t scancode, bool was_two_byte, Player *player) {
  if (player == NULL)
    return STATE_EXIT;

  if (!was_two_byte && scancode == KEY_4)
    return STATE_MENU;
  if (!was_two_byte && scancode == P_BREAK_CODE)
    return STATE_PAUSE;
  if (!was_two_byte && scancode == ESC_BREAK_CODE)
    return STATE_PAUSE;

  if (was_two_byte) {
    switch (scancode) {
    case ARROW_UP_MAKE:
      key_up = true;
      break;
    case ARROW_UP_BREAK:
      key_up = false;
      break;
    case ARROW_DOWN_MAKE:
      key_down = true;
      break;
    case ARROW_DOWN_BREAK:
      key_down = false;
      break;
    case ARROW_LEFT_MAKE:
      key_left = true;
      break;
    case ARROW_LEFT_BREAK:
      key_left = false;
      break;
    case ARROW_RIGHT_MAKE:
      key_right = true;
      break;
    case ARROW_RIGHT_BREAK:
      key_right = false;
      break;
    default:
      break;
    }
  }
  //
  // update_player_movement(player, key_up, key_down, key_left, key_right,
  //                        SCREEN_W, SCREEN_H);
  // sprite_draw(player->sprite);

  return STATE_GAME;
}
