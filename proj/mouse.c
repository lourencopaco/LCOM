#include <lcom/lcf.h>

#include <stdint.h>
#include "mouse.h"

static int hook_id = 2;
bool error = false;
int byteIndex = 0;
uint8_t byte_read = 0;
uint8_t array[3];

struct packet mouse_packet; 

int mouse_subscribe_int(uint8_t *bit_no) {
    *bit_no = hook_id;
    return sys_irqsetpolicy(KBC_IRQ12, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id);
}

int (mouse_unsubscribe_int)() {
    return sys_irqrmpolicy(&hook_id);
}

int (kbc_issue_cmd)(uint8_t cmd) {
    uint8_t status;
    for (int i = 0; i < 3; i++) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (!(status & KBC_ST_IBF)) {
            return sys_outb(KBC_CMD_REG, cmd);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

static int (kbc_read_response)(uint8_t *data) {
    uint8_t status;
    for (int i = 0; i < 3; i++) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (status & KBC_OBF) {
            return util_sys_inb(KBC_OUT_BUF, data);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

static int (kbc_write_arg)(uint8_t arg) {
    uint8_t status;
    for (int i = 0; i < 3; i++) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (!(status & KBC_ST_IBF)) {
            return sys_outb(KBC_IN_BUF, arg);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

static int write_to_mouse(uint8_t cmd) {
    uint8_t ack;
    if (kbc_issue_cmd(0xD4) != 0) return 1;
    if (kbc_write_arg(cmd) != 0) return 1;
    if (kbc_read_response(&ack) != 0) return 1;
    if (ack != 0xFA) return 1;
    return 0;
}

int mouse_disable_data_reporting() { return write_to_mouse(0xF5); }

void (mouse_ih)() {
    uint8_t status;
    uint8_t data;

    if (util_sys_inb(KBC_ST_REG, &status) != 0) {
        error = true;
        return;
    }

    if (!(status & KBC_OBF)) {
        error = true;
        return;
    }

    if (util_sys_inb(KBC_OUT_BUF, &data) != 0) {
        error = true;
        return;
    }

    if (!(status & KBC_MOUSE_DATA)) {
        error = true;
        return;
    }

    if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) {
        error = true;
        return;
    }

    byte_read = data;
    error = false;
}


int mouse_enable_data_reporting_custom() { 
    return write_to_mouse(0xF4); 
}

void mouse_sync_bytes() {
    if (byteIndex == 0 && (byte_read & BIT(3))) {
        array[byteIndex] = byte_read;
        byteIndex++;
    }
    else if (byteIndex > 0) {
        array[byteIndex] = byte_read;
        byteIndex++;
    }
}

void mouse_build_packet() {
    for (int i = 0; i < 3; i++) {
        mouse_packet.bytes[i] = array[i];
    }
    
    mouse_packet.lb = array[0] & BIT(0);
    mouse_packet.rb = array[0] & BIT(1);
    mouse_packet.mb = array[0] & BIT(2);
    
    mouse_packet.delta_x = (array[0] & BIT(4)) ? (0xFF00 | array[1]) : array[1];
    mouse_packet.delta_y = (array[0] & BIT(5)) ? (0xFF00 | array[2]) : array[2];
    
    mouse_packet.x_ov = array[0] & BIT(6);
    mouse_packet.y_ov = array[0] & BIT(7);
}

