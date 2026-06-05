#include "weaponMissile.h"
#include "assets/attacks.h"
#include "graphic.h"

#include <stdlib.h>
#include <string.h>

static int isqrt(int v) {
  if (v <= 0)
    return 0;
  int x = v, y = (x + 1) / 2;
  while (y < x) {
    x = y;
    y = (x + v / x) / 2;
  }
  return x;
}

static int dist2(int ax, int ay, int bx, int by) {
  int dx = bx - ax, dy = by - ay;
  return dx * dx + dy * dy;
}

static int clamp(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

static int nearest_enemy(Enemy **enemies, int count, int ox, int oy) {
  int best = -1, best_d2 = 0x7FFFFFFF;
  for (int i = 0; i < count; i++) {
    if (enemies[i] == NULL || enemy_is_dead(enemies[i]))
      continue;
    int ex = enemies[i]->sprite->x + enemies[i]->sprite->display_w / 2;
    int ey = enemies[i]->sprite->y + enemies[i]->sprite->display_h / 2;
    int d2 = dist2(ox, oy, ex, ey);
    if (d2 < best_d2) {
      best_d2 = d2;
      best = i;
    }
  }
  return best;
}

static bool target_alive(Enemy **enemies, int count, int idx) {
  if (idx < 0 || idx >= count)
    return false;
  return enemies[idx] != NULL && !enemy_is_dead(enemies[idx]);
}

static void fire_at(MissileData *md, int origin_x, int origin_y,
                    Enemy **enemies, int count, int target_idx) {
  if (target_idx < 0)
    return;

  Projectile *p = NULL;
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (!md->pool[i].active) {
      p = &md->pool[i];
      break;
    }
  }
  if (p == NULL)
    return;

  Enemy *t = enemies[target_idx];
  int tx = t->sprite->x + t->sprite->img.width / 2;
  int ty = t->sprite->y + t->sprite->img.height / 2;

  int dx = tx - origin_x;
  int dy = ty - origin_y;
  int d = isqrt(dx * dx + dy * dy);
  if (d == 0)
    d = 1;

  p->lifeTime = 60;
  p->vx = (int16_t)(dx * md->speed) / d;
  p->vy = (int16_t)(dy * md->speed) / d;
  p->x = (int16_t)origin_x;
  p->y = (int16_t)origin_y;
  p->damage = t->max_hp * 2;
  p->active = true;
  p->homing = true;
  p->target_idx = target_idx;
  p->turn_rate = md->turn_rate;
}

static void steer(Projectile *p, Enemy **enemies, int count) {
  if (!p->homing)
    return;

  if (!target_alive(enemies, count, p->target_idx)) {
    p->target_idx = nearest_enemy(enemies, count, p->x, p->y);
    if (p->target_idx < 0) {
      p->homing = false;
      return;
    }
  }

  Enemy *t = enemies[p->target_idx];
  int tx = t->sprite->x + t->sprite->display_w / 2;
  int ty = t->sprite->y + t->sprite->display_h / 2;

  int dx = tx - p->x;
  int dy = ty - p->y;
  int d = isqrt(dx * dx + dy * dy);
  if (d == 0)
    return;
  int speed = isqrt((int)p->vx * (int)p->vx + (int)p->vy * (int)p->vy);
  if (speed == 0)
    speed = 1;

  int desired_vx = dx * speed / d;
  int desired_vy = dy * speed / d;

  int diff_x = desired_vx - p->vx;
  int diff_y = desired_vy - p->vy;
  diff_x = clamp(diff_x, -p->turn_rate, p->turn_rate);
  diff_y = clamp(diff_y, -p->turn_rate, p->turn_rate);

  p->vx += (int16_t)diff_x;
  p->vy += (int16_t)diff_y;
}

static void missile_update(Weapon *w, Player *player, Enemy **enemies,
                           int count, int sw, int sh) {
  MissileData *md = (MissileData *)w->data;
  if (md == NULL || player == NULL)
    return;

  if (md->cooldown_cur > 0) {
    md->cooldown_cur--;
  } else {
    int ox = player->sprite->x + player->sprite->display_w / 2;
    int oy = player->sprite->y + player->sprite->display_h / 2;
    for (int s = 0; s < md->num_per_shot; s++) {
      int t = nearest_enemy(enemies, count, ox, oy);
      fire_at(md, ox, oy, enemies, count, t);
    }
    md->cooldown_cur = md->cooldown_max;
  }

  for (int i = 0; i < MAX_PROJECTILES; i++) {
    Projectile *p = &md->pool[i];
    if (!p->active)
      continue;

    if (--p->lifeTime <= 0) {
      p->active = false;
      continue;
    }

    steer(p, enemies, count);

    p->x += (int16_t)(p->vx / 10);
    p->y += (int16_t)(p->vy / 10);

    if (p->x < 0 || p->y < 0 || p->x >= sw || p->y >= sh) {
      p->active = false;
      continue;
    }

    for (int ei = 0; ei < count; ei++) {
      Enemy *e = enemies[ei];
      if (e == NULL || enemy_is_dead(e))
        continue;
      bool hx = (p->x >= e->sprite->x) &&
                (p->x < e->sprite->x + e->sprite->display_w);
      bool hy = (p->y >= e->sprite->y) &&
                (p->y < e->sprite->y + e->sprite->display_h);
      if (hx && hy) {
        enemy_take_damage(e, p->damage);
        p->active = false;
        break;
      }
    }
  }
}

static void missile_draw(Weapon *w) {
  MissileData *md = (MissileData *)w->data;
  if (md == NULL || md->sprite_template == NULL)
    return;

  for (int i = 0; i < MAX_PROJECTILES; i++) {
    const Projectile *p = &md->pool[i];
    if (!p->active)
      continue;

    md->sprite_template->x = p->x - md->sprite_template->img.width / 2;
    md->sprite_template->y = p->y - md->sprite_template->img.height / 2;
    sprite_draw(md->sprite_template);
  }
}

static void missile_upgrade(Weapon *w) {
  MissileData *md = (MissileData *)w->data;
  if (md == NULL)
    return;
  switch (w->level) {
  case 2:
    md->cooldown_max -= 15;
    break;
  case 3:
    md->turn_rate += 1;
    break;
  case 4:
    md->cooldown_max -= 15;
    break;
  case 5:
    md->num_per_shot += 1;
    break;
  case 6:
    md->cooldown_max -= 15;
    break;
  case 7:
    md->turn_rate += 2;
    break;
  case 8:
    md->num_per_shot += 1;
    break;
  case 9:
    md->speed += 20;
    break;
  case 10:
    md->num_per_shot += 2;
    md->cooldown_max = 20;
    md->turn_rate += 3;
    md->speed += 30;
    break;
  default:
    if (md->cooldown_max > 20)
      md->cooldown_max -= 5;
    break;
  }
}
Weapon *missile_weapon_create(void) {
  Weapon *w = (Weapon *)malloc(sizeof(Weapon));
  if (w == NULL)
    return NULL;

  MissileData *md = (MissileData *)malloc(sizeof(MissileData));
  if (md == NULL) {
    free(w);
    return NULL;
  }
  memset(md, 0, sizeof(*md));
  md->sprite_template = sprite_create((xpm_map_t)blackHole, 0, 0, 0, 0);
  md->cooldown_max = 100;
  md->cooldown_cur = 100;
  md->speed = 100;
  md->size = 2;
  md->num_per_shot = 1;
  md->turn_rate = 3;

  w->type = WEAPON_MISSILE;
  w->level = 1;
  w->update = missile_update;
  w->draw = missile_draw;
  w->upgrade = missile_upgrade;
  w->data = md;

  return w;
}

void missile_weapon_destroy(Weapon *w) {
  if (w == NULL)
    return;
  MissileData *md = (MissileData *)w->data;
  if (md)
    sprite_destroy(md->sprite_template);
  free(md);
  free(w);
}
