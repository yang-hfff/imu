#ifndef __UART_H
#define __UART_H

#include <stdint.h>

void USART1_Init(void);
void USART1_SendByte(uint8_t c);
uint8_t USART1_ReceiveByte(void);
void USART1_IRQHandler_Proc(void);

#endif
