#include <lcom/lcf.h>

#include <stdbool.h>
#include <stdint.h>

#include "keyboard.h"
#include "kbc.h"

#define ESC_BREAK 0x81

static uint8_t scancode[2];
static uint8_t scancode_size;
static bool scancode_prefix_e0;

static bool assemble_scancode(uint8_t byte) {
  if (byte == 0xE0 && !scancode_prefix_e0) {
    scancode_prefix_e0 = true;
    return false;
  }

  if (scancode_prefix_e0) {
    scancode[0] = 0xE0;
    scancode[1] = byte;
    scancode_size = 2;
    scancode_prefix_e0 = false;
  } else {
    scancode[0] = byte;
    scancode_size = 1;
  }

  return true;
}

void keyboard_reset_scancode_state(void) {
  scancode_size = 0;
  scancode_prefix_e0 = false;
}

bool keyboard_read_scancode_interrupt(bool *byte_received) {
  kbc_ih();
  if (!kbc_has_data()) {
    if (byte_received != NULL) *byte_received = false;
    return false;
  }

  if (byte_received != NULL) *byte_received = true;

  return assemble_scancode(kbc_get_data());
}

bool keyboard_read_scancode_polling(void) {
  uint8_t byte;

  if (kbc_read_output(&byte, false) != 0) return false;
  return assemble_scancode(byte);
}

uint8_t keyboard_get_scancode_size(void) {
  return scancode_size;
}

uint8_t *keyboard_get_scancode(void) {
  return scancode;
}

int keyboard_wait_for_esc(void) {
  uint8_t bit_no;
  if (kbc_subscribe_int(&bit_no) != 0) return 1;

  uint32_t irq_set = BIT(bit_no);
  int ipc_status;
  message msg;

  keyboard_reset_scancode_state();

  while (true) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;
    if (!is_ipc_notify(ipc_status)) continue;
    if (_ENDPOINT_P(msg.m_source) != HARDWARE) continue;

    if (msg.m_notify.interrupts & irq_set) {
      if (!keyboard_read_scancode_interrupt(NULL)) continue;

      if (keyboard_get_scancode_size() == 1 && keyboard_get_scancode()[0] == ESC_BREAK)
        break;
    }
  }

  if (kbc_unsubscribe_int() != 0) return 1;
  return 0;
}
