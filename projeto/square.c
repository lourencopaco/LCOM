#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>
#include <lcom/timer.h>

#include "animation.h"
#include "graphic.h"
#include "keyboard.h"
#include "square.h"
#include "player.h" 

#define SQ_MODE 0x105
#define SCREEN_W 1024
#define SCREEN_H 768

int square_run(xpm_map_t xpm) {
  if (vg_init(SQ_MODE) != 0)
    return 1;

  Player *mago = create_player(xpm, (SCREEN_W - 50) / 2, (SCREEN_H - 50) / 2);
  if (mago == NULL) {
    vg_exit();
    return 1;
  }

  sprite_draw(mago->sprite);
  vg_flush();

  uint8_t kbd_bit;
  if (kbd_subscribe_int(&kbd_bit) != 0) {
    destroy_player(mago);
    vg_exit();
    return 1;
  }
  uint32_t kbd_irq = BIT(kbd_bit);

  uint8_t timer_bit;
  if (timer_subscribe_int(&timer_bit) != 0) {
    kbd_unsubscribe_int();
    destroy_player(mago);
    vg_exit();
    return 1;
  }
  uint32_t timer_irq = BIT(timer_bit);

  int ipc_status;
  message msg;
  bool done = false;

  bool move_up = false;
  bool move_down = false;
  bool move_left = false;
  bool move_right = false;

  while (!done) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0)
      continue;
    if (!is_ipc_notify(ipc_status))
      continue;
    if (_ENDPOINT_P(msg.m_source) != HARDWARE)
      continue;

    if (msg.m_notify.interrupts & kbd_irq) {
      kbc_ih();
      if (scancode_ready) {
        scancode_ready = false;
        bool was_two_byte = scancode_is_two_byte;
        scancode_is_two_byte = false;

        if (!was_two_byte) {
          if (scancode_byte == W_MAKE_CODE) move_up = true;
          if (scancode_byte == S_MAKE_CODE) move_down = true;
          if (scancode_byte == A_MAKE_CODE) move_left = true;
          if (scancode_byte == D_MAKE_CODE) move_right = true;

          if (scancode_byte == W_BREAK_CODE) move_up = false;
          if (scancode_byte == S_BREAK_CODE) move_down = false;
          if (scancode_byte == A_BREAK_CODE) move_left = false;
          if (scancode_byte == D_BREAK_CODE) move_right = false;

          if (scancode_byte == 0x26) {
              player_gain_xp(mago, 50);
          }

          if (scancode_byte == 0x25) {
              player_take_damage(mago, 20);
          }

          if (scancode_byte == ESC_BREAK_CODE) done = true;
        } else {
          if (scancode_byte == ARROW_UP_MAKE)   move_up = true;
          if (scancode_byte == ARROW_DOWN_MAKE) move_down = true;
          if (scancode_byte == ARROW_LEFT_MAKE) move_left = true;
          if (scancode_byte == ARROW_RIGHT_MAKE) move_right = true;

          if (scancode_byte == ARROW_UP_BREAK)   move_up = false;
          if (scancode_byte == ARROW_DOWN_BREAK) move_down = false;
          if (scancode_byte == ARROW_LEFT_BREAK) move_left = false;
          if (scancode_byte == ARROW_RIGHT_BREAK) move_right = false;
        }
      }
    }

    if (msg.m_notify.interrupts & timer_irq) {
      
      if (player_is_dead(mago)) {
          printf("GAME OVER! O Mago sucumbiu aos zombies no nivel %d.\n", mago->level);
          done = true; 
          continue; 
      }
      
      vg_clear_buffer();

      update_player_movement(mago, move_up, move_down, move_left, move_right, SCREEN_W, SCREEN_H);

      sprite_draw(mago->sprite);

      vg_flush();
    }
  }

  timer_unsubscribe_int();
  kbd_unsubscribe_int();
  destroy_player(mago); 
  vg_exit();
  
  return 0;
}