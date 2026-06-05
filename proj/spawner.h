#ifndef _SPAWNER_H_
#define _SPAWNER_H_

#include "enemy.h"
#include "player.h"
#include "weapon.h"
#include "weaponMissile.h"

#define SPAWN_INTERVAL_START 300
#define SPAWN_INTERVAL_MIN 60
#define SPAWN_ACCEL_EVERY 1800
#define SPAWN_ACCEL_STEP 20

#define ENEMY_SCALE_EVERY 1800
#define ENEMY_HP_BONUS 25
#define ENEMY_ATK_BONUS 3
#define ENEMY_SPEED_BONUS 1

#define SCREEN_W 1024
#define SCREEN_H 768

extern int spawn_interval;
extern int spawn_timer;
extern int game_ticks;
extern int enemy_hp_bonus;
extern int enemy_atk_bonus;
extern int enemy_spd_bonus;

void spawn_position(int *out_x, int *out_y);
void try_spawn_enemy(Enemy **enemies, int *count);
void clear_all_enemies(Enemy **enemies, int *count);
void reset_game(Player *player, Enemy **enemies, int *count, Weapon **weapons,
                int weapon_count);

#endif
