#ifndef CODE_STEERING_H_
#define CODE_STEERING_H_

#include "zf_common_headfile.h"

// **************************** 舵机硬件配置 ****************************

#define SERVO_MOTOR_PWM             (ATOM1_CH1_P33_9)  // 定义舵机PWM输出引脚
#define SERVO_MOTOR_FREQ            (50)      // 定义舵机PWM频率 (标准模拟舵机为50Hz)

// 定义舵机软件限位角度，防止物理结构卡死
#define SERVO_MOTOR_L_MAX           (70)      // 左死点角度
#define SERVO_MOTOR_R_MAX           (110)     // 右死点角度

// ------------------ 舵机占空比计算宏 ------------------
// 将输入的角度值(x)转换为底层PWM库所需的占空比数值
// 计算原理: 0.5ms-2.5ms的高电平对应0-180度
// 脉宽(ms) = 0.5 + 2.0 * (角度 / 180) = 0.5 + 角度 / 90
// 占空比 = (脉宽 / 周期) * 最大占空比值 = (脉宽 / (1000/频率)) * PWM_DUTY_MAX
// --------------------------------------------------------
#define SERVO_MOTOR_DUTY(x)         ((uint32)((float)PWM_DUTY_MAX/(1000.0f/(float)SERVO_MOTOR_FREQ)*(0.5f+(float)(x)/90.0f)))

// 编译时检查舵机频率是否在合理范围
#if (SERVO_MOTOR_FREQ < 50 || SERVO_MOTOR_FREQ > 300)
    #error "SERVO_MOTOR_FREQ ERROE! Please set between 50 and 300."
#endif

// --- 外部可调用的函数声明 ---
void steering_Init(void);
void steering_motor(uint16 angle); // 参数现在是角度值

#endif /* CODE_STEERING_H_ */
