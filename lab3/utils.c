#include <lcom/lcf.h>
#include <lcom/utils.h>

int (util_sys_inb)(int port, uint8_t *byte) {
  uint32_t val;
  if (sys_inb(port, &val)) return 1;
  *byte = val & 0xFF;
  return 0;
}

int (util_get_LSB)(uint16_t val, uint8_t *lsb) {
  *lsb = val & 0xFF;
  return 0;
}

int (util_get_MSB)(uint16_t val, uint8_t *msb) {
  *msb = (val >> 8) & 0xFF;
  return 0;
}
