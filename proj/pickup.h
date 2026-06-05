#ifndef _PICKUP_H_
#define _PICKUP_H_

#include "graphic.h"
#include "player.h"
#include <lcom/lcf.h>

#define MAX_PICKUPS 20
#define HP_BOTTLE_HEAL 20
#define HP_BOTTLE_CHANCE 100

typedef struct {
  sprite_t *sprite;
  bool active;
} Pickup;

extern Pickup pickups[MAX_PICKUPS];
extern int pickup_count;

void pickup_init(xpm_map_t xpm);
void pickup_spawn(int x, int y);
void pickup_update(Player *p);
void pickup_draw();
void pickup_cleanup();

#endif
