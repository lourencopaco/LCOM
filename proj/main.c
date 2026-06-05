#include "animation.h"
#include "assets/HPBottle.h"
#include "assets/attacks.h"
#include "assets/grass.h"
#include "assets/heart.h"
#include "assets/mage.h"
#include "background.h"
#include "bad_apple.h"
#include "enemy.h"
#include "font.h"
#include "graphic.h"
#include "keyboard.h"
#include "levelUp.h"
#include "mouse.h"
#include "pickup.h"
#include "player.h"
#include "spawner.h"
#include "square.h"
#include "state.h"
#include "weapon.h"
#include "weaponAura.h"
#include "weaponBlaster.h"
#include "weaponMissile.h"
#include "weaponZone.h"
#include <lcom/lcf.h>
#include <lcom/timer.h>
#include "rtc.h"

extern real_time_info_t current_time_info;

static int ba_tick = 0;
#define BA_EVERY (60 / 24)

extern int timer_counter;
LevelUpState lu_state;
int lu_cursor = 0;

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

  if (!ba_open()) {
    vg_exit();
    return 1;
  }
  ba_next_frame();
  if (bg_init((xpm_map_t)grass) != 0) {
    vg_exit();
    return 1;
  }
  int menu_option = 0;
  int pause_option = 0;
  state_t previous_state = STATE_MENU;

  int mouse_x = SCREEN_W / 2;
  int mouse_y = SCREEN_H / 2;

  int target_x = mouse_x;
  int target_y = mouse_y;
  bool is_moving_to_target = false;
  bool prev_lb = false;
  int click_cooldown = 0;

  uint8_t timer_bit, kbd_bit, mouse_bit, rtc_bit;

  if (rtc_subscribe_int(&rtc_bit) != 0) {
    vg_exit();
    return 1;
  }
  rtc_enable_update_int();
  rtc_read_time(&current_time_info);

  if (timer_subscribe_int(&timer_bit) != 0) {
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }
  if (kbd_subscribe_int(&kbd_bit) != 0) {
    timer_unsubscribe_int();
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }
  if (mouse_subscribe_int(&mouse_bit) != 0) {
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }
  if (mouse_enable_data_reporting_custom() != 0) {
    mouse_unsubscribe_int();
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }

  uint8_t garbage;
  uint8_t status_flush;
  while (util_sys_inb(KBC_ST_REG, &status_flush) == 0 &&
         (status_flush & KBC_OBF)) {
    util_sys_inb(KBC_OUT_BUF, &garbage);
    tickdelay(micros_to_ticks(DELAY_US));
  }

  uint8_t timer_irq = BIT(timer_bit);
  uint8_t kbd_irq = BIT(kbd_bit);
  uint8_t mouse_irq = BIT(mouse_bit);
  uint8_t rtc_irq = BIT(rtc_bit);

  Player *player = create_player((xpm_map_t)mage_f0, (SCREEN_W - 32) / 2,
                                 (SCREEN_H - 32) / 2);
  if (player == NULL) {
    mouse_disable_data_reporting();
    mouse_unsubscribe_int();
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }

  Enemy *enemies[MAX_ENEMIES];
  int enemy_count = 0;
  memset(enemies, 0, sizeof(enemies));

  Weapon *weapons[MAX_WEAPONS];
  int weapon_count = 0;
  memset(weapons, 0, sizeof(weapons));

  weapons[weapon_count] = missile_weapon_create();
  if (weapons[weapon_count] == NULL) {
    destroy_player(player);
    mouse_disable_data_reporting();
    mouse_unsubscribe_int();
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    rtc_disable_update_int();
    rtc_unsubscribe_int();
    vg_exit();
    return 1;
  }
  weapon_count++;

  pickup_init(HPBottle);

  sprite_t *spr_heart_full =
      sprite_create((xpm_map_t)heart_full_xpm, 0, 0, 0, 0);
  sprite_t *spr_heart_3_4 = sprite_create((xpm_map_t)heart_3_4_xpm, 0, 0, 0, 0);
  sprite_t *spr_heart_half =
      sprite_create((xpm_map_t)heart_half_xpm, 0, 0, 0, 0);
  sprite_t *spr_heart_1_4 = sprite_create((xpm_map_t)heart_1_4_xpm, 0, 0, 0, 0);
  sprite_t *spr_heart_empty =
      sprite_create((xpm_map_t)heart_empty_xpm, 0, 0, 0, 0);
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

    if (msg.m_notify.interrupts & rtc_irq) {
      rtc_ih();
    }

    if (msg.m_notify.interrupts & timer_irq) {
      if (click_cooldown > 0) {
        click_cooldown--;
      }
      timer_int_handler();
      if (cur_state == STATE_GAME || cur_state == STATE_LEVEL_UP ||
          cur_state == STATE_PAUSE) {
        bg_draw();
      } else {
        vg_clear_buffer();
      }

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

      } else if (cur_state == STATE_LEVEL_UP) {

        sprite_draw_scaled(player->sprite, 40, 40);
        levelup_draw(&lu_state, lu_cursor);

      } else if (cur_state == STATE_GAME) {
        game_ticks++;
        if (game_ticks % SPAWN_ACCEL_EVERY == 0) {
          spawn_interval -= SPAWN_ACCEL_STEP;
          if (spawn_interval < SPAWN_INTERVAL_MIN)
            spawn_interval = SPAWN_INTERVAL_MIN;
        }
        if (game_ticks % ENEMY_SCALE_EVERY == 0) {
          enemy_hp_bonus += ENEMY_HP_BONUS;
          enemy_spd_bonus += ENEMY_SPEED_BONUS;
          enemy_atk_bonus += ENEMY_ATK_BONUS;
        }

        vg_draw_rectangle(20, 20, 150, 12, 8);
        int hp_fill = (player->hp * 150) / player->max_hp;
        vg_draw_rectangle(20, 20, hp_fill, 12, 4);

        vg_draw_rectangle(20, 36, 150, 8, 8);
        // int xp_fill = (player->xp * 150) / player->xp_to_next_level;
        // vg_draw_rectangle(20, 36, xp_fill, 8, 14);

        // if (game_ticks % ((ENEMY_SCALE_EVERY))) {
        // }

        spawn_timer++;
        if (spawn_timer >= spawn_interval) {
          spawn_timer = 0;
          try_spawn_enemy(enemies, &enemy_count);
        }

        bool up = key_up;
        bool down = key_down;
        bool left = key_left;
        bool right = key_right;

        if (up || down || left || right) {
          is_moving_to_target = false;
        }

        if (is_moving_to_target) {
          int epx = player->sprite->x + player->sprite->display_w / 2;
          int epy = player->sprite->y + player->sprite->display_h / 2;
          int deadzone = 15;

          if (epy > target_y + deadzone)
            up = true;
          else if (epy < target_y - deadzone)
            down = true;

          if (epx > target_x + deadzone)
            left = true;
          else if (epx < target_x - deadzone)
            right = true;

          if (!up && !down && !left && !right)
            is_moving_to_target = false;
        }

        update_player_movement(player, up, down, left, right, SCREEN_W,
                               SCREEN_H);
        sprite_draw_scaled(player->sprite, 40, 40);

        int px = player->sprite->x + player->sprite->display_w / 2;
        int py = player->sprite->y + player->sprite->display_h / 2;

        for (int ei = 0; ei < enemy_count; ei++) {
          if (enemies[ei] == NULL)
            continue;
          if (enemy_is_dead(enemies[ei])) {
            if (player_gain_xp(player, enemies[ei]->xp_reward)) {
              levelup_generate_offers(&lu_state, weapons, weapon_count);
              cur_state = STATE_LEVEL_UP;
            }
            int drop_x = enemies[ei]->sprite->x;
            int drop_y = enemies[ei]->sprite->y;
            destroy_enemy(enemies[ei]);
            enemies[ei] = NULL;
            if (rand() % HP_BOTTLE_CHANCE == 0)
              pickup_spawn(drop_x, drop_y);
            try_spawn_enemy(enemies, &enemy_count);
            continue;
          }
          update_enemy_movement(enemies[ei], px, py, SCREEN_W, SCREEN_H);
          sprite_draw_scaled(enemies[ei]->sprite, 45, 45);

          if (enemy_collides_with_player(enemies[ei], player->sprite)) {
            int ecx =
                enemies[ei]->sprite->x + enemies[ei]->sprite->display_w / 2;
            int ecy =
                enemies[ei]->sprite->y + enemies[ei]->sprite->display_h / 2;
            player_take_damage_from(player, enemies[ei]->attack, ecx, ecy);
          }
        }

        for (int wi = 0; wi < weapon_count; wi++) {
          weapon_update(weapons[wi], player, enemies, enemy_count, SCREEN_W,
                        SCREEN_H);
          if (weapons[wi]->type == WEAPON_AURA)
            aura_draw_at(weapons[wi], player);
          else if (weapons[wi]->type == WEAPON_ZONE)
            zone_draw_at(weapons[wi], player);
          else
            weapon_draw(weapons[wi]);
        }
        pickup_update(player);
        pickup_draw();
        int total_hearts = player->max_hp / 20;
        int current_hp = player->hp;
        if (current_hp < 0)
          current_hp = 0;

        for (int h = 0; h < total_hearts; h++) {
          sprite_t *spr = spr_heart_empty;
          int heart_val = current_hp - (h * 20);
          if (heart_val >= 20)
            spr = spr_heart_full;
          else if (heart_val >= 15)
            spr = spr_heart_3_4;
          else if (heart_val >= 10)
            spr = spr_heart_half;
          else if (heart_val >= 5)
            spr = spr_heart_1_4;

          spr->x = 20 + h * 45;            // 45 pixels spacing for 40x40 size
          spr->y = SCREEN_H - 60;          // bottom corner
          sprite_draw_scaled(spr, 40, 40); // Size of the character
        }

        vg_draw_rectangle(20, 36, 150, 8, 8);
        int xp_fill = (player->xp * 150) / player->xp_to_next_level;
        vg_draw_rectangle(20, 36, xp_fill, 8, 14);
        vg_draw_text("XP", 174, 34, 1, 15);

        char lv_buf[8] = "LV ";
        int lv = player->level;
        lv_buf[3] = (lv >= 10) ? ('0' + lv / 10) : ('0' + lv);
        lv_buf[4] = (lv >= 10) ? ('0' + lv % 10) : '\0';
        lv_buf[5] = '\0';
        vg_draw_text(lv_buf, 20, 48, 1, 15);

        int seconds = game_ticks / 60; // 60 FPS
        int mins = seconds / 60;
        int secs = seconds % 60;
        char time_buf[16] = "TIME 00:00";
        time_buf[5] = '0' + (mins / 10);
        time_buf[6] = '0' + (mins % 10);
        time_buf[8] = '0' + (secs / 10);
        time_buf[9] = '0' + (secs % 10);
        vg_draw_text(time_buf, SCREEN_W - 90, 20, 1, 15);

        char rtc_buf[16] = "00/00/00 00:00";
        rtc_buf[0] = '0' + (current_time_info.day / 10);
        rtc_buf[1] = '0' + (current_time_info.day % 10);
        rtc_buf[3] = '0' + (current_time_info.month / 10);
        rtc_buf[4] = '0' + (current_time_info.month % 10);
        rtc_buf[6] = '0' + (current_time_info.year / 10);
        rtc_buf[7] = '0' + (current_time_info.year % 10);
        rtc_buf[9] = '0' + (current_time_info.hour / 10);
        rtc_buf[10] = '0' + (current_time_info.hour % 10);
        rtc_buf[12] = '0' + (current_time_info.minute / 10);
        rtc_buf[13] = '0' + (current_time_info.minute % 10);
        vg_draw_text(rtc_buf, SCREEN_W - 122, 40, 1, 15);

        if (player_is_dead(player)) {
          cur_state = STATE_DEFEATED;
        }

      } else if (cur_state == STATE_PAUSE) {
        sprite_draw_scaled(player->sprite, 40, 40);
        int selector_y = 200 + pause_option * 50;
        vg_draw_text(">", SCREEN_W / 2 - 250, selector_y, 2, 14);
        vg_draw_text("RESUME GAME", SCREEN_W / 2 - 200, 200, 2, 15);
        vg_draw_text("HOW TO PLAY", SCREEN_W / 2 - 200, 250, 2, 15);
        vg_draw_text("MAIN MENU", SCREEN_W / 2 - 200, 300, 2, 15);

      } else if (cur_state == STATE_DEFEATED) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 4);
        vg_draw_text("DEFEATED", SCREEN_W / 2 - 150, 280, 3, 15);
        vg_draw_text("PRESS ANY KEY", SCREEN_W / 2 - 160, 360, 2, 15);
        vg_draw_text("TO RETURN TO MENU", SCREEN_W / 2 - 200, 400, 2, 15);

        int seconds = game_ticks / 60;
        int mins = seconds / 60;
        int secs = seconds % 60;
        char time_buf[16] = "TIME 00:00";
        time_buf[5] = '0' + (mins / 10);
        time_buf[6] = '0' + (mins % 10);
        time_buf[8] = '0' + (secs / 10);
        time_buf[9] = '0' + (secs % 10);
        vg_draw_text(time_buf, SCREEN_W / 2 - 170, 200, 4, 15);

      } else if (cur_state == STATE_VICTORY) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 2);
        vg_draw_text("VICTORY", SCREEN_W / 2 - 120, 300, 3, 15);

      } else if (cur_state == STATE_HOW_TO_PLAY) {
        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 0);
        vg_draw_text("HOW TO PLAY", 270, 20, 3, 14);

        vg_draw_text("MOVEMENT", 50, 80, 2, 14);
        vg_draw_text("ARROW KEYS: MOVE CHARACTER", 50, 110, 1, 15);
        vg_draw_text("LEFT CLICK: MOVE TO POSITION", 50, 130, 1, 15);

        vg_draw_text("WEAPONS", 50, 170, 2, 14);
        vg_draw_text("MISSILE: AUTO-AIMS AT NEAREST ENEMY", 50, 200, 1, 15);
        vg_draw_text("AURA: DAMAGES ALL NEARBY ENEMIES", 50, 220, 1, 15);
        vg_draw_text("BLASTER: FIRES IN ALL DIRECTIONS", 50, 240, 1, 15);
        vg_draw_text("ZONE: PLACES A DAMAGING ZONE", 50, 260, 1, 15);

        vg_draw_text("LEVEL UP", 50, 300, 2, 14);
        vg_draw_text("KILL ENEMIES TO GAIN XP", 50, 330, 1, 15);
        vg_draw_text("CHOOSE A NEW WEAPON OR UPGRADE STATS", 50, 350, 1, 15);
        vg_draw_text("STATS: MAX HP +25  SPEED +1  DURABILITY +15", 50, 370, 1,
                     15);

        vg_draw_text("HP BOTTLE", 50, 410, 2, 14);
        vg_draw_text("RARE DROP FROM ENEMIES - RESTORES 20 HP", 50, 440, 1, 15);

        vg_draw_text("PAUSE: P OR ESC", 50, 470, 1, 8);
        vg_draw_text(">", 30, 500, 2, 14);
        if (previous_state == STATE_PAUSE)
          vg_draw_text("GO BACK", 50, 500, 2, 15);
        else
          vg_draw_text("MAIN MENU", 50, 500, 2, 15);
      }

      if (cur_state == STATE_GAME && is_moving_to_target) {
        vg_draw_rectangle(target_x - 2, target_y - 2, 5, 5, 14);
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
        } else if (scancode_byte == ENTER_BREAK_CODE) {
          if (menu_option == 0) {
            reset_game(player, enemies, &enemy_count, weapons, weapon_count);
            game_ticks = 0;
            key_up = false;
            key_down = false;
            key_left = false;
            key_right = false;
            cur_state = STATE_GAME;
          } else if (menu_option == 1) {
            previous_state = STATE_MENU;
            cur_state = STATE_HOW_TO_PLAY;
          } else if (menu_option == 2) {
            cur_state = STATE_EXIT;
          }
        }
        break;

      case STATE_GAME:
        cur_state = handle_game(scancode_byte, was_two_byte, player);
        if (!was_two_byte) {
          if (scancode_byte == 0x26)
            player_gain_xp(player, 50);
          if (scancode_byte == 0x25)
            player_take_damage_from(player, 20, player->sprite->x,
                                    player->sprite->y);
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
        } else if (scancode_byte == ENTER_BREAK_CODE) {
          if (pause_option == 0) {
            key_up = false;
            key_down = false;
            key_left = false;
            key_right = false;
            cur_state = STATE_GAME;
          } else if (pause_option == 1) {
            previous_state = STATE_PAUSE;
            cur_state = STATE_HOW_TO_PLAY;
          } else if (pause_option == 2) {
            cur_state = STATE_MENU;
          }
        } else if (scancode_byte == P_BREAK_CODE) {
          key_up = false;
          key_down = false;
          key_left = false;
          key_right = false;
          cur_state = STATE_GAME;
        }
        break;

      case STATE_DEFEATED:
        cur_state = handle_defeated(scancode_byte, was_two_byte);
        if (cur_state == STATE_MENU)
          player->hp = player->max_hp;
        break;

      case STATE_VICTORY:
        cur_state = handle_victory(scancode_byte, was_two_byte);
        break;

      case STATE_HOW_TO_PLAY:
        if (!was_two_byte && scancode_byte == ENTER_BREAK_CODE)
          cur_state = previous_state;
        break;

      case STATE_LEVEL_UP:
        if (was_two_byte) {
          if (scancode_byte == ARROW_UP_MAKE && lu_cursor > 0)
            lu_cursor--;
          else if (scancode_byte == ARROW_DOWN_MAKE && lu_cursor < 2)
            lu_cursor++;
        } else if (scancode_byte == ENTER_BREAK_CODE) {
          levelup_apply(&lu_state, lu_cursor, weapons, &weapon_count, player);
          lu_cursor = 0;
          key_up = false;
          key_down = false;
          key_left = false;
          key_right = false;
          cur_state = STATE_GAME;
        }
        break;

      default:
        break;
      }
      if (cur_state == STATE_GAME && player_is_dead(player))
        cur_state = STATE_DEFEATED;
    }

    if (msg.m_notify.interrupts & mouse_irq) {
      mouse_ih();

      if (error) {
        byteIndex = 0;
      } else {
        mouse_sync_bytes();
        if (byteIndex == 3) {
          byteIndex = 0;
          mouse_build_packet();

          if (!mouse_packet.x_ov && !mouse_packet.y_ov &&
              mouse_packet.delta_x > -100 && mouse_packet.delta_x < 100 &&
              mouse_packet.delta_y > -100 && mouse_packet.delta_y < 100) {

            mouse_x += mouse_packet.delta_x;
            mouse_y -= mouse_packet.delta_y;

            if (mouse_x < 0)
              mouse_x = 0;
            if (mouse_y < 0)
              mouse_y = 0;
            if (mouse_x >= SCREEN_W)
              mouse_x = SCREEN_W - 1;
            if (mouse_y >= SCREEN_H)
              mouse_y = SCREEN_H - 1;
          }

          if (mouse_packet.lb && !prev_lb && click_cooldown == 0) {
            target_x = mouse_x;
            target_y = mouse_y;
            is_moving_to_target = true;

            click_cooldown = 10;
          }

          prev_lb = mouse_packet.lb;
        }
      }
    }
  }

  for (int wi = 0; wi < weapon_count; wi++) {
    if (weapons[wi] == NULL)
      continue;
    if (weapons[wi]->type == WEAPON_AURA)
      aura_weapon_destroy(weapons[wi]);
    else
      missile_weapon_destroy(weapons[wi]);
  }

  bg_destroy();
  sprite_destroy(spr_heart_full);
  sprite_destroy(spr_heart_3_4);
  sprite_destroy(spr_heart_half);
  sprite_destroy(spr_heart_1_4);
  sprite_destroy(spr_heart_empty);

  pickup_cleanup();
  mouse_disable_data_reporting();
  mouse_unsubscribe_int();
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  rtc_disable_update_int();
  rtc_unsubscribe_int();
  ba_close();
  vg_exit();
  return 0;
}
