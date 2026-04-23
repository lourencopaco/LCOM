#include <lcom/lcf.h>
#include <stdint.h>

// --- Variáveis Globais Estáticas ---
static int mouse_hook_id = 2; // ID para a subscrição do rato
static uint8_t current_byte;  // Byte lido no IH
static uint8_t packet_bytes[3]; // Array para guardar os 3 bytes do pacote
static int byte_index = 0;    // Índice do byte atual (0, 1 ou 2)

// --- 1. Subscrição de Interrupções ---
int (mouse_subscribe_int)(uint8_t *bit_no) {
    *bit_no = mouse_hook_id;
    // Atenção: O rato requer IRQ_EXCLUSIVE e IRQ_REENABLE
    return sys_irqsetpolicy(12, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id);
}

int (mouse_unsubscribe_int)() {
    return sys_irqrmpolicy(&mouse_hook_id);
}

// --- 2. Interrupt Handler (IH) ---
void (mouse_ih)() {
    uint8_t status;
    // Lê o Status Register (0x64)
    if (util_sys_inb(0x64, &status) != 0) return;

    // Verifica se o Output Buffer está cheio (OBF = 1)
    if (status & BIT(0)) {
        // Verifica se não há erros de paridade ou timeout
        if ((status & (BIT(6) | BIT(7))) == 0) {
            // Lê o byte do porto 0x60
            util_sys_inb(0x60, &current_byte);
        }
    }
}

// --- 3. Construção e Parse do Pacote ---
void mouse_parse_packet(struct packet *pp) {
    pp->bytes[0] = packet_bytes[0];
    pp->bytes[1] = packet_bytes[1];
    pp->bytes[2] = packet_bytes[2];

    pp->lb = packet_bytes[0] & BIT(0);
    pp->rb = packet_bytes[0] & BIT(1);
    pp->mb = packet_bytes[0] & BIT(2);
    
    pp->delta_x = packet_bytes[1];
    pp->delta_y = packet_bytes[2];

    // Extensão de sinal para X e Y (se forem negativos)
    if (packet_bytes[0] & BIT(4)) pp->delta_x |= 0xFF00;
    if (packet_bytes[0] & BIT(5)) pp->delta_y |= 0xFF00;

    pp->x_ov = packet_bytes[0] & BIT(6);
    pp->y_ov = packet_bytes[0] & BIT(7);
}

// --- 4. Envio de Comandos para o Rato ---
int mouse_write_command(uint8_t cmd) {
    uint8_t ack_byte;
    uint8_t status;

    while (true) {
        // 1. Escrever o comando 0xD4 (Write to Mouse) no KBC (porto 0x64)
        util_sys_inb(0x64, &status);
        if ((status & BIT(1)) == 0) { // Input buffer vazio
            sys_outb(0x64, 0xD4);
        }

        // 2. Escrever o comando desejado no porto 0x60
        util_sys_inb(0x64, &status);
        if ((status & BIT(1)) == 0) {
            sys_outb(0x60, cmd);
        }

        // 3. Ler o Acknowledgment byte (porto 0x60)
        util_sys_inb(0x60, &ack_byte);

        if (ack_byte == 0xFA) return 0; // Sucesso
        if (ack_byte == 0xFC) return 1; // Erro (abortar)
        // Se for 0xFE, o ciclo while repete o processo
    }
}

// --- 5. Funções Principais de Teste ---

int (mouse_test_packet)(uint32_t cnt) {
    uint8_t irq_set;
    int ipc_status, r;
    message msg;
    uint32_t packets_read = 0;
    struct packet pp;

    // Ativa o data reporting (função dada pela LCF no primeiro teste)
    mouse_enable_data_reporting();
    
    mouse_subscribe_int(&irq_set);
    uint32_t irq_mouse = BIT(irq_set);

    while (packets_read < cnt) {
        if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_mouse) {
                        mouse_ih(); // Lê apenas 1 byte

                        // Sincronização: O bit 3 do 1º byte tem de ser sempre 1
                        if (byte_index == 0 && (current_byte & BIT(3)) == 0) {
                            continue; // Ignora e volta a tentar ler o 1º byte
                        }

                        packet_bytes[byte_index] = current_byte;
                        byte_index++;

                        // Se já lemos os 3 bytes, construímos o pacote
                        if (byte_index == 3) {
                            mouse_parse_packet(&pp);
                            mouse_print_packet(&pp);
                            packets_read++;
                            byte_index = 0; // Reset para o próximo pacote
                        }
                    }
                    break;
            }
        }
    }

    mouse_unsubscribe_int();
    
    // Desativar Data Reporting (comando 0xF5)
    mouse_write_command(0xF5); 

    return 0;
}