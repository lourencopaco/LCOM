#include <stdarg.h>
#include "bitwise.h"

// Removemos ou ignoramos o TODO para implementar a lógica real

uint8_t clear(uint8_t msk, int pos) {
    // Retorna msk com o bit na posição 'pos' a 0
    return msk & ~(1 << pos);
}

uint8_t set(uint8_t msk, int pos) {
    // Retorna msk com o bit na posição 'pos' a 1
    return msk | (1 << pos);
}

bool is_set(uint8_t msk, int pos) {
    // Verifica se o bit na posição 'pos' é 1
    return (msk & (1 << pos)) != 0;
}

uint8_t lsb(uint16_t wide_msk) {
    // Extrai os 8 bits menos significativos (o byte da direita)
    return (uint8_t) (wide_msk & 0xFF);
}

uint8_t msb(uint16_t wide_msk) {
    // Desloca 8 bits para a direita para obter o byte mais significativo
    return (uint8_t) (wide_msk >> 8);
}

uint8_t mask(int pos, ...) {
    uint8_t m = 0;
    va_list args;
    
    // Inicia a lista de argumentos variáveis a partir de 'pos'
    va_start(args, pos);
    
    int current_pos = pos;
    
    // O loop continua até encontrar o sentinela MSK_END (-1) definido no .h
    while (current_pos != MSK_END) {
        // Apenas processamos se a posição for válida (0 a 7 para uint8_t)
        if (current_pos >= 0 && current_pos < 8) {
            m |= (1 << current_pos);
        }
        
        // Vai buscar o próximo argumento da lista
        // Nota: usamos int porque o C promove tipos pequenos em variadics
        current_pos = va_arg(args, int);
    }
    
    va_end(args);
    return m;
}