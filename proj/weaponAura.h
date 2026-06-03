#ifndef _WEAPON_AURA_H_
#define _WEAPON_AURA_H_

#include "animation.h"
#include "enemy.h"
#include "player.h"
#include "weapon.h"

typedef struct {
  int radius;
  int damage;
  int cooldown_max;
  int cooldown_cur;
} AuraData;

Weapon *aura_weapon_create(void);
void aura_weapon_destroy(Weapon *w);
void aura_draw_at(Weapon *w, Player *player);

#endif
