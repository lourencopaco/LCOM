#include <lcom/lcf.h>
#include <stdint.h>

int (util_sys_inb)(int port, uint8_t *value) {
  uint32_t val;
  if (sys_inb(port, &val) != 0) return 1;
  *value = (uint8_t) val;
  return 0;
}

