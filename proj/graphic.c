#include <lcom/lcf.h>
#include "graphic.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h> 

static char *video_mem;
static char *back_buffer; 
static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel;

void(reg86_setter)(reg86_t *reg, uint16_t mode) {
  reg->intno = 0x10;
  reg->ah = 0x4F;
  reg->al = 0x02;
  reg->bx = mode | BIT(14);
}

int(graphic_setter)(reg86_t *reg, uint16_t mode) {
  memset(reg, 0, sizeof(*reg));
  reg86_setter(reg, mode);
  if (sys_int86(reg) != 0) return 1;
  return 0;
}

void *(vg_init)(uint16_t mode) {
  int r;
  struct minix_mem_range mr;

  if (vbe_get_mode_info(mode, &vmi) != 0) return NULL;

  bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;
  unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;

  mr.mr_base = vmi.PhysBasePtr;
  mr.mr_limit = vmi.PhysBasePtr + vram_size;

  if ((r = sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr)) != 0) return NULL;

  video_mem = vm_map_phys(SELF, (void *)mr.mr_base, vram_size);
  if (video_mem == MAP_FAILED) return NULL;

  back_buffer = (char *) malloc(vram_size);
  if (back_buffer == NULL) return NULL;
  
  memset(back_buffer, 0, vram_size); 

  reg86_t reg;
  graphic_setter(&reg, mode);

  return video_mem; 
}

int(vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color) {
  if (x >= vmi.XResolution || y >= vmi.YResolution) return 1;
  unsigned int index = (y * vmi.XResolution + x) * bytes_per_pixel;
  memcpy(&back_buffer[index], &color, bytes_per_pixel);
  return 0;
}

int(vg_draw_hline)(uint16_t x, uint16_t y, uint16_t length, uint32_t color) {
  for (uint16_t i = 0; i < length; i++) vg_draw_pixel(x + i, y, color);
  return 0;
}

int(vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) {
  for (uint16_t i = 0; i < height; i++) vg_draw_hline(x, y + i, width, color);
  return 0;
}

int vg_draw_xpm(uint16_t x, uint16_t y, xpm_image_t img, uint8_t *map) {
  uint16_t width = img.width;
  uint16_t height = img.height;
  
  for (uint16_t row = 0; row < height; row++) {
    for (uint16_t col = 0; col < width; col++) {
      uint8_t color = map[row * width + col];
      if (color != xpm_transparency_color(img.type)) { 
        vg_draw_pixel(x + col, y + row, color);
      }
    }
  }
  return 0;
}

int(vg_clear_buffer)() {
  unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;
  memset(back_buffer, 0, vram_size);
  return 0;
}

int(vg_flush)() {
  unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;
  memcpy(video_mem, back_buffer, vram_size);
  return 0;
}


