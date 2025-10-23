#include "steering.h"

/**
 * @brief      初始化舵机PWM通道
 */
void steering_Init(void)
{
    // 初始化指定的PWM引脚，设定频率，初始占空比为0（舵机无力）
    pwm_init(SERVO_MOTOR_PWM, SERVO_MOTOR_FREQ, 0);
}

/**
 * @brief      设置舵机旋转到指定角度
 * @param      angle 目标角度 (范围由 SERVO_MOTOR_L_MAX 和 SERVO_MOTOR_R_MAX 决定)
 */
void steering_motor(uint16 angle)
{
    // 调用头文件中的宏，将角度值转换为实际的PWM占空比数值，并设置
    pwm_set_duty(SERVO_MOTOR_PWM, SERVO_MOTOR_DUTY(angle));
}
