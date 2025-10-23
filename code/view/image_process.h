#ifndef _IMAGE_PROCESS_H_
#define _IMAGE_PROCESS_H_

#include "zf_common_headfile.h"
#include "zf_device_mt9v03x.h" // 确保包含了MT9V03X的宏定义

// --- 外部可见的数据数组定义 ---
// 这些数组由 find_image_edge 填充
extern uint8 left_edge[MT9V03X_H][2];
extern uint8 right_edge[MT9V03X_H][2];

// --- 核心函数声明 ---

/**
 * @brief 核心函数：直接在原始灰度图像上扫描，寻找赛道左右边界
 */
void find_image_edge(uint8 mt9v03x_image[MT9V03X_H][MT9V03X_W],
                     uint8 out_left_edge[MT9V03X_H][2],
                     uint8 out_right_edge[MT9V03X_H][2]);

/**
 * @brief 对找到的边线点进行逆透视变换 (IPM)
 */
void image_IPM(uint8 edge_points[][2], int num_points);


/**
 * @brief 圆环入口检测函数
 * @brief 通过分析边线数据，检测一侧丢线而另一侧保留的圆环入口特征
 * @brief 如果检测到，将自动设置全局控制状态 (g_control_mode)
 */
void check_for_roundabout_entry(uint8 l_edge[MT9V03X_H][2], uint8 r_edge[MT9V03X_H][2]);

#endif
