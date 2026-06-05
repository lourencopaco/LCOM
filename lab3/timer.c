#include <lcom/lcf.h>
#include <lcom/timer.h>
#include <stdint.h>
#include "i8254.h"

int counter = 0;

void (timer_int_handler)() {
  counter++;
}

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {
  if (freq < 19 || freq > TIMER_FREQ) return 1;

  uint8_t st;
  if (timer_get_conf(timer, &st)) return 1;

  // Build control word: keep lower 4 bits, set timer select and LSB+MSB load
  uint8_t ctrl = st & 0x0F; // keep counting mode and BCD
  ctrl |= (timer << 6);     // timer select (bits 7-6)
  ctrl |= TIMER_LSB_MSB;    // load LSB then MSB (bits 5-4)

  uint16_t divider = TIMER_FREQ / freq;

  if (sys_outb(TIMER_CTRL, ctrl)) return 1;

  uint8_t lsb, msb;
  if (util_get_LSB(divider, &lsb)) return 1;
  if (util_get_MSB(divider, &msb)) return 1;

  uint8_t port = TIMER_0 + timer;
  if (sys_outb(port, lsb)) return 1;
  if (sys_outb(port, msb)) return 1;

  return 0;
}

static int hook_id = TIMER0_IRQ;

int (timer_subscribe_int)(uint8_t *bit_no) {
  *bit_no = 1 << hook_id;
  return sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &hook_id);
}

int (timer_unsubscribe_int)() {
  return sys_irqrmpolicy(&hook_id);
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
  // Read-back command: latch status of selected timer
  uint8_t rb_cmd = TIMER_RB_CMD | TIMER_RB_SEL(timer) | TIMER_RB_COUNT_;
  if (sys_outb(TIMER_CTRL, rb_cmd)) return 1;

  uint8_t port = TIMER_0 + timer;
  return util_sys_inb(port, st);
}

int (timer_display_conf)(uint8_t timer, uint8_t st, enum timer_status_field field) {
  union timer_status_field_val val;

  switch (field) {
    case tsf_all:
      val.byte = st;
      break;
    case tsf_initial:
      // bits 5-4 of status byte
      switch ((st >> 4) & 0x03) {
        case 1: val.in_mode = LSB_only; break;
        case 2: val.in_mode = MSB_only; break;
        case 3: val.in_mode = MSB_after_LSB; break;
        default: val.in_mode = INVAL_val; break;
      }
      break;
    case tsf_mode:
      // bits 3-1
      val.count_mode = (st >> 1) & 0x07;
      if (val.count_mode > 5) val.count_mode &= 0x03;
      break;
    case tsf_base:
      // bit 0: 0 = binary, 1 = BCD
      val.bcd = st & 0x01;
      break;
    default:
      return 1;
  }

  return timer_print_config(timer, field, val);
}
