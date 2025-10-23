#include "zf_common_headfile.h"

// **************************** 电机代码区域  ****************************
void motor_Init()
{
    // 初始化四个PWM通道，频率设置为17KHz，初始占空比为0
    pwm_init(PWM_L1, 17000, 0); // 左电机通道1
    pwm_init(PWM_L2, 17000, 0); // 左电机通道2
    pwm_init(PWM_R1, 17000, 0); // 右电机通道1
    pwm_init(PWM_R2, 17000, 0); // 右电机通道2
}

void motor_L2(int16 PWM)
{

    // 定义最大占空比，这里以 PWM_DUTY_MAX 的 80% (1/1.25) 为例
    int16 max_duty = PWM_DUTY_MAX / 1.25;

    if (PWM > max_duty)
    {
        PWM = max_duty; // 限制最大正转占空比
    }
    else if (PWM < -max_duty)
    {
        PWM = -max_duty; // 限制最大反转占空比
    }

    // 根据PWM值的正负控制电机方向
    if (PWM >= 0) // 正转或停止
    {
        pwm_set_duty(PWM_L1, 0);
        pwm_set_duty(PWM_L2, PWM);
    }
    else // 反转
    {
        pwm_set_duty(PWM_L1, -PWM); // 传入负值的绝对值
        pwm_set_duty(PWM_L2, 0);
    }
}

void motor_R2(int16 PWM)
{

    int16 max_duty = PWM_DUTY_MAX / 1.25;

    if (PWM > max_duty)
    {
        PWM = max_duty;
    }
    else if (PWM < -max_duty)
    {
        PWM = -max_duty;
    }

    // 根据PWM值的正负控制电机方向
    if (PWM >= 0) // 正转或停止
    {
        pwm_set_duty(PWM_R1, 0);
        pwm_set_duty(PWM_R2, PWM);
    }
    else // 反转
    {
        pwm_set_duty(PWM_R1, -PWM); // 传入负值的绝对值
        pwm_set_duty(PWM_R2, 0);
    }
}

void motor_move(int16 motor_left, int16 motor_right)
{
    // 传入正值即为正转，负值即为反转
    motor_L2(motor_left);
    motor_R2(motor_right);
}
