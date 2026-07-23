#include "Quaternion.h"

 
// 比例增益支配率收敛到加速度计/磁强计
#define Kp 2.0f    
// 积分增益支配率的陀螺仪偏见的衔接                    
#define Ki 0.02f
//采样周期
#define T 0.01f 
//积分限幅
#define I_LIMIT 0.5f


// 传感器测量值
int16_t gx;
int16_t gy;
int16_t gz;
int16_t ax;
int16_t ay;
int16_t az;
int16_t mx;
int16_t my;
int16_t mz;


//转换单位(g,deg/s)
float ax_gra;
float ay_gra;
float az_gra;
float gx_deg;
float gy_deg;
float gz_deg;
float mx_cal;
float my_cal;
float mz_cal;


// 四元数的元素，代表估计方向
float q0 = 1;
float q1 = 0;
float q2 = 0;
float q3 = 0;

//偏航角，俯仰角，翻滚角
float roll;
float pitch;
float yaw;  

// 按比例缩小积分误差
static float exInt = 0;
static float eyInt = 0;
static float ezInt = 0;

static void NormalizeQuaternion(void)
{
    float norm = sqrtf(q0*q0 + q1*q1 + q2*q2 + q3*q3);
    if(norm < 1e-6f) return;

    q0 = q0 / norm;
    q1 = q1 / norm;
    q2 = q2 / norm;
    q3 = q3 / norm;
}

void UpdateIMU(void)
{
    //量程参数
    const float gra_max = 2.0f;
    const float deg_max = 2000.0f;

    //自动参数
    const float scale2gra = gra_max/32768.0f;
    const float scale2deg = deg_max/32768.0f;
    const float rad2deg = 57.2957795f;
    const float deg2rad = 0.01745329252f;
    const float hT = T*0.5f;

    float norm;
    float vx, vy, vz;
    float wx, wy, wz;
    float hx, hy, bx, bz;
    float ex, ey, ez;
    float gx_rad;
    float gy_rad;
    float gz_rad;
    float mx_norm;
    float my_norm;
    float mz_norm;
    uint8_t mag_valid;

    // 单位转换
    ax_gra = (float)ax * scale2gra;
    ay_gra = (float)ay * scale2gra;
    az_gra = (float)az * scale2gra;
    gx_deg = (float)gx * scale2deg;
    gy_deg = (float)gy * scale2deg;
    gz_deg = (float)gz * scale2deg;
    gx_rad = gx_deg * deg2rad;
    gy_rad = gy_deg * deg2rad;
    gz_rad = gz_deg * deg2rad;
    mx_norm = mx_cal;
    my_norm = my_cal;
    mz_norm = mz_cal;
 
    // 测量加速度计归一化
    norm = sqrtf(ax_gra*ax_gra + ay_gra*ay_gra + az_gra*az_gra);
    if(norm < 1e-6f) return;    
    ax_gra = ax_gra / norm;
    ay_gra = ay_gra / norm;
    az_gra = az_gra / norm;      

    norm = sqrtf(mx_norm*mx_norm + my_norm*my_norm + mz_norm*mz_norm);
    mag_valid = (norm >= 1e-6f);
    if(mag_valid)
    {
        mx_norm = mx_norm / norm;
        my_norm = my_norm / norm;
        mz_norm = mz_norm / norm;
    }
    
    // 估计方向的重力
    vx = 2*(q1*q3 - q0*q2);
    vy = 2*(q0*q1 + q2*q3);
    vz = q0*q0 - q1*q1 - q2*q2 + q3*q3;

    ex = (ay_gra*vz - az_gra*vy);
    ey = (az_gra*vx - ax_gra*vz);
    ez = (ax_gra*vy - ay_gra*vx);

    if(mag_valid)
    {
        hx = 2.0f * mx_norm * (0.5f - q2*q2 - q3*q3)
           + 2.0f * my_norm * (q1*q2 - q0*q3)
           + 2.0f * mz_norm * (q1*q3 + q0*q2);
        hy = 2.0f * mx_norm * (q1*q2 + q0*q3)
           + 2.0f * my_norm * (0.5f - q1*q1 - q3*q3)
           + 2.0f * mz_norm * (q2*q3 - q0*q1);
        bx = sqrtf(hx*hx + hy*hy);
        bz = 2.0f * mx_norm * (q1*q3 - q0*q2)
           + 2.0f * my_norm * (q2*q3 + q0*q1)
           + 2.0f * mz_norm * (0.5f - q1*q1 - q2*q2);

        wx = 2.0f * bx * (0.5f - q2*q2 - q3*q3)
           + 2.0f * bz * (q1*q3 - q0*q2);
        wy = 2.0f * bx * (q1*q2 - q0*q3)
           + 2.0f * bz * (q0*q1 + q2*q3);
        wz = 2.0f * bx * (q0*q2 + q1*q3)
           + 2.0f * bz * (0.5f - q1*q1 - q2*q2);

        ex += (my_norm*wz - mz_norm*wy);
        ey += (mz_norm*wx - mx_norm*wz);
        ez += (mx_norm*wy - my_norm*wx);
    }
    
    // 积分误差比例积分增益
    exInt = exInt + ex*Ki;
    eyInt = eyInt + ey*Ki;
    ezInt = ezInt + ez*Ki;
    if(exInt > I_LIMIT) exInt = I_LIMIT;
    if(exInt < -I_LIMIT) exInt = -I_LIMIT;
    if(eyInt > I_LIMIT) eyInt = I_LIMIT;
    if(eyInt < -I_LIMIT) eyInt = -I_LIMIT;
    if(ezInt > I_LIMIT) ezInt = I_LIMIT;
    if(ezInt < -I_LIMIT) ezInt = -I_LIMIT;
 
    // 调整后的陀螺仪测量
    float gx_corr = gx_rad + Kp*ex + exInt;
    float gy_corr = gy_rad + Kp*ey + eyInt;
    float gz_corr = gz_rad + Kp*ez + ezInt;
    
    // 整合四元数率和正常化
    float qa = q0;
    float qb = q1;
    float qc = q2;
    float qd = q3;
    q0 = qa + (-qb*gx_corr - qc*gy_corr - qd*gz_corr)*hT;
    q1 = qb + (qa*gx_corr + qc*gz_corr - qd*gy_corr)*hT;
    q2 = qc + (qa*gy_corr - qb*gz_corr + qd*gx_corr)*hT;
    q3 = qd + (qa*gz_corr + qb*gy_corr - qc*gx_corr)*hT;  
    
    // 正常化四元
    NormalizeQuaternion();
    
    // pitch, roll, yaw 角度转换
    pitch  = asinf(-2.0f * q1 * q3 + 2.0f * q0* q2)* rad2deg; 
    roll = atan2f(2.0f * q2 * q3 + 2.0f * q0 * q1, -2.0f * q1 * q1 - 2.0f * q2* q2 + 1.0f)* rad2deg; 
    yaw = atan2f(2.0f*(q1*q2 + q0*q3), q0*q0 + q1*q1 - q2*q2 - q3*q3) * rad2deg;
}
