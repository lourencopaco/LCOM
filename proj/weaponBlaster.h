#ifndef _WEAPON_BLASTER_H_
#define _WEAPON_BLASTER_H_

#include "enemy.h"
#include "player.h"
#include "weapon.h"

#define MAX_BLASTERS 10

typedef struct {
  int x, y;
  int angle;
  int beam_timer;
  int beam_tx;
  int beam_ty;
} Blaster;

typedef struct {
  Blaster blasters[MAX_BLASTERS];
  int count;
  int cooldown_cur;
  int cooldown_max;
  int damage;
  int beam_duration;
} BlasterData;

Weapon *blaster_weapon_create(void);
void blaster_weapon_destroy(Weapon *w);

#endif
