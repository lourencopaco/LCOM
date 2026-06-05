#ifndef _LEVELUP_H_
#define _LEVELUP_H_
#include "player.h"
#include "weapon.h"

typedef enum { OFFER_WEAPON, OFFER_STAT } OfferKind;

typedef enum {
  STAT_NONE = 0,
  STAT_MAX_HP,
  STAT_SPEED,
  STAT_DURABILITY
} StatType;

typedef struct {
  OfferKind kind;

  WeaponType type;
  bool is_upgrade;
  int weapon_idx;

  StatType stat;

  char label[40];
} LevelUpOffer;

typedef struct {
  LevelUpOffer offers[3];
} LevelUpState;

void levelup_generate_offers(LevelUpState *s, Weapon **weapons, int count);
void levelup_draw(LevelUpState *s, int cursor);
void levelup_apply(LevelUpState *s, int choice, Weapon **weapons, int *count,
                   Player *p);

#endif
