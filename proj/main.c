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

/* ------------------------------------------------------------------ */
/* Sistema de spawn de inimigos                                        */
/* ------------------------------------------------------------------ */

/* Intervalo inicial entre spawns: 5 segundos a 60 Hz = 300 ticks.    */
/* A cada SPAWN_ACCEL_EVERY ticks de jogo, o intervalo diminui         */
/* SPAWN_ACCEL_STEP ticks, até ao mínimo de SPAWN_INTERVAL_MIN.       */
#define SPAWN_INTERVAL_START  300
#define SPAWN_INTERVAL_MIN     60   /* 1 segundo mínimo entre spawns  */
#define SPAWN_ACCEL_EVERY    1800   /* a cada 30 s o spawn acelera    */
#define SPAWN_ACCEL_STEP       20

/* Dificuldade dos inimigos: a cada ENEMY_SCALE_EVERY ticks de jogo   */
/* os stats dos inimigos aumentam ENEMY_HP_BONUS HP e ENEMY_ATK_BONUS  */
/* de ataque.                                                          */
#define ENEMY_SCALE_EVERY    1800
#define ENEMY_HP_BONUS        25
#define ENEMY_ATK_BONUS        3

static int spawn_interval  = SPAWN_INTERVAL_START;
static int spawn_timer     = 0;   /* ticks desde o último spawn       */
static int game_ticks      = 0;   /* ticks totais dentro de STATE_GAME */
static int enemy_hp_bonus  = 0;
static int enemy_atk_bonus = 0;

/* Escolhe uma posição de spawn nas bordas do ecrã */
static void spawn_position(int *out_x, int *out_y) {
  /* usa timer_counter como semente simples */
  int side = timer_counter % 4;
  switch (side) {
    case 0: *out_x = timer_counter % SCREEN_W; *out_y = 0;            break;
    case 1: *out_x = timer_counter % SCREEN_W; *out_y = SCREEN_H - 32; break;
    case 2: *out_x = 0;            *out_y = timer_counter % SCREEN_H; break;
    default:*out_x = SCREEN_W - 32;*out_y = timer_counter % SCREEN_H; break;
  }
}

/* Procura o primeiro slot livre no array e cria um inimigo */
static void try_spawn_enemy(Enemy **enemies, int *count) {
  if (*count >= MAX_ENEMIES) return;

  /* Primeiro tenta preencher um slot NULL existente */
  int slot = -1;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i] == NULL) { slot = i; break; }
  }
  if (slot == -1) return;  /* array completamente cheio */

  int sx, sy;
  spawn_position(&sx, &sy);

  Enemy *e = create_enemy((xpm_map_t)mage2, sx, sy);
  if (e == NULL) return;

  /* Aplica bónus de dificuldade acumulado */
  e->max_hp += enemy_hp_bonus;
  e->hp      = e->max_hp;
  e->attack += enemy_atk_bonus;

  enemies[slot] = e;

  /* Atualiza count apenas se o slot era >= count anterior */
  if (slot >= *count) *count = slot + 1;
}

/* Limpa e destrói todos os inimigos — usado no reset do jogo */
static void clear_all_enemies(Enemy **enemies, int *count) {
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i] != NULL) {
      destroy_enemy(enemies[i]);
      enemies[i] = NULL;
    }
  }
  *count = 0;
}

/* Repõe o estado de jogo para começar do início */
static void reset_game(Player *player, Enemy **enemies, int *count,
                       Weapon **weapons, int weapon_count) {
  /* Reset do jogador */
  player->hp    = player->max_hp;
  player->xp    = 0;
  player->level = 1;
  player->xp_to_next_level = 50;
  player->magic_power = 10;
  player->speed = 10;
  player->sprite->x = (SCREEN_W - 32) / 2;
  player->sprite->y = (SCREEN_H - 32) / 2;

  /* Limpa inimigos */
  clear_all_enemies(enemies, count);

  /* Reset das variáveis de spawn e dificuldade */
  spawn_interval  = SPAWN_INTERVAL_START;
  spawn_timer     = 0;
  game_ticks      = 0;
  enemy_hp_bonus  = 0;
  enemy_atk_bonus = 0;

  /* Limpa projéteis das armas */
  for (int wi = 0; wi < weapon_count; wi++) {
    if (weapons[wi] == NULL) continue;
    MissileData *md = (MissileData *)weapons[wi]->data;
    if (md != NULL) {
      for (int i = 0; i < MAX_PROJECTILES; i++)
        md->pool[i].active = false;
      md->cooldown_cur = md->cooldown_max;
    }
  }

  /* Spawna o primeiro inimigo imediatamente */
  try_spawn_enemy(enemies, count);
}

/* ------------------------------------------------------------------ */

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

  int menu_option   = 0;
  int pause_option  = 0;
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
  uint8_t kbd_irq   = BIT(kbd_bit);

  /* ---- Criação dos objetos ---- */
  Player *player = create_player((xpm_map_t)mage2,
                                 (SCREEN_W - 32) / 2,
                                 (SCREEN_H - 32) / 2);
  if (player == NULL) {
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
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
    kbd_unsubscribe_int();
    timer_unsubscribe_int();
    vg_exit();
    return 1;
  }
  weapon_count++;

  /* ---- Loop principal ---- */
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

    /* ---- Interrupção do timer ---- */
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
        vg_draw_text(">",           SCREEN_W / 2 - 250, selector_y, 2, 14);
        vg_draw_text("START GAME",  SCREEN_W / 2 - 200, 200,        2, 15);
        vg_draw_text("HOW TO PLAY", SCREEN_W / 2 - 200, 250,        2, 15);
        vg_draw_text("QUIT",        SCREEN_W / 2 - 200, 300,        2, 15);

      } else if (cur_state == STATE_GAME) {

        /* -- Contagem de tempo de jogo e escalada de dificuldade -- */
        game_ticks++;

        /* Acelera o intervalo de spawn a cada SPAWN_ACCEL_EVERY ticks */
        if (game_ticks % SPAWN_ACCEL_EVERY == 0) {
          spawn_interval -= SPAWN_ACCEL_STEP;
          if (spawn_interval < SPAWN_INTERVAL_MIN)
            spawn_interval = SPAWN_INTERVAL_MIN;
        }

        /* Aumenta os stats dos inimigos futuros a cada ENEMY_SCALE_EVERY ticks */
        if (game_ticks % ENEMY_SCALE_EVERY == 0) {
          enemy_hp_bonus  += ENEMY_HP_BONUS;
          enemy_atk_bonus += ENEMY_ATK_BONUS;
        }

        /* -- Spawn automático -- */
        spawn_timer++;
        if (spawn_timer >= spawn_interval) {
          spawn_timer = 0;
          try_spawn_enemy(enemies, &enemy_count);
        }

        /* -- Movimentação do jogador -- */
        update_player_movement(player, key_up, key_down, key_left, key_right,
                               SCREEN_W, SCREEN_H);
        sprite_draw(player->sprite);

        int px = player->sprite->x + player->sprite->img.width  / 2;
        int py = player->sprite->y + player->sprite->img.height / 2;

        /* -- Atualização dos inimigos -- */
        for (int ei = 0; ei < enemy_count; ei++) {
          if (enemies[ei] == NULL)
            continue;

          if (enemy_is_dead(enemies[ei])) {
            /* Dá XP ao jogador e remove o inimigo */
            player_gain_xp(player, enemies[ei]->xp_reward);
            destroy_enemy(enemies[ei]);
            enemies[ei] = NULL;
            continue;
          }

          update_enemy_movement(enemies[ei], px, py, SCREEN_W, SCREEN_H);
          sprite_draw(enemies[ei]->sprite);

          if (enemy_collides_with_player(enemies[ei], player->sprite)) {
            if (timer_counter % 30 == 0)
              player_take_damage(player, enemies[ei]->attack);
          }
        }

        /* -- Atualização das armas -- */
        for (int wi = 0; wi < weapon_count; wi++) {
          weapon_update(weapons[wi], player, enemies, enemy_count,
                        SCREEN_W, SCREEN_H);
          weapon_draw(weapons[wi]);
        }

        /* -- HUD básico -- */
        {
          char buf[32];

          /* Barra de HP (fundo cinzento + fill vermelho) */
          vg_draw_rectangle(20, 20, 150, 12, 8);
          int hp_fill = (player->hp * 150) / player->max_hp;
          vg_draw_rectangle(20, 20, hp_fill, 12, 4);
          vg_draw_text("HP", 174, 18, 1, 15);

          /* Barra de XP (fundo cinzento + fill amarelo) */
          vg_draw_rectangle(20, 36, 150, 8, 8);
          int xp_fill = (player->xp * 150) / player->xp_to_next_level;
          vg_draw_rectangle(20, 36, xp_fill, 8, 14);
          vg_draw_text("XP", 174, 34, 1, 15);

          /* Nível */
          buf[0] = 'L'; buf[1] = 'V'; buf[2] = ' ';
          int lv = player->level;
          buf[3] = (lv >= 10) ? ('0' + lv / 10) : '0' + lv;
          buf[4] = (lv >= 10) ? ('0' + lv % 10) : '\0';
          buf[5] = '\0';
          vg_draw_text(buf, 20, 48, 1, 15);
        }

      } else if (cur_state == STATE_PAUSE) {

        sprite_draw(player->sprite);

        int selector_y = 200 + pause_option * 50;
        vg_draw_text(">",            SCREEN_W / 2 - 250, selector_y, 2, 14);
        vg_draw_text("RESUME GAME",  SCREEN_W / 2 - 200, 200,        2, 15);
        vg_draw_text("HOW TO PLAY",  SCREEN_W / 2 - 200, 250,        2, 15);
        vg_draw_text("MAIN MENU",    SCREEN_W / 2 - 200, 300,        2, 15);

      } else if (cur_state == STATE_DEFEATED) {

        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 4);
        vg_draw_text("DEFEATED",        SCREEN_W / 2 - 150, 280, 3, 15);
        vg_draw_text("PRESS ANY KEY",   SCREEN_W / 2 - 160, 360, 2, 15);
        vg_draw_text("TO RETURN TO MENU", SCREEN_W / 2 - 200, 400, 2, 15);

      } else if (cur_state == STATE_VICTORY) {

        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 2);
        vg_draw_text("VICTORY", SCREEN_W / 2 - 120, 300, 3, 15);

      } else if (cur_state == STATE_HOW_TO_PLAY) {

        vg_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, 0);
        vg_draw_text("HOW TO PLAY",      270, 20,  3, 14);
        vg_draw_text("MOVE: ARROW KEYS",  50, 100, 2, 15);
        vg_draw_text("PAUSE: P OR ESC",   50, 150, 2, 15);
        vg_draw_text(">", 30, 200, 2, 14);
        if (previous_state == STATE_PAUSE)
          vg_draw_text("GO BACK",   50, 200, 2, 15);
        else
          vg_draw_text("MAIN MENU", 50, 200, 2, 15);

      }

      vg_flush();
    }

    /* ---- Interrupção do teclado ---- */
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
            if (menu_option > 0) menu_option--;
          } else if (scancode_byte == ARROW_DOWN_MAKE) {
            if (menu_option < 2) menu_option++;
          }
        } else {
          if (scancode_byte == ENTER_BREAK_CODE) {
            if (menu_option == 0) {
              /* Reinicia o estado de jogo ANTES de entrar */
              reset_game(player, enemies, &enemy_count,
                         weapons, weapon_count);
              cur_state = STATE_GAME;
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
        /* Teclas de debug (manter ou remover conforme necessário) */
        if (!was_two_byte) {
          if (scancode_byte == 0x26) player_gain_xp(player, 50);
          if (scancode_byte == 0x25) player_take_damage(player, 20);
        }
        break;

      case STATE_PAUSE:
        if (was_two_byte) {
          if (scancode_byte == ARROW_UP_MAKE) {
            if (pause_option > 0) pause_option--;
          } else if (scancode_byte == ARROW_DOWN_MAKE) {
            if (pause_option < 2) pause_option++;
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
        /* handle_defeated devolve STATE_MENU com qualquer tecla não-E0 */
        break;

      case STATE_VICTORY:
        cur_state = handle_victory(scancode_byte, was_two_byte);
        break;

      case STATE_HOW_TO_PLAY:
        if (!was_two_byte && scancode_byte == ENTER_BREAK_CODE)
          cur_state = previous_state;
        break;

      default:
        break;
      }

      /* Verifica morte do jogador */
      if (cur_state == STATE_GAME && player_is_dead(player))
        cur_state = STATE_DEFEATED;
    }
  }

  /* ---- Limpeza final ---- */
  for (int wi = 0; wi < weapon_count; wi++)
    missile_weapon_destroy(weapons[wi]);
  destroy_player(player);
  clear_all_enemies(enemies, &enemy_count);
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  ba_close();
  vg_exit();
  return 0;
}
