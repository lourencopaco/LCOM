#ifndef _KEYBOARD_H_
#define _KEYBOARD_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include "i8254.h"

extern bool scancode_ready;
extern uint8_t scancode_byte;


#define KBC_IRQ1        1
#define KBC_ST_REG      0x64    
#define KBC_CMD_REG     0x64    
#define KBC_OUT_BUF     0x60    
#define KBC_IN_BUF      0x60    


#define KBC_OBF         BIT(0)   
#define KBC_ST_IBF      BIT(1)   
#define KBC_TIMEOUT_ERR BIT(6)  
#define KBC_PARITY_ERR  BIT(7)  


#define KBC_CMD_INT     BIT(0)  
#define KBC_CMD_INT2    BIT(1)  
#define KBC_CMD_DIS     BIT(4)  
#define KBC_CMD_DIS2    BIT(5)  


#define KBC_READ_CMD    0x20    
#define KBC_WRITE_CMD   0x60    
#define KBC_SELF_TEST   0xAA    
#define KBC_CHECK_KBD   0xAB       
#define KBC_DISABLE_KBD 0xAD    
#define KBC_ENABLE_KBD  0xAE                        


#define SCANCODE_TWO_BYTE  0xE0   
#define ESC_BREAK_CODE     0x81   

#define DELAY_US        20000  
#define KBC_MAX_RETRIES 5   


int (kbd_subscribe_int)(uint8_t *bit_no);
int (kbd_unsubscribe_int)();
void (kbc_ih)();
void (kbc_ih)(void);
int kbc_read_scancode(uint8_t *scancode, bool *full);
int kbc_read_cmd_byte(uint8_t *cmd_byte);
int kbc_write_cmd_byte(uint8_t cmd_byte);
int kbc_issue_cmd(uint8_t cmd);
int kbc_read_response(uint8_t *data);
int kbc_write_arg(uint8_t arg);
extern uint8_t scancode_buf;
extern bool scancode_ready;
extern bool scancode_error;

#endif 


