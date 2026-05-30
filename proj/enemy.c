#include <lcom/lcf.h>
#include "enemy.h"
#include <stdlib.h>
#include <stdio.h>
 
Enemy* create_enemy(xpm_map_t xpm, int start_x, int start_y) {
    Enemy *e = (Enemy*) malloc(sizeof(Enemy));
    if (e == NULL) return NULL;
 
    e->sprite = sprite_create(xpm, start_x, start_y, 0, 0);
    if (e->sprite == NULL) {
        free(e);
        return NULL;
    }
 
    e->speed      = 2;
    e->max_hp     = 50;
    e->hp         = e->max_hp;
    e->attack     = 5;
    e->xp_reward  = 20; 
    return e;
}
 
void destroy_enemy(Enemy *e) {
    if (e == NULL) return;
    if (e->sprite != NULL) {
        sprite_destroy(e->sprite);
    }
    free(e);
}
 
void update_enemy_movement(Enemy *e, int player_x, int player_y, int screen_w, int screen_h) {
    if (e == NULL || e->sprite == NULL) return;
 
    int16_t ex = e->sprite->x + e->sprite->img.width  / 2;
    int16_t ey = e->sprite->y + e->sprite->img.height / 2;
 
    int16_t dx = 0;
    int16_t dy = 0;
 
    if (player_x > ex) dx += e->speed;
    else if (player_x < ex) dx -= e->speed;
 
    if (player_y > ey) dy += e->speed;
    else if (player_y < ey) dy -= e->speed;
 
    // Normalização diagonal buscada do player
    if (dx != 0 && dy != 0) {
        dx = (dx * 7) / 10;
        dy = (dy * 7) / 10;
    }
 
    int16_t nx = e->sprite->x + dx;
    int16_t ny = e->sprite->y + dy;
 
    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    if (nx + e->sprite->img.width  > screen_w) nx = screen_w - e->sprite->img.width;
    if (ny + e->sprite->img.height > screen_h) ny = screen_h - e->sprite->img.height;
 
    e->sprite->x = nx;
    e->sprite->y = ny;
}
 
void enemy_take_damage(Enemy *e, int damage) {
    if (e == NULL) return;
 
    e->hp -= damage;
    if (e->hp < 0) e->hp = 0;
 
    printf("Inimigo perdeu %d HP! HP Restante: %d/%d\n", damage, e->hp, e->max_hp);
 
}
 
bool enemy_is_dead(Enemy *e) {
    if (e == NULL) return true;
    return (e->hp <= 0);
}
 

//claude help
bool enemy_collides_with_player(Enemy *e, sprite_t *player_sprite) {
    if (e == NULL || player_sprite == NULL) return false;
 
    bool x_overlap = (e->sprite->x < player_sprite->x + player_sprite->img.width) &&
                     (e->sprite->x + e->sprite->img.width > player_sprite->x);
    bool y_overlap = (e->sprite->y < player_sprite->y + player_sprite->img.height) &&
                     (e->sprite->y + e->sprite->img.height > player_sprite->y);
 
    return x_overlap && y_overlap;
}
