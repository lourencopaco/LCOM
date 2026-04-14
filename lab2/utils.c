#include <lcom/lcf.h>
#include <stdint.h>

int(util_get_LSB)(uint16_t val, uint8_t *lsb) {
  if (lsb == NULL) return 1; // Boa prática: verificar se o ponteiro é válido

  // Extraímos os 8 bits menos significativos
  *lsb = (uint8_t) (val & 0xFF);

  return 0;
}

int(util_get_MSB)(uint16_t val, uint8_t *msb) {
  if (msb == NULL) return 1;

  // Empurramos 8 bits para a direita para apanhar os mais significativos
  *msb = (uint8_t) (val >> 8);

  return 0;
}

int (util_sys_inb)(int port, uint8_t *value) {
  if (value == NULL) return 1;

  uint32_t val32; // Variável temporária de 32 bits exigida pelo sys_inb

  // O sys_inb do Minix lê sempre 32 bits (4 bytes)
  if (sys_inb(port, &val32) != OK) {
    return 1;
  }

  // Convertendo para 8 bits, o C descarta automaticamente os 24 bits superiores
  *value = (uint8_t) val32;

  return 0;
}