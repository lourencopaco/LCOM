#include "levelUp.h"
#include "font.h"
#include "graphic.h"
#include "weapon.h"
#include "weaponAura.h"
#include "weaponBlaster.h"
#include "weaponMissile.h"
#include "weaponZone.h"
#include <stdlib.h>
#include <string.h>

static const WeaponType ALL_WEAPON_TYPES[] = {WEAPON_MISSILE, WEAPON_AURA,
                                              WEAPON_BLASTER, WEAPON_ZONE};
#define N_WEAPON_TYPES 4

static const StatType ALL_STATS[] = {STAT_MAX_HP, STAT_SPEED, STAT_DURABILITY};
#define N_STATS 3

static const char *weapon_name(WeaponType t) {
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

static const char *stat_label(StatType s) {
  switch (s) {
  case STAT_MAX_HP:
    return "MAX HP  +25";
  case STAT_SPEED:
    return "SPEED   +1";
  case STAT_DURABILITY:
    return "DURABILITY +15 IFRAMES";
  default:
    return "???";
  }
}

typedef struct {
  OfferKind kind;
  WeaponType wtype;
  StatType stype;
} PoolSlot;

static void str_append(char *buf, int *j, const char *src) {
  while (*src)
    buf[(*j)++] = *src++;
}

static void fill_weapon_offer(LevelUpOffer *o, WeaponType t, Weapon **weapons,
                              int count) {
  o->kind = OFFER_WEAPON;
  o->type = t;
  o->stat = STAT_NONE;
  o->weapon_idx = -1;
  o->is_upgrade = false;

  int type_count = 0;
  int first_idx = -1;
  for (int wi = 0; wi < count; wi++) {
    if (weapons[wi] && weapons[wi]->type == t) {
      if (first_idx == -1)
        first_idx = wi;
      type_count++;
    }
  }

  if (t == WEAPON_ZONE && type_count > 0 && type_count < 3) {
    o->is_upgrade = false;
    o->weapon_idx = -1;
    int j = 0;
    str_append(o->label, &j, "ADD ZONE (");
    o->label[j++] = '0' + type_count + 1;
    str_append(o->label, &j, "/3)");
    o->label[j] = '\0';
    return;
  }
  if (type_count > 0) {
    o->is_upgrade = true;
    o->weapon_idx = first_idx;
  }

  int j = 0;
  if (o->is_upgrade) {
    int lv = weapons[o->weapon_idx]->level;
    if (lv >= 10) {
      str_append(o->label, &j, "MAXED: ");
      str_append(o->label, &j, weapon_name(t));
      o->weapon_idx = -2;
    } else {
      str_append(o->label, &j, "UPGRADE ");
      str_append(o->label, &j, weapon_name(t));
      o->label[j++] = ' ';
      o->label[j++] = 'L';
      o->label[j++] = 'v';
      o->label[j++] = '0' + lv;
      o->label[j++] = '-';
      o->label[j++] = '>';
      int next = lv + 1;
      if (next >= 10) {
        o->label[j++] = '0' + next / 10;
        o->label[j++] = '0' + next % 10;
      } else
        o->label[j++] = '0' + next;
    }
  } else {
    str_append(o->label, &j, "ADD ");
    str_append(o->label, &j, weapon_name(t));
  }
  o->label[j] = '\0';
}
static void fill_stat_offer(LevelUpOffer *o, StatType st) {
  o->kind = OFFER_STAT;
  o->stat = st;
  o->weapon_idx = -1;
  o->is_upgrade = false;
  int j = 0;
  str_append(o->label, &j, stat_label(st));
  o->label[j] = '\0';
}

void levelup_generate_offers(LevelUpState *s, Weapon **weapons, int count) {
  PoolSlot pool[N_WEAPON_TYPES + N_STATS];
  int pool_size = 0;

  for (int i = 0; i < N_WEAPON_TYPES; i++) {
    pool[pool_size].kind = OFFER_WEAPON;
    pool[pool_size].wtype = ALL_WEAPON_TYPES[i];
    pool[pool_size].stype = STAT_NONE;
    pool_size++;
  }
  for (int i = 0; i < N_STATS; i++) {
    pool[pool_size].kind = OFFER_STAT;
    pool[pool_size].wtype = WEAPON_MISSILE;
    pool[pool_size].stype = ALL_STATS[i];
    pool_size++;
  }

  for (int i = pool_size - 1; i > 0; i--) {
    int j = rand() % (i + 1);
    PoolSlot tmp = pool[i];
    pool[i] = pool[j];
    pool[j] = tmp;
  }

  for (int i = 0; i < 3; i++) {
    if (pool[i].kind == OFFER_WEAPON)
      fill_weapon_offer(&s->offers[i], pool[i].wtype, weapons, count);
    else
      fill_stat_offer(&s->offers[i], pool[i].stype);
  }
}

void levelup_draw(LevelUpState *s, int cursor) {
  vg_draw_rectangle(100, 150, 600, 230, 0);
  vg_draw_text("LEVEL UP! CHOOSE:", 270, 160, 2, 14);
  for (int i = 0; i < 3; i++) {
    int y = 210 + i * 55;
    uint8_t col = (s->offers[i].kind == OFFER_STAT) ? 10 : 15;
    if (i == cursor) {
      vg_draw_text(">", 110, y, 2, 14);
      col = 14;
    }
    vg_draw_text(s->offers[i].label, 140, y, 2, col);
  }
  vg_draw_text("UP/DOWN: SELECT   ENTER: CONFIRM", 175, 390, 1, 8);
}

void levelup_apply(LevelUpState *s, int choice, Weapon **weapons, int *count,
                   Player *p) {
  LevelUpOffer *o = &s->offers[choice];

  if (o->kind == OFFER_STAT) {
    if (p == NULL)
      return;
    switch (o->stat) {
    case STAT_MAX_HP:
      p->max_hp += 25;
      p->hp += 25;
      if (p->hp > p->max_hp)
        p->hp = p->max_hp;
      break;
    case STAT_SPEED:
      p->speed += 1;
      break;
    case STAT_DURABILITY:
      p->base_iframes += 15;
      break;
    default:
      break;
    }
    return;
  }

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
