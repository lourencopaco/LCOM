// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include "keyboard.h"
#include <lcom/lab5.h>
#include <stdint.h>
#include <stdio.h>

// Any header files included below this line should have been created by you

int main(int argc, char *argv[]) {
  // sets the language of LCF messages (can be either EN-US or PT-PT)
  lcf_set_language("EN-US");

  // enables to log function invocations that are being "wrapped" by LCF
  // [comment this out if you don't want/need it]
  lcf_trace_calls("/home/lcom/labs/lab5/trace.txt");

  // enables to save the output of printf function calls on a file
  // [comment this out if you don't want/need it]
  lcf_log_output("/home/lcom/labs/lab5/output.txt");

  // handles control over to LCF
  // [LCF handles command line arguments and invokes the right function]
  if (lcf_start(argc, argv))
    return 1;

  // LCF clean up tasks
  // [must be the last statement before return]
  lcf_cleanup();

  return 0;
}

int(video_test_init)(uint16_t mode, uint8_t delay) {
  reg86_t reg;
  memset(&reg, -1, sizeof(reg));

  reg.intno = 0x10;
  reg.ah = 0x4F;
  reg.al = 0x02;
  reg.bx = mode | BIT(14);

  if (sys_int86(&reg) != 0) {
    printf("sys_int86 failed \n");
    return 1;
  }

  tickdelay(micros_to_ticks(delay * 10000000));

  return vg_exit();
}

int(video_test_rectangle)(uint16_t mode, uint16_t x, uint16_t y, uint16_t width,
                          uint16_t height, uint32_t color) {
  // Step 1: map VRAM (must come before switching mode, per LCF requirements)
  if (vg_init(mode) != 0) {
    printf("vg_init() failed\n");
    return 1;
  }

  // Step 2: switch to graphics mode
  reg86_t reg;
  memset(&reg, 0, sizeof(reg));
  reg.intno = 0x10;
  reg.ah = 0x4F;
  reg.al = 0x02;
  reg.bx = mode | BIT(14);

  if (sys_int86(&reg) != OK) {
    printf("sys_int86() failed\n");
    return 1;
  }

  // Step 3: draw the rectangle
  if (vg_draw_rectangle(x, y, width, height, color) != 0) {
    printf("vg_draw_rectangle() failed\n");
    return 1;
  }

  // Step 4: wait for ESC breakcode then return to text mode
  int ipc_status;
  message msg;
  uint8_t kbd_hook = KBC_IRQ1;

  if (kbd_subscribe_int(&kbd_hook) != 0) {
    printf("kbd_subscribe_int() failed\n");
    return 1;
  }

  bool esc_received = false;
  while (!esc_received) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0)
      continue;

    if (is_ipc_notify(ipc_status) &&
        _ENDPOINT_P(msg.m_source) == _ENDPOINT_P(HARDWARE)) {
      if (msg.m_notify.interrupts & BIT(kbd_hook)) {
        kbc_ih();
        if (scancode_ready && scancode_buf == ESC_BREAK_CODE)
          esc_received = true;
      }
    }
  }

  if (kbd_unsubscribe_int() != 0) {
    printf("kbd_unsubscribe_int() failed\n");
    return 1;
  }

  // Step 5: return to text mode
  return vg_exit();
}

int(video_test_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y) {
  /* To be completed */
  printf("%s(%8p, %u, %u): under construction\n", __func__, xpm, x, y);

  return 1;
}
