#ifndef _WEAPON_ZONE_H_
#define _WEAPON_ZONE_H_

#include "enemy.h"
#include "player.h"
#include "weapon.h"
#include <stdbool.h>

typedef struct {
  int radius;
  int damage;
  int active_max;
  int inactive_max;
  int timer;
  bool active;
  int x;
  int y;
} ZoneData;

Weapon *zone_weapon_create(void);
void zone_weapon_destroy(Weapon *w);
void zone_draw_at(Weapon *w, Player *player);

#endif
