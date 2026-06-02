#include "player.h"
#include "assets/mage.h" 
#include <lcom/lcf.h>
#include <stdlib.h>

xpm_map_t mage_animation[12] = {
  (xpm_map_t)mage_f0,  (xpm_map_t)mage_f1,  (xpm_map_t)mage_f2,  
  (xpm_map_t)mage_f9,  (xpm_map_t)mage_f10, (xpm_map_t)mage_f11, 
  (xpm_map_t)mage_f3,  (xpm_map_t)mage_f4,  (xpm_map_t)mage_f5,  
  (xpm_map_t)mage_f6,  (xpm_map_t)mage_f7,  (xpm_map_t)mage_f8   
};

Player *create_player(xpm_map_t xpm, int start_x, int start_y) {
  Player *p = (Player *)malloc(sizeof(Player));
  if (p == NULL) return NULL;

  p->sprite = sprite_create(xpm, start_x, start_y, 0, 0);
  if (p->sprite == NULL) {
    free(p);
    return NULL;
  }

  // O TEU CÓDIGO
  for (int i = 0; i < 12; i++) {
    xpm_image_t img;
    p->animations[i] = xpm_load(mage_animation[i], XPM_INDEXED, &img);
  }
  
  p->current_dir = DIR_DOWN;
  p->current_frame = 0;
  p->anim_timer = 0;
  p->is_moving = false;

  // O CÓDIGO DELE
  p->speed = 10;
  p->max_hp = 100;
  p->hp = p->max_hp;
  p->xp = 0;
  p->level = 1;
  p->xp_to_next_level = 50;
  p->magic_power = 10;

  return p;
}

void destroy_player(Player *p) {
  if (p == NULL) return;
  if (p->sprite != NULL) sprite_destroy(p->sprite);
  free(p);
}

// A TUA FUNÇÃO
void update_player_animation(Player *p) {
  if (p == NULL || p->sprite == NULL) return;

  if (!p->is_moving) {
    p->current_frame = 0; 
  } else {
    p->anim_timer++;
    if (p->anim_timer > 5) { 
      p->current_frame = (p->current_frame + 1) % 3;
      p->anim_timer = 0;
    }
  }

  int index = p->current_dir * 3 + p->current_frame;
  p->sprite->pixmap = p->animations[index]; 
}

void update_player_movement(Player *p, bool up, bool down, bool left, bool right, int screen_w, int screen_h) {
  if (p == NULL || p->sprite == NULL) return;

  int16_t dx = 0;
  int16_t dy = 0;

  if (up) dy -= p->speed;
  if (down) dy += p->speed;
  if (left) dx -= p->speed;
  if (right) dx += p->speed;

  p->is_moving = (dx != 0 || dy != 0);
  if (dx > 0) p->current_dir = DIR_RIGHT;
  else if (dx < 0) p->current_dir = DIR_LEFT;
  else if (dy > 0) p->current_dir = DIR_DOWN;
  else if (dy < 0) p->current_dir = DIR_UP;

  if (dx != 0 && dy != 0) {
    dx = (dx * 7) / 10;
    dy = (dy * 7) / 10;
  }

  int16_t nx = p->sprite->x + dx;
  int16_t ny = p->sprite->y + dy;

  if (nx < 0) nx = 0;
  if (ny < 0) ny = 0;
  if (nx + p->sprite->img.width > screen_w) nx = screen_w - p->sprite->img.width;
  if (ny + p->sprite->img.height > screen_h) ny = screen_h - p->sprite->img.height;

  p->sprite->x = nx;
  p->sprite->y = ny;

  update_player_animation(p); 
}

void player_gain_xp(Player *p, int amount) {
  if (p == NULL) return;
  p->xp += amount;
  while (p->xp >= p->xp_to_next_level) {
    p->xp -= p->xp_to_next_level;
    player_level_up(p);
  }
}

void player_level_up(Player *p) {
  if (p == NULL) return;
  p->level++;
  p->xp_to_next_level = (int)(p->xp_to_next_level * 1.5);
  p->max_hp += 15;
  p->hp = p->max_hp;
  p->magic_power += 4;
  if (p->level % 2 == 0 && p->speed < 12) p->speed += 5;
  printf("Mago Level %d", p->level);
}


void player_take_damage(Player *p, int damage) {
  if (p == NULL) return;
  
  p->hp -= damage; 

  if (p->hp < 0) p->hp = 0;
  printf("Mago recebeu %d de dano! HP Atual: %d/%d\n", damage, p->hp, p->max_hp);
}

bool player_is_dead(Player *p) {
  if (p == NULL) return true;
  return (p->hp <= 0); 
}




