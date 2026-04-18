#include <lcom/lcf.h>
#include <stdint.h>
#include "i8254.h"

int timer_hook_id = 0;
uint32_t timer_counter = 0; // Esta variável tem de ser global

int (timer_subscribe_int)(uint8_t *bit_no) {
  *bit_no = (uint8_t) timer_hook_id;
  return sys_irqsetpolicy(0, IRQ_REENABLE, &timer_hook_id);
}

int (timer_unsubscribe_int)() {
  return sys_irqrmpolicy(&timer_hook_id);
}

void (timer_int_handler)() {
  timer_counter++;
}
