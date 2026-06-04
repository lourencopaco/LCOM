#ifndef _BACKGROUND_H_
#define _BACKGROUND_H_

#include <lcom/lcf.h>

/* Initializes the background with a 32x32 XPM tile.
 * Must be called after vg_init().
 * Returns 0 on success, 1 on failure. */
int bg_init(xpm_map_t xpm);

/* Frees memory allocated by bg_init(). */
void bg_destroy(void);

/* Draws the tiled background into the back buffer.
 * Call this first every frame, before drawing anything else. */
void bg_draw(void);

#endif
