#include "weaponZone.h"
#include "graphic.h"
#include "player.h"
#include "spawner.h"
#include "weapon.h"
#include <stdlib.h>
#include <string.h>

#define ZONE_ACTIVE_TICKS 300
#define ZONE_COOLDOWN_TICKS 900

static void draw_circle(int cx, int cy, int r, uint8_t color) {
  if (r <= 0)
    return;
  int x = 0, y = r, d = 1 - r;
  while (x <= y) {
    vg_draw_pixel((uint16_t)(cx + x), (uint16_t)(cy + y), color);
    vg_draw_pixel((uint16_t)(cx - x), (uint16_t)(cy + y), color);
    vg_draw_pixel((uint16_t)(cx + x), (uint16_t)(cy - y), color);
    vg_draw_pixel((uint16_t)(cx - x), (uint16_t)(cy - y), color);
    vg_draw_pixel((uint16_t)(cx + y), (uint16_t)(cy + x), color);
    vg_draw_pixel((uint16_t)(cx - y), (uint16_t)(cy + x), color);
    vg_draw_pixel((uint16_t)(cx + y), (uint16_t)(cy - x), color);
    vg_draw_pixel((uint16_t)(cx - y), (uint16_t)(cy - x), color);
    if (d < 0)
      d += 2 * x + 3;
    else {
      d += 2 * (x - y) + 5;
      y--;
    }
    x++;
  }
}

static void zone_pick_position(ZoneData *az, Player *player) {
  int px = player->sprite->x + player->sprite->display_w / 2;
  int py = player->sprite->y + player->sprite->display_h / 2;
  int min_dist = 80;

  for (int attempt = 0; attempt < 10; attempt++) {
    int nx = az->radius + rand() % (SCREEN_W - 2 * az->radius);
    int ny = az->radius + rand() % (SCREEN_H - 2 * az->radius);
    int dx = nx - px, dy = ny - py;
    if (dx * dx + dy * dy >= min_dist * min_dist) {
      az->x = nx;
      az->y = ny;
      return;
    }
  }
  az->x = az->radius + rand() % (SCREEN_W - 2 * az->radius);
  az->y = az->radius + rand() % (SCREEN_H - 2 * az->radius);
}

static void zone_update(Weapon *w, Player *player, Enemy **enemies, int count,
                        int sw, int sh) {
  (void)sw;
  (void)sh;
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL || player == NULL)
    return;

  az->timer--;

  if (az->active) {

    int r2 = az->radius * az->radius;
    for (int i = 0; i < count; i++) {
      if (enemies[i] == NULL || enemy_is_dead(enemies[i]))
        continue;
      int ex = enemies[i]->sprite->x + enemies[i]->sprite->display_w / 2;
      int ey = enemies[i]->sprite->y + enemies[i]->sprite->display_h / 2;
      int dx = ex - az->x, dy = ey - az->y;
      if (dx * dx + dy * dy <= r2)
        enemy_take_damage(enemies[i], az->damage);
    }

    if (az->timer <= 0) {

      az->active = false;
      az->timer = az->inactive_max;
    }
  } else {
    if (az->timer <= 0) {

      zone_pick_position(az, player);
      az->active = true;
      az->timer = az->active_max;
    }
  }
}

static void zone_draw(Weapon *w) { (void)w; }

void zone_draw_at(Weapon *w, Player *player) {
  (void)player;
  if (w == NULL)
    return;
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL || !az->active)
    return;

  uint8_t color;
  int threshold = az->active_max / 4;
  color = (az->timer <= threshold) ? 14 : 11;

  draw_circle(az->x, az->y, az->radius, color);
  draw_circle(az->x, az->y, az->radius - 1, color);
  draw_circle(az->x, az->y, az->radius - 2, color);
}

static void zone_upgrade(Weapon *w) {
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL)
    return;
  switch (w->level) {
  case 2:
    az->damage += 3;
    az->radius += 10;
    break;
  case 3:
    az->damage += 3;
    break;
  case 4:
    az->inactive_max = 750;
    break;
  case 5:
    az->damage += 5;
    az->radius += 15;
    break;
  case 6:
    az->damage += 5;
    break;
  case 7:
    az->inactive_max = 600;
    break;
  case 8:
    az->damage += 8;
    az->radius += 20;
    break;
  case 9:
    az->damage += 8;
    break;
  case 10:
    az->damage += 15;
    az->radius += 30;
    az->inactive_max = 480;
    break;
  default:
    az->damage += 2;
    break;
  }
}

Weapon *zone_weapon_create(void) {
  Weapon *w = (Weapon *)malloc(sizeof(Weapon));
  if (w == NULL)
    return NULL;

  ZoneData *az = (ZoneData *)malloc(sizeof(ZoneData));
  if (az == NULL) {
    free(w);
    return NULL;
  }

  az->radius = 80;
  az->damage = 5;
  az->active_max = 300;
  az->inactive_max = 900;
  az->timer = 0;
  az->active = false;
  az->x = SCREEN_W / 2;
  az->y = SCREEN_H / 2;

  w->type = WEAPON_ZONE;
  w->level = 1;
  w->update = zone_update;
  w->draw = zone_draw;
  w->upgrade = zone_upgrade;
  w->data = az;
  return w;
}

void zone_weapon_destroy(Weapon *w) {
  if (w == NULL)
    return;
  free(w->data);
  free(w);
}
