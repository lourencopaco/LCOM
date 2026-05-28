#ifndef _ANIMATION_H_
#define _ANIMATION_H_

#include <lcom/lcf.h>

typedef struct {
  uint8_t *pixmap;
  xpm_image_t img;
  int16_t x;
  int16_t y;
  int16_t dx;
  int16_t dy;
} sprite_t;

sprite_t *sprite_create(xpm_map_t xpm, int16_t x, int16_t y, int16_t dx,
                        int16_t dy);

void sprite_destroy(sprite_t *sp);

void sprite_update(sprite_t *sp, uint16_t x_limit, uint16_t y_limit);

int sprite_draw(sprite_t *sp);

int sprite_erase(sprite_t *sp);

int animation_run(xpm_map_t xpm);

#endif
