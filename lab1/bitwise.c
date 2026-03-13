#include "bitwise.h"

#define TODO return 255

uint8_t clear(uint8_t msk, int pos) { 
    msk &= ~(1 << pos);
    return msk;
}

uint8_t set(uint8_t msk, int pos) { 
    msk |= (1 << pos);
    return msk;
}

bool is_set(uint8_t msk, int pos) { 
    return ((msk & (1 << pos)) != 0);
}

uint8_t lsb(uint16_t wide_msk) { 
    return wide_msk;
}

uint8_t msb(uint16_t wide_msk) { 
    return wide_msk >> 8; }

uint8_t mask(int pos, ...) { TODO; }
