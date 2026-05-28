#include <lcom/lcf.h>

#include <stdint.h>

int(util_get_LSB)(uint16_t val, uint8_t *lsb) {
  if (lsb == NULL) return 1;

  *lsb = (uint8_t)(val & 0xFF);

  return 0;
}

int(util_get_MSB)(uint16_t val, uint8_t *msb) {
  if (msb == NULL) return 1;

  *msb = (uint8_t)((val >> 8) & 0xFF);

  return 0;
}

int (util_sys_inb)(int port, uint8_t *value) {
  if (value == NULL) return 1;

  uint32_t val_32;
  int ret = sys_inb(port, &val_32);

  if(ret == 0) {*value = 0xFF & val_32;}
  
  return ret;
}


