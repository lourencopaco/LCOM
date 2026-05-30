#include <lcom/lcf.h>
#include "player.h"
#include <stdlib.h>

Player* create_player(xpm_map_t xpm, int start_x, int start_y) {
    Player *p = (Player*) malloc(sizeof(Player));
    if (p == NULL) return NULL;

    p->sprite = sprite_create(xpm, start_x, start_y, 0, 0);
    if (p->sprite == NULL) {
        free(p);
        return NULL;
    }

    p->speed = 5;                
    p->max_hp = 5;               
    p->hp = p->max_hp;           
    p->xp = 0;                   
    p->level = 1;                
    p->xp_to_next_level = 50;      
    p->magic_power = 10;         

    p->base_damage = 12;         
    p->defence_mult = 1.0f;      
    p->attack_size = 1.0f;       
    
    p->i_frames = 0;
    p->max_i_frames = 30; 

    return p;
}

void destroy_player(Player *p) {
    if (p == NULL) return;
    if (p->sprite != NULL) {
        sprite_destroy(p->sprite);
    }
    free(p);
}

void update_player_movement(Player *p, bool up, bool down, bool left, bool right, int screen_w, int screen_h) {
    if (p == NULL || p->sprite == NULL) return;

    int16_t dx = 0;
    int16_t dy = 0;

    if (up)    dy -= p->speed;
    if (down)  dy += p->speed;
    if (left)  dx -= p->speed;
    if (right) dx += p->speed;

    if (dx != 0 && dy != 0) {
        dx = (dx * 7) / 10;
        dy = (dy * 7) / 10;
    }

    int16_t nx = p->sprite->x + dx;
    int16_t ny = p->sprite->y + dy;

    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    
    if (nx + p->sprite->img.width > screen_w) {
        nx = screen_w - p->sprite->img.width;
    }
    if (ny + p->sprite->img.height > screen_h) {
        ny = screen_h - p->sprite->img.height;
    }

    p->sprite->x = nx;
    p->sprite->y = ny;
}

void player_gain_xp(Player *p, int amount) {
    if (p == NULL) return;

    p->xp += amount;

    while (p->xp >= p->xp_to_next_level) {
        p->xp -= p->xp_to_next_level; 
        player_level_up(p);
    }
}

void player_level_up(Player *p) {
    if (p == NULL) return;

    p->level++;
    p->xp_to_next_level = (int)(p->xp_to_next_level * 1.5);

    p->max_hp += 1;             
    p->hp = p->max_hp;                
    p->magic_power += 4;     
    p->base_damage += 3;         
    
    p->attack_size += 0.05f;     
    if (p->attack_size > 3.0f) p->attack_size = 3.0f; 
    
    if (p->defence_mult > 0.50f) {
        p->defence_mult -= 0.04f; 
    }
    if (p->defence_mult < 0.50f) p->defence_mult = 0.50f; 
    
    if (p->level % 2 == 0 && p->speed < 12) {
        p->speed += 1;
    }
}

void player_take_damage(Player *p, int damage) {
    if (p == NULL) return;
    if (p->i_frames > 0) return;

    p->hp -= damage;

    if (p->hp < 0) p->hp = 0;

    p->i_frames = p->max_i_frames;

    printf("Mago perdeu um coracao! Coracoes Restantes: %d/%d\n", p->hp, p->max_hp);
}

bool player_is_dead(Player *p) {
    if (p == NULL) return true;
    return (p->hp <= 0);
}

void update_player_iframes(Player *p) {
    if (p != NULL && p->i_frames > 0) {
        p->i_frames--;
    }
}








