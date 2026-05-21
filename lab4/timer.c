#include <lcom/lcf.h>
#include <lcom/timer.h>

#include <stdint.h>

#include "i8254.h"

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {
  if (timer > 2 || freq == 0) return 1;

  uint8_t st;
  if (timer_get_conf(timer, &st) != 0) return 1;
  
  uint8_t control = st & 0x0F;

  control |= TIMER_LSB_MSB;

  if (timer == 0) control |= TIMER_SEL0;
  else if (timer == 1) control |= TIMER_SEL1;
  else if (timer == 2) control |= TIMER_SEL2;

  if (sys_outb(TIMER_CTRL, control) != 0) return 1;

  uint16_t div = TIMER_FREQ / freq;
  
  uint8_t lsb, msb;

  if (util_get_LSB(div, &lsb) != 0) return 1;
  if (util_get_MSB(div, &msb) != 0) return 1;

  if (sys_outb(TIMER_0 + timer, lsb) != 0) return 1;
  if (sys_outb(TIMER_0 + timer, msb) != 0) return 1;

  return 0;
}
// supostamente o erro ao demorar estava nestas duas funções de alguma forma
static int timer_hook_id = 0;
int (timer_subscribe_int)(uint8_t *bit_no) {
  /*if (sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &hook_id) != 0) return 1;

  *bit_no = hook_id;

  return 0;*/
  *bit_no = timer_hook_id;
  return sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &timer_hook_id);

}

int (timer_unsubscribe_int)() {
  /*if (sys_irqrmpolicy(&hook_id) != 0) return 1;
  return 0;*/
  return (sys_irqrmpolicy(&timer_hook_id));
}

uint32_t timer_counter = 0;
void (timer_int_handler)() {
  timer_counter++;
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
  if (timer > 2 || st == NULL) return 1;

  uint8_t readback_cmd = TIMER_RB_CMD | TIMER_RB_COUNT_ | TIMER_RB_SEL(timer);
  if(sys_outb(TIMER_CTRL, readback_cmd) != 0) return 1;

  uint8_t status;
  if(util_sys_inb(TIMER_0 + timer, &status) != 0) return 1;

  *st = status;
  
  return 0;
}


int (timer_display_conf)(uint8_t timer, uint8_t st, enum timer_status_field field){
  
  union timer_status_field_val val;

  if (field == tsf_all){
    val.byte = st;
  }

  else if (field == tsf_initial){
    uint8_t init = (st >> 4) & 0x03;
      switch(init) {
          case 0: val.in_mode = INVAL_val; break;
          case 1: val.in_mode = LSB_only; break;
          case 2: val.in_mode = MSB_only; break; 
          case 3: val.in_mode = MSB_after_LSB; break;
    }
  }

  else if (field == tsf_mode){
    uint8_t mode = (st >> 1) & 0x07;
    if (mode >=6) mode -= 4;

    val.count_mode = mode;
  }

  else if (field == tsf_base){
    val.bcd = st & 0x01;
  
  }

  else return 1;

  if (timer_print_config(timer, field, val) != 0) return 1;
  
  return 0;
}

