#include "keyboard.h"
#include "i8042.h"

int kbd_hook_id = 1;
uint8_t scancode_byte = 0;

int (kbd_subscribe_int)(uint8_t *bit_no) {
    *bit_no = (uint8_t) kbd_hook_id;
    return sys_irqsetpolicy(KBD_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &kbd_hook_id);
}

int (kbd_unsubscribe_int)() {
    return sys_irqrmpolicy(&kbd_hook_id);
}

void (kbc_ih)() {
    uint8_t status;
    if (util_sys_inb(KBD_STAT_REG, &status) != 0) return;

    if (status & KBD_OBF) {
        uint8_t data;
        if (util_sys_inb(KBD_OUT_BUF, &data) != 0) return;

        if (!(status & (KBD_PARITY | KBD_TIMEOUT))) {
            scancode_byte = data;
        } else {
            scancode_byte = 0;
        }
    } else {
        scancode_byte = 0;
    }
}

int (kbc_restore_interrupts)() {
    uint8_t cmd_byte;

    if (sys_outb(KBD_CMD_REG, READ_CMD_BYTE) != 0) return 1;
    if (util_sys_inb(KBD_OUT_BUF, &cmd_byte) != 0) return 1;

    cmd_byte |= INT_KBD;

    if (sys_outb(KBD_CMD_REG, WRITE_CMD_BYTE) != 0) return 1;
    if (sys_outb(KBD_IN_BUF, cmd_byte) != 0) return 1;

    return 0;
}
