#include <lcom/lcf.h>
#include "graphics.h"
#include "scene.h"
#include "ptero.h"
#include "asteroid.h"
#include "obstacle.h"
#include "game_state.h"
#include "deque.h"

/* ---- Recursos estáticos ---- */
static uint8_t    *ptero_map = NULL;
static xpm_image_t ptero_img;
static uint8_t    *ast1_map  = NULL;
static xpm_image_t ast1_img;
static uint8_t    *ast2_map  = NULL;
static xpm_image_t ast2_img;

/* Fundos */
static xpm_image_t day_img;
static uint8_t *day_map = NULL;

static xpm_image_t sunset_img;
static uint8_t *sunset_map = NULL;

static xpm_image_t night_img;
static uint8_t *night_map = NULL;

static deque_t obstacles;             /* deque partilhado por ambos os jogadores */
static int     current_speed = 4;    /* pixels por tick */
static uint8_t transp_color  = 0;

/* ---- Velocidade ---- */
int  scene_get_speed(void)       { return current_speed; }
void scene_set_speed(int speed)  { if (speed > 0) current_speed = speed; }

/* ---- Getter do deque ---- */
deque_t *scene_get_obstacles(void) { return &obstacles; }

/* ---- Inicialização ---- */
int scene_init(void) {
    deque_init(&obstacles, sizeof(obstacle_t));

    ptero_map = xpm_load(ptero_xpm,     XPM_INDEXED, &ptero_img);
    ast1_map  = xpm_load(asteroid1_xpm, XPM_INDEXED, &ast1_img);
    ast2_map  = xpm_load(asteroid2_xpm, XPM_INDEXED, &ast2_img);

    /* Carregar fundos */
    day_map    = xpm_load(day_xpm,    XPM_INDEXED, &day_img);
    sunset_map = xpm_load(sunset_xpm, XPM_INDEXED, &sunset_img);
    night_map  = xpm_load(night_xpm,  XPM_INDEXED, &night_img);

    if (!ptero_map || !ast1_map || !ast2_map ||
        !day_map || !sunset_map || !night_map)
        return 1;

    transp_color = (uint8_t)xpm_transparency_color(XPM_INDEXED);
    return 0;
}

/* ---- Limpeza ---- */
void scene_cleanup(void) {
    if (ptero_map) { free(ptero_map); ptero_map = NULL; }
    if (ast1_map)  { free(ast1_map);  ast1_map  = NULL; }
    if (ast2_map)  { free(ast2_map);  ast2_map  = NULL; }
    deque_free(&obstacles);
}

/* ---- Fundo (chamado apenas uma vez) ---- */
void draw_background(void) {
    vg_fast_clear(0, 0, SCREEN_W, SCREEN_H, 0);
}

static void draw_day_background(void) {
    vg_blit_sprite(0, 0, day_img.width, day_img.height, day_map, 0);
}

static void draw_sunset_background(void) {
    vg_blit_sprite(0, 0, sunset_img.width, sunset_img.height, sunset_map, 0);
}

static void draw_night_background(void) {
    vg_blit_sprite(0, 0, night_img.width, night_img.height, night_map, 0);
}

void draw_background_from_settings(void) {
    switch (g_settings.background) {
        case BG_DAY:
            draw_day_background();
            break;
        case BG_SUNSET:
            draw_sunset_background();
            break;
        case BG_NIGHT:
            draw_night_background();
            break;
    }
}

/* ---- Apagar bounding box de um ptero ---- */
void erase_ptero(uint16_t x, uint16_t y) {
    vg_fast_clear(x, y, PTERO_W, PTERO_H, 0);
}

/* ---- Apagar bounding boxes de todos os obstáculos ---- */
void erase_obstacles(void) {
    for (size_t i = 0; i < deque_size(&obstacles); i++) {
        obstacle_t *o = (obstacle_t *)deque_get(&obstacles, i);
        if (!o || !o->active) continue;
        int x = o->x < 0 ? 0 : o->x;
        int y = o->y < 0 ? 0 : o->y;
        int w = (o->x + ASTEROID_W > SCREEN_W) ? SCREEN_W - x : ASTEROID_W;
        int h = (o->y + ASTEROID_H > SCREEN_H) ? SCREEN_H - y : ASTEROID_H;
        if (w > 0 && h > 0)
            vg_fast_clear((uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, 0);
    }
}

/* ---- Obstáculos ---- */
void draw_obstacles(void) {
    for (size_t i = 0; i < deque_size(&obstacles); i++) {
        obstacle_t *o = (obstacle_t *)deque_get(&obstacles, i);
        if (!o || !o->active) continue;
        /* Alternar entre os dois asteroides para variedade visual */
        uint8_t     *amap = (i % 2 == 0) ? ast1_map  : ast2_map;
        xpm_image_t *aimg = (i % 2 == 0) ? &ast1_img : &ast2_img;
        vg_blit_sprite(o->x, o->y, ASTEROID_W, ASTEROID_H, amap, transp_color);
        (void)aimg;
    }
}

/* ---- Pterodáctilo com remapeamento de cor ---- */
static void draw_ptero(uint16_t x, uint16_t y, uint8_t c_dark, uint8_t c_mid) {
    if (!ptero_map) return;
    static uint8_t remap_buf[PTERO_W * PTERO_H];
    int count = ptero_img.width * ptero_img.height;
    for (int i = 0; i < count; i++) {
        uint8_t c = ptero_map[i];
        if      (c == 2)  remap_buf[i] = c_dark;
        else if (c == 10) remap_buf[i] = c_mid;
        else              remap_buf[i] = c;
    }
    vg_blit_sprite((int)x, (int)y, PTERO_W, PTERO_H, remap_buf, transp_color);
}

void draw_pterodactyl_p1(uint16_t x, uint16_t y) {
    uint8_t dark, mid;

    switch (g_settings.ptero_color) {
        case COLOR_RED:    dark = 4;  mid = 12; break;
        case COLOR_ORANGE: dark = 5;  mid = 13; break;
        case COLOR_YELLOW: dark = 6;  mid = 14; break;
        case COLOR_GREEN:  dark = 2;  mid = 10; break;
        case COLOR_BLUE:   dark = 7;  mid = 15; break;
        case COLOR_PURPLE: dark = 8;  mid = 16; break;
        default:           dark = 2;  mid = 10; break;
    }

    draw_ptero(x, y, dark, mid);
}

void draw_pterodactyl_p2(uint16_t x, uint16_t y) { draw_ptero(x, y, 4,  12); }  /* vermelho */
