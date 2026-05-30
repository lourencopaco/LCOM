#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <lcom/lcf.h>
#include "graphic.h"   
#include "animation.h" 

typedef struct {
    sprite_t *sprite;     
    int speed;            

    int hp;               
    int max_hp;           
    
    int xp;               
    int level;            
    int xp_to_next_level; 
    
    int base_damage;      
    float defence_mult;   
    float attack_size;    
    int magic_power;      

    int i_frames;         
    int max_i_frames;     
} Player;

Player* create_player(xpm_map_t xpm, int start_x, int start_y);
void destroy_player(Player *p);
void update_player_movement(Player *p, bool up, bool down, bool left, bool right, int screen_w, int screen_h);
void player_gain_xp(Player *p, int amount);
void player_level_up(Player *p);
void player_take_damage(Player *p, int damage);
bool player_is_dead(Player *p);
void update_player_iframes(Player *p);

#endif 





