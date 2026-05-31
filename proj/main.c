#include "animation.h"
#include "graphic.h"
#include "keyboard.h"
#include "mage.h"
#include "player.h"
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
  if (vg_init(0x105) != 0) {
    return 1;
  }

  // int selected_char = 1; // Removed since it's no longer used
  int menu_option = 0; // 0: Start, 1: How to play, 2: Quit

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

  sprite_t *menu_sp = sprite_create((xpm_map_t)mage, (SCREEN_W - 32) / 2,
                                    (SCREEN_H - 32) / 2, 0, 0);
  if (menu_sp == NULL) {
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }

  Player *player =
      create_player((xpm_map_t)mage, (SCREEN_W - 32) / 2, (SCREEN_H - 32) / 2);
  if (player == NULL) {
    sprite_destroy(menu_sp);
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }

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

      vg_clear_buffer();

      if (cur_state == STATE_MENU) {
        // We clear screen to black then draw placeholders for the text since we
        // have no font
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 0);

        // Selector (represents the '>')
        int selector_y = 400 + menu_option * 50;
        vg_draw_rectangle(SCREEN_W / 2 - 150, selector_y, 20, 20,
                          14); // Yellow square as selector

        // Placeholder boxes for "Start Game", "How to play", "Quit"
        vg_draw_rectangle(SCREEN_W / 2 - 100, 400, 200, 20, 1);
        vg_draw_rectangle(SCREEN_W / 2 - 100, 450, 200, 20, 1);
        vg_draw_rectangle(SCREEN_W / 2 - 100, 500, 200, 20, 1);
      } else if (cur_state == STATE_GAME) {
        update_player_movement(player, key_up, key_down, key_left, key_right,
                               SCREEN_W, SCREEN_H);
        sprite_draw(player->sprite);
      } else if (cur_state == STATE_PAUSE) {
        sprite_draw(player->sprite);
        vg_draw_rectangle(SCREEN_W / 2 - 100, SCREEN_H / 2 - 50, 200, 100,
                          1); // Blue-ish in standard indexed palette
      } else if (cur_state == STATE_DEFEATED) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H,
                          4); // Red-ish in standard indexed palette
      } else if (cur_state == STATE_VICTORY) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H,
                          2); // Green-ish in standard indexed palette
      }

      vg_flush();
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
        if (was_two_byte) {
          if (scancode_byte == ARROW_UP_MAKE) {
            if (menu_option > 0)
              menu_option--;
          } else if (scancode_byte == ARROW_DOWN_MAKE) {
            if (menu_option < 2)
              menu_option++;
          }
        } else {
          if (scancode_byte == ENTER_BREAK_CODE) {
            if (menu_option == 0) {
              cur_state = STATE_GAME;

              // Load the default character sprite when game starts
              free(player->sprite->pixmap);
              player->sprite->pixmap =
                  xpm_load((xpm_map_t)mage, XPM_INDEXED, &player->sprite->img);
            } else if (menu_option == 2) {
              cur_state = STATE_EXIT;
            }
          }
        }
        break;

      case STATE_GAME:
        cur_state = handle_game(scancode_byte, was_two_byte, player);
        if (!was_two_byte) {
          if (scancode_byte == 0x26)
            player_gain_xp(player, 50);
          if (scancode_byte == 0x25)
            player_take_damage(player, 20);
        }

        break;
      case STATE_PAUSE:
        cur_state = handle_pause(scancode_byte, was_two_byte);
        break;
      case STATE_DEFEATED:
        cur_state = handle_defeated(scancode_byte, was_two_byte);
        if (cur_state == STATE_MENU) {
          player->hp = player->max_hp; // Reset health when going to menu to
                                       // avoid instant death again
        }
        break;
      case STATE_VICTORY:
        cur_state = handle_victory(scancode_byte, was_two_byte);
        if (cur_state == STATE_MENU) {
          player->hp = player->max_hp;
        }
        break;
      default:
        break;
      }

      if (cur_state == STATE_GAME && player_is_dead(player))
        cur_state = STATE_DEFEATED;
    }
  }

  destroy_player(player);
  sprite_destroy(menu_sp);
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  vg_exit();
  return 0;
}
