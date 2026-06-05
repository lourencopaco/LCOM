#include <lcom/lcf.h>

#include "videoCard.h"
#include "graphics.h"
#include <lcom/vbe.h>
#include <machine/int86.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int (vbe_set_mode)(uint16_t mode) {
    reg86_t r;
    memset(&r, 0, sizeof(r));
    r.intno = 0x10;
    r.ax    = 0x4F02;
    r.bx    = mode | BIT(14);

    if (sys_int86(&r) != OK) return 1;
    if (r.ax != 0x004f)      return 1;
    return 0;
}

static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel;
static unsigned hres, vres;
static char init_ok;

void* (vg_init)(uint16_t mode) {
    if (vbe_get_mode_info(mode, &vmi) != 0) return NULL;

    hres = vmi.XResolution;
    vres = vmi.YResolution;
    bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;

    if (set_frame_buffer(mode) != 0) return NULL;
    if (vbe_set_mode(mode)     != 0) return NULL;

    return &init_ok;
}

/* Copiar back_buffer para VRAM — elimina tearing */
int vg_swap_buffers(void) {
    return vg_perform_swap();
}

unsigned get_hres(void)           { return hres; }
unsigned get_vres(void)           { return vres; }
unsigned get_bytes_per_pixel(void){ return bytes_per_pixel; }
