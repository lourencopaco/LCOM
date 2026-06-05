#ifndef _VIDEOCARD_H_
#define _VIDEOCARD_H_

#include <lcom/lcf.h>
#include <machine/int86.h>


void* (vg_init)(uint16_t mode);
int (vbe_set_mode)(uint16_t mode);
int vg_swap_buffers(void);


// getters
unsigned get_hres(void);
unsigned get_vres(void);
unsigned get_bytes_per_pixel(void);

#endif

