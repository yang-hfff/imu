#ifndef __IMU_H
#define __IMU_H


#include <stdint.h>
#include <math.h>

#define FAST_MATH 1

//传感器编码值
extern int16_t ax;
extern int16_t ay;
extern int16_t az;
extern int16_t gx;
extern int16_t gy;
extern int16_t gz;

//转换单位(g,deg/s)
extern float ax_gra;
extern float ay_gra;
extern float az_gra;
extern float gx_deg;
extern float gy_deg;
extern float gz_deg;

//姿态角
extern float roll;
extern float pitch;
extern float yaw;


//读取传感器后更新IMU数据
void UpdateIMU(void);


#endif