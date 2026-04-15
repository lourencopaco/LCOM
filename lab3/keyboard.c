#include "keyboard.h"

int kbc_issue_cmd(uint8_t cmd) {
  uint32_t stat;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (sys_inb(KBC_ST_REG, &stat) != OK)
      return 1;

    if ((stat & KBC_ST_IBF) == 0) {
      if (sys_outb(KBC_CMD_REG, cmd) != OK)
        return 1;
      return 0;
    }

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int kbc_write_arg(uint8_t arg) {
  uint32_t stat;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (sys_inb(KBC_ST_REG, &stat) != OK)
      return 1;

    if ((stat & KBC_ST_IBF) == 0) {
      if (sys_outb(KBC_IN_BUF, arg) != OK)
        return 1;
      return 0;
    }

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int kbc_read_response(uint8_t *data) {
  uint32_t stat, val;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (sys_inb(KBC_ST_REG, &stat) != OK)
      return 1;

    if (stat & KBC_OBF) {
      if (sys_inb(KBC_OUT_BUF, &val) != OK)
        return 1;

      if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
        return 1;

      *data = (uint8_t) val;
      return 0;
    }

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int kbc_read_cmd_byte(uint8_t *cmd_byte) {
  if (kbc_issue_cmd(KBC_READ_CMD) != 0)
    return 1;

  if (kbc_read_response(cmd_byte) != 0)
    return 1;

  return 0;
}

int kbc_write_cmd_byte(uint8_t cmd_byte) {
  if (kbc_issue_cmd(KBC_WRITE_CMD) != 0)
    return 1;

  if (kbc_write_arg(cmd_byte) != 0)
    return 1;

  return 0;
}

int kbc_read_scancode(uint8_t *scancode, bool *full) {
  uint32_t stat, val;

  *full = false;

  if (sys_inb(KBC_ST_REG, &stat) != OK)
    return 1;

  if (!(stat & KBC_OBF))
    return 0;

  if (sys_inb(KBC_OUT_BUF, &val) != OK)
    return 1;

  if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
    return 1;

  *scancode = (uint8_t) val;
  *full = true;
  return 0;
}
