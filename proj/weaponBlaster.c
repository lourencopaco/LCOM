#include "weaponBlaster.h"
#include "font.h"
#include "graphic.h"
#include <stdlib.h>
#include <string.h>

static int icos[360];
static int isin[360];
static int trig_ready = 0;

static int fast_sin1024(int deg) { // note. I did *not* program this
  // I found the fast sin online, and since this is not a math project
  // and I need those things to rotate I used it
  // I coded the fast cos, but... Ya it's just +90º
  deg = ((deg % 360) + 360) % 360;
  if (!trig_ready) {
    for (int a = 0; a < 360; a++) {
      if (a == 0 || a == 180)
        isin[a] = 0;
      else if (a < 180)
        isin[a] = (4 * a * (180 - a) * 1024) / (40500 - a * (180 - a));
      else
        isin[a] = -isin[360 - a];
    }
    for (int a = 0; a < 360; a++)
      icos[a] = isin[(a + 90) % 360];
    trig_ready = 1;
  }
  return isin[deg];
}
static int fast_cos1024(int deg) {
  fast_sin1024(0);
  deg = ((deg % 360) + 360) % 360;
  return icos[deg];
}
static int isqrt_b(int v) {
  if (v <= 0)
    return 0;
  int x = v, y = (x + 1) / 2;
  while (y < x) {
    x = y;
    y = (x + v / x) / 2;
  }
  return x;
}

static void draw_beam(int x1, int y1, int x2, int y2, uint8_t color,
                      int thickness) {
  int dx = x2 - x1, dy = y2 - y1;
  int steps = isqrt_b(dx * dx + dy * dy);
  if (steps == 0)
    return;
  for (int i = 0; i <= steps; i++) {
    int x = x1 + dx * i / steps;
    int y = y1 + dy * i / steps;
    for (int ox = -thickness; ox <= thickness; ox++)
      for (int oy = -thickness; oy <= thickness; oy++)
        vg_draw_pixel((uint16_t)(x + ox), (uint16_t)(y + oy), color);
  }
}

static void draw_blaster_sprite(int cx, int cy) {
  vg_draw_rectangle(cx - 8, cy - 5, 16, 10, 8);
  vg_draw_rectangle(cx - 5, cy - 2, 3, 3, 15);
  vg_draw_rectangle(cx + 2, cy - 2, 3, 3, 15);
  vg_draw_rectangle(cx - 3, cy + 2, 6, 2, 15);
}

static void blaster_update(Weapon *w, Player *player, Enemy **enemies,
                           int count, int sw, int sh) {
  (void)sw;
  (void)sh;
  BlasterData *bd = (BlasterData *)w->data;
  if (bd == NULL || player == NULL)
    return;

  int px = player->sprite->x + player->sprite->display_w / 2;
  int py = player->sprite->y + player->sprite->display_h / 2;
  int orbit_r = 60;

  for (int i = 0; i < bd->count; i++) {
    int angle_deg = (bd->blasters[i].angle / 100) % 360;
    bd->blasters[i].x = px + (fast_cos1024(angle_deg) * orbit_r / 1024);
    bd->blasters[i].y = py + (fast_sin1024(angle_deg) * orbit_r / 1024);
    bd->blasters[i].angle += 50;
    if (bd->blasters[i].angle >= 36000)
      bd->blasters[i].angle -= 36000;

    if (bd->blasters[i].beam_timer > 0) {
      bd->blasters[i].beam_timer--;

      int dir_x = fast_cos1024(angle_deg);
      int dir_y = fast_sin1024(angle_deg);
      int bx1 = bd->blasters[i].x;
      int by1 = bd->blasters[i].y;

      for (int ei = 0; ei < count; ei++) {
        if (enemies[ei] == NULL || enemy_is_dead(enemies[ei]))
          continue;
        int ex = enemies[ei]->sprite->x + enemies[ei]->sprite->display_w / 2;
        int ey = enemies[ei]->sprite->y + enemies[ei]->sprite->display_h / 2;

        int to_ex = ex - bx1, to_ey = ey - by1;
        if (to_ex * dir_x + to_ey * dir_y < 0)
          continue;

        int cross = to_ex * dir_y - to_ey * dir_x;
        if (cross < 0)
          cross = -cross;
        if (cross <= 24 * 1024)
          enemy_take_damage(enemies[ei], bd->damage);
      }
    }
  }

  if (bd->cooldown_cur > 0) {
    bd->cooldown_cur--;
    return;
  }
  bd->cooldown_cur = bd->cooldown_max;

  for (int i = 0; i < bd->count; i++) {
    int angle_deg = (bd->blasters[i].angle / 100) % 360;
    int dir_x = fast_cos1024(angle_deg);
    int dir_y = fast_sin1024(angle_deg);
    int bx1 = bd->blasters[i].x;
    int by1 = bd->blasters[i].y;

    bd->blasters[i].beam_tx = bx1 + dir_x * 1200 / 1024;
    bd->blasters[i].beam_ty = by1 + dir_y * 1200 / 1024;
    bd->blasters[i].beam_timer = bd->beam_duration;
  }
}

static void blaster_draw(Weapon *w) {
  BlasterData *bd = (BlasterData *)w->data;
  if (bd == NULL)
    return;

  for (int i = 0; i < bd->count; i++) {
    if (bd->blasters[i].beam_timer > 0) {
      uint8_t color =
          (bd->blasters[i].beam_timer > bd->beam_duration / 2) ? 15 : 11;
      draw_beam(bd->blasters[i].x, bd->blasters[i].y, bd->blasters[i].beam_tx,
                bd->blasters[i].beam_ty, color, 12);
    }
    draw_blaster_sprite(bd->blasters[i].x, bd->blasters[i].y);
  }
}

static void blaster_upgrade(Weapon *w) {
  BlasterData *bd = (BlasterData *)w->data;
  if (bd == NULL)
    return;
  if (bd->count < MAX_BLASTERS) {
    int i = bd->count;
    bd->blasters[i].angle = (36000 / (bd->count + 1)) * i;
    bd->blasters[i].beam_timer = 0;
    bd->count++;
    for (int j = 0; j < bd->count; j++)
      bd->blasters[j].angle = (36000 / bd->count) * j;
  }
  if (w->level % 2 == 0)
    bd->damage += 20;
  if (w->level == 10) {
    bd->cooldown_max = 600;
    bd->damage += 100;
  }
}

Weapon *blaster_weapon_create(void) {
  Weapon *w = (Weapon *)malloc(sizeof(Weapon));
  if (w == NULL)
    return NULL;

  BlasterData *bd = (BlasterData *)malloc(sizeof(BlasterData));
  if (bd == NULL) {
    free(w);
    return NULL;
  }
  memset(bd, 0, sizeof(*bd));

  bd->count = 1;
  bd->blasters[0].angle = 0;
  bd->blasters[0].beam_timer = 0;
  bd->cooldown_max = 600;
  bd->cooldown_cur = 600;
  bd->damage = 300000;
  bd->beam_duration = 30;

  w->type = WEAPON_BLASTER;
  w->level = 1;
  w->update = blaster_update;
  w->draw = blaster_draw;
  w->upgrade = blaster_upgrade;
  w->data = bd;

  return w;
}

void blaster_weapon_destroy(Weapon *w) {
  if (w == NULL)
    return;
  free(w->data);
  free(w);
}
