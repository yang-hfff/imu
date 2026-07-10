#ifndef _i2c_H
#define _i2c_H

#include "stm32f10x.h"
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;

#define BITBAND_PERIPH(addr, bit)  (*(volatile uint32_t *)(0x42000000 + (((uint32_t)(addr) - 0x40000000) * 32) + ((bit) * 4)))

#define PBout(n)  BITBAND_PERIPH(&GPIOB->ODR, n)
#define PBin(n)   BITBAND_PERIPH(&GPIOB->IDR, n)
#define PDout(n)  BITBAND_PERIPH(&GPIOD->ODR, n)
#define PDin(n)   BITBAND_PERIPH(&GPIOD->IDR, n)
#define PEout(n)  BITBAND_PERIPH(&GPIOE->ODR, n)
#define PEin(n)   BITBAND_PERIPH(&GPIOE->IDR, n)

/*  IIC_SCL时钟端口、引脚定义 */
#define IIC_SCL_PORT 		GPIOD
#define IIC_SCL_PIN 		(GPIO_Pin_9)
#define IIC_SCL_PORT_RCC	RCC_APB2Periph_GPIOD

/*  IIC_SDA时钟端口、引脚定义 */
#define IIC_SDA_PORT 		GPIOE
#define IIC_SDA_PIN 		(GPIO_Pin_15)
#define IIC_SDA_PORT_RCC	RCC_APB2Periph_GPIOE

//IO操作函数	 
#define IIC_SCL    PDout(9)
#define IIC_SDA    PEout(15)
#define READ_SDA   PEin(15)

//IIC所有操作函数
void IIC_Init(void);            //初始化IIC的IO口				 
void IIC_Start(void);			//发送IIC开始信号
void IIC_Stop(void);	  		//发送IIC停止信号
void IIC_Send_Byte(u8 txd);		//IIC发送一个字节
u8 IIC_Read_Byte(u8 ack);		//IIC读取一个字节
u8 IIC_Wait_Ack(void); 			//IIC等待ACK信号
void IIC_Ack(void);				//IIC发送ACK信号
void IIC_NAck(void);			//IIC不发送ACK信号

#endif
