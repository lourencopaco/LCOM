#ifndef OBSTACLE_H
#define OBSTACLE_H

#include <stdint.h>
#include <stdbool.h>

#define OBSTACLE_WEIGHT 64
#define OBSTACLE_HEIGHT 64
#define OBSTACLE_MAX_ON_SCREEN 3

typedef enum {
    OBSTACLE_HORIZONTAL,
    OBSTACLE_VERTICAL,
    OBSTACLE_DIAGONAL,
    OBSTACLE_SERPENTINE,
    OBSTACLE_SPLITTER
} obstacle_type_t;

typedef struct {
    int x, y, w, h;
    int dx, dy;          // movimento em x e y
    int speed;
    bool active;

    obstacle_type_t type;

    int serp_timer;      // para o serpenteante
    bool has_split;      // para o splitter
} obstacle_t;


void obstacle_init(obstacle_t *o, int x, int y, int w, int h, int speed);
void obstacle_update(obstacle_t *o);
bool obstacle_is_offscreen(obstacle_t *o, int screen_h);

bool obstacle_collides(
    int ax, int ay, int aw, int ah,
    int bx, int by, int bw, int bh
);


#endif
