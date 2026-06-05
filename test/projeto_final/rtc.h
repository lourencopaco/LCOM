#ifndef RTC_H
#define RTC_H

#include <stdint.h>

// I/O ports
#define RTC_ADDR_REG  0x70
#define RTC_DATA_REG  0x71

// data registers
#define RTC_SECONDS   0x00
#define RTC_MINUTES   0x02
#define RTC_HOURS     0x04
#define RTC_DAY       0x07
#define RTC_MONTH     0x08
#define RTC_YEAR      0x09

// status registers
#define RTC_REG_A     0x0A
#define RTC_REG_B     0x0B

// register A bits
#define RTC_UIP       BIT(7)   // UIP

// register B bits
#define RTC_DM        BIT(2)   // data mode? binary : BCD
#define RTC_24H       BIT(1)   // hour format? 24h : 12h
#define RTC_SET BIT(7)

typedef struct {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t day;
    uint8_t month;
    uint8_t year;
} rtc_time_t;

int rtc_read(rtc_time_t *t);

#endif // RTC_H

