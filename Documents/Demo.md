# AgroTimer — Hardware Demonstration

Setup notes: the soil probe was in air, not in soil, so the reading sits at **SOIL:0%–5%** — the dry end of the scale. The LM35 read **28.06 °C** through the demo (room air). Keypad is the external membrane 4×4; switches are the board's active-low bank on the LPC2148 trainer board.

## 1. Startup condition

![Startup screen: AGROTIMER READY...](Demo/01-start-condition.jpeg)

System powers up and initializes peripherals, displaying `AGROTIMER READY...` on the 16×2 LCD before entering the main loop.

## 2. Normal screen — AUTO, pump on

![Normal screen: SOIL:5% T:28.06C, AUTO, PUMP:ON](Demo/02-normal-auto.jpeg)

Soil is dry (`5%`, below the dry threshold) during an active irrigation window, so the system operates in **AUTO** mode with **PUMP:ON**.

## 3. Manual mode — pump on

![Manual mode: SOIL:0% T:28.06C, MANUAL PUMP:ON](Demo/03-normal-manual-pump-on.jpeg)

MODE switch pressed to toggle into **MANUAL**, then the manual pump switch engaged → **PUMP:ON** (`SOIL:0%`, `T:28.06C`).

## 4. Config menu

![Config menu: 1.RTC 2.SOIL / 3.SCHED 4.TIME](Demo/04-Configuration.jpg)

Config switch opens the on-screen menu: `1.RTC 2.SOIL / 3.SCHED 4.TIME` for configuring the real-time clock, moisture limits, irrigation schedules, and max pump runtime via the 4×4 keypad.

## 5. Hardware & Circuit Setup

![Complete circuit wiring on LPC2148 trainer board](Demo/05-Circuit-hardware.jpeg)

Full bench setup showing the ARM7 **LPC2148** development board wired to the 16×2 LCD, active-low switch bank, sensors, and serial terminal monitor.

![External membrane 4x4 keypad](Demo/06-Keypad.jpg)

External membrane **4×4 keypad** used for entering menu selections, time/date values, thresholds, and confirmation (`#`).

![LM35 temperature sensor](Demo/07-LM35.jpg)

**LM35** analog temperature sensor connected to the LPC2148 ADC channel.

![FC-28 soil moisture module, powered](Demo/08-Soil-sensor-module.jpg)

**FC-28** soil moisture comparator/amplifier module powered on with green power LED lit, feeding analog output (`AO`) to the ADC.

![Soil probe](Demo/09-Soil-sensor-probe.jpg)

Two-prong **soil moisture probe** connected to the FC-28 module.

![Active-low switch bank on the trainer board](Demo/10-Control-switches.jpg)

**Active-low** push-button switch bank on the trainer board used for mode selection, manual pump toggle, configuration menu entry, and emergency stop interrupts.
```[cite: 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
