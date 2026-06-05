#ifndef LAB3_KBC_H
#define LAB3_KBC_H

#include <stdbool.h>
#include <stdint.h>

#define KBC_STAT_REG 0x64
#define KBC_OUT_BUF 0x60
#define KBC_CMD_REG 0x64
#define KBC_ARG_REG 0x60

#define KBC_READ_CMD_BYTE 0x20
#define KBC_WRITE_CMD_BYTE 0x60

#define KBC_OBF BIT(0)
#define KBC_IBF BIT(1)
#define KBC_AUX BIT(5)
#define KBC_TIMEOUT_ERR BIT(6)
#define KBC_PARITY_ERR BIT(7)

#define KBC_CMD_INT BIT(0)

#define KBC_MAX_ATTEMPTS 10
#define KBC_WAIT_US 20000

int kbc_read_status(uint8_t *status);
int kbc_read_output(uint8_t *data, bool expect_mouse_data);
int kbc_wait_for_input_buffer(void);
int kbc_write_command(uint8_t command);
int kbc_write_argument(uint8_t argument);
int kbc_subscribe_int(uint8_t *bit_no);
int kbc_unsubscribe_int(void);
int kbc_read_command_byte(uint8_t *command_byte);
int kbc_write_command_byte(uint8_t command_byte);
int kbc_enable_keyboard_interrupts(void);
void kbc_reset_sys_inb_count(void);
uint32_t kbc_get_sys_inb_count(void);
void (kbc_ih)();
bool kbc_has_data(void);
uint8_t kbc_get_data(void);

#endif
