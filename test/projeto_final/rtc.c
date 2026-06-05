#include <lcom/lcf.h>
#include "rtc.h"

// Helpers

static int rtc_read_reg(uint8_t reg, uint8_t *val) {
    if (sys_outb(RTC_ADDR_REG, reg) != 0) return 1;
    uint32_t tmp;
    if (sys_inb(RTC_DATA_REG, &tmp) != 0) return 1;
    *val = (uint8_t) tmp;
    return 0;
}

static uint8_t bcd_to_bin(uint8_t bcd) { // bcd to binary converter
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

// Public API

int rtc_read(rtc_time_t *t) {
    if (t == NULL) return 1;

    uint8_t reg_a, reg_b, prev_b;

    // Esperar até não estar a atualizar
    do {
        rtc_read_reg(RTC_REG_A, &reg_a);
    } while (reg_a & RTC_UIP);

    // Ler registo B
    rtc_read_reg(RTC_REG_B, &reg_b);
    prev_b = reg_b;

    // Desativar updates enquanto lês
    sys_outb(RTC_ADDR_REG, RTC_REG_B);
    sys_outb(RTC_DATA_REG, reg_b | RTC_SET);

    uint8_t sec, min, hr, day, mon, yr;
    rtc_read_reg(RTC_SECONDS, &sec);
    rtc_read_reg(RTC_MINUTES, &min);
    rtc_read_reg(RTC_HOURS,   &hr);
    rtc_read_reg(RTC_DAY,     &day);
    rtc_read_reg(RTC_MONTH,   &mon);
    rtc_read_reg(RTC_YEAR,    &yr);

    // Reativar updates
    sys_outb(RTC_ADDR_REG, RTC_REG_B);
    sys_outb(RTC_DATA_REG, prev_b);

    // Converter BCD se necessário
    if (!(reg_b & RTC_DM)) {
        sec = bcd_to_bin(sec);
        min = bcd_to_bin(min);
        hr  = bcd_to_bin(hr);
        day = bcd_to_bin(day);
        mon = bcd_to_bin(mon);
        yr  = bcd_to_bin(yr);
    }

    t->seconds = sec;
    t->minutes = min;
    t->hours   = hr;
    t->day     = day;
    t->month   = mon;
    t->year    = 2000 + yr;

    return 0;
}
