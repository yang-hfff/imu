#include "imu.h"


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


#if FAST_MATH


// 快速开平方根
static float FastSqrtf(float number)
{
    union {
        float f;
        long i;
    } u;
    float x2, y;
    const float threehalfs = 1.5F;
    
    x2 = number * 0.5F;
    u.f = number;
    u.i = 0x5f3759df - (u.i >> 1);  // 魔数技巧
    y = u.f;
    y = y * (threehalfs - (x2 * y * y));   // 第1次牛顿迭代
    y = y * (threehalfs - (x2 * y * y));   // 第2次牛顿迭代
    
    return number * y;  // 注意：这里返回的是 number * (1/sqrt(number)) = sqrt(number)
}

// 快速反正切函数
float FastAtan2f(float y, float x)
{
    const float PI   = 3.14159265358979323846f;
    const float PI_2 = 1.57079632679489661923f;
    const float PI_4 = 0.78539816339744830962f;

    if (x == 0.0f)
    {
        if (y > 0.0f) return PI_2;
        if (y < 0.0f) return -PI_2;
        return 0.0f;
    }

    float ax = x < 0.0f ? -x : x;
    float ay = y < 0.0f ? -y : y;

    float a;

    if (ax > ay)
    {
        float r = y / x;
        float ar = r < 0.0f ? -r : r;

        a = PI_4 * r
          - r * (ar - 1.0f) * (0.2447f + 0.0663f * ar);

        if (x < 0.0f)
            a += (y >= 0.0f) ? PI : -PI;
    }
    else
    {
        float r = x / y;
        float ar = r < 0.0f ? -r : r;

        a = PI_2
          - (PI_4 * r
          - r * (ar - 1.0f) * (0.2447f + 0.0663f * ar));

        if (y < 0.0f)
            a -= PI;
    }

    return a;
}
 
#endif

/**
 * @brief 姿态解算（互补滤波）
 * @note 角速度单位为 度/秒，加速度单位为 g（重力加速度）
 * @note 偏航角仅由陀螺仪积分，无磁力计修正，长时间会漂移
 * @note tau:互补滤波时间常数，ts:采样周期
 * @note gra_max:加速度计量程，deg_max:陀螺仪量程
 * @note FAST_MATH 宏定义为 1 时使用快速数学函数，0 时使用标准库函数
 * @note FAST_MATH 使用快速数学函数可能会有一定误差，但计算速度更快，适合对性能要求较高的场景
 */
void UpdateIMU(void)
{
    //可调参数
    const float tau = 0.1f;
    const float ts = 0.01f;
    const float gra_max = 2.0f;
    const float deg_max = 2000.0f;

    //自动参数
    const float scale2gra = gra_max/32768.0f;
    const float scale2deg = deg_max/32768.0f;
    const float a = tau / (tau + ts);
    const float rad2deg = 57.2957795f;
    

    //临时变量(存储加速度计算的姿态角)
    float pitch_acc,roll_acc;
    

    // 单位转换
    ax_gra = (float)ax * scale2gra;
    ay_gra = (float)ay * scale2gra;
    az_gra = (float)az * scale2gra;
    gx_deg = (float)gx * scale2deg;
    gy_deg = (float)gy * scale2deg;
    gz_deg = (float)gz * scale2deg;

    // 利用加速度计算姿态
#if FAST_MATH
    roll_acc  = FastAtan2f(ay_gra, az_gra) * rad2deg;
    pitch_acc = FastAtan2f(-ax_gra, FastSqrtf(ay_gra * ay_gra + az_gra * az_gra)) * rad2deg;
#else
    roll_acc  = atan2f(ay_gra, az_gra) * rad2deg;
    pitch_acc = atan2f(-ax_gra, sqrtf(ay_gra * ay_gra + az_gra * az_gra)) * rad2deg;
#endif

    // 姿态融合
    pitch = a * (pitch + gy_deg * ts) + (1.0f - a) * pitch_acc;
    roll  = a * (roll  + gx_deg * ts) + (1.0f - a) * roll_acc;

    //缺少信息无法融合yaw
    yaw   = yaw + gz_deg * ts;
}