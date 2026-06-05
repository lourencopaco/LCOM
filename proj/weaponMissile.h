#ifndef _WEAPON_MISSILE_H_
#define _WEAPON_MISSILE_H_

#include "animation.h"
#include "projectile.h"
#include "weapon.h"

typedef struct {
  Projectile pool[MAX_PROJECTILES];
  sprite_t *sprite_template;

  int cooldown_max;
  int cooldown_cur;
  int speed;
  int size;
  int num_per_shot;
  int turn_rate;
} MissileData;

Weapon *missile_weapon_create(void);

void missile_weapon_destroy(Weapon *w);

#endif
