#ifndef _PROJECTILE_H_
#define _PROJECTILE_H_

#include <stdbool.h>
#include <stdint.h>

#define MAX_PROJECTILES 32

typedef struct {
  int16_t x, y;
  int16_t vx, vy;
  int damage;
  bool active;

  bool homing;
  int target_idx;
  int turn_rate;
  int lifeTime;

} Projectile;

#endif
