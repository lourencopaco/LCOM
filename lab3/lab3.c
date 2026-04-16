#include <lcom/lcf.h>
#include "i8042.h"
#include "keyboard.h"

extern uint8_t scancode_byte;
#ifdef LAB3
extern uint32_t sys_inb_counter;
#endif

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");
  lcf_log_output("/home/lcom/labs/lab3/output.txt");
  if (lcf_start(argc, argv)) return 1;
  lcf_cleanup();
  return 0;
}

int (kbd_test_scan)() {
    uint8_t bit_no;
    if (kbd_subscribe_int(&bit_no) != 0) return 1;

    int r, ipc_status;
    message msg;
    uint32_t irq_set = BIT(bit_no);
    uint8_t bytes[2];
    int size = 0;
    bool done = false;

    while (!done) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;
        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set) {
                        kbc_ih();
                        if (scancode_byte == 0) continue;
                        bytes[size++] = scancode_byte;
                        if (scancode_byte == FIRST_BYTE) continue;

                        kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
                        if (scancode_byte == ESC_BREAK) done = true;
                        size = 0;
                    }
                    break;
            }
        }
    }
    return kbd_unsubscribe_int();
}

int (kbd_test_poll)() {
    uint8_t bytes[2];
    int size = 0;
    
#ifdef LAB3
    sys_inb_counter = 0;
#endif

    while (scancode_byte != ESC_BREAK) {
        kbc_ih();

        if (scancode_byte == 0) {
            tickdelay(micros_to_ticks(DELAY_US));
            continue;
        }

        bytes[size++] = scancode_byte;
        if (scancode_byte == FIRST_BYTE) continue;

        kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
        if (scancode_byte == ESC_BREAK) break;
        
        size = 0;
        scancode_byte = 0;
        tickdelay(micros_to_ticks(DELAY_US));
    }

    kbc_restore_interrupts();

#ifdef LAB3
    printf("Total sys_inb calls: %u\n", sys_inb_counter);
#endif

    return 0;
}

int(kbd_test_timed_scan)(uint8_t n) { return 1; }
