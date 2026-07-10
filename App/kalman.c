#include "kalman.h"
#include <math.h>

//传感器编码值
int16_t ax;
int16_t ay;
int16_t az;
int16_t gx;
int16_t gy;
int16_t gz;

//转换单位(g,deg/s)
float ax_gra;
float ay_gra;
float az_gra;
float gx_deg;
float gy_deg;
float gz_deg;

//姿态角
float roll;
float pitch;
float yaw;


//误差协方差矩阵
static float P[2][2] = { { 1, 0 }, { 0, 1 } }; 
//过程噪声协方差矩阵
static float Q[2][2] = { { 0.001, 0 }, { 0, 0.001 } }; 
//测量噪声协方差矩阵
static float R[2][2] = { { 0.03, 0 }, { 0, 0.03 } }; 
//状态估计值(roll, pitch)
static float x[2] = { 0, 0 };
//测量值(roll, pitch)
static float z[2] = { 0, 0 };
//卡尔曼增益
static float K[2][2] = { { 0, 0 }, { 0, 0 } };
//时间间隔s
static float dt = 0.01; 




/**
 * @brief 卡尔曼滤波器实现
 * @note 角速度单位为 度/秒，加速度单位为 g（重力加速度）
 * @note 偏航角仅由陀螺仪积分，无磁力计修正，长时间会漂移
 * @note gra_max:加速度计量程，deg_max:陀螺仪量程
 * @note FAST_MATH 宏定义为 1 时使用快速数学函数，0 时使用标准库
 * @note 如果要提高精度，建议校准陀螺仪零偏
 */
void KalmanFilter(void)
{
    //先验变量
    float xh[2] = { 0, 0 }; //先验状态估计值
    float Ph[2][2] = { { 0, 0 }, { 0, 0 } }; //先验误差协方差矩阵

    //可调参数
    const float gra_max = 2.0f;
    const float deg_max = 2000.0f;

    //自动参数
    const float scale2gra = gra_max/32768.0f;
    const float scale2deg = deg_max/32768.0f;
    const float rad2deg = 57.2957795f;
    const float deg2rad = 0.0174532925f; //角度转弧度

    //换算单位
    ax_gra = (float)ax * scale2gra;
    ay_gra = (float)ay * scale2gra;
    az_gra = (float)az * scale2gra;
    gx_deg = (float)gx * scale2deg;
    gy_deg = (float)gy * scale2deg;
    gz_deg = (float)gz * scale2deg;

    //重力加速度计测量的roll和pitch角度
    z[0] = atan2f(ay_gra, az_gra) * rad2deg; // roll
    z[1] = atan2f(-ax_gra, sqrtf(ay_gra * ay_gra + az_gra * az_gra)) * rad2deg; // pitch

    //得到导数

    float droll = gx_deg + gy_deg * sinf(roll*deg2rad) * tanf(pitch*deg2rad) + gz_deg * cosf(roll*deg2rad) * tanf(pitch*deg2rad);
    float dpitch = gy_deg * cosf(roll*deg2rad) - gz_deg * sinf(roll*deg2rad);

    //状态方程先验估计
    xh[0] = x[0] + droll * dt; // roll
    xh[1] = x[1] + dpitch * dt; // pitch

    //协方差矩阵先验估计
    Ph[0][0] = P[0][0] + Q[0][0]*dt;
    Ph[1][1] = P[1][1] + Q[1][1]*dt;

    //计算卡尔曼增益
    K[0][0] = Ph[0][0] / (Ph[0][0] + R[0][0]);
    K[1][1] = Ph[1][1] / (Ph[1][1] + R[1][1]);

    //更新状态估计值
    x[0] = xh[0] + K[0][0] * (z[0] - xh[0]);
    x[1] = xh[1] + K[1][1] * (z[1] - xh[1]);


    //更新协方差矩阵
    P[0][0] = (1 - K[0][0]) * Ph[0][0];
    P[1][1] = (1 - K[1][1]) * Ph[1][1];

    //输出姿态角
    roll = x[0];
    pitch = x[1];
    yaw = 0; // 假设没有偏航角的测量，保持为0
}