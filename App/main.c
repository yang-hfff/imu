#include "stm32f10x.h"
#include "delay.h"
#include "led.h"
#include "uart.h"
#include "mpu6050.h"
#include "mpuExti.h"
#include "qmc5883p.h"
#include <stdio.h>


int main(void)
{
    SysTick_Config(SystemCoreClock / 1000);

    USART1_Init();
    LED_Init();

    printf("MPU6050 init...\n");
    if (MPU6050_Init() == 0)
        printf("MPU6050 OK\n");
    else
        printf("MPU6050 FAIL\n");

    printf("QMC5883P init...\n");
    if (QMC5883P_Init() == QMC5883P_OK)
        printf("QMC5883P OK\n");
    else
        printf("QMC5883P FAIL\n");

    MPU6050_EXTI_Init();

    while (1)
    {
        LED_Toggle();
        delay_ms(100);
        printf("%.3f,%.3f,%.3f\n", roll, pitch, yaw);
    }
}
    
