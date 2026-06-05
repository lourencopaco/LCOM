#ifndef LAB3_KEYBOARD_H
#define LAB3_KEYBOARD_H

#include <stdbool.h>
#include <stdint.h>

void keyboard_reset_scancode_state(void);
bool keyboard_read_scancode_interrupt(bool *byte_received);
bool keyboard_read_scancode_polling(void);
uint8_t keyboard_get_scancode_size(void);
uint8_t *keyboard_get_scancode(void);

int keyboard_wait_for_esc(void);

#endif
