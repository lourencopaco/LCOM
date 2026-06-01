#include "foxy.h"
#include "graphic.h"
#include <stdio.h>

static FILE *foxy_file = NULL;
static uint8_t frame_buf[FOXY_FRAME_BYTES];
static bool is_done = false;

bool foxy_open(void) {
  is_done = false;
  foxy_file = fopen("/home/lcom/labs/proj/foxy.bin", "rb");
  return foxy_file != NULL;
}

void foxy_close(void) {
  if (foxy_file) {
    fclose(foxy_file);
    foxy_file = NULL;
  }
}

bool foxy_next_frame(void) {
  if (!foxy_file)
    return false;
  if (fread(frame_buf, 1, FOXY_FRAME_BYTES, foxy_file) != FOXY_FRAME_BYTES) {
    is_done = true;
    return false;
  }
  return true;
}

bool foxy_done(void) { return is_done; }

void foxy_draw(int screen_x, int screen_y) {
  for (int y = 0; y < FOXY_H; y++) {
    for (int x = 0; x < FOXY_W; x++) {
      int bit_index = y * FOXY_W + x;
      uint8_t byte = frame_buf[bit_index / 8];
      bool white = (byte >> (7 - (bit_index % 8))) & 1;
      uint32_t color = white ? 15 : 0;

      for (int dy = 0; dy < FOXY_SCALE; dy++)
        for (int dx = 0; dx < FOXY_SCALE; dx++)
          vg_draw_pixel(screen_x + x * FOXY_SCALE + dx,
                        screen_y + y * FOXY_SCALE + dy, color);
    }
  }
}
