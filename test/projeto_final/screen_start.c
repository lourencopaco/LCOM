#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>

#include "screen_start.h"
#include "../lab5/graphics.h"
#include "../lab4/mouse.h"
#include "../lab4/kbc.h"
#include "../lab3/keyboard.h"
#include "font.h"
#include "game_state.h"
#include "rtc.h"

#define BTN_W 200
#define BTN_H 40

#define COL_WHITE 15
#define COL_GRAY  0
#define COL_RED   4

int vg_swap_buffers(void);

static bool inside(int mx, int my, int x, int y, int w, int h) {
    return (mx >= x && mx <= x+w && my >= y && my <= y+h);
}

game_state_t screen_start_run(xpm_image_t bg_img, uint8_t *bg_map, uint32_t irq_timer, uint32_t irq_mouse, uint32_t irq_kbd) {

    int ipc_status;
    message msg;

    int mx = 400, my = 300;
    bool running = true;

    while (running) {

        /* Botões */
        int bx = 300;
        int by1 = 220;
        int by2 = 280;
        int by4 = 400;

        /* Tenta receber mensagem, mas NÃO bloqueia o loop */
        if (driver_receive(ANY, &msg, &ipc_status) == 0) {
            if (is_ipc_notify(ipc_status)) {
                switch (_ENDPOINT_P(msg.m_source)) {

                case HARDWARE:

                    if (msg.m_notify.interrupts & irq_mouse) {
                        mouse_ih();
                        while (mouse_has_packet()) {
                            struct packet pkt;
                            mouse_get_packet(&pkt);

                            mx += pkt.delta_x;
                            my -= pkt.delta_y;

                            if (mx < 0) mx = 0;
                            if (my < 0) my = 0;
                            if (mx > 790) mx = 790;
                            if (my > 590) my = 590;

                            if (pkt.lb) {
                                if (inside(mx, my, bx, by1, BTN_W, BTN_H)) return STATE_PLAYING;
                                if (inside(mx, my, bx, by2, BTN_W, BTN_H)) return STATE_MP_LOBBY;
                                if (inside(mx, my, bx, by4, BTN_W, BTN_H)) return STATE_NONE;
                            }
                        }
                    }

                    if (msg.m_notify.interrupts & irq_kbd) {
                        kbc_ih();
                        if (kbc_has_data()) {
                            uint8_t sc = kbc_get_data();
                            if (sc == 0x01) return STATE_NONE;
                        }
                    }

                    break;
                }
            }
        }

        /* DESENHO SEMPRE, MESMO SEM INTERRUPÇÕES */
        vg_blit_sprite(0, 0, bg_img.width, bg_img.height, bg_map, 0);

        vg_draw_text(330, 150, "PTERODACTYL RACE", COL_GRAY);

        /* RTC */
        rtc_time_t t;
        rtc_read(&t);
        char buf[32];

        sprintf(buf, "%02u:%02u:%02u", t.hours, t.minutes, t.seconds);
        vg_draw_text(10, 10, buf, COL_WHITE);

        sprintf(buf, "%02u/%02u/%04u", t.day, t.month, t.year);
        vg_draw_text(10, 25, buf, COL_WHITE);


        vg_draw_rectangle(bx, by1, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx+20, by1+12, "START GAME", COL_WHITE);

        vg_draw_rectangle(bx, by2, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx+20, by2+12, "MULTIPLAYER", COL_WHITE);

        vg_draw_rectangle(bx, by4, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx+20, by4+12, "EXIT", COL_WHITE);

        vg_draw_rectangle(mx, my, 10, 10, COL_RED);

        /* Forçar redraw completo no menu */
        vg_mark_all_dirty();

        vg_swap_buffers();
    }


    return STATE_NONE;
}
