#include <lcom/lcf.h>
#include <lcom/timer.h>

#include <stdint.h>

#include "i8254.h"

int hook_id = 0;
uint32_t timer_counter = 0;

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {

  if (timer > 2) return 1;
  if (freq < TIMER_MIN_FREQ || freq > TIMER_FREQ) return 1;

  uint32_t divisor = TIMER_FREQ / freq;
  if (divisor == 0 || divisor > UINT16_MAX) return 1;

  uint8_t st;
  if (timer_get_conf(timer, &st) != 0) return 1;

  uint8_t control = (st & 0x0F) | TIMER_LSB_MSB;

  switch(timer) {
    case 0:
      control |= TIMER_SEL0;
      break;
    case 1:
      control |= TIMER_SEL1;
      break;
    case 2:
      control |= TIMER_SEL2;
      break;
  }

  if (sys_outb(TIMER_CTRL, control) != 0) return 1;

  uint16_t initial_value = (uint16_t) divisor;

  uint8_t lsb = initial_value & 0xFF;
  uint8_t msb = initial_value >> 8;

  if (sys_outb(TIMER_0 + timer, lsb) != 0) return 1;
  if (sys_outb(TIMER_0 + timer, msb) != 0) return 1;

  return 0;
}

int (timer_subscribe_int)(uint8_t *bit_no) {
  if (bit_no == NULL) return 1;

  *bit_no = (uint8_t) hook_id;

  if (sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &hook_id) != 0) return 1;

  return 0;
}

int (timer_unsubscribe_int)() {
  if (sys_irqrmpolicy(&hook_id) != 0) return 1;

  return 0;
}

void (timer_int_handler)() {
  timer_counter++;
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
  if (timer > 2 || st == NULL) return 1;

  uint8_t read_back = TIMER_RB_CMD | TIMER_RB_COUNT_ | TIMER_RB_SEL(timer);
  if (sys_outb(TIMER_CTRL, read_back) != 0) return 1;

  uint32_t status = 0;
  if (sys_inb(TIMER_0 + timer, &status) != 0) return 1;

  *st = (uint8_t) status;

  return 0;
}

int (timer_display_conf)(uint8_t timer, uint8_t st,
                        enum timer_status_field field) {
  union timer_status_field_val val;

  switch (field) {
    case tsf_all:
      val.byte = st;
      break;
    case tsf_initial:
      val.in_mode = (enum timer_init) ((st >> 4) & 0x03);
      break;
    case tsf_mode: {
      uint8_t mode = (st >> 1) & 0x07;
      if (mode > 5) mode &= 0x03;
      val.count_mode = mode;
      break;
    }
    case tsf_base:
      val.bcd = (st & TIMER_BCD) != 0;
      break;
    default:
      return 1;
  }

  return timer_print_config(timer, field, val);
}

