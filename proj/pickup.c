#include "pickup.h"
#include <stdlib.h>

Pickup pickups[MAX_PICKUPS];
int pickup_count = 0;
static const void *bottle_xpm = NULL;
void pickup_init(xpm_map_t xpm) {
  bottle_xpm = xpm;
  pickup_count = 0;
  memset(pickups, 0, sizeof(pickups));
}

void pickup_spawn(int x, int y) {
  if (pickup_count >= MAX_PICKUPS)
    return;
  for (int i = 0; i < MAX_PICKUPS; i++) {
    if (!pickups[i].active) {
      pickups[i].sprite = sprite_create((xpm_map_t)bottle_xpm, x, y, 0, 0);
      pickups[i].active = true;
      pickup_count++;
      return;
    }
  }
}

void pickup_update(Player *p) {
  for (int i = 0; i < MAX_PICKUPS; i++) {
    if (!pickups[i].active)
      continue;
    sprite_t *s = pickups[i].sprite;
    sprite_t *ps = p->sprite;
    if (s->x < ps->x + ps->display_w && s->x + s->display_w > ps->x &&
        s->y < ps->y + ps->display_h && s->y + s->display_h > ps->y) {
      p->hp += HP_BOTTLE_HEAL;
      if (p->hp > p->max_hp)
        p->hp = p->max_hp;
      sprite_destroy(pickups[i].sprite);
      pickups[i].active = false;
      pickup_count--;
    }
  }
}

void pickup_draw() {
  for (int i = 0; i < MAX_PICKUPS; i++) {
    if (pickups[i].active)
      sprite_draw_scaled(pickups[i].sprite, 45, 45);
  }
}

void pickup_cleanup() {
  for (int i = 0; i < MAX_PICKUPS; i++) {
    if (pickups[i].active) {
      sprite_destroy(pickups[i].sprite);
      pickups[i].active = false;
    }
  }
  pickup_count = 0;
}
