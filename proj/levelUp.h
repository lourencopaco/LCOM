#ifndef _LEVELUP_H_
#define _LEVELUP_H_
#include "player.h"
#include "weapon.h"

typedef struct {
  WeaponType type;
  char label[32];
  bool is_upgrade;
  int weapon_idx;
} LevelUpOffer;

typedef struct {
  LevelUpOffer offers[3];
} LevelUpState;

void levelup_generate_offers(LevelUpState *s, Weapon **weapons, int count);
void levelup_draw(LevelUpState *s, int cursor);
void levelup_apply(LevelUpState *s, int choice, Weapon **weapons, int *count,
                   Player *p);

#endif
