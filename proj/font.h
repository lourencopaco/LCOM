#ifndef _FONT_H_
#define _FONT_H_

#include <lcom/lcf.h>
#include <stdint.h>

int vg_draw_char(char c, uint16_t x, uint16_t y, uint8_t scale, uint32_t color);
int vg_draw_text(const char *str, uint16_t x, uint16_t y, uint8_t scale, uint32_t color);

#endif /* _FONT_H_ */
