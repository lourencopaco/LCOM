#ifndef __GRAPHICS_H
#define __GRAPHICS_H

#include <stdint.h>
#include <stddef.h>
#include <lcom/vbe.h>
#include <lcom/xpm.h>

int  set_frame_buffer(uint16_t mode);
int  set_graphic_mode(uint16_t submode);
int  vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color);
int  (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t len, uint32_t color);
int  (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color);
int (vg_draw_char)(uint16_t x, uint16_t y, char c, uint32_t color);
int (vg_draw_text)(uint16_t x, uint16_t y, const char *str, uint32_t color);
int  print_xpm(xpm_map_t xpm, uint16_t x, uint16_t y);
void vg_fast_clear(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t color);
void vg_mark_all_dirty(void);
int  vg_perform_swap(void);

/* Blit rápido: escreve sprite directamente no back_buffer, sem overhead por pixel */
void vg_blit_sprite(int ox, int oy, uint16_t sw, uint16_t sh,
                    const uint8_t *pixels, uint8_t transp);

#endif /* __GRAPHICS_H */
