#include <lcom/lcf.h>

#include "keyboard.h"
#include <stdint.h>

static int hook_id = 1;
bool scancode_ready = false;
uint8_t scancode_byte = 0;
bool scancode_is_two_byte = false;

int(kbd_subscribe_int)(uint8_t *bit_no) {
  *bit_no = hook_id;
  return sys_irqsetpolicy(KBC_IRQ1, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id);
}

int(kbd_unsubscribe_int)() { return sys_irqrmpolicy(&hook_id); }

void(kbc_ih)() {
  uint8_t status;
  uint8_t data;

  if (util_sys_inb(KBC_ST_REG, &status) != 0)
    return;

  if (status & KBC_OBF) {
    if (util_sys_inb(KBC_OUT_BUF, &data) != 0)
      return;

    if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
      return;

    if (data == SCANCODE_TWO_BYTE) {
      scancode_is_two_byte = true;
      scancode_ready = false;
      return;
    }

    scancode_byte = data;
    scancode_ready = true;
  }
}

int(kbc_read_scancode)(uint8_t *byte) {
  uint8_t status;
  int retries = KBC_MAX_RETRIES;

  while (retries--) {
    if (util_sys_inb(KBC_ST_REG, &status) != 0)
      return 1;

    if (status & KBC_OBF) {
      if (util_sys_inb(KBC_OUT_BUF, byte) != 0)
        return 1;

      if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
        return 1;

      return 0;
    }

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int(kbc_enable_interrupts)() {
  uint8_t cmd;

  sys_outb(KBC_CMD_REG, KBC_READ_CMD);
  util_sys_inb(KBC_OUT_BUF, &cmd);

  cmd |= KBC_CMD_INT;

  sys_outb(KBC_CMD_REG, KBC_WRITE_CMD);
  sys_outb(KBC_IN_BUF, cmd);

  return 0;
}
