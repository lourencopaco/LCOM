#include "graphic.h"
#include "videoCard.h"
#include <lcom/lcf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *video_mem;
static char *back_buffer;
static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel;
static unsigned row_bytes; /* vmi.XResolution * bytes_per_pixel, cached */

void(reg86_setter)(reg86_t *reg, uint16_t mode) {
  reg->intno = 0x10;
  reg->ah = 0x4F;
  reg->al = 0x02;
  reg->bx = mode | BIT(14);
}

int(graphic_setter)(reg86_t *reg, uint16_t mode) {
  memset(reg, 0, sizeof(*reg));
  reg86_setter(reg, mode);
  if (sys_int86(reg) != 0)
    return 1;
  return 0;
}

void *(vg_init)(uint16_t mode) {
  int r;
  struct minix_mem_range mr;

  if (vbe_get_mode_info(mode, &vmi) != 0)
    return NULL;

  bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;
  row_bytes       = vmi.XResolution * bytes_per_pixel;

  unsigned int vram_base = vmi.PhysBasePtr;
  unsigned int vram_size = vmi.YResolution * row_bytes;

  mr.mr_base  = vram_base;
  mr.mr_limit = vram_base + vram_size;

  if ((r = sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr)) != 0)
    return NULL;

  video_mem = vm_map_phys(SELF, (void *)mr.mr_base, vram_size);
  if (video_mem == MAP_FAILED)
    return NULL;

  back_buffer = (char *)malloc(vram_size);
  if (back_buffer == NULL)
    return NULL;

  memset(back_buffer, 0, vram_size);

  reg86_t reg;
  graphic_setter(&reg, mode);

  return 0;
}

int(vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color) {
  if (x >= vmi.XResolution || y >= vmi.YResolution)
    return 1;

  unsigned int index = y * row_bytes + x * bytes_per_pixel;
  back_buffer[index] = (uint8_t)color;

  return 0;
}

int(vg_draw_hline)(uint16_t x, uint16_t y, uint16_t length, uint32_t color) {
  if (y >= vmi.YResolution || x >= vmi.XResolution)
    return 1;

  /* Clamp length to screen edge */
  if ((unsigned)(x + length) > vmi.XResolution)
    length = vmi.XResolution - x;

  memset(back_buffer + y * row_bytes + x * bytes_per_pixel,
         (uint8_t)color, length * bytes_per_pixel);
  return 0;
}

int(vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       uint32_t color) {
  if (x >= vmi.XResolution || y >= vmi.YResolution)
    return 1;

  /* Clamp to screen boundaries */
  if ((unsigned)(x + width)  > vmi.XResolution) width  = vmi.XResolution - x;
  if ((unsigned)(y + height) > vmi.YResolution) height = vmi.YResolution - y;

  size_t row_len = width * bytes_per_pixel;
  char  *dst     = back_buffer + y * row_bytes + x * bytes_per_pixel;

  for (uint16_t i = 0; i < height; i++, dst += row_bytes)
    memset(dst, (uint8_t)color, row_len);

  return 0;
}

static enum xpm_image_type xpm_type;

int vg_draw_xpm(uint16_t x, uint16_t y, xpm_image_t img, uint8_t *map) {
  uint16_t width  = img.width;
  uint16_t height = img.height;
  uint8_t  bpp    = (xpm_type == XPM_INDEXED) ? 1 : 3;

  /* Clamp to screen */
  uint16_t draw_w = width;
  uint16_t draw_h = height;
  if ((unsigned)(x + draw_w) > vmi.XResolution) draw_w = vmi.XResolution - x;
  if ((unsigned)(y + draw_h) > vmi.YResolution) draw_h = vmi.YResolution - y;

  if (bpp == 1) {
    /* Fast path: 1 byte per pixel — copy whole rows at once */
    for (uint16_t row = 0; row < draw_h; row++) {
      memcpy(back_buffer + (y + row) * row_bytes + x,
             map + row * width,
             draw_w);
    }
  } else {
    /* Slower path for non-indexed modes */
    for (uint16_t row = 0; row < draw_h; row++) {
      for (uint16_t col = 0; col < draw_w; col++) {
        uint32_t color = 0;
        memcpy(&color, map + (row * width + col) * bpp, bpp);
        vg_draw_pixel(x + col, y + row, color);
      }
    }
  }
  return 0;
}

/* Writes a full prebuilt screen row directly into the back buffer.
 * Used by background.c to blit tile rows without any per-pixel overhead. */
void vg_blit_row(uint16_t y, const uint8_t *src, uint16_t len) {
  if (y >= vmi.YResolution) return;
  if (len > vmi.XResolution) len = vmi.XResolution;
  memcpy(back_buffer + y * row_bytes, src, len);
}

int(vg_clear_buffer)() {
  memset(back_buffer, 0, vmi.YResolution * row_bytes);
  return 0;
}

int(vg_flush)() {
  memcpy(video_mem, back_buffer, vmi.YResolution * row_bytes);
  return 0;
}
