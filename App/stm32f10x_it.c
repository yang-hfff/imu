/**
 * @file    stm32f10x_it.c
 * @brief   STM32F10x 中断服务例程
 */

#include "stm32f10x_it.h"
#include "delay.h"
#include "uart.h"

/** @brief 非可屏蔽中断 */
void NMI_Handler(void) {}
/** @brief 硬错误（死循环 */
void HardFault_Handler(void) { while (1); }
/** @brief 内存管理错误 */
void MemManage_Handler(void) { while (1); }
/** @brief 总线错误 */
void BusFault_Handler(void) { while (1); }
/** @brief 用法错误 */
void UsageFault_Handler(void) { while (1); }
/** @brief SVC 系统调用 */
void SVC_Handler(void) {}
/** @brief 调试监视器 */
void DebugMon_Handler(void) {}
/** @brief 可挂起 PendSV */
void PendSV_Handler(void) {}
/** @brief SysTick 滴答定时器 */
void SysTick_Handler(void) { sysTick++; }

void USART1_IRQHandler(void)
{
    USART1_IRQHandler_Proc();
}
