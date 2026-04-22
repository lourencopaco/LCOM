#include <lcom/lcf.h>
#include "mouse.h"
#include "ps2.h"

int mouse_hook_id = 2; 
uint8_t byte_index = 0;
uint8_t packet_bytes[3];
struct packet mouse_pkt;
bool packet_ready = false;

int (mouse_subscribe_int)(uint8_t *bit_no) {
    *bit_no = (uint8_t) mouse_hook_id;
    return sys_irqsetpolicy(MOUSE_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id);
}

int (mouse_unsubscribe_int)() {
    return sys_irqrmpolicy(&mouse_hook_id);
}

void (mouse_ih)() {
    uint8_t status, data;
    packet_ready = false;

    if (util_sys_inb(KBD_STAT_REG, &status) != 0) return;

    if ((status & KBD_OBF) != 0) {
        if (util_sys_inb(KBD_OUT_BUF, &data) != 0) return;

        if ((status & (KBD_PAR_ERR | KBD_TO_ERR)) != 0) return;

        if ((status & KBD_AUX) != 0) {
            if (byte_index == 0 && !(data & BIT(3))) return;
            packet_bytes[byte_index++] = data;
            if (byte_index == 3) {
                byte_index = 0;
                packet_ready = true;
            }
        }
    }
}

void (mouse_parse_packet)() {
    for (int i = 0; i < 3; i++) mouse_pkt.bytes[i] = packet_bytes[i];
    mouse_pkt.lb = packet_bytes[0] & BIT(0);
    mouse_pkt.rb = packet_bytes[0] & BIT(1);
    mouse_pkt.mb = packet_bytes[0] & BIT(2);
    mouse_pkt.x_ov = packet_bytes[0] & BIT(6);
    mouse_pkt.y_ov = packet_bytes[0] & BIT(7);
    mouse_pkt.delta_x = (packet_bytes[0] & BIT(4)) ? (packet_bytes[1] | 0xFF00) : packet_bytes[1];
    mouse_pkt.delta_y = (packet_bytes[0] & BIT(5)) ? (packet_bytes[2] | 0xFF00) : packet_bytes[2];
}

int (mouse_write_cmd)(uint8_t cmd) {
    uint8_t status, ack;
    int retries = 20;
    while (retries > 0) {
        util_sys_inb(KBD_STAT_REG, &status);
        if (!(status & KBD_IBF)) {
            sys_outb(KBD_CTRL_REG, 0xD4);
            sys_outb(KBD_IN_BUF, cmd);
            tickdelay(micros_to_ticks(20000));
            util_sys_inb(KBD_OUT_BUF, &ack);
            if (ack == 0xFA) return 0;
        }
        retries--;
        tickdelay(micros_to_ticks(20000));
    }
    return 1;
}



