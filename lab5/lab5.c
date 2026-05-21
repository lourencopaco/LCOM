// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include "animation.h"
#include <lcom/lab5.h>
#include <stdint.h>
#include <stdio.h>

// Any header files included below this line should have been created by you
#include "graphic.h"
#include "keyboard.h"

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

  memset(&reg, 0, sizeof(reg));

  reg86_setter(&reg, mode);

  if (sys_int86(&reg) != 0) {
    return 1;
  }

  sleep(delay);

  vg_exit();

  return 0;
}

int(video_test_rectangle)(uint16_t mode, uint16_t x, uint16_t y, uint16_t width,
                          uint16_t height, uint32_t color) {

  // graphic mode + drawing rectangle part
  if (vg_init(mode) != 0)
    return 1;

  if (vg_draw_rectangle(x, y, width, height, color) != 0)
    return 1;

  // ESC part
  int ipc_status, r;
  message msg;
  uint8_t scancode = 0;

  uint8_t irq_set;
  bool done = false;

  if (kbd_subscribe_int(&irq_set) != 0)
    return 1;

  irq_set = BIT(irq_set);

  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0)
      continue;

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {

      case HARDWARE:

        if (msg.m_notify.interrupts & irq_set) {

          kbc_ih();

          if (!scancode_ready)
            continue;

          scancode_ready = false;

          scancode = scancode_byte;

          if (scancode == ESC_BREAK_CODE)
            done = true;
        }
        break;
      }
    }
  }

  kbd_unsubscribe_int();

  vg_exit();

  return 0;
}

int(video_test_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y) {

  // 1) Entrar no modo gráfico é feito automaticamente pelo LCF
  if (vg_init(0x105) != 0)
    return 1;
  // 2) Carregar XPM
  xpm_image_t img;
  uint8_t *map = xpm_load(xpm, XPM_INDEXED, &img);
  if (map == NULL) {
    vg_exit();
    return 1;
  }

  // 3) Desenhar XPM
  vg_draw_xpm(x, y, img, map);

  // 4) Subscrever teclado
  // ESC part
  int ipc_status, r;
  message msg;
  uint8_t scancode = 0;

  uint8_t irq_set;
  bool done = false;

  if (kbd_subscribe_int(&irq_set) != 0)
    return 1;

  irq_set = BIT(irq_set);

  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0)
      continue;

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {

      case HARDWARE:

        if (msg.m_notify.interrupts & irq_set) {

          kbc_ih();

          if (!scancode_ready)
            continue;

          scancode_ready = false;

          scancode = scancode_byte;

          if (scancode == ESC_BREAK_CODE)
            done = true;
        }
        break;
      }
    }
  }

  // 5) Sair do modo gráfico
  kbd_unsubscribe_int();
  vg_exit();

  return 0;
}

int(video_test_move)(xpm_map_t xpm, uint16_t xi, uint16_t yi, uint16_t xf,
                     uint16_t yf, int16_t speed, uint8_t fr_rate) {
  return animation_run(xpm);
}
