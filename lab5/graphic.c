#include <lcom/lcf.h>

#include <stdint.h>
#include "graphic.h"



void (reg86_setter)(reg86_t *reg, uint16_t mode){
    reg->intno = 0x10;
    reg->ah = 0x4F;
    reg->al = 0x02;

    reg->bx = mode | BIT(14);
}

void (vg_init)(uint16_t mode){
    reg86_t reg;

    memset(&reg, 0, sizeof(reg));

    reg86_setter(&reg, mode);

    if (sys_int86(&reg) != 0){
        return 1;
    }
}