#include "TFT.h"
#include "zf_common_headfile.h" // 确保包含了颜色等通用定义

/**
 * @brief  初始化TFT屏幕
 * @note   一个好的初始化函数应该只负责让硬件进入就绪状态。
 * 具体的显示内容应由主循环中的业务逻辑函数负责。
 */
void TFT_Init(void)
{
    // 1. 设置屏幕方向为竖屏 (根据您的需求，也可以是 IPS200_LANDSCAPE 横屏)
    //    这个函数必须在 ips200_init() 之前调用
    ips200_set_dir(IPS200_PORTAIT);

    // 2. 初始化屏幕的SPI接口和硬件寄存器
    //    这是最核心的初始化步骤
    ips200_init(IPS200_TYPE_SPI);

    // 3. 设置前景色和背景色
    //    接下来的 ips200_clear() 函数将会使用在这里设置的背景色。
    ips200_set_color(RGB565_WHITE, RGB565_WHITE); // 将前景色设为白色，背景色设为蓝色

    // 4. 清空屏幕
    //    此函数不接收任何参数，它会用上面设置好的背景色来填充屏幕。
    ips200_clear();

    // 执行到这里，您的屏幕应该会变成蓝色，证明初始化成功。
}
