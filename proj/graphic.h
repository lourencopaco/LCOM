#ifndef _GRAPHIC_H_
#define _GRAPHIC_H_

#include <lcom/lcf.h>
#include <stdint.h>

void(reg86_setter)(reg86_t *reg, uint16_t mode);
int(graphic_setter)(reg86_t *reg, uint16_t mode);
void *(vg_init)(uint16_t mode);
int(vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color);
int(vg_draw_hline)(uint16_t x, uint16_t y, uint16_t length, uint32_t color);
int(vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       uint32_t color);
int(vg_draw_xpm)(uint16_t x, uint16_t y, xpm_image_t img, uint8_t *map);
int(vg_clear_buffer)();
int(vg_flush)();
void (vg_blit_row)(uint16_t y, const uint8_t *src, uint16_t len);

#endif
