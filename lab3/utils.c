#include <lcom/lcf.h>
#include <stdint.h>

#ifdef LAB3
uint32_t sys_inb_counter = 0;
#endif

int (util_sys_inb)(int port, uint8_t *value) {
    uint32_t val;
    if (sys_inb(port, &val) != 0) return 1;
    
    *value = (uint8_t) val;

#ifdef LAB3
    sys_inb_counter++;
#endif

    return 0;
}
