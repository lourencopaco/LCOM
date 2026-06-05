#include "obstacle.h"
#include "scene.h"
#include "deque.h"

void obstacle_init(obstacle_t *o, int x, int y, int w, int h, int speed) {
    o->x = x;
    o->y = y;
    o->w = w;
    o->h = h;
    o->speed = speed;
    o->dx = 0;
    o->dy = speed;      // por defeito, cai para baixo
    o->active = true;

    o->serp_timer = 0;
    o->has_split = false;
}


void obstacle_update(obstacle_t *o) {
    if (!o->active) return;

    // mover corretamente usando dx/dy
    o->x += o->dx;
    o->y += o->dy;

    switch (o->type) {

        case OBSTACLE_SERPENTINE:
            o->serp_timer++;
            /* Inverte dy a cada 20 ticks: zigzag vertical enquanto
               atravessa o ecrã horizontalmente (dx constante) */
            if (o->serp_timer >= 20) {
                o->dy = -o->dy;
                o->serp_timer = 0;
            }
            break;

        default:
            break;
    }
}


bool obstacle_is_offscreen(obstacle_t *o, int screen_h) {
    return (o->y > screen_h      /* saiu pelo fundo  */
         || o->y + o->h < 0     /* saiu pelo topo   */
         || o->x + o->w < 0     /* saiu pela esquerda */
         || o->x > SCREEN_W);   /* saiu pela direita  */
}

bool obstacle_collides(
    int ax, int ay, int aw, int ah,
    int bx, int by, int bw, int bh
) {
    return !(ax + aw < bx ||
             bx + bw < ax ||
             ay + ah < by ||
             by + bh < ay);
}
