#ifndef CODE_PID_H_
#define CODE_PID_H_

#include "zf_common_headfile.h"

#define PI                      (3.14159265f)
#define WHEEL_DIAMETER_M        (0.05f)    // 车轮直径，单位：米 (例如6.5厘米)
#define ENCODER_PPR             (1024)      // 编码器每转一圈的脉冲数 (Pulses Per Revolution)

// 自动计算的常量
#define WHEEL_CIRCUMFERENCE_M   (WHEEL_DIAMETER_M * PI) // 车轮周长
#define METERS_PER_PULSE        (WHEEL_CIRCUMFERENCE_M / ENCODER_PPR) // 每个脉冲代表的距离

//================================================================================
// 3. 控制参数定义
//================================================================================
#define CONTROL_PERIOD_MS       (20)        // 控制周期, 20毫秒
#define CONTROL_PERIOD_S        (0.02f)     // 控制周期, 单位秒

// --- PID 参数 (!!关键!! 需要后期整定) ---
#define PID_KP                  (2000.0f)   // 比例系数
#define PID_KI                  (10.0f)     // 积分系数
#define PID_KD                  (5.0f)      // 微分系数

#define PWM_MAX_VALUE           (8000)      // PWM最大占空比值 (假设)


// PID 控制器结构体
typedef struct
{
    float32 Kp;
    float32 Ki;
    float32 Kd;

    float32 target;
    float32 actual;

    float32 error;
    float32 last_error;
    float32 integral;

    int16 output_limit;

} PID_Controller;

void PID_Init(PID_Controller* pid, float32 kp, float32 ki, float32 kd, int16 limit);
int16 PID_Calculate(PID_Controller* pid, float32 target, float32 actual);

#endif /* CODE_PID_H_ */
