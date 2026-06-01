#ifndef FOXY_H
#define FOXY_H

#include <stdbool.h>
#include <stdint.h>

#define FOXY_W 64
#define FOXY_H 64
#define FOXY_SCALE 12
#define FOXY_FRAME_BYTES (FOXY_W * FOXY_H / 8)

bool foxy_open(void);
void foxy_close(void);
bool foxy_next_frame(void);
void foxy_draw(int screen_x, int screen_y);
bool foxy_done(void);

#endif
