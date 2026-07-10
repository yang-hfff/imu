#include "delay.h"
#include "stm32f10x.h"

volatile uint32_t sysTick;

void delay_ms(uint32_t ms)
{
    uint32_t start = sysTick;
    while (sysTick - start < ms);
}

void delay_us(uint32_t us)
{
    uint32_t count = us * (SystemCoreClock / 1000000) / 3;
    while (count--);
}
