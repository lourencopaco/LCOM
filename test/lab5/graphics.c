#include <lcom/lcf.h>
#include "graphics.h"
#include "../projeto_final/font.h"
#include <stdlib.h>
#include <string.h>

static vbe_mode_info_t mode_info;
static uint8_t *frame_buffer = NULL;
static uint8_t *back_buffer  = NULL;
static size_t   buf_size     = 0;
static size_t   row_bytes    = 0;

/* Bitmap de linhas sujas: 1 bit por linha, max 768 linhas → 96 bytes */
#define MAX_ROWS 768
static uint8_t dirty[MAX_ROWS];


int (set_graphic_mode)(uint16_t submode) {
    reg86_t r;
    memset(&r, 0, sizeof(r));
    r.intno = 0x10; r.ah = 0x4F; r.al = 0x02;
    r.bx = submode | BIT(14);
    if (sys_int86(&r) != 0) { printf("Set graphic mode failed\n"); return 1; }
    return 0;
}

int (set_frame_buffer)(uint16_t mode) {
    memset(&mode_info, 0, sizeof(mode_info));
    if (vbe_get_mode_info(mode, &mode_info)) return 1;

    unsigned bpp = (mode_info.BitsPerPixel + 7) / 8;
    row_bytes = (size_t)mode_info.XResolution * bpp;
    buf_size  = row_bytes * mode_info.YResolution;

    struct minix_mem_range mr;
    mr.mr_base  = mode_info.PhysBasePtr;
    mr.mr_limit = mr.mr_base + buf_size - 1;
    if (sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr)) {
        printf("Physical memory error\n"); return 1;
    }
    frame_buffer = vm_map_phys(SELF, (void *)mr.mr_base, buf_size);
    if (frame_buffer == MAP_FAILED) { printf("VM map error\n"); return 1; }

    back_buffer = malloc(buf_size);
    if (!back_buffer) { printf("Back buffer alloc error\n"); return 1; }

    memset(back_buffer,  0, buf_size);
    memset(frame_buffer, 0, buf_size);
    memset(dirty, 0, sizeof(dirty));
    return 0;
}

/*
 * Swap com dirty-row bitmap:
 *   - Só copia para a VRAM as linhas marcadas como sujas neste frame
 *   - Tipicamente 200-350 linhas (sprites + fundo limpo) em vez de 768
 *   - Sem memcmp — o dirty bit já sabe quais linhas mudaram
 */
int vg_perform_swap(void) {
    if (!back_buffer || !frame_buffer) return 0;

    uint16_t yres = mode_info.YResolution;
    for (uint16_t y = 0; y < yres; y++) {
        if (!dirty[y]) continue;
        dirty[y] = 0;
        memcpy(frame_buffer + y * row_bytes,
               back_buffer  + y * row_bytes,
               row_bytes);
    }
    return 0;
}

/* ---- Desenho — escreve no back_buffer e marca linhas sujas ---- */

int vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color) {
    if (!back_buffer) return 1;
    if (x >= mode_info.XResolution || y >= mode_info.YResolution) return 1;
    unsigned bpp = (mode_info.BitsPerPixel + 7) / 8;
    uint8_t *p = back_buffer + (size_t)y * row_bytes + (size_t)x * bpp;
    uint32_t mc = (mode_info.BitsPerPixel < 32)
                ? color & ((1u << mode_info.BitsPerPixel) - 1) : color;
    for (unsigned i = 0; i < bpp; i++) p[i] = (mc >> (8*i)) & 0xFF;
    dirty[y] = 1;
    return 0;
}

int (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t len, uint32_t color) {
    for (unsigned i = 0; i < len; i++) vg_draw_pixel((uint16_t)(x+i), y, color);
    return 0;
}

int (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color) {
    for (unsigned i = 0; i < h; i++) vg_draw_hline(x, (uint16_t)(y+i), w, color);
    return 0;
}

int (vg_draw_char)(uint16_t x, uint16_t y, char c, uint32_t color) {
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';

    if ((unsigned char)c >= 128 || (font5x7[(uint8_t)c][0] == 0 && c != ' ')) return 0;

    for (int row = 0; row < FONT_H; row++) {
        uint8_t bits = font5x7[(uint8_t)c][row];
        for (int col = 0; col < FONT_W; col++) {
            // msb first
            if (bits & (0x10 >> col)) {
                vg_draw_pixel(x + col, y + row, color);
            }
        }
    }
    return 0;
}

int (vg_draw_text)(uint16_t x, uint16_t y, const char *str, uint32_t color) {
  if (str == NULL) return 1;
    uint16_t cx = x;
    for (int i = 0; str[i] != '\0'; i++) {
        vg_draw_char(cx, y, str[i], color);
        cx += FONT_W + FONT_GAP;
    }
    return 0;
}

void vg_mark_all_dirty(void) {
    for (int y = 0; y < mode_info.YResolution; y++)
        dirty[y] = 1;
}


int print_xpm(xpm_map_t xpm, uint16_t x, uint16_t y) {
    xpm_image_t img;
    uint8_t *colors = xpm_load(xpm, XPM_INDEXED, &img);
    if (!colors) return 1;
    for (int h = 0; h < img.height; h++)
        for (int w = 0; w < img.width; w++)
            vg_draw_pixel((uint16_t)(x+w), (uint16_t)(y+h), *colors++);
    return 0;
}

/* Limpa rectângulo no back_buffer e marca as linhas como sujas */
void vg_fast_clear(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t color) {
    if (!back_buffer) return;
    uint16_t xres = mode_info.XResolution;
    uint16_t yres = mode_info.YResolution;
    unsigned bpp  = (mode_info.BitsPerPixel + 7) / 8;
    if (x >= xres || y >= yres) return;
    if ((uint32_t)x + w > xres) w = (uint16_t)(xres - x);
    if ((uint32_t)y + h > yres) h = (uint16_t)(yres - y);
    for (uint16_t row = y; row < (uint16_t)(y+h); row++) {
        uint8_t *ptr = back_buffer + (size_t)row * row_bytes + (size_t)x * bpp;
        memset(ptr, color, (size_t)w * bpp);
        dirty[row] = 1;
    }
}

/* Blit rápido: escreve sprite no back_buffer, marca linhas sujas */
void vg_blit_sprite(int ox, int oy, uint16_t sw, uint16_t sh,
                    const uint8_t *pixels, uint8_t transp) {
    if (!back_buffer) return;
    uint16_t xres = mode_info.XResolution;
    uint16_t yres = mode_info.YResolution;

    for (int row = 0; row < (int)sh; row++) {
        int sy = oy + row;
        if (sy < 0)           { pixels += sw; continue; }
        if (sy >= (int)yres)    break;

        uint8_t *dst_row = back_buffer + (size_t)sy * row_bytes;
        int wrote = 0;

        for (int col = 0; col < (int)sw; col++) {
            uint8_t c = pixels[col];
            if (c == transp) continue;
            int sx = ox + col;
            if (sx < 0 || sx >= (int)xres) continue;
            dst_row[sx] = c;
            wrote = 1;
        }
        if (wrote) dirty[sy] = 1;
        pixels += sw;
    }
}
