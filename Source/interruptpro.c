#include <LPC21xx.h>
#include "types.h"
#include "delay.h"
#include "lcdpro.h"
#include "gpiopro.h"
#include "interruptpro.h"

#define EINT1_VIC_CHNO 15
#define EINT2_VIC_CHNO 16

#define EXT_INT1 1
#define EXT_INT2 2

volatile unsigned char config_request=0;
volatile unsigned char emergency_latched=0;

void interrupt_init(void)
{

//p0.3=EINT1 and p0.7=EINT2 .for function 10 selects external interrupt
PINSEL0&=~((3<<6)|(3<<14));
PINSEL0|=((3<<6)|(3<<14));//m.why no macros for pin function
//changed to recommended order EINT->Select->Address->Control->Enable
//cfg external interrupt peripheral
//default all EINTs enabled 
//EXTINT=0;

//cfg EINT1,2,as a edge sensitive 
EXTMODE=((1<<EXT_INT1)|(1<<EXT_INT2));

//cfg EINT1,2 as a falling edge
EXTPOLAR&=~((1<<EXT_INT1)|(1<<EXT_INT2));
EXTINT=(1<<1)|(1<<2);//
//cfg EINT2 (chno 16) as fiq type
VICIntSelect|=1<<EINT2_VIC_CHNO;

//cfg EINT1 as irq type;
VICVectAddr0=(unsigned)eint1_irq_isr;
VICVectCntl0=(1<<5)|EINT1_VIC_CHNO;


//enable the interrupts
VICIntEnable|=(1<<EINT1_VIC_CHNO)|(1<<EINT2_VIC_CHNO);

}

void eint1_irq_isr(void)__irq
{//config also need pump turn off,according to project info
config_request=1;//ask main loop to open for cfg menu
EXTINT=1<<EXT_INT1;//clear EINT1 interrupt flag
VICVectAddr=0;//end VIC interrupt
}

void eint2_fiq_isr(void)__irq
{
IOCLR0=(1<<PUMP_PIN);//immediate off the pump
emergency_latched=1;//latch emergy until conformation
EXTINT=1<<EXT_INT2;//clear EINT2 interrupt flag
}
