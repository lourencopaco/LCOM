#include "animation.h"
#include "graphic.h"
#include "keyboard.h"
#include "mage.h"
#include "square.h"
#include "state.h"
#include "player.h" 
#include <lcom/lcf.h>
#include <lcom/timer.h>

#define SCREEN_W 1024
#define SCREEN_H 768

extern bool move_up;
extern bool move_down;
extern bool move_left;
extern bool move_right;

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/proj/trace.txt");
  lcf_log_output("/home/lcom/labs/proj/output.txt");
  if (lcf_start(argc, argv)) return 1;
  lcf_cleanup();
  return 0;
}

int(proj_main_loop)(int argc, char *argv[]) {
  if (vg_init(0x105) == NULL) {
    printf("[ERRO] O vg_init falhou!\n");
    return 1;
  }

  uint8_t timer_bit, kbd_bit;
  if (timer_subscribe_int(&timer_bit) != 0) return 1;
  if (kbd_subscribe_int(&kbd_bit) != 0) return 1;
  
  uint8_t timer_irq = BIT(timer_bit);
  uint8_t kbd_irq = BIT(kbd_bit);

  Player *player = create_player((xpm_map_t)mage, (SCREEN_W - 50) / 2, (SCREEN_H - 50) / 2);
  sprite_t *sp_jack = sprite_create((xpm_map_t)hpotion_xpm, (SCREEN_W - 50) / 2, (SCREEN_H - 50) / 2, 0, 0);

  if (player == NULL || player->sprite == NULL || sp_jack == NULL) {
    vg_exit();
    printf("\n[ERRO] Falha ao criar as texturas!\n");
    return 1;
  }

  state_t cur_state = STATE_MENU;
  int ipc_status;
  message msg;

  vg_clear_buffer();
  vg_flush();

  while (cur_state != STATE_EXIT) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;
    if (!is_ipc_notify(ipc_status)) continue;
    if (_ENDPOINT_P(msg.m_source) != HARDWARE) continue;

    if (msg.m_notify.interrupts & timer_irq) {
      timer_int_handler();
      vg_clear_buffer(); 

      if (cur_state == STATE_GAME) {
        update_player_movement(player, move_up, move_down, move_left, move_right, SCREEN_W, SCREEN_H);
        update_player_iframes(player);

        if (player_is_dead(player)) {
          printf("\n===================================================\n");
          printf("                    GAME OVER!                     \n");
          printf(" O teu Mago sobreviveu ate ao Nivel %d com %d de XP\n", player->level, player->xp);
          printf("===================================================\n\n");
          
          cur_state = STATE_EXIT; 
        }
      }
      
      if (cur_state == STATE_GAME || cur_state == STATE_PAUSE) {
        sprite_draw(player->sprite); 
      }

      vg_flush();
    }

    if (msg.m_notify.interrupts & kbd_irq) {
      kbc_ih();
      if (!scancode_ready) continue;
      scancode_ready = false;
      bool was_two_byte = scancode_is_two_byte;
      scancode_is_two_byte = false;

      if (scancode_byte == 0x01 || scancode_byte == 0x81) { 
        cur_state = STATE_EXIT;
        continue;
      }

      if (scancode_byte == 0x39 || scancode_byte == 0x1c) {
        cur_state = STATE_GAME;
      }

      if (cur_state == STATE_GAME) {
        
        if (!was_two_byte && scancode_byte == 0x2E) { 
          sp_jack->x = player->sprite->x;
          sp_jack->y = player->sprite->y;
          
          sprite_t *temp = player->sprite;
          player->sprite = sp_jack;
          sp_jack = temp;
        }

        if (!was_two_byte && scancode_byte == 0x26) { 
          player_gain_xp(player, 50);
          printf("\n[TESTE] Ganhaste 50 XP!\n");
          printf(" -> Nivel: %d | XP: %d/%d\n", player->level, player->xp, player->xp_to_next_level);
          printf(" -> Vida: %d | Vel: %d | Dano Base: %d\n", player->max_hp, player->speed, player->base_damage);
          printf(" -> Defesa Mult: %.2f | Magia Tamanho: %.2f\n\n", player->defence_mult, player->attack_size);

          int def_percent = (int)(player->defence_mult * 100);
          int atk_percent = (int)(player->attack_size * 100);
          printf(" -> Defesa: %d%% do dano recebido | Magia Tamanho: %d%%\n\n", def_percent, atk_percent);
        }

        if (!was_two_byte && scancode_byte == 0x25) { 
          printf("[TESTE] ZOMBIE ATACA!\n");
          player_take_damage(player, 1); 
        }
      }

      switch (cur_state) {
        case STATE_MENU: cur_state = handle_menu(scancode_byte, was_two_byte, player->sprite); break;
        case STATE_GAME: cur_state = handle_game(scancode_byte, was_two_byte, player->sprite); break;
        case STATE_PAUSE: cur_state = handle_pause(scancode_byte, was_two_byte); break;
        default: break;
      }
    }
  }

  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  
  destroy_player(player);
  sprite_destroy(sp_jack);
  
  vg_exit();
  return 0;
}















