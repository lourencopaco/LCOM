#ifndef _ENEMY_H_
#define _ENEMY_H_

#include "animation.h"
#include "graphic.h"
#include <lcom/lcf.h>

#define SPAWN_ENEMY_MAKE 0x12 // make code da tecla 'E'
#define MAX_ENEMIES 200

typedef struct {
  sprite_t *sprite;
  int speed;
  int initial_speed;
  int hp;
  int max_hp;
  int attack;
  int xp_reward;
} Enemy;

Enemy *create_enemy(xpm_map_t xpm, int start_x, int start_y);
void destroy_enemy(Enemy *e);
void update_enemy_movement(Enemy *e, int player_x, int player_y, int screen_w,
                           int screen_h);
void enemy_take_damage(Enemy *e, int damage);
bool enemy_is_dead(Enemy *e);
bool enemy_collides_with_player(Enemy *e, sprite_t *player_sprite);

#endif
