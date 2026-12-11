#include <LPC21xx.h>

#include "types.h"
#include "delay.h"
#include "lcdpro.h"
#include "gpiopro.h"
#include "keypadpro.h"
#include "adcpro.h"
#include "rtcpro.h"
#include "timerpro.h"
#include "interruptpro.h"
#include "uartpro.h"
#include "irregation.h"
#include "menu.h"


u32 display_timer = 0;
u8 display_mode = 0;
/* Convert RTC date into one number.
   Example: 03/12/2026 becomes 20261203. */
static u32 make_date_key(void)
{
    return (u32)rtc_year() * 10000 +
           (u32)rtc_month() * 100 +
           (u32)rtc_date();
}
/* Send sensor readings and system status to UART */
static void uart_log(int soil, float temperature, u8 manual_mode)
{
    uart0_putc('0' + (rtc_hour() / 10));
    uart0_putc('0' + (rtc_hour() % 10));
    uart0_putc(':');

    uart0_putc('0' + (rtc_minute() / 10));
    uart0_putc('0' + (rtc_minute() % 10));
    uart0_putc(':');

    uart0_putc('0' + (rtc_second() / 10));
    uart0_putc('0' + (rtc_second() % 10));

    uart0_puts(" SOIL=");
    uart0_interger((unsigned int)soil);

    uart0_puts("% TEMP=");
    uart0_interger((unsigned int)temperature);

    uart0_puts("C MODE=");

    if (manual_mode)
        uart0_puts("MANUAL");
    else
        uart0_puts("AUTO");

    uart0_puts(" PUMP=");

    if (pump_status())
        uart0_puts("ON\r\n");
    else
        uart0_puts("OFF\r\n");
}


int main(void)
{
    float soil = 0.0f;
    float temperature = 0.0f;

    u8 manual_mode = 0;
    u8 manual_request = 0;

    u32 last_sample_time = 0;
    u32 current_time;
    u32 rtc_hhmm;

    /* Make sure pump is OFF before initializing other modules */
    pump_OFF();

    /* Initialize LCD first */
    init_LCD();

    cmd_LCD(0x80);
    str_LCD((u8 *)"AGROTIMER");
		delay_s(1);

    cmd_LCD(0xC0);
    str_LCD((u8 *)"INITIALIZING");
		delay_s(1);

    /* Initialize hardware modules */
    init_GPIO();
    init_keypad();
    adc_init();
    rtc_init();
    timer0_init();
    uart0_init();

    /* Initialize irrigation logic */
    irrigation_init();

    /* Initialize EINT1 and EINT2 */
    interrupt_init();


    uart0_puts("AGROTIMER READY\r\n");

    cmd_LCD(0x01);
    str_LCD((u8 *)" AGROTIMER READY");
    delay_s(1);

    /* Main program loop */
    while (1)
    {
        current_time = millis();

//      1. EMERGENCY HANDLING
        if (emergency_latched)
        {
            pump_OFF();
            irrigation_force_off();

            cmd_LCD(0x01);
            str_LCD((u8 *)" EMERGENCY STOP!");

            setcursor_LCD(1, 0);
            str_LCD((u8 *)"PUMP:OFF LATCHED");
			
		    uart0_putc('0' + (rtc_hour() / 10));
    		uart0_putc('0' + (rtc_hour() % 10));
    		uart0_putc(':');

    		uart0_putc('0' + (rtc_minute() / 10));
    		uart0_putc('0' + (rtc_minute() % 10));
    		uart0_putc(':');

    		uart0_putc('0' + (rtc_second() / 10));
    		uart0_putc('0' + (rtc_second() % 10));

				uart0_puts("EINT2 EMERGENCY STOP | PUMP=OFF | LATCHED\r\n");
				PINSEL0&=~(3<<(14));
				while(!((IOPIN0>>7)&1));
				PINSEL0|=(3<<14);
            // Emergency switch P0.7 must be released.
              // Then press D followed by # to acknowledge.
									
                while(keypad_Getkey() != 'D');
                
                    while (keypad_Getkey() != '#');

                    // The switch is released and # was pressed, so acknowledge it. 
                    emergency_latched = 0;
                    {
                        manual_request = 0;
                        irrigation_force_off();

                        cmd_LCD(0x01);
                        str_LCD((u8 *)" EMERGENCY CLEAR");
                        delay_s(1);
                    }                           
            continue;
        }
//           2. CONFIGURATION MENU
        if (config_request)
        {
            config_request = 0;

            //Stop pump before opening menu 
            irrigation_force_off();
				   
            config_menu();

            // Discard old manual request 
            manual_request = 0;

            // Reset sampling reference 
            last_sample_time = millis();
					display_timer=last_sample_time;

            continue;
        }
//           3. CHECK OPERATING MODE
        if (read_SW1_mode())
        {
            manual_mode = !manual_mode;
            manual_request = 0;
        }
//           4. MANUAL WATERING REQUEST
        if (read_SW2_pressed() && manual_mode)
        {
            manual_request = 1;
        }
 //          5. READ SENSORS EVERY 5 SECONDS
        if ((u32)(current_time - last_sample_time) >= 5000)
        {
            last_sample_time = current_time;

            soil_moisture_percent(&soil);
            temperature_celsius(&temperature);

            uart_log(soil, temperature, manual_mode);
        }
//           6. READ RTC TIME
        rtc_hhmm = (u32)rtc_hour() * 100 +
                   (u32)rtc_minute();
//           7. RUN IRRIGATION CONTROL LOGIC
        irrigation_update(manual_mode,
                          manual_request,
                          soil,
                          current_time,
                          rtc_hhmm,
                          make_date_key());
//           8. CLEAR COMPLETED MANUAL REQUEST
        if (manual_request &&
            manual_mode &&
            !irrigation_is_running())
        {
            manual_request = 0;
        }
//           9. DISPLAY CURRENT STATUS ON LCD
        cmd_LCD(0x80);

        str_LCD((u8 *)"SOIL:");
        u32_LCD((u32)soil);

        char_LCD('%');

        str_LCD((u8 *)" T:");
        f32_LCD(temperature);
        char_LCD('C');

        setcursor_LCD(1, 0);
				
        if (manual_mode)
            str_LCD((u8 *)"MANUAL ");
        else
            str_LCD((u8 *)"AUTO   ");

        str_LCD((u8 *)"PUMP:");

        if (pump_status())
            str_LCD((u8 *)"ON ");
        else
            str_LCD((u8 *)"OFF");
    }
	}
	
	


