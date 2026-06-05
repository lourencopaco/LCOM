#include "game_state.h"

settings_t *settings_get(void) {
    return &g_settings;
}

void settings_init(void) {
    g_settings.ptero_color = COLOR_GREEN;
    g_settings.background = BG_DAY;
}

void settings_cycle_color(void) {
    g_settings.ptero_color = (g_settings.ptero_color + 1) % 6;
}

void settings_cycle_background(void) {
    g_settings.background = (g_settings.background + 1) % 3;
}
