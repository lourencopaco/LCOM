#ifndef _KBD_H_
#define _KBD_H_

#include <lcom/lcf.h>

#define KBD_IRQ     1
#define ESC_BREAK   0x81

#define KBC_MAX_RETRIES 10
#define DELAY_US        20000

int kbd_subscribe_int(uint8_t *bit_no);
int kbd_unsubscribe_int();
void my_kbc_ih();
int kbc_read_scancode(uint8_t *byte);
int kbc_enable_interrupts();

extern uint8_t scancode;
extern bool scancode_ready;

#endif 
