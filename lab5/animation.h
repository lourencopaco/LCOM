#ifndef _ANIMATION_H_
#define _ANIMATION_H_

#include <lcom/lcf.h>

/**
 * @brief Estrutura que representa um sprite animado em movimento.
 */
typedef struct {
  uint8_t *pixmap; /* mapa de pixeis carregado por xpm_load()   */
  xpm_image_t img; /* metadados: width, height, ...             */
  int16_t x;       /* posição horizontal actual                 */
  int16_t y;       /* posição vertical actual                   */
  int16_t dx;      /* deslocamento horizontal por frame         */
  int16_t dy;      /* deslocamento vertical por frame           */
} sprite_t;

/**
 * @brief Cria um sprite a partir de um XPM.
 *
 * @param xpm   Mapa XPM (e.g. pic1)
 * @param x     Posição inicial X
 * @param y     Posição inicial Y
 * @param dx    Velocidade horizontal (pixels/frame)
 * @param dy    Velocidade vertical   (pixels/frame)
 * @return      Ponteiro para sprite_t alocado, ou NULL em erro
 */
sprite_t *sprite_create(xpm_map_t xpm, int16_t x, int16_t y, int16_t dx,
                        int16_t dy);

/**
 * @brief Liberta a memória associada a um sprite.
 */
void sprite_destroy(sprite_t *sp);

/**
 * @brief Atualiza a posição do sprite e faz bounce nas bordas do ecrã.
 *
 * Deve ser chamada uma vez por frame (e.g. a cada N ticks de timer).
 *
 * @param sp       Sprite a atualizar
 * @param x_limit  Largura do ecrã (XResolution)
 * @param y_limit  Altura do ecrã  (YResolution)
 */
void sprite_update(sprite_t *sp, uint16_t x_limit, uint16_t y_limit);

/**
 * @brief Desenha o sprite na posição actual usando vg_draw_pixel().
 *
 * Pixels com cor == 0 (cor transparente) são ignorados.
 *
 * @param sp Sprite a desenhar
 * @return 0 em sucesso
 */
int sprite_draw(sprite_t *sp);

/**
 * @brief Apaga o sprite (pinta a zona que ele ocupa a preto).
 *
 * Deve ser chamado ANTES de atualizar a posição para implementar
 * o Painter's Algorithm mais simples (limpar → mover → desenhar).
 *
 * @param sp Sprite a apagar
 * @return 0 em sucesso
 */
int sprite_erase(sprite_t *sp);

/**
 * @brief Loop principal da animação simples.
 *
 * - Modo gráfico 0x105 (1024×768, 8 bpp indexado)
 * - Timer a 60 Hz; o sprite move-se a cada FPS ticks
 * - Termina ao pressionar ESC
 *
 * @param xpm Mapa XPM do sprite a animar
 * @return 0 em sucesso, não-zero em erro
 */
int animation_run(xpm_map_t xpm);

#endif /* _ANIMATION_H_ */
