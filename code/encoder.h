#ifndef CODE_ENCODER_H_
#define CODE_ENCODER_H_

#include "zf_common_headfile.h"
#define ENCODER_L_MODULE        (TIM2_ENCODER)
#define ENCODER_L_A_PIN         (TIM2_ENCODER_CH1_P33_7)
#define ENCODER_L_B_PIN         (TIM2_ENCODER_CH2_P33_6)

#define ENCODER_R_MODULE        (TIM4_ENCODER)
#define ENCODER_R_A_PIN         (TIM4_ENCODER_CH1_P02_8)
#define ENCODER_R_B_PIN         (TIM4_ENCODER_CH2_P00_9)

// --- 周期中断定时器定义 ---
#define PIT_TIMER_MODULE        (CCU60_CH0)
#define PIT_TIMER_PRIORITY      (20) // 中断优先级

void encoder_Init(void);
void encoder_GetAndClearCounts(int16* left_counts, int16* right_counts);

#endif /* CODE_ENCODER_H_ */
