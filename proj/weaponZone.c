#include "weaponZone.h"
#include "graphic.h"
#include "player.h"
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

  ZoneData *zd = (ZoneData *)w->data;

  if (az == NULL || player == NULL)
    return;

  if (az->cooldown_cur > 0) {
    az->cooldown_cur--;
    return;
  }

  az->cooldown_cur = az->cooldown_max;

  int px = rand() % SCREEN_W;
  int py = rand() % SCREEN_H;
  int r2 = az->radius * az->radius;

  for (int i = 0; i < count; i++) {
    if (enemies[i] == NULL || enemy_is_dead(enemies[i]))
      continue;
    int ex = enemies[i]->sprite->x + enemies[i]->sprite->display_w / 2;
    int ey = enemies[i]->sprite->y + enemies[i]->sprite->display_h / 2;
    int dx = ex - px, dy = ey - py;
    if (dx * dx + dy * dy <= r2)
      enemy_take_damage(enemies[i], ad->damage);
  }
}

static void zone_draw(Weapon *w) { (void)w; }

void zone_draw_at(Weapon *w, Player *player) {
  if (w == NULL || player == NULL)
    return;
  ZoneData *az = (ZoneData *)w->data;
  if (az == NULL)
    return;

  int px = rand() % SCREEN_W;
  int py = rand() % SCREEN_H;

  uint8_t color = (az->cooldown_cur < az->cooldown_max / 4) ? 12 : 4;
}
