/**
 * @file    qmc5883p.h
 * @brief   QMC5883P 三轴电子罗盘驱动（模拟 I2C）
 */

#ifndef __QMC5883P_H
#define __QMC5883P_H

#include <stdint.h>
#include <math.h>

/* 芯片数据 -------------------------------------------------------------- */
#define QMC5883P_ADDR_7BIT   0x2C
#define QMC5883P_CHIP_ID     0x80
#define QMC5883P_REG_CHIPID  0x00
#define QMC5883P_REG_XL      0x01
#define QMC5883P_REG_XH      0x02
#define QMC5883P_REG_YL      0x03
#define QMC5883P_REG_YH      0x04
#define QMC5883P_REG_ZL      0x05
#define QMC5883P_REG_ZH      0x06
#define QMC5883P_REG_STATUS  0x09
#define QMC5883P_REG_CTRL1   0x0A
#define QMC5883P_REG_CTRL2   0x0B

/* 配置项 ---------------------------------------------------------------- */
#define QMC5883P_CTRL1_CFG   0xc3
#define QMC5883P_CTRL2_CFG   0x08

typedef enum
{
    QMC5883P_OK = 0,
    QMC5883P_ERR_ADDR_WRITE_ACK,
    QMC5883P_ERR_REG_ACK,
    QMC5883P_ERR_ADDR_READ_ACK,
    QMC5883P_ERR_DATA_ACK,
    QMC5883P_ERR_CHIP_ID,
    QMC5883P_ERR_NULL_PTR
} QMC5883P_Status_t;

QMC5883P_Status_t QMC5883P_Init(void);
uint8_t QMC5883P_GetID(void);
QMC5883P_Status_t QMC5883P_GetData(int16_t *x, int16_t *y, int16_t *z);
QMC5883P_Status_t QMC5883P_Read_Len(uint8_t reg, uint8_t len, uint8_t *buf);
QMC5883P_Status_t QMC5883P_Write_Byte(uint8_t reg, uint8_t data);
QMC5883P_Status_t QMC5883P_Read_Byte(uint8_t reg, uint8_t *data);
void magnetometer_calibrate(
	const float x,
	const float y,
	const float z,
	float *x_new,
	float *y_new,
	float *z_new);
float calculate_heading(float mx, float my);


#endif
