#ifndef _MOUSE_H_
#define _MOUSE_H_

#include <lcom/lcf.h>

extern bool packet_ready;
extern uint8_t mouse_bytes[3];
extern uint8_t byte_index;


#define KBC_IRQ12       12
#define KBC_ST_REG      0x64    
#define KBC_CMD_REG     0x64    
#define KBC_OUT_BUF     0x60    
#define KBC_IN_BUF      0x60    


#define KBC_OBF         BIT(0)   
#define KBC_ST_IBF      BIT(1)
#define KBC_AUX         BIT(5)   
#define KBC_TIMEOUT_ERR BIT(6)  
#define KBC_PARITY_ERR  BIT(7)  


#define KBC_CMD_INT     BIT(0)  
#define KBC_CMD_INT2    BIT(1)  
#define KBC_CMD_DIS     BIT(4)  
#define KBC_CMD_DIS2    BIT(5)  

#define WRITE_TO_MOUSE  0xD4

#define ENB_DATA_REPORT 0xF4
#define DSB_DATA_REPORT 0xF5

#define ACK             0xFA
#define NACK            0xFE
#define ERROR           0xFC


#define DELAY_US        20000  
#define KBC_MAX_RETRIES 5   
//#define TIMER_FREQ  60

int (mouse_subscribe_int)(uint8_t *bit_no);
int (mouse_unsubscribe_int)();
void (mouse_ih)();
void (process_packet)(struct packet *pp);
int (mouse_write_command)(uint8_t cmd);
void (drain_output_buffer)();
#endif 
