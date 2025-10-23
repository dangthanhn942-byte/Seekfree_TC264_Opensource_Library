#include "zf_common_headfile.h"
#include "image_process.h"
#include "IPM.h"
#include "motor.h"
#include "steering.h"
#include "TFT.h"
#include "zf_driver_timer.h"
#include "stdio.h" // 包含 printf

// 将核心代码和数据放入高速缓存以提升性能
#pragma section all "cpu0_dsram"

// --- 屏幕显示颜色定义 (RGB565格式) ---
#define COLOR_RED           0xF800  // 红色，用于左边线
#define COLOR_BLUE          0x001F  // 蓝色，用于右边线
#define COLOR_GREEN         0x07E0  // 绿色，用于计算出的中线

// =========================================================================
// ===             "control.h" 和 "control.c" 的代码合并于此             ===
// =========================================================================

// --- 控制状态机 ---
enum ControlMode {
    NORMAL,         // 正常PID循线
    FAR_CIRCLE_L,   // 检测到左圆环入口
    FAR_CIRCLE_R    // 检测到右圆环入口
};

// --- 全局变量定义 (不再使用 extern) ---
enum ControlMode g_control_mode = NORMAL;
uint32 g_roundabout_entry_time = 0; // 匹配逐飞库的 uint32 类型

// --- 分段PID控制参数 ---
#define STRAIGHT_KP  0.3f
#define STRAIGHT_KD  0.6f
#define CORNER_KP    0.3f
#define CORNER_KD    0.8f
#define CORNER_ERROR_THRESHOLD  15.0f

// --- 全局参数 ---
#define KI  0.0f
#define BASE_SPEED  1200
#define INTEGRAL_MAX 2000.0f

// --- 圆环盲跑参数 ---
#define ROUNDABOUT_BLIND_TIME   1000  // "盲目直行"的持续时间 (ms)

// --- 【核心调试】单边循迹参数 ---
// 【已根据调试结果确认】
#define IPM_TARGET_DISTANCE_FROM_LINE 45.0f
// 【新增】最大赛道宽度，用于拒绝错误数据
// 45.0 * 2 = 90.0。我们给 30 像素的容差。
#define IPM_MAX_VALID_TRACK_WIDTH     120.0f

// --- 信号滤波器参数 ---
#define ERROR_FILTER_ALPHA  0.7f

// --- 舵机物理角度参数 ---
#define SERVO_CENTER_ANGLE  90
// (已在 "steering.h" 中定义)
// #define SERVO_L_MAX         SERVO_MOTOR_L_MAX
// #define SERVO_R_MAX         SERVO_MOTOR_R_MAX

// --- 预瞄行参数 ---
#define IPM_CENTER_X 94.0f
#define ROW_FAR     60
#define ROW_MID     70
#define ROW_NEAR    80
#define WEIGHT_FAR  0.2f
#define WEIGHT_MID  0.3f
#define WEIGHT_NEAR 0.5f

// --- 静态变量 (仅供 line_following_control 内部使用) ---
static float previous_error = 0.0f;
static float integral_sum = 0.0f;
static float filtered_error = 0.0f;


/**
 * @brief 核心循迹控制函数 (V5 - 最终版：宽度检测+补线+盲跑)
 */
void line_following_control(uint8 left_edge[MT9V03X_H][2], uint8 right_edge[MT9V03X_H][2])
{
    float final_error = 0.0f;
    float total_weight = 0.0f;

    // 1. --- 提取所有预瞄行的边线数据 ---
    uint8 left_x_f = left_edge[ROW_FAR][0];
    uint8 right_x_f = right_edge[ROW_FAR][0];
    uint8 left_x_m = left_edge[ROW_MID][0];
    uint8 right_x_m = right_edge[ROW_MID][0];
    uint8 left_x_n = left_edge[ROW_NEAR][0];
    uint8 right_x_n = right_edge[ROW_NEAR][0];

    // 各种布尔标志，使逻辑更清晰
    bool left_n_valid = (left_x_n != 0);
    bool right_n_valid = (right_x_n != 0);
    bool left_m_valid = (left_x_m != 0);
    bool right_m_valid = (right_x_m != 0);
    bool left_f_valid = (left_x_f != 0);
    bool right_f_valid = (right_x_f != 0);

    // ================== 【核心修正】状态机与误差计算 ==================

    // 【阶段 1: 盲跑执行】
    // 检查是否处于“左圆环”跳过状态
    if (g_control_mode == FAR_CIRCLE_L)
    {
        if (system_getval_ms() - g_roundabout_entry_time < ROUNDABOUT_BLIND_TIME)
        {
            // --- 状态: 跳过左圆环 ---
            // --- 策略: 【盲跑】舵机回中，保持直行 ---
            steering_motor(SERVO_CENTER_ANGLE);
            motor_move(BASE_SPEED, BASE_SPEED);
            return; // 立即返回，跳过所有PID计算
        }
        else
        {
            g_control_mode = NORMAL; // 时间到，恢复正常
        }
    }
    // 检查是否处于“右圆环”跳过状态
    else if (g_control_mode == FAR_CIRCLE_R)
    {
        if (system_getval_ms() - g_roundabout_entry_time < ROUNDABOUT_BLIND_TIME)
        {
            // --- 状态: 跳过右圆环 ---
            // --- 策略: 【盲跑】舵机回中，保持直行 ---
            steering_motor(SERVO_CENTER_ANGLE);
            motor_move(BASE_SPEED, BASE_SPEED);
            return; // 立即返回，跳过所有PID计算
        }
        else
        {
            g_control_mode = NORMAL; // 时间到，恢复正常
        }
    }

    // 【阶段 2: 正常循线 (带补线)】
    // (如果模式为NORMAL，或者盲跑时间到了，代码会执行到这里)
    // (这是 V5 的核心：它在 NORMAL 模式下就能处理圆环入口的“假边线”)
    if (g_control_mode == NORMAL)
    {
        float center_f = 0, center_m = 0, center_n = 0;

        // --- 近行 (ROW_NEAR) ---
        if (left_n_valid && right_n_valid) { // 1. 找到两条线
            float width = (float)right_x_n - (float)left_x_n;
            if (width > 0 && width < IPM_MAX_VALID_TRACK_WIDTH) { // 1a. 宽度正常
                center_n = (left_x_n + right_x_n) / 2.0f;
            } else if (width >= IPM_MAX_VALID_TRACK_WIDTH) { // 1b. 赛道异常宽 (例如右圆环入口)
                center_n = left_x_n + IPM_TARGET_DISTANCE_FROM_LINE; // 【信任左线】
            } // 1c. (宽度为负，交叉，忽略)
        }
        else if (left_n_valid) { // 2. 只找到左线
            center_n = left_x_n + IPM_TARGET_DISTANCE_FROM_LINE; // 重建右线
        }
        else if (right_n_valid) { // 3. 只找到右线
            center_n = right_x_n - IPM_TARGET_DISTANCE_FROM_LINE; // 重建左线
        }
        // 4. (两条都没找到, center_n = 0)

        if(center_n != 0) { // 如果该行有效
            final_error += (center_n - IPM_CENTER_X) * WEIGHT_NEAR;
            total_weight += WEIGHT_NEAR;
        }

        // --- 中行 (ROW_MID) ---
        if (left_m_valid && right_m_valid) {
            float width = (float)right_x_m - (float)left_x_m;
            if (width > 0 && width < IPM_MAX_VALID_TRACK_WIDTH) {
                center_m = (left_x_m + right_x_m) / 2.0f;
            } else if (width >= IPM_MAX_VALID_TRACK_WIDTH) {
                center_m = left_x_m + IPM_TARGET_DISTANCE_FROM_LINE; // 【信任左线】
            }
        }
        else if (left_m_valid) {
            center_m = left_x_m + IPM_TARGET_DISTANCE_FROM_LINE;
        }
        else if (right_m_valid) {
            center_m = right_x_m - IPM_TARGET_DISTANCE_FROM_LINE;
        }

        if(center_m != 0) {
            final_error += (center_m - IPM_CENTER_X) * WEIGHT_MID;
            total_weight += WEIGHT_MID;
        }

        // --- 远行 (ROW_FAR) ---
                if (left_f_valid && right_f_valid) {
                    float width = (float)right_x_f - (float)left_x_f;
                    if (width > 0 && width < IPM_MAX_VALID_TRACK_WIDTH) {
                        center_f = (left_x_f + right_x_f) / 2.0f;
                    } else if (width >= IPM_MAX_VALID_TRACK_WIDTH) {
                        center_f = left_x_f + IPM_TARGET_DISTANCE_FROM_LINE; // 【已修正: left_f_f -> left_x_f】
                    }
                }
                else if (left_f_valid) {
                    center_f = left_x_f + IPM_TARGET_DISTANCE_FROM_LINE; // 【已修正: left_f_f -> left_x_f】
                }
                else if (right_f_valid) {
                    center_f = right_x_f - IPM_TARGET_DISTANCE_FROM_LINE; // 【已修正: right_f_f -> right_x_f】
                }

                if(center_f != 0) {
                    final_error += (center_f - IPM_CENTER_X) * WEIGHT_FAR;
                    total_weight += WEIGHT_FAR;
                }
    }

    // --- 2. --- 统一的误差处理 ---
    if (total_weight > 0.0f) {
        final_error = final_error / total_weight;
    } else {
        final_error = previous_error; // 彻底丢线，保持上一帧的误差
    }

    // --- 3. --- 统一的PID计算 ---

    filtered_error = ERROR_FILTER_ALPHA * final_error + (1.0f - ERROR_FILTER_ALPHA) * filtered_error;

    float current_kp;
    float current_kd;
    if(fabs(filtered_error) > CORNER_ERROR_THRESHOLD)
    {
        current_kp = CORNER_KP;
        current_kd = CORNER_KD;
    }
    else
    {
        current_kp = STRAIGHT_KP;
        current_kd = STRAIGHT_KD;
    }

    float proportional = filtered_error;
    integral_sum += filtered_error;
    if (integral_sum > INTEGRAL_MAX) integral_sum = INTEGRAL_MAX;
    else if (integral_sum < -INTEGRAL_MAX) integral_sum = -INTEGRAL_MAX;
    float derivative = filtered_error - previous_error;
    previous_error = filtered_error;

    // --- 4. --- 计算最终控制输出量 ---
    float steering_output = (current_kp * proportional) + (KI * integral_sum) + (current_kd * derivative);

    // --- 5. --- 应用控制量到舵机和电机 ---
    int16 target_angle = SERVO_CENTER_ANGLE - (int16)steering_output;
    if (target_angle < SERVO_MOTOR_L_MAX) target_angle = SERVO_MOTOR_L_MAX;
    else if (target_angle > SERVO_MOTOR_R_MAX) target_angle = SERVO_MOTOR_R_MAX;

    steering_motor(target_angle);
    motor_move(BASE_SPEED, BASE_SPEED);
}

// =========================================================================
// ===                合并结束，下方是您原来的 main 文件内容                ===
// =========================================================================


/**
 * @brief      可视化调试函数：将原始图像和识别出的边界线绘制到屏幕上
 */
void display_image_with_edges(uint8 img[MT9V03X_H][MT9V03X_W],
                              uint8 l_edge[MT9V03X_H][2],
                              uint8 r_edge[MT9V03X_H][2])
{
    // (函数内容未改变)
    ips200_displayimage03x((uint8 *)img, MT9V03X_W, MT9V03X_H);
    for (int i = 0; i < MT9V03X_H; i++)
    {
        uint8 left_x = l_edge[i][0];
        uint8 right_x = r_edge[i][0];

        if (left_x != 0) {
            ips200_draw_point(left_x, i, COLOR_RED);
        }
        if (right_x != 0) {
            ips200_draw_point(right_x, i, COLOR_BLUE);
        }
        if (left_x != 0 && right_x != 0 && left_x < right_x) {
            uint8 mid_x = (left_x + right_x) / 2;
            ips200_draw_point(mid_x, i, COLOR_GREEN);
        }
    }
}

/**
 * @brief      主函数入口
 */
int core0_main(void)
{
    // 1. 系统和硬件初始化
    clock_init();
    debug_init();
    TFT_Init();         // 初始化TFT屏幕
    mt9v03x_init();     // 初始化摄像头 (请确保已按步骤1修改 config 文件)
    motor_Init();       // 初始化后轮驱动电机
    steering_Init();    // 初始化前轮转向舵机

    // 启动系统计时器，以便 system_getval_ms() 能够工作
    system_start();

    printf("All peripherals initialized. Entering main loop...\n");

    // 2. 算法模块初始化
    IPM_init(0.0f, 0.0f);

    cpu_wait_event_ready();

    while (TRUE)
    {
        // 等待摄像头完成一帧图像的采集
        if (mt9v03x_finish_flag)
        {
            mt9v03x_finish_flag = 0; // 必须立即清除标志位

            // =================== 智能车核心处理流水线 =====================

            // 步骤 1: 在原始图像上寻找赛道边界
            find_image_edge(mt9v03x_image, left_edge, right_edge);

            // 步骤 2: 分析边线数据，检测是否进入圆环 (此函数不变)
            check_for_roundabout_entry(left_edge, right_edge);

            // 步骤 3: (调试用) 将原始图像和找到的边线显示出来
            display_image_with_edges(mt9v03x_image, left_edge, right_edge);

            // 步骤 4: 将边线坐标从图像坐标系转换到鸟瞰图物理坐标系
            image_IPM(left_edge, MT9V03X_H);
            image_IPM(right_edge, MT9V03X_H);

            // 步骤 5: 循迹控制 (已包含 V5 最终逻辑)
            line_following_control(left_edge, right_edge);

            // ======================== 流水线结束 ==========================
        }
    }
}

#pragma section all restore
