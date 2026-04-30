#include <lcom/lcf.h>

#include <stdint.h>
#include "graphic.h"


static char *video_mem;
static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel;



void (reg86_setter)(reg86_t *reg, uint16_t mode){
    reg->intno = 0x10;
    reg->ah = 0x4F;
    reg->al = 0x02;

    reg->bx = mode | BIT(14);
}

int (graphic_setter)(reg86_t *reg, uint16_t mode){

    memset(reg, 0, sizeof(*reg));

    reg86_setter(reg, mode);

    if (sys_int86(reg) != 0)
        return 1;

    return 0;
}

void *(vg_init)(uint16_t mode){
    int r;
    struct minix_mem_range mr;


    if (vbe_get_mode_info(mode, &vmi) != 0) return NULL; // first part - Map the video memory to the process’ address space


    bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;

    unsigned int vram_base = vmi.PhysBasePtr;
    unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;

    mr.mr_base = vram_base;
    mr.mr_limit = vram_base + vram_size;

    if ((r = sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr)) != 0) return NULL;

    video_mem = vm_map_phys(SELF, (void *)mr.mr_base, vram_size);

    if (video_mem == MAP_FAILED) return NULL;

    reg86_t reg;
    graphic_setter(&reg, mode); //second part - Change the video mode to the mode specified

    return 0;
}

int (vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color) {

    if (x >= vmi.XResolution || y >= vmi.YResolution) return 1;

    unsigned int index = (y * vmi.XResolution + x) * bytes_per_pixel;

    for (unsigned int j = 0; j < bytes_per_pixel; j++) {
        video_mem[index + j] = (color >> (8 * j)) & 0xFF;
    }

    return 0;
}

int (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t length, uint32_t color) {

    for (uint16_t i = 0; i < length; i++) {
        if (vg_draw_pixel(x + i, y, color) != 0)
            return 1;
    }

    return 0;
}

int (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) {

    for (uint16_t i = 0; i < height; i++) {
        if (vg_draw_hline(x, y + i, width, color) != 0)
            return 1;
    }

    return 0;
}

