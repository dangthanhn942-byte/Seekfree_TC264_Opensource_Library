#include <icm42688.h>
#include "zf_common_headfile.h"
#include "zf_common_debug.h"
#include "zf_driver_delay.h"
#include "zf_driver_spi.h"
#include "zf_driver_gpio.h"
#include "zf_device_config.h"

// **************************** 陀螺仪代码区域 ****************************

// 定义全局变量
int16 icm42688_acc_x_raw,  icm42688_acc_y_raw,  icm42688_acc_z_raw;
int16 icm42688_gyro_x_raw, icm42688_gyro_y_raw, icm42688_gyro_z_raw;
float icm42688_transition_factor[2] = {2048.0f, 16.4f}; // [0] for Acc, [1] for Gyro

#if !ICM42688_USE_SOFT_IIC

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     写寄存器
//-------------------------------------------------------------------------------------------------------------------
static void icm42688_write_register (uint8 reg, uint8 data)
{
    ICM42688_CS(0);
    spi_write_8bit_register(ICM42688_SPI, reg, data);
    ICM42688_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     读数据
//-------------------------------------------------------------------------------------------------------------------
static void icm42688_read_registers (uint8 reg, uint8 *data, uint32 len)
{
    ICM42688_CS(0);
    spi_read_8bit_registers(ICM42688_SPI, reg | ICM42688_SPI_R, data, len);
    ICM42688_CS(1);
}
#endif

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     自检
// 返回参数     uint8           1-自检失败 0-自检成功
//-------------------------------------------------------------------------------------------------------------------
static uint8 icm42688_self_check (void)
{
    uint8 dat = 0;
    uint8 time = ICM42688_TIMEOUT_COUNT;

    while(time--)
    {
        uint8 temp_buffer[1];
        icm42688_read_registers(ICM42688_WHO_AM_I, temp_buffer, 1);
        dat = temp_buffer[0];

        if(dat == 0x47)
        {
            return 0; // 自检成功
        }
        system_delay_ms(1);
    }
    return 1; // 自检失败
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     获取加速度计数据
//-------------------------------------------------------------------------------------------------------------------
void icm42688_get_acc (void)
{
    uint8 dat[6];
    icm42688_read_registers(ICM42688_ACCEL_DATA_X1, dat, 6);
    icm42688_acc_x_raw = (int16)(((uint16)dat[0] << 8) | dat[1]);
    icm42688_acc_y_raw = (int16)(((uint16)dat[2] << 8) | dat[3]);
    icm42688_acc_z_raw = (int16)(((uint16)dat[4] << 8) | dat[5]);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     获取陀螺仪数据
//-------------------------------------------------------------------------------------------------------------------
void icm42688_get_gyro (void)
{
    uint8 dat[6];
    icm42688_read_registers(ICM42688_GYRO_DATA_X1, dat, 6);
    icm42688_gyro_x_raw = (int16)(((uint16)dat[0] << 8) | dat[1]);
    icm42688_gyro_y_raw = (int16)(((uint16)dat[2] << 8) | dat[3]);
    icm42688_gyro_z_raw = (int16)(((uint16)dat[4] << 8) | dat[5]);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     初始化
// 返回参数     uint8           1-初始化失败 0-初始化成功
//-------------------------------------------------------------------------------------------------------------------
uint8 icm42688_init (void)
{
    uint8 return_state = 0;
    system_delay_ms(20);                                                        // 等待设备上电成功
#if !ICM42688_USE_SOFT_IIC
    spi_init(ICM42688_SPI, SPI_MODE0, ICM42688_SPI_SPEED, ICM42688_SPC_PIN, ICM42688_SDI_PIN, ICM42688_SDO_PIN, SPI_CS_NULL);
    gpio_init(ICM42688_CS_PIN, GPO, GPIO_HIGH, GPO_PUSH_PULL);
#endif

    do{
        if(icm42688_self_check())
        {
            zf_log(0, "ICM42688 self check error. Check wiring.");
            return_state = 1;
            break;
        }

        icm42688_write_register(ICM42688_PWR_MGMT0, 0x00);      // 复位设备
        system_delay_ms(10);

        // 配置加速度计量程和数据率
        icm42688_write_register(ICM42688_ACCEL_CONFIG0, (ICM42688_ACC_RANGE_DEFAULT << 5) | (ICM42688_ACC_ODR_DEFAULT + 1));
        // 配置陀螺仪量程和数据率
        icm42688_write_register(ICM42688_GYRO_CONFIG0, (ICM42688_GYRO_RANGE_DEFAULT << 5) | (ICM42688_GYRO_ODR_DEFAULT + 1));

        // 根据选择的量程，设置转换系数
        switch(ICM42688_ACC_RANGE_DEFAULT)
        {
            case ICM42688_AFS_2G:  icm42688_transition_factor[0] = 16384.0f; break; // 32768/2
            case ICM42688_AFS_4G:  icm42688_transition_factor[0] = 8192.0f;  break; // 32768/4
            case ICM42688_AFS_8G:  icm42688_transition_factor[0] = 4096.0f;  break; // 32768/8
            case ICM42688_AFS_16G: icm42688_transition_factor[0] = 2048.0f;  break; // 32768/16
        }

        switch(ICM42688_GYRO_RANGE_DEFAULT)
        {
            case ICM42688_GFS_2000DPS: icm42688_transition_factor[1] = 16.4f;  break; // 32768/2000
            case ICM42688_GFS_1000DPS: icm42688_transition_factor[1] = 32.8f;  break; // 32768/1000
            case ICM42688_GFS_500DPS:  icm42688_transition_factor[1] = 65.5f;  break; // 32768/500
            case ICM42688_GFS_250DPS:  icm42688_transition_factor[1] = 131.0f; break; // 32768/250
            // 其他量程可继续添加
        }

        icm42688_write_register(ICM42688_PWR_MGMT0, 0x0f);      // 设置GYRO_MODE, ACCEL_MODE为低噪声模式
        system_delay_ms(10);

    }while(0);

    return return_state;
}
