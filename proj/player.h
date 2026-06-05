#ifndef _PLAYER_H_
#define _PLAYER_H_

#include "animation.h"
#include "graphic.h"
#include <lcom/lcf.h>

typedef enum {
  DIR_DOWN = 0,
  DIR_LEFT = 1,
  DIR_RIGHT = 2,
  DIR_UP = 3
} Direction;

typedef struct {
  sprite_t *sprite;

  uint8_t *animations[12];
  Direction current_dir;
  int current_frame;
  int anim_timer;
  bool is_moving;

  int speed;
  int hp;
  int max_hp;
  int xp;
  int level;
  int xp_to_next_level;
  int magic_power;

  int16_t knockback_vx;
  int16_t knockback_vy;
  int iframes;
  int base_iframes;

} Player;

Player *create_player(xpm_map_t xpm, int start_x, int start_y);
void destroy_player(Player *p);
void update_player_movement(Player *p, bool up, bool down, bool left,
                            bool right, int screen_w, int screen_h);
void update_player_animation(Player *p);

bool player_gain_xp(Player *p, int amount);
bool player_level_up(Player *p);
void player_take_damage(Player *p, int damage);
bool player_is_dead(Player *p);
void player_take_damage_from(Player *p, int damage, int enemy_cx, int enemy_cy);

#endif
