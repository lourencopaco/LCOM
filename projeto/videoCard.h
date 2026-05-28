#ifndef _VIDEOCARD_H_
#define _VIDEOCARD_H_

#include <lcom/lcf.h>
#include <machine/int86.h>

void *my_vg_init(uint16_t mode);
int my_vbe_set_mode(uint16_t mode);
int bios_set_text_mode(void);
int my_vg_exit();

// getters
unsigned get_hres(void);
unsigned get_vres(void);
unsigned get_bytes_per_pixel(void);
char *get_video_mem(void);

#endif



