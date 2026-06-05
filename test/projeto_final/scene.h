#ifndef SCENE_H
#define SCENE_H

#include <lcom/lcf.h>
#include <stdint.h>
#include "deque.h"
#include "day.h"
#include "sunset.h"
#include "night.h"

#define SCREEN_W  1024
#define SCREEN_H   768

/* Velocidade dos obstáculos */
int  scene_get_speed(void);
void scene_set_speed(int speed);

/* Ciclo de vida */
int  scene_init(void);
void scene_cleanup(void);

/* Deque de obstáculos (partilhado) */
deque_t *scene_get_obstacles(void);

/* Desenho inicial (fundo preto — chamado uma vez) */
void draw_background(void);
void draw_background_from_settings(void);

/* Erase de sprites na posição dada (substitui por preto) */
void erase_ptero(uint16_t x, uint16_t y);
void erase_obstacles(void);

/* Desenho de sprites */
void draw_obstacles(void);
void draw_pterodactyl_p1(uint16_t x, uint16_t y);   /* verde   */
void draw_pterodactyl_p2(uint16_t x, uint16_t y);   /* vermelho */

#endif /* SCENE_H */
