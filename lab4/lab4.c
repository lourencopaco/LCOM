#include <lcom/lcf.h>
#include <stdint.h>
#include "mouse.h"
#include "ps2.h"

extern uint32_t timer_counter;
extern int (timer_subscribe_int)(uint8_t *bit_no);
extern int (timer_unsubscribe_int)();
extern void (timer_int_handler)();

extern struct packet mouse_pkt;
extern bool packet_ready;

int main(int argc, char *argv[]) {
    lcf_set_language("EN-US");
    lcf_trace_calls("/home/lcom/labs/lab4/trace.txt");
    lcf_log_output("/home/lcom/labs/lab4/output.txt");
    if (lcf_start(argc, argv)) return 1;
    lcf_cleanup();
    return 0;
}

int (mouse_test_packet)(uint32_t cnt) {
    uint8_t bit_no;
    if (mouse_enable_data_reporting() != 0) return 1;
    if (mouse_subscribe_int(&bit_no) != 0) return 1;

    int r, ipc_status;
    message msg;
    uint32_t irq_set = BIT(bit_no);

    while (cnt > 0) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;
        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            if (msg.m_notify.interrupts & irq_set) {
                mouse_ih();
                if (packet_ready) {
                    mouse_parse_packet();
                    mouse_print_packet(&mouse_pkt);
                    cnt--;
                }
            }
        }
    }

    mouse_unsubscribe_int();
    mouse_write_cmd(0xF5);
    return 0;
}

int (mouse_test_async)(uint8_t idle_time) {
    uint8_t m_bit, t_bit;
    uint32_t freq = sys_hz();

    if (mouse_write_cmd(0xF4) != 0) return 1;
    if (mouse_subscribe_int(&m_bit) != 0) return 1;
    if (timer_subscribe_int(&t_bit) != 0) return 1;

    int r, ipc_status;
    message msg;
    uint32_t mouse_irq = BIT(m_bit);
    uint32_t timer_irq = BIT(t_bit);

    timer_counter = 0;
    uint8_t seconds_elapsed = 0;

    while (seconds_elapsed < idle_time) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;
        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            if (msg.m_notify.interrupts & mouse_irq) {
                mouse_ih();
                if (packet_ready) {
                    mouse_parse_packet();
                    mouse_print_packet(&mouse_pkt);
                    timer_counter = 0;   
                    seconds_elapsed = 0; 
                }
            }
            if (msg.m_notify.interrupts & timer_irq) {
                timer_int_handler();
                if (timer_counter % freq == 0) seconds_elapsed++;
            }
        }
    }

    timer_unsubscribe_int();
    mouse_unsubscribe_int();
    mouse_write_cmd(0xF5);
    
    return 0;
}

int (mouse_test_gesture)(uint8_t x_len, uint8_t tolerance) { return 1; }
int (mouse_test_remote)(uint16_t period, uint8_t cnt) { return 1; }



