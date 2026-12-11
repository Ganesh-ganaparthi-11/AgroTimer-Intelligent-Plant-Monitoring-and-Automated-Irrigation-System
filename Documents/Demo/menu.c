#include <LPC21xx.h>
#include "types.h"
#include "menu.h"
#include "keypad.h"
#include "lcds.h"
#include "delay.h"
#include "rtcs.h"
#include "irregation.h"
#include "uarts.h"

/* Set by EINT2 emergency interrupt */
extern volatile unsigned char emergency_latched;

/* Read a fixed number of digits from keypad.
   # = confirm
   * = cancel
   D = cancel current entry */
static int read_number(const char *label,
                       unsigned int *value,
                       unsigned int required_digits)
{
    unsigned int number = 0;
    unsigned int digit_count = 0;
    u8 key;

    cmd_LCD(0x01);
    str_LCD((u8 *)label);
    setcursor_LCD(1, 0);

    while (1)
    {
        if (emergency_latched)
            return 0;

        key = keypad_Getkey();

        if (key == 0)
            continue;

        /* Accept numeric keys */
        if ((key >= '0') && (key <= '9') &&
            (digit_count < required_digits))
        {
            number = (number * 10) + (key - '0');

            char_LCD(key);
            digit_count++;
        }

        /* Cancel entry */
        else if ((key == '*') || (key == 'D'))
        {
            return 0;
        }

        /* Confirm only after all required digits are entered */
        else if ((key == '#') &&
                 (digit_count == required_digits))
        {
            *value = number;
            return 1;
        }
    }
}
/* Check leap year */
static int is_leap_year(unsigned int year)
{
    if ((year % 400) == 0)
        return 1;

    if (((year % 4) == 0) && ((year % 100) != 0))
        return 1;

    return 0;
}
/* Validate day, month and year */
static int valid_date(unsigned int day,
                      unsigned int month,
                      unsigned int year)
{
    static const u8 month_days[12] =
    {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    unsigned int maximum_days;

    if ((month < 1) || (month > 12))
        return 0;

    if (year > 4095)
        return 0;

    maximum_days = month_days[month - 1];

    if ((month == 2) && is_leap_year(year))
        maximum_days = 29;

    if ((day < 1) || (day > maximum_days))
        return 0;

    return 1;
}
/* Display error message */
static void show_error(const char *message)
{
    cmd_LCD(0x01);
    str_LCD((u8 *)message);
    delay_s(1);
}


/* Main configuration menu */
void config_menu(void)
{
    unsigned int value;
    unsigned int day;
    unsigned int month;
    unsigned int year;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;

    unsigned int dry_value;
    unsigned int target_value;

    unsigned int morning_h;
    unsigned int morning_m;
    unsigned int evening_h;
    unsigned int evening_m;

    u8 key;

    /* Save current irrigation settings.
       If emergency happens, restore these values. */
    u8 old_dry_limit = dry_limit;
    u8 old_target_moisture = target_moisture;

    u8 old_morning_hour = morning_hour;
    u8 old_morning_minute = morning_minute;

    u8 old_evening_hour = evening_hour;
    u8 old_evening_minute = evening_minute;

    u16 old_max_pump_seconds = max_pump_seconds;


    while (!emergency_latched)
    {
        cmd_LCD(0x01);
        str_LCD((u8 *)"1.RTC 2.SOIL");

        setcursor_LCD(1, 0);
        str_LCD((u8 *)"3.SCHED 4.TIME D");

        key = 0;

        while ((!key) && (!emergency_latched))
            key = keypad_Getkey();

        if (emergency_latched)
            break;

        /* D exits the configuration menu */
        if (key == 'D')
            break;


        /* OPTION 1: RTC DATE AND TIME */
        if (key == '1')
        {
            /* Enter date as DDMMYY */
            if (!read_number("DATE DDMMYY", &value, 6))
                continue;

            day = value / 10000;
            month = (value / 100) % 100;
            year = (value % 100) + 2000;

            if (!valid_date(day, month, year))
            {
                show_error("INVALID DATE");
                continue;
            }

            /* Enter time as HHMMSS */
            if (!read_number("TIME HHMMSS", &value, 6))
                continue;

            hour = value / 10000;
            minute = (value / 100) % 100;
            second = value % 100;

            if ((hour > 23) || (minute > 59) || (second > 59))
            {
                show_error("INVALID TIME");
                continue;
            }

            if (emergency_latched)
                break;

            rtc_set_date(day, month, year);
            rtc_set_time(hour, minute, second);

            uart0_puts("RTC UPDATED\r\n");
            show_error("RTC UPDATED");
        }


        /* OPTION 2: SOIL MOISTURE LIMITS */
        else if (key == '2')
        {
            if (!read_number("DRY LIMIT 00-99", &value, 2))
                continue;

            dry_value = value;

            if (!read_number("TARGET 00-99", &value, 2))
                continue;

            target_value = value;

            /* Dry limit must be lower than target */
            if ((dry_value >= target_value) ||
                (target_value > 100))
            {
                show_error("INVALID LIMITS");
                continue;
            }

            if (emergency_latched)
                break;

            dry_limit = (u8)dry_value;
            target_moisture = (u8)target_value;

            uart0_puts("MOISTURE LIMITS UPDATED\r\n");
            show_error("SOIL LIMITS SET");
        }


        /* OPTION 3: MORNING AND EVENING SCHEDULE */
        else if (key == '3')
        {
            if (!read_number("MORN HHMM", &value, 4))
                continue;

            morning_h = value / 100;
            morning_m = value % 100;

            if ((morning_h > 23) || (morning_m > 59))
            {
                show_error("INVALID MORNING");
                continue;
            }

            if (!read_number("EVE HHMM", &value, 4))
                continue;

            evening_h = value / 100;
            evening_m = value % 100;

            if ((evening_h > 23) || (evening_m > 59))
            {
                show_error("INVALID EVENING");
                continue;
            }

            if (emergency_latched)
                break;

            morning_hour = (u8)morning_h;
            morning_minute = (u8)morning_m;

            evening_hour = (u8)evening_h;
            evening_minute = (u8)evening_m;

            uart0_puts("SCHEDULE UPDATED\r\n");
            show_error("SCHEDULE SET");
        }


        /* OPTION 4: MAXIMUM PUMP RUNTIME */
        else if (key == '4')
        {
            if (!read_number("MAX SECONDS", &value, 3))
                continue;

            if ((value < 1) || (value > 300))
            {
                show_error("RANGE 1-300 SEC");
                continue;
            }

            if (emergency_latched)
                break;

            max_pump_seconds = (u16)value;

            uart0_puts("MAX RUNTIME UPDATED\r\n");
            show_error("TIME LIMIT SET");
        }
    }
    /* If emergency happened during menu, restore old settings */
    if (emergency_latched)
    {
        dry_limit = old_dry_limit;
        target_moisture = old_target_moisture;

        morning_hour = old_morning_hour;
        morning_minute = old_morning_minute;

        evening_hour = old_evening_hour;
        evening_minute = old_evening_minute;

        max_pump_seconds = old_max_pump_seconds;
    }

    cmd_LCD(0x01);
    str_LCD((u8 *)" CONFIG EXIT");
    delay_s(1);
}
