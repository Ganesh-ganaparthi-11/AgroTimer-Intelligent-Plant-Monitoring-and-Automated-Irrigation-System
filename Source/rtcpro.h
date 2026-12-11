#ifndef RTC_H
#define RTC_H
#include"types.h"
void rtc_init(void);
unsigned int rtc_hour(void);
unsigned int rtc_minute(void);
unsigned int rtc_second(void);
void rtc_set_time(u32 h,u32 m,u32 s);
unsigned int rtc_date(void);
unsigned int rtc_month(void);
unsigned int rtc_year(void);
void rtc_set_date(u32 d, u32 mo, u32 y);
#endif

