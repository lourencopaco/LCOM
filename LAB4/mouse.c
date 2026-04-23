#include "mouse.h"

int hook_id_mouse = 2; // ID da interrupção do rato
uint8_t mouse_byte;    // Byte lido no Interrupt Handler
uint8_t packet[3];     // Array que guarda os 3 bytes do pacote
int byte_idx = 0;      // Índice atual (0, 1 ou 2)
struct packet pp;      // Estrutura do pacote da LCF

int (mouse_subscribe_int)(uint8_t *bit_no) {
    *bit_no = hook_id_mouse;
    // O rato requer IRQ_EXCLUSIVE e IRQ_REENABLE
    return sys_irqsetpolicy(IRQ_MOUSE, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id_mouse);
}

int (mouse_unsubscribe_int)() {
    return sys_irqrmpolicy(&hook_id_mouse);
}

void (mouse_ih)() {
    uint8_t status;
    
    // Lê o Status Register
    if (util_sys_inb(KBC_ST_REG, &status) != 0) return;

    // Verifica se há dados no Output Buffer
    if (status & BIT(0)) {
        // Verifica se NÃO há erros de Paridade ou Timeout
        if ((status & (BIT(6) | BIT(7))) == 0) {
            util_sys_inb(KBC_OUT_BUF, &mouse_byte);
        }
    }
}

void (mouse_parse_packet)() {
    pp.bytes[0] = packet[0];
    pp.bytes[1] = packet[1];
    pp.bytes[2] = packet[2];

    pp.lb = packet[0] & BIT(0);
    pp.rb = packet[0] & BIT(1);
    pp.mb = packet[0] & BIT(2);
    
    pp.delta_x = packet[1];
    pp.delta_y = packet[2];

    // Extensão de sinal para delta_x (se negativo)
    if (packet[0] & BIT(4)) pp.delta_x |= 0xFF00;
    
    // Extensão de sinal para delta_y (se negativo)
    if (packet[0] & BIT(5)) pp.delta_y |= 0xFF00;

    pp.x_ov = packet[0] & BIT(6);
    pp.y_ov = packet[0] & BIT(7);
}

int (mouse_write_command)(uint8_t cmd) {
    uint8_t status, ack;

    while (true) {
        // 1. Avisar o KBC que vamos enviar um byte para o rato (Comando 0xD4)
        util_sys_inb(KBC_ST_REG, &status);
        if ((status & BIT(1)) == 0) {
            sys_outb(KBC_CMD_REG, KBC_WRITE_MOUSE);
        }

        // 2. Enviar o comando do rato
        util_sys_inb(KBC_ST_REG, &status);
        if ((status & BIT(1)) == 0) {
            sys_outb(KBC_IN_BUF, cmd);
            
            // 3. Ler o Acknowledgment
            util_sys_inb(KBC_OUT_BUF, &ack);

            if (ack == MOUSE_ACK) return 0;   // Sucesso
            if (ack == MOUSE_ERROR) return 1; // Erro fatal
            // Se for MOUSE_NACK (0xFE), o ciclo repete
        }
        tickdelay(micros_to_ticks(20000));
    }
}