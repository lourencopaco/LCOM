#ifndef _WEAPON_H_
#define _WEAPON_H_

#include "enemy.h"
#include "player.h"

typedef enum {
  WEAPON_MISSILE,
  WEAPON_ZONE,
  WEAPON_AURA,
  WEAPON_ORBIT,
  WEAPON_BLASTER,
} WeaponType;

typedef struct Weapon Weapon;

struct Weapon {
  WeaponType type;
  int level;

  void (*update)(Weapon *w, Player *p, Enemy **enemies, int count, int sw,
                 int sh);
  void (*draw)(Weapon *w);
  void (*upgrade)(Weapon *w);

  void *data;
};

static inline void weapon_update(Weapon *w, Player *p, Enemy **enemies,
                                 int count, int sw, int sh) {
  if (w && w->update)
    w->update(w, p, enemies, count, sw, sh);
}
static inline void weapon_draw(Weapon *w) {
  if (w && w->draw)
    w->draw(w);
}
static inline void weapon_upgrade(Weapon *w) {
  if (w && w->upgrade) {
    w->level++;
    w->upgrade(w);
  }
}

#define MAX_WEAPONS 8

#endif
