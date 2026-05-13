#include <lcom/lcf.h>

#include "videoCard.h"
#include <lcom/vbe.h>
#include <machine/int86.h>
#include <stdint.h>
#include <stdio.h>

int my_vbe_set_mode(uint16_t mode) {
  reg86_t r;
  memset(&r, 0, sizeof(r));

  r.intno = 0x10;
  r.ax = 0x4F02;
  r.bx = mode | BIT(14);

  if (sys_int86(&r) != OK) {
    return 1;
  }

  if (r.ax != 0x004f) { // AL=4FH AND AH=00h means sucess
    return 1;
  }
  return 0;
}

static char *video_mem;
static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel static unsigned hres, vres;
static unsigned vram_size;

void *vg_init(uint16_t mode) {
  if (vbe_get_mode_info(mode, &vmi) != 0)
    return NULL;

  hres = vmi.XResolution;
  vres = vmi.YResolution;
  bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;
  vram_size = hres * vres * bytes_per_pixel;

  struct minix_mem_range mr;
  mr.mr_base = vmi.PhysBasePtr;
  mr.mr_limit = mr.mr_base + vram_size;

  if (sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr) != OK)
    return NULL;

  video_mem = vm_map_phys(SELF, (void *)mr.mr_base, vram_size);
  if (video_mem == MAP_FAILED)
    return NULL;

  if (my_vbe_set_mode(mode) != 0)
    return NULL;

  return video_mem;
}

/* Set default text mode */
int bios_set_text_mode() {
  reg86_t r86;

  /* Specify the appropriate register values */

  memset(&r86, 0, sizeof(r86)); /* zero the structure */

  r86.intno = 0x10; /* BIOS video services */
  r86.ah = 0x00;    /* Set Video Mode - standard BIOS function */
  r86.al = 0x03;    /* 80x25 text mode */

  /* Make the BIOS call */

  if (sys_int86(&r86) != OK) {
    printf("\tvg_exit(): sys_int86() failed \n");
    return 1;
  }
  return 0;
}

int my_vg_exit() {
  reg86_t r;
  memset(&r, 0, sizeof(r));

  r.intno = 0x10;
  r.ah = 0x00;
  r.al = 0x03;

  if (sys_int86(&r) != OK)
    return 1;

  return 0;
}

// getters
unsigned get_hres() { return hres; }
unsigned get_vres() { return vres; }
unsigned get_bytes_per_pixel() { return bytes_per_pixel; }
char *get_video_mem() { return video_mem; }
