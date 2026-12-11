#ifndef INTERRUPT_H
#define INTERRUPT_H
void interrupt_init(void);
extern volatile unsigned char config_request;
extern volatile unsigned char emergency_latched;
void eint1_irq_isr(void)__irq;
void eint2_fiq_isr(void)__irq;
#endif
