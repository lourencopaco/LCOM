#ifndef _KEYBOARD_H_
#define _KEYBOARD_H_

#include <lcom/lcf.h>

extern uint8_t scancode_byte;
extern bool scancode_ready;
extern bool scancode_is_two_byte;

#define ARROW_UP_MAKE 0X48
#define ARROW_DOWN_MAKE 0X50
#define ARROW_LEFT_MAKE 0X4B
#define ARROW_RIGHT_MAKE 0X4D

#define KBC_IRQ1 1
#define KBC_ST_REG 0x64
#define KBC_CMD_REG 0x64
#define KBC_OUT_BUF 0x60
#define KBC_IN_BUF 0x60

#define KBC_OBF BIT(0)
#define KBC_ST_IBF BIT(1)
#define KBC_TIMEOUT_ERR BIT(6)
#define KBC_PARITY_ERR BIT(7)

#define KBC_CMD_INT BIT(0)
#define KBC_CMD_INT2 BIT(1)
#define KBC_CMD_DIS BIT(4)
#define KBC_CMD_DIS2 BIT(5)

#define KBC_READ_CMD 0x20
#define KBC_WRITE_CMD 0x60
#define KBC_SELF_TEST 0xAA
#define KBC_CHECK_KBD 0xAB
#define KBC_DISABLE_KBD 0xAD
#define KBC_ENABLE_KBD 0xAE

#define SCANCODE_TWO_BYTE 0xE0
#define ESC_BREAK_CODE 0x81

#define DELAY_US 20000
#define KBC_MAX_RETRIES 5

// --- Mantém o que já tinhas e adiciona isto por baixo: ---

// Break codes das Setas (são o Make Code + 0x80)
#define ARROW_UP_BREAK    0xC8
#define ARROW_DOWN_BREAK  0xD0
#define ARROW_LEFT_BREAK  0xCB
#define ARROW_RIGHT_BREAK 0xCD

// Teclas WASD (Ideais para jogar com o Rato em simultâneo)
#define W_MAKE_CODE       0x11
#define W_BREAK_CODE      0x91
#define A_MAKE_CODE       0x1E
#define A_BREAK_CODE      0x9E
#define S_MAKE_CODE       0x1F
#define S_BREAK_CODE      0x9F
#define D_MAKE_CODE       0x20
#define D_BREAK_CODE      0xA0

int(kbd_subscribe_int)(uint8_t *bit_no);
int(kbd_unsubscribe_int)();
void(kbc_ih)();
int(kbc_read_scancode)();
int(kbc_enable_interrupts)();
#endif
