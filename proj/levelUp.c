#include "levelUp.h"
#include "font.h"
#include "graphic.h"
#include "weapon.h"
#include "weaponAura.h"
#include "weaponBlaster.h"
#include "weaponMissile.h"
#include "weaponZone.h"
#include <string.h>

static const WeaponType ALL_TYPES[] = {WEAPON_MISSILE, WEAPON_AURA,
                                       WEAPON_BLASTER, WEAPON_ZONE};

static const char *type_name(WeaponType t) {
  switch (t) {
  case WEAPON_MISSILE:
    return "MISSILE";
  case WEAPON_AURA:
    return "AURA";
  case WEAPON_BLASTER:
    return "BLASTER";
  case WEAPON_ZONE:
    return "ZONE";
  default:
    return "UNKNOWN";
  }
}

void levelup_generate_offers(LevelUpState *s, Weapon **weapons, int count) {
  int order[4] = {0, 1, 2, 3};

  for (int i = 3; i > 0; i--) {
    int j = rand() % (i + 1);
    int tmp = order[i];
    order[i] = order[j];
    order[j] = tmp;
  }

  for (int i = 0; i < 3; i++) {
    WeaponType t = ALL_TYPES[order[i]];
    s->offers[i].type = t;
    s->offers[i].weapon_idx = -1;
    s->offers[i].is_upgrade = false;
    for (int wi = 0; wi < count; wi++) {
      if (weapons[wi] && weapons[wi]->type == t) {
        s->offers[i].is_upgrade = true;
        s->offers[i].weapon_idx = wi;
        break;
      }
    }

    if (s->offers[i].is_upgrade &&
        weapons[s->offers[i].weapon_idx]->level >= 10) {

      const char *name = type_name(t);
      int j = 0;
      const char *pre = "MAXED OUT: ";
      char *lb = s->offers[i].label;
      while (*pre)
        lb[j++] = *pre++;
      while (*name)
        lb[j++] = *name++;
      lb[j] = '\0';
      s->offers[i].weapon_idx = -2;
      s->offers[i].is_upgrade = false;
      continue;
    }

    if (s->offers[i].is_upgrade) {
      char *lb = s->offers[i].label;
      int lv = weapons[s->offers[i].weapon_idx]->level;
      const char *name = type_name(t);
      int j = 0;
      const char *pre = "UPGRADE ";
      while (*pre)
        lb[j++] = *pre++;
      while (*name)
        lb[j++] = *name++;
      lb[j++] = ' ';
      lb[j++] = 'L';
      lb[j++] = 'v';
      lb[j++] = '0' + lv;
      lb[j++] = '-';
      lb[j++] = '>';
      lb[j++] = '0' + lv + 1;
      lb[j] = '\0';
    } else {
      const char *pre = "ADD ";
      const char *name = type_name(t);
      int j = 0;
      while (*pre)
        s->offers[i].label[j++] = *pre++;
      while (*name)
        s->offers[i].label[j++] = *name++;
      s->offers[i].label[j] = '\0';
    }
  }
}

void levelup_draw(LevelUpState *s, int cursor) {
  vg_draw_rectangle(100, 150, 600, 200, 0);
  vg_draw_text("LEVEL UP! CHOOSE:", 270, 160, 2, 14);
  for (int i = 0; i < 3; i++) {
    int y = 210 + i * 50;
    if (i == cursor)
      vg_draw_text(">", 110, y, 2, 14);
    vg_draw_text(s->offers[i].label, 140, y, 2, 15);
  }
}

void levelup_apply(LevelUpState *s, int choice, Weapon **weapons, int *count,
                   Player *p) {
  (void)p;
  LevelUpOffer *o = &s->offers[choice];
  if (o->weapon_idx == -2)
    return;
  if (o->is_upgrade) {
    weapon_upgrade(weapons[o->weapon_idx]);
  } else {
    if (*count >= MAX_WEAPONS)
      return;
    Weapon *w = NULL;
    if (o->type == WEAPON_MISSILE)
      w = missile_weapon_create();
    else if (o->type == WEAPON_AURA)
      w = aura_weapon_create();
    else if (o->type == WEAPON_BLASTER)
      w = blaster_weapon_create();
    else if (o->type == WEAPON_ZONE)
      w = zone_weapon_create();
    if (w)
      weapons[(*count)++] = w;
  }
}
