#ifndef BAD_APPLE_H
#define BAD_APPLE_H

#include <stdbool.h>
#include <stdint.h>

#define BA_W 32
#define BA_H 32
#define BA_FRAME_BYTES (BA_W * BA_H / 8)

bool ba_open(void);
void ba_close(void);
bool ba_next_frame(void);
void ba_draw(int screen_x, int screen_y);

#endif
