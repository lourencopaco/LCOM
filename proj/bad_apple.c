#include "bad_apple.h"
#include "graphic.h"
#include <stdio.h>

#define BA_SCALE 24

static FILE *ba_file = NULL;
static uint8_t frame_buf[BA_FRAME_BYTES];

bool ba_open(void) {
  const char *paths[] = {
      "/home/lcom/labs/proj/bad_apple.bin",
      "/home/lcom/labs/shared/grupo_2leic05_5/proj/bad_apple.bin",
      "/home/lcom/labs/shared/proj/bad_apple.bin",
      "/home/lcom/labs/grupo_2leic05_5/proj/bad_apple.bin",
      "/home/lcom/labs/g05/proj/bad_apple.bin",
      "bad_apple.bin",
      "../bad_apple.bin"
  };
  
  for (int i = 0; i < 7; i++) {
      ba_file = fopen(paths[i], "rb");
      if (ba_file) {
          printf("Success! Found bad_apple.bin at: %s\n", paths[i]);
          return true;
      }
  }
  
  printf("Error: Could not find bad_apple.bin in any known path.\n");
  return false;
}

void ba_close(void) {
  if (ba_file) {
    fclose(ba_file);
    ba_file = NULL;
  }
}

bool ba_next_frame(void) {
  if (!ba_file)
    return false;
  return fread(frame_buf, 1, BA_FRAME_BYTES, ba_file) == BA_FRAME_BYTES;
}

void ba_draw(int screen_x, int screen_y) {
  for (int y = 0; y < BA_H; y++) {
    for (int x = 0; x < BA_W; x++) {
      int bit_index = y * BA_W + x;
      uint8_t byte = frame_buf[bit_index / 8];
      bool white = (byte >> (7 - (bit_index % 8))) & 1;
      uint32_t color = white ? 1 : 0;

      for (int dy = 0; dy < BA_SCALE; dy++)
        for (int dx = 0; dx < BA_SCALE; dx++)
          vg_draw_pixel(screen_x + x * BA_SCALE + dx,
                        screen_y + y * BA_SCALE + dy, color);
    }
  }
}
