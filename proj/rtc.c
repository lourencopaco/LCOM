#include "rtc.h"

static int rtc_hook_id = RTC_IRQ;
real_time_info_t current_time_info;

int rtc_subscribe_int(uint8_t *bit_no) {
  *bit_no = rtc_hook_id;
  if (sys_irqsetpolicy(RTC_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &rtc_hook_id) != OK) {
    return 1;
  }
  return 0;
}

int rtc_unsubscribe_int() {
  if (sys_irqrmpolicy(&rtc_hook_id) != OK) {
    return 1;
  }
  return 0;
}

static int rtc_is_updating() {
  uint32_t regA = 0;
  sys_outb(RTC_ADDR_REG, RTC_REG_A);
  sys_inb(RTC_DATA_REG, &regA);
  return regA & RTC_UIP;
}

static uint8_t bcd_to_bin(uint8_t bcd) {
  return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static int rtc_read_reg(uint8_t reg, uint8_t *data) {
  if (sys_outb(RTC_ADDR_REG, reg) != OK) return 1;
  uint32_t val;
  if (sys_inb(RTC_DATA_REG, &val) != OK) return 1;
  *data = (uint8_t)val;
  return 0;
}

int rtc_read_time(real_time_info_t *time_info) {
  uint8_t regB = 0;
  
  if (rtc_read_reg(RTC_REG_B, &regB) != 0) return 1;

  while (rtc_is_updating()) {}

  uint8_t s, m, h, d, mo, y;
  rtc_read_reg(RTC_SEC, &s);
  rtc_read_reg(RTC_MIN, &m);
  rtc_read_reg(RTC_HOUR, &h);
  rtc_read_reg(RTC_DAY, &d);
  rtc_read_reg(RTC_MONTH, &mo);
  rtc_read_reg(RTC_YEAR, &y);

  if (!(regB & BIT(2))) { // If in BCD mode
    s = bcd_to_bin(s);
    m = bcd_to_bin(m);
    h = bcd_to_bin(h);
    d = bcd_to_bin(d);
    mo = bcd_to_bin(mo);
    y = bcd_to_bin(y);
  }

  time_info->second = s;
  time_info->minute = m;
  time_info->hour = h;
  time_info->day = d;
  time_info->month = mo;
  time_info->year = y;

  return 0;
}

int rtc_enable_update_int() {
  uint8_t regB;
  rtc_read_reg(RTC_REG_B, &regB);
  regB |= RTC_UIE;
  sys_outb(RTC_ADDR_REG, RTC_REG_B);
  sys_outb(RTC_DATA_REG, regB);
  return 0;
}

int rtc_disable_update_int() {
  uint8_t regB;
  rtc_read_reg(RTC_REG_B, &regB);
  regB &= ~RTC_UIE;
  sys_outb(RTC_ADDR_REG, RTC_REG_B);
  sys_outb(RTC_DATA_REG, regB);
  return 0;
}

void rtc_ih() {
  uint8_t regC;
  rtc_read_reg(RTC_REG_C, &regC);
  if (regC & RTC_UIE) {
    rtc_read_time(&current_time_info);
  }
}
