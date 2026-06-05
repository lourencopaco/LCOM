#include "spawner.h"
#include "assets/attacks.h"
#include "assets/mage.h"
#include "assets/slime.h"

#include <lcom/lcf.h>
#include <string.h>

extern int timer_counter;

int spawn_interval = SPAWN_INTERVAL_START;
int spawn_timer = 0;
int game_ticks = 0;
int enemy_hp_bonus = 0;
int enemy_atk_bonus = 0;
int enemy_spd_bonus = 0;

void spawn_position(int *out_x, int *out_y) {
  int seed = timer_counter * 1103515245 + 12345;
  int side = (seed >> 16) % 4;
  int pos = (seed >> 8) & 0x7FFF;
  switch (side) {
  case 0:
    *out_x = pos % SCREEN_W;
    *out_y = 0;
    break;
  case 1:
    *out_x = pos % SCREEN_W;
    *out_y = SCREEN_H - 32;
    break;
  case 2:
    *out_x = 0;
    *out_y = pos % SCREEN_H;
    break;
  default:
    *out_x = SCREEN_W - 32;
    *out_y = pos % SCREEN_H;
    break;
  }
}

void try_spawn_enemy(Enemy **enemies, int *count) {
  if (*count >= MAX_ENEMIES)
    return;

  int slot = -1;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i] == NULL) {
      slot = i;
      break;
    }
  }
  if (slot == -1)
    return;

  int sx, sy;
  spawn_position(&sx, &sy);

  Enemy *e = create_enemy((xpm_map_t)slime_xpm, sx, sy);
  if (e == NULL)
    return;

  e->max_hp += enemy_hp_bonus;
  e->hp = e->max_hp;
  e->attack += enemy_atk_bonus;
  e->speed += enemy_spd_bonus;

  enemies[slot] = e;
  if (slot >= *count)
    *count = slot + 1;
}

void clear_all_enemies(Enemy **enemies, int *count) {
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i] != NULL) {
      destroy_enemy(enemies[i]);
      enemies[i] = NULL;
    }
  }
  *count = 0;
}

void reset_game(Player *player, Enemy **enemies, int *count, Weapon **weapons,
                int weapon_count) {
  player->hp = player->max_hp;
  player->xp = 0;
  player->level = 1;
  player->xp_to_next_level = 50;
  player->magic_power = 10;
  player->speed = 10;
  player->sprite->x = (SCREEN_W - 32) / 2;
  player->sprite->y = (SCREEN_H - 32) / 2;

  clear_all_enemies(enemies, count);

  spawn_interval = SPAWN_INTERVAL_START;
  spawn_timer = 0;
  game_ticks = 0;
  enemy_hp_bonus = 0;
  enemy_spd_bonus = 0;
  enemy_atk_bonus = 0;

  for (int wi = 0; wi < weapon_count; wi++) {
    if (weapons[wi] == NULL)
      continue;
    MissileData *md = (MissileData *)weapons[wi]->data;
    if (md != NULL) {
      for (int i = 0; i < MAX_PROJECTILES; i++)
        md->pool[i].active = false;
      md->cooldown_cur = md->cooldown_max;
    }
  }

  try_spawn_enemy(enemies, count);
}
