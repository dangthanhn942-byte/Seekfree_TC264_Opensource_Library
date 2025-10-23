#ifndef CODE_MOTOR_H_
#define CODE_MOTOR_H_

// **************************** PWM代码区域 ****************************

#define MAX_DUTY            (50 )                                               // 最大 MAX_DUTY% 占空比
#define DIR_R1              (P02_4)
#define PWM_R1              (ATOM0_CH5_P02_5)
#define DIR_L1              (P02_6)
#define PWM_L1              (ATOM0_CH7_P02_7)

#define DIR_R2              (P21_2)
#define PWM_R2              (ATOM0_CH1_P21_3)
#define DIR_L2              (P21_4)
#define PWM_L2              (ATOM0_CH3_P21_5)


void motor_Init(void);//电机初始化
void motor_L2(int16 PWM);//左电机驱动2  后驱
void motor_R2(int16 PWM);//右电机驱动2   后驱
void motor_move(int16 motor4, int16 motor3);//左电机 右电机 //左右电机同时驱动


#endif
