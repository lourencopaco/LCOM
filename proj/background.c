#include "background.h"
#include "graphic.h"
#include <lcom/lcf.h>
#include <stdlib.h>
#include <string.h>

#define TILE_W   32
#define TILE_H   32
#define SCREEN_W 1024
#define SCREEN_H 768

/* One prebuilt row of the screen (1024 bytes for 8bpp).
 * We build TILE_H of these rows once in bg_init(), then
 * memcpy them into the back buffer every frame. */
static uint8_t *tile_rows[TILE_H]; /* tile_rows[r] = one full screen row */
static int bg_ready = 0;

/* Access the back buffer directly — declared in graphic.c as static,
 * so we expose a helper there. We use vg_draw_pixel as a fallback,
 * but for real speed we write the prebuilt rows via a dedicated function. */

/* ------------------------------------------------------------------ */
/* We need write access to the back buffer.                            */
/* Add this function declaration to graphic.h and graphic.c:          */
/*   void vg_blit_row(uint16_t y, const uint8_t *row, uint16_t len);  */
/* See graphic.c addition below.                                       */
/* ------------------------------------------------------------------ */

extern void vg_blit_row(uint16_t y, const uint8_t *src, uint16_t len);

int bg_init(xpm_map_t xpm) {
  xpm_image_t img;
  uint8_t *pixmap = xpm_load(xpm, XPM_INDEXED, &img);
  if (pixmap == NULL)
    return 1;

  if (img.width != TILE_W || img.height != TILE_H) {
    free(pixmap);
    return 1;
  }

  /* Allocate TILE_H full-screen rows */
  for (int r = 0; r < TILE_H; r++) {
    tile_rows[r] = (uint8_t *)malloc(SCREEN_W);
    if (tile_rows[r] == NULL) {
      /* cleanup already allocated */
      for (int i = 0; i < r; i++) free(tile_rows[i]);
      free(pixmap);
      return 1;
    }
    /* Fill the row by repeating the tile horizontally */
    const uint8_t *src_row = pixmap + r * TILE_W;
    uint8_t *dst = tile_rows[r];
    for (int x = 0; x < SCREEN_W; x += TILE_W)
      memcpy(dst + x, src_row, TILE_W);
  }

  free(pixmap); /* tile data is now baked into tile_rows */
  bg_ready = 1;
  return 0;
}

void bg_destroy(void) {
  if (!bg_ready) return;
  for (int r = 0; r < TILE_H; r++) {
    free(tile_rows[r]);
    tile_rows[r] = NULL;
  }
  bg_ready = 0;
}

void bg_draw(void) {
  if (!bg_ready) return;
  /* Blit each screen row — tile repeats vertically with % TILE_H */
  for (int y = 0; y < SCREEN_H; y++)
    vg_blit_row((uint16_t)y, tile_rows[y % TILE_H], SCREEN_W);
}
