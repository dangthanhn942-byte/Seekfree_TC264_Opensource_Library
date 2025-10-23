#include "image_process.h"
#include "IPM.h"
#include "stdlib.h"         // 为了 abs
#include "zf_driver_timer.h"  // 为了 system_getval_ms()

// 引入 main.c 中定义的控制变量
// 【注意】这是一种非标准的做法，更好的做法是将其放入 "control.h"
extern enum ControlMode {
    NORMAL,
    FAR_CIRCLE_L,
    FAR_CIRCLE_R
} g_control_mode;
extern uint32 g_roundabout_entry_time;


// --- 算法可调参数 ---
#define CHABIHE_THRESHOLD   0.20f   // “差比和”边线检测的灵敏度阈值 (0.2-0.5)
#define CHABIHE_LENGTH      2       // “差比和”算法比较的像素点间距
#define BACK_LENGTH         12      // 预测性搜索的窗口半径 (5-10)

// --- 圆环检测参数 ---
#define ROUNDABOUT_CHECK_ROW_START  (MT9V03X_H - 20) // 从图像底部向上20行开始检查
#define ROUNDABOUT_CHECK_ROW_END    (MT9V03X_H - 70) // 检查到图像底部向上70行
#define ROUNDABOUT_CONFIRM_COUNT    40  // 在检查区域内，需要有多少行满足丢线条件

// --- 模块内私有变量 ---
static int max_line = MT9V03X_W / 2; // 静态变量，用于帧间中线预测

// --- 外部可见的数据数组定义 ---
uint8 left_edge[MT9V03X_H][2];
uint8 right_edge[MT9V03X_H][2];


// =======================================================================
// ===                    “差比和”辅助函数 (已修正)                     ===
// =======================================================================

/**
 * @brief 辅助函数 (暗 -> 亮): 用于您的 "暗背景、亮赛道"
 * @param a 外侧像素 (暗)
 * @param b 内侧像素 (亮)
 */
static unsigned char chabihe_DarkToBright(int a, int b) {
    if (abs(a - b) < 10) return 0; // 灰度差太小，认为是噪声
    if (a + b == 0) return 0;      // 防止除零
    // 【核心修正】 (b - a) 用于检测 暗 -> 亮
    float result = (float)(b - a) * 1000 / (a + b);
    return (result > CHABIHE_THRESHOLD * 1000);
}

/**
 * @brief 核心函数：直接在原始灰度图像上扫描，寻找赛道左右边界
 */
void find_image_edge(uint8 mt9v03x_image[MT9V03X_H][MT9V03X_W],
                     uint8 out_left_edge[MT9V03X_H][2],
                     uint8 out_right_edge[MT9V03X_H][2])
{
    unsigned char find_flag_L = 0, find_flag_R = 0;

    int last_update_L = max_line - 10;
    int last_update_R = max_line + 10;

    for (int i = MT9V03X_H - 2; i >= 0; i--) {
        out_left_edge[i][0] = 0; out_left_edge[i][1] = 0;
        out_right_edge[i][0] = 0; out_right_edge[i][1] = 0;

        find_flag_L = 0;
        find_flag_R = 0;

        // --- 寻找左边界 (暗 -> 亮) ---
        for (int j = last_update_L + BACK_LENGTH; j >= last_update_L - BACK_LENGTH; j--) {
            if (j <= 0 || j >= MT9V03X_W - CHABIHE_LENGTH) continue;
            // chabihe_DarkToBright(外侧, 内侧)
            if (chabihe_DarkToBright(mt9v03x_image[i][j], mt9v03x_image[i][j + CHABIHE_LENGTH])) {
                out_left_edge[i][0] = (uint8)j;
                out_left_edge[i][1] = (uint8)i;
                find_flag_L = 1;
                break;
            }
        }
        if (!find_flag_L) {
            for (int j = MT9V03X_W / 2; j > 0; j--) {
                if (j >= MT9V03X_W - CHABIHE_LENGTH) continue;
                if (chabihe_DarkToBright(mt9v03x_image[i][j], mt9v03x_image[i][j + CHABIHE_LENGTH])) {
                    out_left_edge[i][0] = (uint8)j;
                    out_left_edge[i][1] = (uint8)i;
                    find_flag_L = 1;
                    break;
                }
            }
        }

        // --- 寻找右边界 (暗 -> 亮) ---
        for (int j = last_update_R - BACK_LENGTH; j <= last_update_R + BACK_LENGTH; j++) {
            if (j <= CHABIHE_LENGTH || j >= MT9V03X_W) continue;
            // chabihe_DarkToBright(外侧, 内侧)
            if (chabihe_DarkToBright(mt9v03x_image[i][j], mt9v03x_image[i][j - CHABIHE_LENGTH])) {
                out_right_edge[i][0] = (uint8)j;
                out_right_edge[i][1] = (uint8)i;
                find_flag_R = 1;
                break;
            }
        }
        if (!find_flag_R) {
            for (int j = MT9V03X_W / 2; j < MT9V03X_W; j++) {
                if (j <= CHABIHE_LENGTH) continue;
                if (chabihe_DarkToBright(mt9v03x_image[i][j], mt9v03x_image[i][j - CHABIHE_LENGTH])) {
                    out_right_edge[i][0] = (uint8)j;
                    out_right_edge[i][1] = (uint8)i;
                    find_flag_R = 1;
                    break;
                }
            }
        }

        // --- 更新下一行预测值 ---
        if(find_flag_L && find_flag_R)
        {
            if(out_left_edge[i][0] < out_right_edge[i][0])
            {
                last_update_L = out_left_edge[i][0];
                last_update_R = out_right_edge[i][0];
            }
        }
        else if(find_flag_L) { last_update_L = out_left_edge[i][0]; }
        else if(find_flag_R) { last_update_R = out_right_edge[i][0]; }
    }

    // 更新全局的max_line，为下一帧做准备
    if(out_left_edge[MT9V03X_H / 2][0] != 0 && out_right_edge[MT9V03X_H / 2][0] != 0)
    {
        max_line = (out_left_edge[MT9V03X_H / 2][0] + out_right_edge[MT9V03X_H / 2][0]) / 2;
    }
}


/**
 * @brief      对找到的边线点进行逆透视变换 (IPM)
 */
void image_IPM(uint8 edge_points[][2], int num_points)
{
    float ipm_result[2];

    for (int i = 0; i < num_points; i++)
    {
        if (edge_points[i][0] != 0)
        {
            IPM(edge_points[i][0], edge_points[i][1], ipm_result);
            int new_x = (int)ipm_result[0];
            int new_y = (int)ipm_result[1];
            edge_points[i][0] = (new_x > 255) ? 255 : ((new_x < 0) ? 0 : (uint8)new_x);
            edge_points[i][1] = (new_y > 255) ? 255 : ((new_y < 0) ? 0 : (uint8)new_y);
        }
    }
}


/**
 * @brief 【新增】圆环入口检测函数
 */
void check_for_roundabout_entry(uint8 l_edge[MT9V03X_H][2], uint8 r_edge[MT9V03X_H][2])
{
    // 1. 如果当前不在 NORMAL 模式（例如已在圆环中），则不进行检测
    if (g_control_mode != NORMAL)
    {
        return;
    }

    // 2. 统计指定区域内的丢线情况
    int left_line_lost_count = 0;
    int right_line_present_count = 0;
    int right_line_lost_count = 0;
    int left_line_present_count = 0;

    for (int i = ROUNDABOUT_CHECK_ROW_START; i >= ROUNDABOUT_CHECK_ROW_END; i--)
    {
        if (l_edge[i][0] == 0) left_line_lost_count++;
        if (r_edge[i][0] != 0) right_line_present_count++;

        if (r_edge[i][0] == 0) right_line_lost_count++;
        if (l_edge[i][0] != 0) left_line_present_count++;
    }

    // 3. 判断是否触发
    // 【右圆环】: 左线丢失，右线保留
    if (left_line_lost_count > ROUNDABOUT_CONFIRM_COUNT && right_line_present_count > ROUNDABOUT_CONFIRM_COUNT)
    {
        g_control_mode = FAR_CIRCLE_R;
        g_roundabout_entry_time = system_getval_ms();
    }
    // 【左圆环】: 右线丢失，左线保留
    else if (right_line_lost_count > ROUNDABOUT_CONFIRM_COUNT && left_line_present_count > ROUNDABOUT_CONFIRM_COUNT)
    {
        g_control_mode = FAR_CIRCLE_L;
        g_roundabout_entry_time = system_getval_ms();
    }
}
