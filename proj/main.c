#include "animation.h"
#include "assets/attacks.h"
#include "assets/mage.h"
#include "bad_apple.h"
#include "enemy.h"
#include "font.h"
#include "graphic.h"
#include "keyboard.h"
#include "player.h"
#include "square.h"
#include "state.h"
#include "weapon.h"
#include "weaponMissile.h"
#include <lcom/lcf.h>
#include <lcom/timer.h>

static int ba_tick = 0;
#define BA_EVERY (60 / 24)

extern int timer_counter;

#define SCREEN_W 1024
#define SCREEN_H 768
#define MAX_ENEMIES 16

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
  if (!ba_open()) {
    vg_exit();
    return 1;
  }

  ba_next_frame();

  int menu_option = 0;
  int pause_option = 0;
  state_t previous_state = STATE_MENU;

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

  //----------------Declaration of objects---
  sprite_t *menu_sp = sprite_create((xpm_map_t)mage_f0, (SCREEN_W - 32) / 2,
                                    (SCREEN_H - 32) / 2, 0, 0);
  if (menu_sp == NULL) {
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }

  Player *player =
      create_player((xpm_map_t)mage_f0, (SCREEN_W - 32) / 2, (SCREEN_H - 32) / 2);
  if (player == NULL) {
    sprite_destroy(menu_sp);
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }

  Enemy *enemy = create_enemy((xpm_map_t)mage_f0, 100, 100);
  if (enemy == NULL) {
    destroy_player(player);
    sprite_destroy(menu_sp);
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }

  Weapon *weapons[MAX_WEAPONS];
  int weapon_count = 0;
  memset(weapons, 0, sizeof(weapons));

  weapons[weapon_count] = missile_weapon_create();
  if (weapons[weapon_count] == NULL) {
    return 1;
  }
  weapon_count++;

  //--------------------------------------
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
        ba_tick++;
        if (ba_tick >= BA_EVERY) {
          ba_tick = 0;
          if (!ba_next_frame()) {
            ba_close();
            ba_open();
            ba_next_frame();
          }
        }
        ba_draw(0, 0);

        int selector_y = 200 + menu_option * 50;
        vg_draw_text(">", SCREEN_W / 2 - 250, selector_y, 2, 14);
        vg_draw_text("START GAME", SCREEN_W / 2 - 200, 200, 2, 15);
        vg_draw_text("HOW TO PLAY", SCREEN_W / 2 - 200, 250, 2, 15);
        vg_draw_text("QUIT", SCREEN_W / 2 - 200, 300, 2, 15);

      } else if (cur_state == STATE_GAME) {
        update_player_movement(player, key_up, key_down, key_left, key_right,
                               SCREEN_W, SCREEN_H);
        sprite_draw(player->sprite);

        for (int i = 0; i < enemy_count; i++) {
          if (enemies[i] == NULL || enemy_is_dead(enemies[i]))
            continue;
          update_enemy_movement(
              enemies[i], player->sprite->x + player->sprite->img.width / 2,
              player->sprite->y + player->sprite->img.height / 2, SCREEN_W,
              SCREEN_H);
          sprite_draw(enemies[i]->sprite);
          if (enemy_collides_with_player(enemies[i], player->sprite))
            player_take_damage(player, enemies[i]->attack);
        }

        for (int wi = 0; wi < weapon_count; wi++) {
          weapon_update(weapons[wi], player, enemies, enemy_count, SCREEN_W,
                        SCREEN_H);
          weapon_draw(weapons[wi]);
        }

        for (int i = 0; i < enemy_count; i++) {
          if (enemies[i] != NULL && enemy_is_dead(enemies[i])) {
            player_gain_xp(player, enemies[i]->xp_reward);
            destroy_enemy(enemies[i]);
            enemies[i] = NULL;
            if (enemy_count < MAX_ENEMIES) {
              enemies[enemy_count] = create_enemy((xpm_map_t)mage2, 100, 100);
              enemy_count++;
            }
          }
        }

      } else if (cur_state == STATE_PAUSE) {
        sprite_draw(player->sprite);

        int selector_y = 200 + pause_option * 50;
        vg_draw_text(">", SCREEN_W / 2 - 250, selector_y, 2, 14);
        vg_draw_text("RESUME GAME", SCREEN_W / 2 - 200, 200, 2, 15);
        vg_draw_text("HOW TO PLAY", SCREEN_W / 2 - 200, 250, 2, 15);
        vg_draw_text("MAIN MENU", SCREEN_W / 2 - 200, 300, 2, 15);

      } else if (cur_state == STATE_DEFEATED) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 4);
        vg_draw_text("DEFEATED", SCREEN_W / 2 - 150, 300, 3, 15);

      } else if (cur_state == STATE_VICTORY) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 2);
        vg_draw_text("VICTORY", SCREEN_W / 2 - 120, 300, 3, 15);

      } else if (cur_state == STATE_HOW_TO_PLAY) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 0);
        vg_draw_text("HOW TO PLAY", 270, 20, 3, 14);
        vg_draw_text("MOVE: ARROW KEYS", 50, 100, 2, 15);
        vg_draw_text("PAUSE: P", 50, 150, 2, 15);
        vg_draw_text(">", 30, 200, 2, 14);
        if (previous_state == STATE_PAUSE) {
          vg_draw_text("GO BACK", 50, 200, 2, 15);
        } else {
          vg_draw_text("MAIN MENU", 50, 200, 2, 15);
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
              free(player->sprite->pixmap);
              player->sprite->pixmap =
                  xpm_load((xpm_map_t)mage2, XPM_INDEXED, &player->sprite->img);
            } else if (menu_option == 1) {
              previous_state = STATE_MENU;
              cur_state = STATE_HOW_TO_PLAY;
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
        if (was_two_byte) {
          if (scancode_byte == ARROW_UP_MAKE) {
            if (pause_option > 0)
              pause_option--;
          } else if (scancode_byte == ARROW_DOWN_MAKE) {
            if (pause_option < 2)
              pause_option++;
          }
        } else {
          if (scancode_byte == ENTER_BREAK_CODE) {
            if (pause_option == 0) {
              cur_state = STATE_GAME;
            } else if (pause_option == 1) {
              previous_state = STATE_PAUSE;
              cur_state = STATE_HOW_TO_PLAY;
            } else if (pause_option == 2) {
              cur_state = STATE_MENU;
            }
          } else if (scancode_byte == P_BREAK_CODE) {
            cur_state = STATE_GAME;
          }
        }
        break;

      case STATE_DEFEATED:
        cur_state = handle_defeated(scancode_byte, was_two_byte);
        if (cur_state == STATE_MENU) {
          player->hp = player->max_hp; 
        }
        break;

      case STATE_VICTORY:
        cur_state = handle_victory(scancode_byte, was_two_byte);
        if (cur_state == STATE_MENU) {
          player->hp = player->max_hp;
        }
        break;

      case STATE_HOW_TO_PLAY:
        if (!was_two_byte && scancode_byte == ENTER_BREAK_CODE) {
          cur_state = previous_state;
        }
        break;

      default:
        break;
      }

      if (cur_state == STATE_GAME && player_is_dead(player)) {
        cur_state = STATE_DEFEATED;
      }
    }
  }

  for (int wi = 0; wi < weapon_count; wi++)
    missile_weapon_destroy(weapons[wi]);
  for (int i = 0; i < enemy_count; i++)
    if (enemies[i] != NULL)
      destroy_enemy(enemies[i]);
  destroy_player(player);
  sprite_destroy(menu_sp);
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  ba_close();
  vg_exit();
  return 0;
}
