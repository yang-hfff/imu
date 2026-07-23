#ifndef __QUATERNION_H__
#define __QUATERNION_H__


#include <math.h>
#include <stdint.h>


// 传感器测量值
extern int16_t gx;
extern int16_t gy;
extern int16_t gz;
extern int16_t ax;
extern int16_t ay;
extern int16_t az;
extern int16_t mx;
extern int16_t my;
extern int16_t mz;


//转换单位(g,deg/s)
extern float ax_gra;
extern float ay_gra;
extern float az_gra;
extern float gx_deg;
extern float gy_deg;
extern float gz_deg;
extern float mx_cal;
extern float my_cal;
extern float mz_cal;


// 四元数的元素，代表估计方向
extern float q0;
extern float q1;
extern float q2;
extern float q3;

//偏航角，俯仰角，翻滚角
extern float roll;
extern float pitch;
extern float yaw;  

void UpdateIMU(void);

#endif //__QUATERNION_H__


