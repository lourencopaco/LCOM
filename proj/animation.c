#include "animation.h"
#include "graphic.h"
#include "keyboard.h"
#include <lcom/lcf.h>
#include <lcom/timer.h>
#include <stdlib.h>
#include <string.h>

extern int timer_counter;

#define ANIM_MODE 0x105
#define ANIM_FPS 60
#define FRAME_STEP 10

sprite_t *sprite_create(xpm_map_t xpm, int16_t x, int16_t y, int16_t dx,
                        int16_t dy) {
  sprite_t *sp = (sprite_t *)malloc(sizeof(sprite_t));
  if (sp == NULL)
    return NULL;

  sp->pixmap = xpm_load(xpm, XPM_INDEXED, &sp->img);
  if (sp->pixmap == NULL) {
    free(sp);
    return NULL;
  }

  sp->x = x;
  sp->y = y;
  sp->dx = dx;
  sp->dy = dy;
  sp->display_w = sp->img.width; // default to full size
  sp->display_h = sp->img.height;
  return sp;
}

void sprite_destroy(sprite_t *sp) {
  if (sp == NULL)
    return;
  free(sp->pixmap);
  free(sp);
}

void sprite_update(sprite_t *sp, uint16_t x_limit, uint16_t y_limit) {
  sp->x += sp->dx;
  sp->y += sp->dy;

  if (sp->x < 0) {
    sp->x = 0;
    sp->dx = -sp->dx;
  } else if (sp->x + sp->display_w > x_limit) {
    sp->x = (int16_t)(x_limit - sp->display_w);
    sp->dx = -sp->dx;
  }

  if (sp->y < 0) {
    sp->y = 0;
    sp->dy = -sp->dy;
  } else if (sp->y + sp->display_h > y_limit) {
    sp->y = (int16_t)(y_limit - sp->display_h);
    sp->dy = -sp->dy;
  }
}

int sprite_draw(sprite_t *sp) {
  uint16_t w = sp->img.width, h = sp->img.height;
  for (uint16_t row = 0; row < h; row++)
    for (uint16_t col = 0; col < w; col++) {
      uint8_t color = sp->pixmap[row * w + col];
      if (color == 0)
        continue;
      if (vg_draw_pixel((uint16_t)(sp->x + col), (uint16_t)(sp->y + row),
                        color) != 0)
        return 1;
    }
  return 0;
}

int sprite_erase(sprite_t *sp) {
  return vg_draw_rectangle((uint16_t)sp->x, (uint16_t)sp->y, sp->display_w,
                           sp->display_h, 0x00);
}

int sprite_draw_scaled(sprite_t *sp, uint16_t w, uint16_t h) {
  sp->display_w = w; // update so collision uses drawn size
  sp->display_h = h;
  uint16_t src_w = sp->img.width;
  uint16_t src_h = sp->img.height;
  for (uint16_t row = 0; row < h; row++) {
    for (uint16_t col = 0; col < w; col++) {
      uint16_t src_col = col * src_w / w;
      uint16_t src_row = row * src_h / h;
      uint8_t color = sp->pixmap[src_row * src_w + src_col];
      if (color == 0)
        continue;
      vg_draw_pixel((uint16_t)(sp->x + col), (uint16_t)(sp->y + row), color);
    }
  }
  return 0;
}

int animation_run(xpm_map_t xpm) {
  if (vg_init(ANIM_MODE) != 0)
    return 1;

  sprite_t *sp = sprite_create(xpm, 400, 300, 4, 3);
  if (sp == NULL) {
    vg_exit();
    return 1;
  }

  uint8_t timer_bit;
  if (timer_subscribe_int(&timer_bit) != 0) {
    sprite_destroy(sp);
    vg_exit();
    return 1;
  }
  uint8_t timer_irq = BIT(timer_bit);

  uint8_t kbd_bit;
  if (kbd_subscribe_int(&kbd_bit) != 0) {
    timer_unsubscribe_int();
    sprite_destroy(sp);
    vg_exit();
    return 1;
  }
  uint8_t kbd_irq = BIT(kbd_bit);

  sprite_draw(sp);

  int ipc_status;
  message msg;
  bool done = false;

  while (!done) {
    if (driver_receive(ANY, &msg, &ipc_status) != 0)
      continue;
    if (!is_ipc_notify(ipc_status))
      continue;

    switch (_ENDPOINT_P(msg.m_source)) {
    case HARDWARE:
      if (msg.m_notify.interrupts & timer_irq) {
        timer_int_handler();
        if (timer_counter % FRAME_STEP == 0) {
          sprite_erase(sp);
          sprite_update(sp, 1024, 768);
          sprite_draw(sp);
        }
      }
      if (msg.m_notify.interrupts & kbd_irq) {
        kbc_ih();
        if (!scancode_ready)
          break;
        scancode_ready = false;
        if (scancode_byte == ESC_BREAK_CODE)
          done = true;
      }
      break;
    default:
      break;
    }
  }

  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  sprite_destroy(sp);
  vg_exit();
  return 0;
}
