#include <lcom/lcf.h>
#include <lcom/timer.h>

#include <stdint.h>

#include "i8254.h"

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

int (timer_subscribe_int)(uint8_t *bit_no) {
    /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

int (timer_unsubscribe_int)() {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

void (timer_int_handler)() {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
  if (timer > 2 || st == NULL) return 1;

  uint8_t readback_cmd = TIMER_RB_CMD | TIMER_RB_COUNT_ | TIMER_RB_SEL(timer);
  if(sys_outb(TIMER_CTRL, readback_cmd) != 0) return 1;

  uint32_t status;
  if(util_sys_inb(TIMER_0 + timer, &status) != 0) return 1;

  *st = status;
  
  return 0;
}

int (timer_display_conf)(uint8_t timer, uint8_t st, enum timer_status_field field) {
  switch (field)
  {
  case tsf_all:
    printf("Timer %d config: 0x%02X\n", timer, st);
    break;

  case tsf_initial: {
    uint8_t init = (conf >> 4) & 0x03;
    printf("Initialization mode: %u\n", timer, st);
    break;
  }

  case tsf_mode: {
    uint8_t init = (conf >> 1) & 0x07;
    printf("Mode: %u\n", mode);
    break;
  }

  case tsf_base: {
    uint8_t bcd = (conf >> 4) & 0x03;
    printf("Counting mode: %s\n", bcd ? "Binary Coded Decimal" : "Binary"); //chatGPT help
    break;
  }

  default:
    return 1;
  }

  return 0;
}
