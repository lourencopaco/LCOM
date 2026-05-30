#include "square.h"
#include "enemy.h"
#include "graphic.h"
#include "keyboard.h"
#include "mage.h" /* mage1, mage2, mage3 — your three XPMs */
#include "state.h"

#define SCREEN_W 1024
#define SCREEN_H 768
#define SQ_STEP 8

#define KEY_1_MAKE 0x02
#define KEY_2_MAKE 0x03
#define KEY_3_MAKE 0x04

state_t handle_menu(uint8_t scancode, bool was_two_byte, sprite_t *sp) {
  if (was_two_byte)
    return STATE_MENU;
  if (scancode == ESC_BREAK_CODE)
    return STATE_EXIT;

  if (scancode == KEY_1_MAKE) {
    sprite_erase(sp);
    free(sp->pixmap);
    sp->pixmap = xpm_load((xpm_map_t)mage, XPM_INDEXED, &sp->img);
    sprite_draw(sp);
    return STATE_GAME;
  } else if (scancode == KEY_2_MAKE) {
    sprite_erase(sp);
    free(sp->pixmap);
    sp->pixmap = xpm_load((xpm_map_t)mage2, XPM_INDEXED, &sp->img);
    sprite_draw(sp);
    return STATE_GAME;
  } else if (scancode == KEY_3_MAKE) {
    sprite_erase(sp);
    free(sp->pixmap);
    sp->pixmap = xpm_load((xpm_map_t)hpotion_xpm, XPM_INDEXED, &sp->img);
    sprite_draw(sp);
    return STATE_GAME;
  }

  return STATE_MENU;
}

state_t handle_pause(uint8_t scancode, bool was_two_byte) {
  if (was_two_byte)
    return STATE_PAUSE;
  if (scancode == ESC_BREAK_CODE)
    return STATE_MENU;
  return STATE_PAUSE;
}

state_t handle_game(uint8_t scancode, bool was_two_byte, sprite_t *sp, Enemy **enemy) {

  if (!was_two_byte && scancode == KEY_4)
    return STATE_MENU;

  if (!was_two_byte && scancode == ESC_BREAK_CODE)
    return STATE_EXIT;

  if (scancode == SPAWN_ENEMY_MAKE && *enemy == NULL) {
    *enemy = create_enemy((xpm_map_t)mage2, (SCREEN_W - 32) / 2, (SCREEN_H - 32) / 2);
    if (*enemy != NULL)
      sprite_draw((*enemy)->sprite);
  }
    return STATE_GAME;
}
  int16_t nx = sp->x, ny = sp->y;
  switch (scancode) {
  case ARROW_UP_MAKE:
    ny -= SQ_STEP;
    break;
  case ARROW_DOWN_MAKE:
    ny += SQ_STEP;
    break;
  case ARROW_LEFT_MAKE:
    nx -= SQ_STEP;
    break;
  case ARROW_RIGHT_MAKE:
    nx += SQ_STEP;
    break;
  default:
    return STATE_GAME;
  }
  if (nx < 0)
    nx = 0;
  if (ny < 0)
    ny = 0;
  if (nx + sp->img.width > SCREEN_W)
    nx = SCREEN_W - sp->img.width;
  if (ny + sp->img.height > SCREEN_H)
    ny = SCREEN_H - sp->img.height;
  sprite_erase(sp);
  sp->x = nx;
  sp->y = ny;
  sprite_draw(sp);
  return STATE_GAME;
}
