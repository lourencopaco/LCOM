#include "weaponZone.h"
#include "player.h"
#include "spawner.h"
#include "weapon.h"
#include <stdlib.h>
#include <string.h>

static void draw_circle(int cx, int cy, int r, uint8_t color) {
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
    if (d < 0) {
      d += 2 * x + 3;
    } else {
      d += 2 * (x - y) + 5;
      y--;
    }
    x++;
  }
}

static void zone_update(Weapon *w, Player *player, Enemy **enemies, int count,
                        int sw, int sh) {
  (void)sw;
  (void)sh;

  ZoneData *az = (ZoneData *)w->data;

  if (az == NULL || player == NULL)
    return;

  if (az->cooldown_cur > 0) {
    az->cooldown_cur--;
    return;
  }

  az->cooldown_cur = az->cooldown_max;

  int x = rand() % SCREEN_W;
  int y = rand() % SCREEN_H;
  int r2 = az->radius * az->radius;

  for (int i = 0; i < count; i++) {
    if (enemies[i] == NULL || enemy_is_dead(enemies[i]))
      continue;
    int ex = enemies[i]->sprite->x + enemies[i]->sprite->display_w / 2;
    int ey = enemies[i]->sprite->y + enemies[i]->sprite->display_h / 2;
    int dx = ex - x, dy = ey - y;
    if (dx * dx + dy * dy <= r2)
      enemy_take_damage(enemies[i], az->damage);
  }
}

static void zone_draw(Weapon *w) { (void)w; }

void zone_draw_at(Weapon *w, Player *player) {
  if (w == NULL || player == NULL)
    return;
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL)
    return;

  int px = az->x;
  int py = az->y;

  uint8_t color = (az->cooldown_cur < az->cooldown_max / 4) ? 14 : 10;

  draw_circle(px, py, az->radius, color);
  draw_circle(px, py, az->radius - 1, color);
  draw_circle(px, py, az->radius - 2, color);
}

static void zone_upgrade(Weapon *w) {
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL)
    return;
  switch (w->level) {
  case 2:
    az->radius += 15;
    break;
  case 3:
    az->damage += 5;
    break;
  case 4:
    az->cooldown_max -= 10;
    break;
  case 5:
    az->radius += 20;
    break;
  case 6:
    az->damage += 10;
    break;
  case 7:
    az->cooldown_max -= 10;
    break;
  case 8:
    az->radius += 25;
    break;
  case 9:
    az->damage += 15;
    break;
  case 10:
    az->radius += 40;
    az->damage += 30;
    az->cooldown_max = 10;
    break;
  default:
    if (az->cooldown_max > 20)
      az->cooldown_max -= 5;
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

  az->radius = 120;
  az->damage = 50;
  az->cooldown_max = 60;
  az->cooldown_cur = 60;
  az->cooldown_interval = 300;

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
