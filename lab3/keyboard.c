#include <lcom/lcf.h>

#include <stdint.h>
#include "keyboard.h"


static int hook_id = 1;
bool scancode_ready = false;
uint8_t scancode_byte = 0;

int (kbd_subscribe_int)(uint8_t *bit_no){
    *bit_no = hook_id;
    return sys_irqsetpolicy(KBC_IRQ1, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id);
}

int (kbd_unsubscribe_int)(){
    return sys_irqrmpolicy(&hook_id);
}

void (kbc_ih)(){
    uint8_t status;
    uint8_t data;


    if (util_sys_inb(KBC_ST_REG, &status) != 0) return;

    if(status & KBC_OBF){
        if (util_sys_inb(KBC_OUT_BUF, &data) != 0) return;
        
        if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)){
            return;
        }
        scancode_byte = data;
        scancode_ready = true;

    }

}


int (kbc_read_scancode)(uint8_t *scancode, bool *full) {
    uint8_t status;
    *full = false;

    if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;

    // Output buffer must be full and should not be mouse data (BIT 5)
    if ((status & KBC_OBF) && !(status & BIT(5))) {
        if (util_sys_inb(KBC_OUT_BUF, scancode) != 0) return 1;
        if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) return 1;
        *full = true;
    }
    return 0;
}

int (kbc_read_cmd_byte)(uint8_t *cmd_byte) {
    if (kbc_issue_cmd(KBC_READ_CMD) != 0) return 1;
    return kbc_read_response(cmd_byte);
}

int (kbc_write_cmd_byte)(uint8_t cmd_byte) {
    if (kbc_issue_cmd(KBC_WRITE_CMD) != 0) return 1;
    return kbc_write_arg(cmd_byte);
}

int (kbc_issue_cmd)(uint8_t cmd) {
    uint8_t status;
    for (int i = 0; i < 10; i++) { // Max retries
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (!(status & KBC_ST_IBF)) { // Wait for Input Buffer Empty
            return sys_outb(KBC_CMD_REG, cmd);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

int (kbc_read_response)(uint8_t *data) {
    uint8_t status;
    for (int i = 0; i < 10; i++) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (status & KBC_OBF) { // Wait for Output Buffer Full
            return util_sys_inb(KBC_OUT_BUF, data);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

int (kbc_write_arg)(uint8_t arg) {
    uint8_t status;
    for (int i = 0; i < 10; i++) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return 1;
        if (!(status & KBC_ST_IBF)) {
            return sys_outb(KBC_IN_BUF, arg);
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

