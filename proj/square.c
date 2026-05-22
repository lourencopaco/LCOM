#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>

#include "animation.h"
#include "graphic.h"
#include "keyboard.h"
#include "square.h"

#define SQ_MODE 0x105
#define SQ_STEP 8
#define SCREEN_W 1024
#define SCREEN_H 768

int square_run(xpm_map_t xpm) {
  if (vg_init(SQ_MODE) != 0)
    return 1;

  sprite_t *sp =
      sprite_create(xpm, (SCREEN_W - 50) / 2, (SCREEN_H - 50) / 2, 0, 0);
  if (sp == NULL) {
    vg_exit();
    return 1;
  }

  sprite_draw(sp);

  uint8_t irq_set;
  if (kbd_subscribe_int(&irq_set) != 0) {
    vg_exit();
    return 1;
  }
  irq_set = BIT(irq_set);

  int ipc_status;
  message msg;
  bool done = false;

  while (!done) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0)
      continue;
    if (!is_ipc_notify(ipc_status))
      continue;
    if (_ENDPOINT_P(msg.m_source) != HARDWARE)
      continue;
    if (!(msg.m_notify.interrupts & irq_set))
      continue;

    kbc_ih();
    if (!scancode_ready)
      continue;
    scancode_ready = false;
    bool was_two_byte = scancode_is_two_byte;
    scancode_is_two_byte = false;

    if (scancode_byte & 0x80) {
      if (!was_two_byte && scancode_byte == ESC_BREAK_CODE)
        done = true;
      continue;
    }

    if (!was_two_byte)
      continue;

    int16_t nx = sp->x, ny = sp->y;

    switch (scancode_byte) {
    case ARROW_UP_MAKE:
      ny -= SQ_STEP;
      break;
    case ARROW_DOWN_MAKE:
      ny += SQ_STEP;
      break;
    case ARROW_LEFT_MAKE:
      nx -= SQ_STEP;
      break;
    case ARROW_RIGHT_MAKE:
      nx += SQ_STEP;
      break;
    default:
      break;
    }

    if (nx < 0)
      nx = 0;
    if (ny < 0)
      ny = 0;
    if (nx + sp->img.width > SCREEN_W)
      nx = SCREEN_W - sp->img.width;
    if (ny + sp->img.height > SCREEN_H)
      ny = SCREEN_H - sp->img.height;

    if (nx != sp->x || ny != sp->y) {
      sprite_erase(sp);
      sp->x = nx;
      sp->y = ny;
      sprite_draw(sp);
    }
  }

  kbd_unsubscribe_int();
  sprite_destroy(sp);
  vg_exit();
  return 0;
}
