#include <lcom/lcf.h>
#include <lcom/utils.h>

#include <stdbool.h>
#include <stdint.h>

#include "kbc.h"

#define KBD_IRQ 1

static int kbc_hook_id = KBD_IRQ;
static uint8_t kbc_ih_byte;
static bool kbc_ih_has_data;
static uint32_t kbc_sys_inb_count;

static int kbc_util_sys_inb(int port, uint8_t *value) {
  int ret = util_sys_inb(port, value);
  if (ret == 0) kbc_sys_inb_count++;
  return ret;
}

static int kbc_read_output_once(uint8_t *data, bool expect_mouse_data) {
  uint8_t status;

  if (kbc_read_status(&status) != 0) return 1;
  if ((status & KBC_OBF) == 0) return 1;

  if (kbc_util_sys_inb(KBC_OUT_BUF, data) != 0) return 1;

  if (status & (KBC_TIMEOUT_ERR | KBC_PARITY_ERR)) return 1;
  if (expect_mouse_data) {
    if ((status & KBC_AUX) == 0) return 1;
  } else {
    if (status & KBC_AUX) return 1;
  }

  return 0;
}

int kbc_subscribe_int(uint8_t *bit_no) {
  if (bit_no == NULL) return 1;

  kbc_hook_id = KBD_IRQ;
  *bit_no = (uint8_t) kbc_hook_id;

  if (sys_irqsetpolicy(KBD_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &kbc_hook_id) != OK)
    return 1;

  return 0;
}

int kbc_unsubscribe_int(void) {
  return sys_irqrmpolicy(&kbc_hook_id);
}

int kbc_read_status(uint8_t *status) {
  if (status == NULL) return 1;

  return kbc_util_sys_inb(KBC_STAT_REG, status);
}

int kbc_read_output(uint8_t *data, bool expect_mouse_data) {
  if (data == NULL) return 1;

  for (int i = 0; i < KBC_MAX_ATTEMPTS; i++) {
    if (kbc_read_output_once(data, expect_mouse_data) == 0) return 0;
    tickdelay(micros_to_ticks(KBC_WAIT_US));
  }

  return 1;
}

int kbc_wait_for_input_buffer(void) {
  uint8_t status;

  for (int i = 0; i < KBC_MAX_ATTEMPTS; i++) {
    if (kbc_read_status(&status) != 0) return 1;
    if ((status & KBC_IBF) == 0) return 0;
    tickdelay(micros_to_ticks(KBC_WAIT_US));
  }

  return 1;
}

int kbc_write_command(uint8_t command) {
  if (kbc_wait_for_input_buffer() != 0) return 1;

  return sys_outb(KBC_CMD_REG, command);
}

int kbc_write_argument(uint8_t argument) {
  if (kbc_wait_for_input_buffer() != 0) return 1;

  return sys_outb(KBC_ARG_REG, argument);
}

int kbc_read_command_byte(uint8_t *command_byte) {
  if (command_byte == NULL) return 1;

  if (kbc_write_command(KBC_READ_CMD_BYTE) != 0) return 1;
  return kbc_read_output(command_byte, false);
}

int kbc_write_command_byte(uint8_t command_byte) {
  if (kbc_write_command(KBC_WRITE_CMD_BYTE) != 0) return 1;
  return kbc_write_argument(command_byte);
}

int kbc_enable_keyboard_interrupts(void) {
  uint8_t cmd_byte;

  if (kbc_read_command_byte(&cmd_byte) != 0) return 1;
  cmd_byte |= KBC_CMD_INT;
  return kbc_write_command_byte(cmd_byte);
}

void kbc_reset_sys_inb_count(void) {
  kbc_sys_inb_count = 0;
}

uint32_t kbc_get_sys_inb_count(void) {
  return kbc_sys_inb_count;
}

void (kbc_ih)() {
  uint8_t byte;

  kbc_ih_has_data = false;
  if (kbc_read_output_once(&byte, false) != 0) return;

  kbc_ih_byte = byte;
  kbc_ih_has_data = true;
}

bool kbc_has_data(void) {
  return kbc_ih_has_data;
}

uint8_t kbc_get_data(void) {
  kbc_ih_has_data = false;
  return kbc_ih_byte;
}
