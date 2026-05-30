#include "animation.h"
#include "enemy.h"
#include "graphic.h"
#include "keyboard.h"
#include "mage.h"
#include "square.h"
#include "state.h"
#include <lcom/lcf.h>
#include <lcom/timer.h>

extern int timer_counter;

#define SCREEN_W 1024
#define SCREEN_H 768

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/proj/trace.txt");
  lcf_log_output("/home/lcom/labs/proj/output.txt");
  if (lcf_start(argc, argv))
    return 1;
  lcf_cleanup();
  return 0;
}

int(proj_main_loop)(int argc, char *argv[]) {
  if (vg_init(0x105) != 0)
    return 1;

  uint8_t timer_bit, kbd_bit;
  if (timer_subscribe_int(&timer_bit) != 0) {
    vg_exit();
    return 1;
  }
  if (kbd_subscribe_int(&kbd_bit) != 0) {
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }
  uint8_t timer_irq = BIT(timer_bit);
  uint8_t kbd_irq = BIT(kbd_bit);

  sprite_t *sp = sprite_create((xpm_map_t)mage, (SCREEN_W - 32) / 2,
                               (SCREEN_H - 32) / 2, 0, 0);
  sprite_draw(sp);

  Enemy *enemy = NULL;

  state_t cur_state = STATE_MENU;
  int ipc_status;
  message msg;

  while (cur_state != STATE_EXIT) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0)
      continue;
    if (!is_ipc_notify(ipc_status))
      continue;
    if (_ENDPOINT_P(msg.m_source) != HARDWARE)
      continue;

  if (msg.m_notify.interrupts & timer_irq) {
    timer_int_handler();
 
    if (cur_state == STATE_GAME && enemy != NULL) {
      int px = sp->x + sp->img.width  / 2;
      int py = sp->y + sp->img.height / 2;
 
      sprite_erase(enemy->sprite);
      update_enemy_tracking(enemy, px, py, SCREEN_W, SCREEN_H);
      sprite_draw(enemy->sprite);
    }
  }

    if (msg.m_notify.interrupts & kbd_irq) {
      kbc_ih();
      if (!scancode_ready)
        continue;
      scancode_ready = false;
      bool was_two_byte = scancode_is_two_byte;
      scancode_is_two_byte = false;

      switch (cur_state) {
      case STATE_MENU:
        cur_state = handle_menu(scancode_byte, was_two_byte, sp);
        break;
      case STATE_GAME:
        cur_state = handle_game(scancode_byte, was_two_byte, sp, &enemy);
        break;
      case STATE_PAUSE:
        cur_state = handle_pause(scancode_byte, was_two_byte);
        break;
      default:
        break;
      }
    }
  }

  sprite_destroy(sp);
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  vg_exit();
  return 0;
}
