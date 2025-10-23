# Seekfree TC264 智能车开发指南

本文档旨在帮助AI代码助手理解并高效地开发本项目。

## 项目架构

本项目是基于英飞凌TC264芯片的智能车控制系统，主要包含以下核心模块：

### 硬件驱动层
- `code/encoder.c` - 编码器驱动，负责读取左右轮速度
- `code/icm42688.c` - IMU传感器驱动，负责姿态检测
- `code/motor.c` - 电机控制驱动
- `code/steering.c` - 舵机控制驱动

### 控制算法层
- `code/PID.c` - PID控制器实现
  - 支持位置式PID算法
  - 包含积分限幅和输出限幅
  - 关键参数：`PID_KP`(2000.0f), `PID_KI`(10.0f), `PID_KD`(5.0f)

### 系统配置
- PWM最大值: 8000 (定义在 `PID.h`)
- 编码器配置:
  - 左轮: TIM2_ENCODER (P33_7, P33_6)
  - 右轮: TIM4_ENCODER (P02_8, P00_9)
- 中断优先级: PIT_TIMER_PRIORITY (20)

## 关键工作流程

### 电机控制
```c
// 初始化
motor_Init();  // PWM初始化(频率17kHz)
encoder_Init();  // 编码器初始化

// 运动控制
motor_move(left_speed, right_speed);  // 控制左右轮速度(-8000~8000)
```

### PID控制
```c
// 初始化PID控制器
PID_Controller pid;
PID_Init(&pid, PID_KP, PID_KI, PID_KD, PWM_MAX_VALUE);

// 计算控制量
int16 output = PID_Calculate(&pid, target_value, current_value);
```

### 传感器数据采集
```c
// 获取编码器计数并清零
int16 left_counts, right_counts;
encoder_GetAndClearCounts(&left_counts, &right_counts);

// 获取IMU数据
icm42688_get_acc();
icm42688_get_gyro();
```

## 项目约定

1. PWM控制
   - 频率: 17kHz
   - 占空比范围: -8000 ~ 8000
   - 正值前进，负值后退

2. 编码器接口
   - 左轮: TIM2
   - 右轮: TIM4
   - 周期性读取并清零计数

3. PID控制
   - 位置式PID算法
   - 积分限幅
   - 输出限幅 
   - 控制周期需要在计算中考虑

## 调试建议

1. 使用AURIX Studio进行开发和调试
2. 确保正确初始化所有硬件外设
3. 在修改PID参数时注意调整限幅值
4. 测试电机控制时先使用较小的PWM值

## 注意事项

1. 修改PWM相关参数时需同时更新PID限幅值
2. 编码器计数需要定期清零避免溢出
3. 确保中断优先级设置合理
4. IMU数据获取前需完成自检初始化