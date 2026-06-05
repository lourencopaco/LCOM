#include <lcom/lcf.h>

#include "game_timer.h"
#include "ptero.h"
#include "scene.h"
#include "obstacle.h"
#include "game_state.h"
#include "screen_start.h"
#include "deque.h"
#include "vector.h"
#include "stack.h"
#include "day.h"
#include "sunset.h"
#include "night.h"
#include "../lab4/kbc.h"
#include "../lab3/keyboard.h"
#include "../lab4/mouse.h"
#include "../lab5/graphics.h"
#include "../lab5/videoCard.h"
#include <stdbool.h>
#include <math.h>

/* ---- Scancodes ---- */
#define SC_W_MAKE    0x11
#define SC_W_BREAK   0x91
#define SC_S_MAKE    0x1F
#define SC_S_BREAK   0x9F
#define SC_A_MAKE    0x1E
#define SC_A_BREAK   0x9E
#define SC_D_MAKE    0x20
#define SC_D_BREAK   0xA0
#define SC_ESC_MAKE  0x01

#define TIMER_FREQ 60
#define PTERO_V_SPEED 8

#define COL_WHITE 15
#define COL_GRAY  0
#define COL_RED   4

/* ---- Constantes de jogo ---- */


int vg_swap_buffers(void);

static void ptero_up(uint16_t *y) {
    if (*y >= PTERO_V_SPEED) *y -= PTERO_V_SPEED; else *y = 0;
}
static void ptero_down(uint16_t *y) {
    if (*y + PTERO_H + PTERO_V_SPEED <= SCREEN_H) *y += PTERO_V_SPEED;
    else *y = SCREEN_H - PTERO_H;
}

/* ---- Spawn: horizontal, diagonal e serpentina ---- */
static void spawn_obstacle(int max_on_screen) {
    deque_t *obs = scene_get_obstacles();
    if ((int)deque_size(obs) >= max_on_screen) return;

    obstacle_t o;
    int speed      = scene_get_speed();
    int type       = rand() % 3;
    int from_right = rand() % 2;
    int start_x    = from_right ? SCREEN_W : -OBSTACLE_WEIGHT;
    int dx         = from_right ? -speed : speed;

    if (type == 0) {
        /* Horizontal: atravessa o ecrã sem componente vertical */
        obstacle_init(&o, start_x,
            rand() % (SCREEN_H - OBSTACLE_HEIGHT),
            OBSTACLE_WEIGHT, OBSTACLE_HEIGHT, speed);
        o.type = OBSTACLE_HORIZONTAL;
        o.dx   = dx;
        o.dy   = 0;

    } else if (type == 1) {
        /* Diagonal: entra pelo lado, desce em diagonal enquanto atravessa */
        int dir_y = (rand() % 2) ? speed : -speed; /* desce ou sobe */
        int start_y = (dir_y > 0)
            ? rand() % (SCREEN_H / 2)               /* entra na metade de cima */
            : SCREEN_H / 2 + rand() % (SCREEN_H / 2 - OBSTACLE_HEIGHT); /* metade de baixo */
        obstacle_init(&o, start_x, start_y,
            OBSTACLE_WEIGHT, OBSTACLE_HEIGHT, speed);
        o.type = OBSTACLE_DIAGONAL;
        o.dx   = dx;
        o.dy   = dir_y;

    } else {
        /* Serpentina: entra pelo lado, zigzagueia verticalmente enquanto atravessa.
           dy inverte a cada 20 ticks (obstacle_update) */
        obstacle_init(&o, start_x,
            rand() % (SCREEN_H - OBSTACLE_HEIGHT),
            OBSTACLE_WEIGHT, OBSTACLE_HEIGHT, speed);
        o.type       = OBSTACLE_SERPENTINE;
        o.dx         = dx;
        o.dy         = (rand() % 2) ? speed / 2 + 1 : -(speed / 2 + 1);
        o.serp_timer = 0;
    }

    deque_push_back(obs, &o);
}

/* ---- Mover + remover obstáculos que saíram ---- */
static void update_obstacles(void) {
    deque_t *obs = scene_get_obstacles();
    deque_t  updated;
    deque_init(&updated, sizeof(obstacle_t));

    for (int i = 0; i < (int)deque_size(obs); i++) {
        obstacle_t *o = (obstacle_t *)deque_get(obs, i);
        obstacle_update(o);
        if (!obstacle_is_offscreen(o, SCREEN_H))
            deque_push_back(&updated, o);
    }

    deque_free(obs);
    *obs = updated;
}

/* ---- Colisão de um ptero com todos os obstáculos ---- */
static bool check_collision(uint16_t px, uint16_t py) {
    deque_t *obs = scene_get_obstacles();
    for (int i = 0; i < (int)deque_size(obs); i++) {
        obstacle_t *o = (obstacle_t *)deque_get(obs, i);
        if (obstacle_collides(px, py, PTERO_W, PTERO_H,
                              o->x, o->y, o->w, o->h))
            return true;
    }
    return false;
}

/* ================================================================ */
int main(int argc, char *argv[]) {
    lcf_set_language("EN-US");
    lcf_trace_calls("/home/lcom/labs/projeto_final/trace.txt");
    lcf_log_output("/home/lcom/labs/projeto_final/output.txt");
    if (lcf_start(argc, argv)) return 1;
    lcf_cleanup();
    return 0;
}

int(proj_main_loop)(int argc, char *argv[]) {
    (void)argc; (void)argv;

    settings_init();   // defaults: cor, fundo, volume

    xpm_image_t day_img;
    uint8_t *day_map = xpm_load(day_xpm, XPM_INDEXED, &day_img);
    if (!day_map) return 1;




    /* ================================================================
     * Seleção de modo ANTES de entrar em modo gráfico
     * (getchar funciona em modo texto; após vg_init o terminal fica oculto)
     * ================================================================ */

    bool multiplayer = false;

    /* ---- Vídeo ---- */
    if (vg_init(0x105) == NULL) return 1;

    /* garantir que KBC/rato estão operacionais para o menu */
    kbc_enable_keyboard_interrupts();
    kbc_enable_mouse_interrupts();
    mouse_set_stream_mode();
    mouse_enable_data_reporting();
    mouse_reset_packet_state();

    /* ---- Subscrever interrupções ANTES do menu ---- */
    uint8_t bit_timer, bit_kbd, bit_mouse;

    if (timer_subscribe_int(&bit_timer) != 0) {
        vg_exit(); return 1;
    }
    if (kbc_subscribe_int(&bit_kbd) != 0) {
        timer_unsubscribe_int();
        vg_exit(); return 1;
    }
    if (mouse_subscribe_int(&bit_mouse) != 0) {
        kbc_unsubscribe_int();
        timer_unsubscribe_int();
        vg_exit(); return 1;
    }

    uint32_t timer_irq = BIT(bit_timer);
    uint32_t kbd_irq   = BIT(bit_kbd);
    uint32_t mouse_irq = BIT(bit_mouse);

    keyboard_reset_scancode_state();
    
    /* ---- Chamar ecrã de start ---- */
    game_state_t st = screen_start_run(day_img, day_map, timer_irq, mouse_irq, kbd_irq);

    if (st == STATE_NONE) {
        timer_unsubscribe_int();
        mouse_disable_data_reporting();
        mouse_unsubscribe_int();
        kbc_unsubscribe_int();
        vg_exit();
        return 0;   // saiu com ESC
    }

    if (st == STATE_MP_LOBBY)
        multiplayer = true;
    else
        multiplayer = false;


    if (timer_set_frequency(0, TIMER_FREQ) != 0) {
        vg_exit(); return 1;
    }

    if (scene_init() != 0) {
        vg_exit(); return 1;
    }

    /* ================================================================
     * Posições iniciais
     * Multiplayer: P1 à esquerda, P2 à direita, oscilam e cruzam-se
     * Single:      P1 no centro horizontal, fixo horizontalmente
     * ================================================================ */
    /* Mesma ordenada (y) inicial; x diferente em multiplayer */
    uint16_t start_y = (SCREEN_H - PTERO_H) / 2;

    uint16_t p1x = SCREEN_W / 2 - PTERO_W / 2;
    uint16_t p1y = start_y;

    uint16_t p2x = SCREEN_W / 2 - PTERO_W / 2;
    uint16_t p2y = start_y;

    /* Flags de movimento vertical P1 */
    bool p1_up   = false;
    bool p1_down = false;



    game_state_t state      = STATE_PLAYING;
    uint32_t     score      = 0;
    uint32_t     high_score = 0;
    bool         p1_dead    = false;
    bool         p2_dead    = false;

    /* ---- Desenho inicial ---- */
    draw_background_from_settings();
    draw_pterodactyl_p1(p1x, p1y);
    if (multiplayer) draw_pterodactyl_p2(p2x, p2y);
    vg_swap_buffers();

    /* ================================================================
     * Game loop
     * ================================================================ */
    int ipc_status;
    message msg;

    while (state != STATE_GAMEOVER) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;
        if (!is_ipc_notify(ipc_status))               continue;

        switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:

            /* ---- Timer: lógica + render ---- */
            if (msg.m_notify.interrupts & timer_irq) {
                my_timer_int_handler();

                score = timer_get_seconds();

                /* Dificuldade progressiva */
                if (timer_increase_speed()) {
                    int spd = scene_get_speed();
                    if (spd < 10) scene_set_speed(spd + 1);
                }

                int max_obs;
                if      (score < 15) max_obs = 1;
                else if (score < 30) max_obs = 2;
                else                 max_obs = 3;

                /* 1. P1 move-se verticalmente (W/S) */
                if (p1_up)   ptero_up(&p1y);
                if (p1_down) ptero_down(&p1y);

                /* 2. Animação horizontal dos pteros no multiplayer */
                static int anim = 0;
                anim++;

                if (multiplayer) {
                    int amplitude = 220;
                    float speed = 0.02f;

                    p1x = SCREEN_W/2 - PTERO_W/2 + (int)(amplitude * sin(anim * speed));
                    p2x = SCREEN_W/2 - PTERO_W/2 - (int)(amplitude * sin(anim * speed));
                }

                /* 3. Spawn + actualizar obstáculos */
                if (timer_spawn_obstacle()) spawn_obstacle(max_obs);
                update_obstacles();

                /* 4. Colisões */
                if (!p1_dead && check_collision(p1x, p1y)) {
                    if (score > high_score) high_score = score;
                    p1_dead = true;
                    state   = STATE_GAMEOVER;   // usa o teu enum aqui
                }
                if (multiplayer && !p2_dead && check_collision(p2x, p2y)) {
                    if (score > high_score) high_score = score;
                    p2_dead = true;
                    state   = STATE_GAMEOVER;
                }

                /* 5. Desenho com double buffering */
                draw_background_from_settings();
                draw_obstacles();
                draw_pterodactyl_p1(p1x, p1y);
                if (multiplayer) draw_pterodactyl_p2(p2x, p2y);

                char buf[32];
                sprintf(buf, "SCORE: %u", score);
                vg_draw_text(10, 10, buf, COL_WHITE);

                sprintf(buf, "HIGH: %u", high_score);
                vg_draw_text(10, 30, buf, COL_WHITE);

                vg_swap_buffers();
            }



            /* ---- Teclado: P1 com WASD, ESC sai ---- */
            if (msg.m_notify.interrupts & kbd_irq) {
                bool byte_received = false;
                bool scancode_ready;

                do {
                    byte_received  = false;
                    scancode_ready = keyboard_read_scancode_interrupt(&byte_received);
                    if (!scancode_ready) continue;

                    uint8_t  size = keyboard_get_scancode_size();
                    uint8_t *sc   = keyboard_get_scancode();

                    if (size != 1) continue;

                    switch (sc[0]) {
                        case SC_W_MAKE:   p1_up   = true;  break;
                        case SC_W_BREAK:  p1_up   = false; break;
                        case SC_S_MAKE:   p1_down = true;  break;
                        case SC_S_BREAK:  p1_down = false; break;
                        case SC_ESC_MAKE: state = STATE_GAMEOVER; break;
                        default: break;
                    }
                } while (byte_received);
            }

            /* ---- Rato ---- */
            if (msg.m_notify.interrupts & mouse_irq) {
                mouse_ih();

                /* Sempre drenar o pacote quando pronto — mantém o assembler
                   de 3 bytes sincronizado mesmo em single player */
                if (mouse_has_packet()) {
                    struct packet pkt;
                    mouse_get_packet(&pkt);

                    /* P2 só se move verticalmente com o rato.
                       Multiplicador 2 para movimentos mais responsivos;
                       ignorar overflow (saltos erráticos ao largar). */
                    if (multiplayer && !p2_dead && !pkt.x_ov && !pkt.y_ov) {
                        int dy = pkt.delta_y;
                        if (dy >  6) dy =  6;  /* cap: evita disparar */
                        if (dy < -6) dy = -6;
                        int ny = (int)p2y - dy;
                        if (ny < 0) ny = 0;
                        if (ny > SCREEN_H - PTERO_H) ny = SCREEN_H - PTERO_H;
                        p2y = (uint16_t)ny;
                    }
                }
            }

            break;
        }
    }

    /* ---- Limpeza ---- */
    timer_unsubscribe_int();
    mouse_disable_data_reporting();
    mouse_unsubscribe_int();
    kbc_unsubscribe_int();
    scene_cleanup();

    /* ---- Ecrã de fim de jogo ---- */
    char buf[64];

    draw_background_from_settings();

    /* Mensagem principal */
    if (multiplayer) {
        if (p1_dead && !p2_dead)
            vg_draw_text(SCREEN_W/2 - 80, SCREEN_H/2 - 40, "PLAYER 2 WINS!", 0xFFFFFF);
        else if (p2_dead && !p1_dead)
            vg_draw_text(SCREEN_W/2 - 80, SCREEN_H/2 - 40, "PLAYER 1 WINS!", 0xFFFFFF);
        else
            vg_draw_text(SCREEN_W/2 - 60, SCREEN_H/2 - 40, "GAME OVER", 0xFFFFFF);
    } else {
        vg_draw_text(SCREEN_W/2 - 60, SCREEN_H/2 - 40, "GAME OVER", 0xFFFFFF);
    }

    /* Score */
    sprintf(buf, "SCORE: %u", score);
    vg_draw_text(SCREEN_W/2 - 50, SCREEN_H/2, buf, 0xFFFFFF);

    /* High score */
    sprintf(buf, "HIGH: %u", high_score);
    vg_draw_text(SCREEN_W/2 - 50, SCREEN_H/2 + 20, buf, 0xFFFFFF);

    /* Swap final */
    vg_swap_buffers();

    /* Pausa para o jogador ver */
    tickdelay(micros_to_ticks(1500000));

    return vg_exit();
}
