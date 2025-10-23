#include "pid.h"

void PID_Init(PID_Controller* pid, float32 kp, float32 ki, float32 kd, int16 limit)
{
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->target = 0.0f;
    pid->actual = 0.0f;
    pid->error = 0.0f;
    pid->last_error = 0.0f;
    pid->integral = 0.0f;
    pid->output_limit = limit;
}

int16 PID_Calculate(PID_Controller* pid, float32 target, float32 actual)
{
    pid->target = target;
    pid->actual = actual;
    pid->error = pid->target - pid->actual;

    // 积分项，并带抗饱和处理
    pid->integral += pid->error;
    if (pid->integral > pid->output_limit)
    {
        pid->integral = pid->output_limit;
    }
    else if (pid->integral < -pid->output_limit)
    {
        pid->integral = -pid->output_limit;
    }

    float32 derivative = pid->error - pid->last_error;

    int16 output = (int16)(pid->Kp * pid->error +
                           pid->Ki * pid->integral * CONTROL_PERIOD_S + // Ki需要乘以时间
                           pid->Kd * derivative / CONTROL_PERIOD_S);    // Kd需要除以时间

    pid->last_error = pid->error;

    // 输出限幅
    if (output > pid->output_limit)
    {
        output = pid->output_limit;
    }
    else if (output < -pid->output_limit)
    {
        output = -pid->output_limit;
    }

    return output;
}
