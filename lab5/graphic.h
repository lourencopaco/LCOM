#ifndef _GRAPHIC_H_
#define _GRAPHIC_H_

#include <lcom/lcf.h>

#include <machine/int86.h>

void (reg86_setter)(reg86_t *reg, uint16_t mode);
int (graphic_setter)(reg86_t *reg, uint16_t mode);
void *(vg_init)(uint16_t mode);
int (vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color);
int (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t length, uint32_t color);
int (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color);
int (vg_draw_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y);


#endif
