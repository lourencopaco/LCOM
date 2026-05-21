#include <lcom/lcf.h>

#include <stdint.h>
#include "mouse.h"


static int mouse_hook_id = 1;
uint8_t mouse_bytes[3];
uint8_t byte_index = 0;
bool packet_ready = false;

int (mouse_subscribe_int)(uint8_t *bit_no){
    *bit_no = mouse_hook_id;
    return sys_irqsetpolicy(KBC_IRQ12, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id);
}

int (mouse_unsubscribe_int)(){
    return sys_irqrmpolicy(&mouse_hook_id);
}

void drain_output_buffer() {
    uint8_t status, data;
    int tries = 10;
    while (tries--) {
        if (util_sys_inb(KBC_ST_REG, &status) != 0) return;
        if (!(status & KBC_OBF)) return;  // buffer empty, done
        util_sys_inb(KBC_OUT_BUF, &data); // discard
        tickdelay(micros_to_ticks(DELAY_US));
    }
}




void (mouse_ih)() {
    uint8_t status, data;

    if(util_sys_inb(KBC_ST_REG, &status) != 0) return;

    if(!(status & KBC_OBF)) return;

    if(status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) return;

    if(!(status & KBC_AUX)) return;

    //if(status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) return;

    if(util_sys_inb(KBC_OUT_BUF, &data) != 0) return;

    
    if(byte_index == 0 && !(data & BIT(3))) { //byte 1 has always bit 3 = 1
        byte_index = 0;
        return;
    }

    mouse_bytes[byte_index++] = data;

    if(byte_index == 3) {
        packet_ready = true;
        byte_index = 0;
    }
}

void (process_packet)(struct packet *pp){

    pp->bytes[0] = mouse_bytes[0];
    pp->bytes[1] = mouse_bytes[1];
    pp->bytes[2] = mouse_bytes[2];

    pp->lb = mouse_bytes[0] & BIT(0); 
    pp->rb = mouse_bytes[0] & BIT(1);
    pp->mb = mouse_bytes[0] & BIT(2);

    pp->x_ov = mouse_bytes[0] & BIT(6);
    pp->y_ov = mouse_bytes[0] & BIT(7);


    if (mouse_bytes[0] & BIT(4)) // x-axis sign (+/-)
        pp->delta_x = mouse_bytes[1] | 0xFF00;
    else
        pp->delta_x = mouse_bytes[1];

    if (mouse_bytes[0] & BIT(5)) // y-axis sign (+/-)
        pp->delta_y = mouse_bytes[2] | 0xFF00;
    else
        pp->delta_y = mouse_bytes[2];

    mouse_print_packet(pp);
    packet_ready = false;
    
}

int (mouse_write_command)(uint8_t cmd) {
    drain_output_buffer();
    uint8_t response, status;
    int attempts = 0;

    while (attempts < KBC_MAX_RETRIES) {

        // wait for input buffer tobe empty
        if (util_sys_inb(KBC_ST_REG, &status) != 0)
            return 1;

        if (status & KBC_ST_IBF) {
            tickdelay(micros_to_ticks(DELAY_US));
            continue;
        }

        // tell KBC we are sending to mouse
        if (sys_outb(KBC_CMD_REG, WRITE_TO_MOUSE) != 0)
            return 1;

        // wait for input buffer once again
        if (util_sys_inb(KBC_ST_REG, &status) != 0)
            return 1;

        if (status & KBC_ST_IBF) {
            tickdelay(micros_to_ticks(DELAY_US));
            continue;
        }
        // send command to input buffer
        if (sys_outb(KBC_IN_BUF, cmd) != 0)
            return 1;

        int wait_attempts = 0;
       while (wait_attempts < KBC_MAX_RETRIES) {

            if (util_sys_inb(KBC_ST_REG, &status) != 0)
                return 1;

            if (status & KBC_OBF) {
                if (!(status & KBC_AUX) || (status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))) {
                    (void) util_sys_inb(KBC_OUT_BUF, &response);
                    tickdelay(micros_to_ticks(DELAY_US));
                } else {
                    if (util_sys_inb(KBC_OUT_BUF, &response) != 0)
                        return 1;

                    if (response == ACK)
                        return 0;

                    if (response == NACK || response == ERROR) {
                        attempts++;
                        break;
                    }
                }
            }

            tickdelay(micros_to_ticks(DELAY_US));
            wait_attempts++;
        }
        attempts++;
    }

    return 1;
}
