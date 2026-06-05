#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>

#include "screen_settings.h"
#include "../lab5/graphics.h"
#include "../lab4/mouse.h"
#include "../lab4/kbc.h"
#include "../lab3/keyboard.h"
#include "font.h"
#include "game_state.h"

#define BTN_W 200
#define BTN_H 40

#define COL_WHITE 15
#define COL_GRAY  7
#define COL_RED   4

static bool inside(int mx, int my, int x, int y, int w, int h) {
    return (mx >= x && mx <= x+w && my >= y && my <= y+h);
}

game_state_t screen_settings_run(uint32_t irq_mouse, uint32_t irq_kbd) {

    int ipc_status;
    message msg;

    int mx = 400, my = 300;
    bool running = true;

    while (running) {

        int bx1 = 300, by1 = 200;
        int bx2 = 300, by2 = 260;
        int bx3 = 300, by3 = 320;

        if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;
        
        if (!is_ipc_notify(ipc_status)) continue;

        switch (_ENDPOINT_P(msg.m_source)) {

        case HARDWARE:

            if (msg.m_notify.interrupts & irq_mouse) {
                mouse_ih();

                if (mouse_has_packet()) {
                    struct packet pkt;
                    mouse_get_packet(&pkt);

                    if (!pkt.x_ov && !pkt.y_ov) {
                        mx += pkt.delta_x * 3;
                        my -= pkt.delta_y * 3;
                    }

                    if (mx < 0) mx = 0;
                    if (my < 0) my = 0;
                    if (mx > 790) mx = 790;
                    if (my > 590) my = 590;

                    if (pkt.lb) {
                        if (inside(mx, my, bx1, by1, BTN_W, BTN_H)) {
                            settings_cycle_color();
                        }
                        if (inside(mx, my, bx2, by2, BTN_W, BTN_H)) {
                            settings_cycle_background();
                        }
                        if (inside(mx, my, bx3, by3, BTN_W, BTN_H)) {
                            running = false;
                            return STATE_START;
                        }
                    }
                }
            }

            if (msg.m_notify.interrupts & irq_kbd) {
                kbc_ih();
                if (kbc_has_data()) {
                    uint8_t sc = kbc_get_data();
                    if (sc == 0x01) { // ESC
                        running = false;
                        return STATE_START;
                    }
                }
            }

            break;
        }

        vg_draw_rectangle(0, 0, 800, 600, COL_GRAY);

        vg_draw_text(300, 100, "SETTINGS", COL_WHITE);

        vg_draw_rectangle(bx1, by1, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx1+20, by1+12, "COLOR", COL_WHITE);

        vg_draw_rectangle(bx2, by2, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx2+20, by2+12, "BACKGROUND", COL_WHITE);

        vg_draw_rectangle(bx3, by3, BTN_W, BTN_H, COL_GRAY);
        vg_draw_text(bx3+20, by3+12, "BACK", COL_WHITE);

        vg_draw_rectangle(mx, my, 10, 10, COL_RED);

        vg_perform_swap();
    }

    return STATE_START;
}
