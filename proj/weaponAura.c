#include "weaponAura.h"
#include "graphic.h"
#include <stdlib.h>
#include <string.h>

// static int isqrt_a(int v) {
//   if (v <= 0)
//     return 0;
//   int x = v, y = (x + 1) / 2;
//   while (y < x) {
//     x = y;
//     y = (x + v / x) / 2;
//   }
//   return x;
// }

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

static void aura_update(Weapon *w, Player *player, Enemy **enemies, int count,
                        int sw, int sh) {
  (void)sw;
  (void)sh;
  AuraData *ad = (AuraData *)w->data;
  if (ad == NULL || player == NULL)
    return;

  if (ad->cooldown_cur > 0) {
    ad->cooldown_cur--;
    return;
  }
  ad->cooldown_cur = ad->cooldown_max;

  int px = player->sprite->x + player->sprite->display_w / 2;
  int py = player->sprite->y + player->sprite->display_h / 2;
  int r2 = ad->radius * ad->radius;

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

static void aura_draw(Weapon *w) { (void)w; }

void aura_draw_at(Weapon *w, Player *player) {
  if (w == NULL || player == NULL)
    return;
  AuraData *ad = (AuraData *)w->data;
  if (ad == NULL)
    return;

  int px = player->sprite->x + player->sprite->display_w / 2;
  int py = player->sprite->y + player->sprite->display_h / 2;

  uint8_t color = (ad->cooldown_cur < ad->cooldown_max / 4) ? 13 : 5;

  draw_circle(px, py, ad->radius, color);
  draw_circle(px, py, ad->radius - 1, color);
}

static void aura_upgrade(Weapon *w) {
  AuraData *ad = (AuraData *)w->data;
  if (ad == NULL)
    return;
  switch (w->level) {
  case 2:
    ad->radius += 15;
    break;
  case 3:
    ad->damage += 5;
    break;
  case 4:
    ad->cooldown_max -= 10;
    break;
  case 5:
    ad->radius += 20;
    break;
  case 6:
    ad->damage += 10;
    break;
  case 7:
    ad->cooldown_max -= 10;
    break;
  case 8:
    ad->radius += 25;
    break;
  case 9:
    ad->damage += 15;
    break;
  case 10:
    ad->radius += 40;
    ad->damage += 30;
    ad->cooldown_max = 20;
    break;
  default:
    if (ad->cooldown_max > 20)
      ad->cooldown_max -= 5;
    break;
  }
}

Weapon *aura_weapon_create(void) {
  Weapon *w = (Weapon *)malloc(sizeof(Weapon));
  if (w == NULL)
    return NULL;

  AuraData *ad = (AuraData *)malloc(sizeof(AuraData));
  if (ad == NULL) {
    free(w);
    return NULL;
  }

  ad->radius = 120;
  ad->damage = 100;
  ad->cooldown_max = 60;
  ad->cooldown_cur = 60;

  w->type = WEAPON_AURA;
  w->level = 1;
  w->update = aura_update;
  w->draw = aura_draw;
  w->upgrade = aura_upgrade;
  w->data = ad;

  return w;
}

void aura_weapon_destroy(Weapon *w) {
  if (w == NULL)
    return;
  free(w->data);
  free(w);
}
