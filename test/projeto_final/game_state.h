#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdint.h>

/* ---------------------------------------------------------------- */
/* Game states — pushed/popped on the stack                          */
/* ---------------------------------------------------------------- */
typedef enum {
    STATE_NONE      = -1,
    STATE_START     =  0,
    STATE_PLAYING   =  2,
    STATE_PAUSED    =  3,
    STATE_GAMEOVER  =  4,
    STATE_MP_LOBBY  =  5
} game_state_t;

/* ---------------------------------------------------------------- */
/* Pterodactyl colour options                                         */
/* ---------------------------------------------------------------- */
typedef enum {
    COLOR_RED    = 0,
    COLOR_ORANGE = 1,
    COLOR_YELLOW = 2,
    COLOR_GREEN  = 3,
    COLOR_BLUE   = 4,
    COLOR_PURPLE = 5,
    COLOR_COUNT  = 6
} ptero_color_t;

/* ---------------------------------------------------------------- */
/* Background options                                                 */
/* ---------------------------------------------------------------- */
typedef enum {
    BG_DAY    = 0,
    BG_SUNSET = 1,
    BG_NIGHT  = 2,
} background_t;

/* ---------------------------------------------------------------- */
/* Settings — written by screen_settings, read by the game screen    */
/* ---------------------------------------------------------------- */
typedef struct {
    ptero_color_t ptero_color;
    background_t  background;
    uint8_t       volume;      /* 0–100 */
} settings_t;

static settings_t g_settings;

settings_t *settings_get(void);

void settings_init(void);
void settings_cycle_color(void);
void settings_cycle_background(void);

#endif

