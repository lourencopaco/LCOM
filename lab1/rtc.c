#include <lcom/lcf.h>
#include "rtc.h"

#define RTC_ADDR_REG 0x70
#define RTC_DATA_REG 0x71
#define RTC_REG_A 0x0A
#define RTC_REG_B 0x0B
#define RTC_REG_DAY 0x07
#define RTC_REG_MONTH 0x08
#define RTC_REG_YEAR 0x09
#define RTC_UIP_MSK (1 << 7)
#define RTC_DM_MSK (1 << 2)

static int bcd_to_bin(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

int rtc_read_date(rtc_date *date) {
    uint32_t reg_a, reg_b, val;

    do {
        sys_outb(RTC_ADDR_REG, RTC_REG_A);
        sys_inb(RTC_DATA_REG, &reg_a);
    } while (reg_a & RTC_UIP_MSK);

    sys_outb(RTC_ADDR_REG, RTC_REG_B);
    sys_inb(RTC_DATA_REG, &reg_b);
    
    bool is_bcd = !(reg_b & RTC_DM_MSK);

    sys_outb(RTC_ADDR_REG, RTC_REG_DAY);
    sys_inb(RTC_DATA_REG, &val);
    date->day = is_bcd ? (uint8_t)bcd_to_bin(val) : (uint8_t)val;

    sys_outb(RTC_ADDR_REG, RTC_REG_MONTH);
    sys_inb(RTC_DATA_REG, &val);
    date->month = is_bcd ? (uint8_t)bcd_to_bin(val) : (uint8_t)val;

    sys_outb(RTC_ADDR_REG, RTC_REG_YEAR);
    sys_inb(RTC_DATA_REG, &val);
    date->year = is_bcd ? (uint8_t)bcd_to_bin(val) : (uint8_t)val;

    return 0; 
}