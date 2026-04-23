#include <lcom/lcf.h>
#include "mouse.h"
#include "timer.c"

#include <stdint.h>
#include <stdio.h>

extern bool error;
extern int byteIndex;
extern uint8_t byte_read;
extern uint8_t array[3];


int main(int argc, char *argv[]) {
    lcf_set_language("EN-US");
    lcf_trace_calls("/home/lcom/labs/lab4/trace.txt");
    lcf_log_output("/home/lcom/labs/lab4/output.txt");

    if (lcf_start(argc, argv))
        return 1;

    lcf_cleanup();
    return 0;
}

static void process_packet() {
    struct packet pp;
    pp.bytes[0] = array[0];
    pp.bytes[1] = array[1];
    pp.bytes[2] = array[2];
    pp.lb    = array[0] & BIT(0);
    pp.rb    = array[0] & BIT(1);
    pp.mb    = array[0] & BIT(2);
    pp.x_ov  = array[0] & BIT(6);
    pp.y_ov  = array[0] & BIT(7);
    pp.delta_x = (array[0] & BIT(4)) ? (int16_t)(0xFF00 | array[1]) : (int16_t)array[1];
    pp.delta_y = (array[0] & BIT(5)) ? (int16_t)(0xFF00 | array[2]) : (int16_t)array[2];
    mouse_print_packet(&pp);
    byteIndex = 0;
}


static bool handle_mouse_byte() {
    mouse_ih();
    if (error) return false;

    if (byteIndex == 0 && !(byte_read & BIT(3))) return false;

    array[byteIndex++] = byte_read;

    if (byteIndex == 3) {
        process_packet();
        return true;
    }
    return false;
}

int (mouse_test_packet)(uint32_t cnt) {
    uint8_t irq_set;
    uint32_t packets_read = 0;
    message msg;
    int ipc_status;
    int r;

    if (mouse_subscribe_int(&irq_set) != 0) return 1;
    if (mouse_enable_data_reporting() != 0) return 1;

    while (packets_read < cnt) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
            printf("driver_receive failed: %d\n", r);
            continue;
        }
        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            if (msg.m_notify.interrupts & irq_set) {
                if (handle_mouse_byte())
                    packets_read++;
            }
        }
    }

    if (mouse_disable_data_reporting() != 0) return 1;
    if (mouse_unsubscribe_int() != 0) return 1;
    return 0;
}

int (mouse_test_async)(uint8_t idle_time) {
    uint8_t mouse_irq_set;
    uint8_t timer_irq_set;
    message msg;
    int ipc_status;
    int r;
    uint32_t tick_count = 0;
    uint32_t sys_freq = sys_hz();
    uint32_t idle_limit = (uint32_t)idle_time * sys_freq;
    if (mouse_enable_data_reporting() != 0) return 1;

    if (mouse_subscribe_int(&mouse_irq_set) != 0) return 1;
   
    if (timer_subscribe_int(&timer_irq_set) != 0) return 1;
    

    while (tick_count < idle_limit) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
            printf("driver_receive failed: %d\n", r);
            continue;
        }
        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            if (msg.m_notify.interrupts & timer_irq_set) {
                timer_int_handler();
                 printf("increase value: %d \n ", tick_count);
                tick_count++;

            }
            if (msg.m_notify.interrupts & mouse_irq_set) {
                if (handle_mouse_byte()) {
                    printf("reset value: %d \n ", tick_count);
                    tick_count = 0; 
                }
            }
        }
    }

    printf("exited while");

    
    if (mouse_unsubscribe_int() != 0) return 1;
    if (timer_unsubscribe_int() != 0) return 1;
    if (mouse_disable_data_reporting() != 0) return 1;
    return 0;
}




