#include <lcom/lcf.h>
#include "mouse.h"

// Variáveis externas definidas em mouse.c e timer.c
extern uint8_t mouse_byte;
extern uint8_t packet[3];
extern int byte_idx;
extern struct packet pp;
extern int timer_ticks; // Deves ter esta variável no teu timer.c do Lab 2

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/lab4/trace.txt");
  lcf_log_output("/home/lcom/labs/lab4/output.txt");
  if (lcf_start(argc, argv)) return 1;
  lcf_cleanup();
  return 0;
}

int (mouse_test_packet)(uint32_t cnt) {
    uint8_t irq_set;
    int ipc_status, r;
    message msg;
    uint32_t packets_read = 0;

    // No teste inicial, a LCF obriga a usar a função deles para ligar o rato
    mouse_enable_data_reporting(); 
    
    if (mouse_subscribe_int(&irq_set) != 0) return 1;
    uint32_t irq_mouse = BIT(irq_set);

    while (packets_read < cnt) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;

        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            if (msg.m_notify.interrupts & irq_mouse) {
                mouse_ih();

                // Sincronização: Se é o 1º byte e o bit 3 é 0, ignoramos
                if (byte_idx == 0 && (mouse_byte & BIT(3)) == 0) continue;

                packet[byte_idx] = mouse_byte;
                byte_idx++;

                // Se lemos os 3 bytes
                if (byte_idx == 3) {
                    mouse_parse_packet();
                    mouse_print_packet(&pp); // Imprime usando a função da LCF
                    packets_read++;
                    byte_idx = 0; // Reset para o próximo pacote
                }
            }
        }
    }

    if (mouse_unsubscribe_int() != 0) return 1;
    
    // Desligar explicitamente no fim com o nosso comando
    if (mouse_write_command(MOUSE_DISABLE_DT) != 0) return 1; 

    return 0;
}

int (mouse_test_async)(uint8_t idle_time) {
    uint8_t irq_mouse_set, irq_timer_set;
    int ipc_status, r;
    message msg;

    // Neste teste temos de usar a nossa função para ligar o rato
    if (mouse_write_command(MOUSE_ENABLE_DT) != 0) return 1;
    
    if (mouse_subscribe_int(&irq_mouse_set) != 0) return 1;
    // O timer_subscribe_int vem do teu timer.c (Lab 2)
    if (timer_subscribe_int(&irq_timer_set) != 0) return 1; 
    
    uint32_t irq_mouse = BIT(irq_mouse_set);
    uint32_t irq_timer = BIT(irq_timer_set);
    
    uint32_t freq = sys_hz();
    timer_ticks = 0;

    while (timer_ticks < (idle_time * freq)) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;

        if (is_ipc_notify(ipc_status) && _ENDPOINT_P(msg.m_source) == HARDWARE) {
            
            // Interrupção do Timer
            if (msg.m_notify.interrupts & irq_timer) {
                timer_int_handler(); // Faz timer_ticks++
            }
            
            // Interrupção do Rato
            if (msg.m_notify.interrupts & irq_mouse) {
                mouse_ih();

                if (byte_idx == 0 && (mouse_byte & BIT(3)) == 0) continue;

                packet[byte_idx] = mouse_byte;
                byte_idx++;

                if (byte_idx == 3) {
                    mouse_parse_packet();
                    mouse_print_packet(&pp);
                    byte_idx = 0;
                    
                    // Se recebemos um pacote, o rato mexeu! Reset ao contador
                    timer_ticks = 0; 
                }
            }
        }
    }

    if (timer_unsubscribe_int() != 0) return 1;
    if (mouse_unsubscribe_int() != 0) return 1;
    if (mouse_write_command(MOUSE_DISABLE_DT) != 0) return 1; 

    return 0;
}