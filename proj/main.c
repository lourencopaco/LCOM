#include "animation.h"
#include "enemy.h"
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

  int selected_char = 1;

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

  Enemy *enemy = NULL;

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
        sprite_draw(menu_sp);
      } else if (cur_state == STATE_GAME) {
        update_player_movement(player, key_up, key_down, key_left, key_right,
                               SCREEN_W, SCREEN_H);
        sprite_draw(player->sprite);

        if (enemy != NULL) {
          if (enemy_is_dead(enemy)) {
            destroy_enemy(enemy);
            enemy = NULL;
          } else {
            update_enemy_movement(enemy,
                                  player->sprite->x + player->sprite->img.width  / 2,
                                  player->sprite->y + player->sprite->img.height / 2,
                                  SCREEN_W, SCREEN_H);
            sprite_draw(enemy->sprite);
            if (enemy_collides_with_player(enemy, player->sprite)){ //DANO AQUI 
              if (timer_counter % 30 == 0){
                player_take_damage(player, enemy->attack);
              }
            }
            sprite_draw(enemy->sprite);
          }
        }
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
        if (!was_two_byte) {
          if (scancode_byte == 0x02)
            selected_char = 1;
          else if (scancode_byte == 0x03)
            selected_char = 2;
          else if (scancode_byte == 0x04)
            selected_char = 3;
        }
        cur_state = handle_menu(scancode_byte, was_two_byte, menu_sp);
        if (cur_state == STATE_GAME) {
          free(player->sprite->pixmap);
          if (selected_char == 1)
            player->sprite->pixmap =
                xpm_load((xpm_map_t)mage, XPM_INDEXED, &player->sprite->img);
          else if (selected_char == 2)
            player->sprite->pixmap =
                xpm_load((xpm_map_t)mage2, XPM_INDEXED, &player->sprite->img);
          else if (selected_char == 3)
            player->sprite->pixmap = xpm_load(
                (xpm_map_t)hpotion_xpm, XPM_INDEXED, &player->sprite->img);
        }
        break;

      case STATE_GAME:
        cur_state = handle_game(scancode_byte, was_two_byte, player);
        if (!was_two_byte) {
          if (scancode_byte == 0x26)
            player_gain_xp(player, 50);
          if (scancode_byte == 0x25)
            player_take_damage(player, 20);
          if (scancode_byte == SPAWN_ENEMY_MAKE) {
            if (enemy == NULL || enemy_is_dead(enemy)) {
              destroy_enemy(enemy);
              enemy = create_enemy((xpm_map_t)mage, SCREEN_W / 2, SCREEN_H / 2);
            }
          }
        }
        break;
      case STATE_PAUSE:
        cur_state = handle_pause(scancode_byte, was_two_byte);
        break;
      default:
        break;
      }

      if (cur_state == STATE_GAME && player_is_dead(player))
        cur_state = STATE_MENU;
    }
  }

  destroy_player(player);
  destroy_enemy(enemy);
  sprite_destroy(menu_sp);
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  vg_exit();
  return 0;
}
