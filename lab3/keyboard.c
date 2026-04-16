#include <lcom/lcf.h>

#include <stdint.h>
#include "keyboard.h"


int hook_id = 1;
bool scancode_ready = false;
uint8_t scancode_byte = 0;

int (kbd_subscribe_int)(uint8_t *bit_no){
    *bit_no = hook_id;
    return sys_irqsetpolicy(KBC_IRQ1, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id);
}

int (kbd_unsubscribe_int)(){
    return sys_irqrmpolicy(&hook_id);
}

void (kbc_ih)(){
    uint8_t status;
    uint8_t data;


    if (util_sys_inb(KBC_ST_REG, &status) != 0) return;

    if(status & KBC_OBF){
        if (util_sys_inb(KBC_OUT_BUF, &data) != 0) return;
        
        if (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)){
            return;
        }
        scancode_byte = data;
        scancode_ready = true;

    }

}
