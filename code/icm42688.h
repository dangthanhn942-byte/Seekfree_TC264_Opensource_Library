#ifndef _zf_device_icm42688_h_
#define _zf_device_icm42688_h_

#include "zf_common_typedef.h"

//-------------------------------------------------------------------------------------------------------------------
// 用户配置区
//-------------------------------------------------------------------------------------------------------------------

// IMU660RA_USE_SOFT_IIC 定义为0表示使用硬件SPI驱动 定义为1表示使用软件IIC驱动
// ICM42688 是一款 SPI/I2C 传感器，本驱动默认仅提供 SPI 驱动方式
#define ICM42688_USE_SOFT_IIC       (0)                                       // 默认使用硬件 SPI 方式驱动

#if ICM42688_USE_SOFT_IIC
// 此处可添加软件 IIC 配置，本驱动暂未实现
#else
//====================================================硬件 SPI 驱动====================================================
#define ICM42688_SPI_SPEED          (24 * 1000 * 1000)                          // 硬件 SPI 速率
#define ICM42688_SPI                (SPI_0)                                     // 硬件 SPI 号 (根据实际连接修改)
#define ICM42688_SPC_PIN            (SPI0_SCLK_P20_11)                          // 硬件 SPI SCK 引脚 (根据实际连接修改)
#define ICM42688_SDI_PIN            (SPI0_MOSI_P20_14)                         // 硬件 SPI MOSI 引脚 (根据实际连接修改)
#define ICM42688_SDO_PIN            (SPI0_MISO_P20_12)                         // 硬件 SPI MISO 引脚 (根据实际连接修改)
//====================================================硬件 SPI 驱动====================================================
#endif
#define ICM42688_CS_PIN             (P20_13)                                       // CS 片选引脚 (根据实际连接修改)
#define ICM42688_CS(x)              ((x) ? (gpio_high(ICM42688_CS_PIN)) : (gpio_low(ICM42688_CS_PIN)))

// 定义加速度计量程和数据输出率的枚举
typedef enum
{
    ICM42688_AFS_16G,   // default
    ICM42688_AFS_8G,
    ICM42688_AFS_4G,
    ICM42688_AFS_2G,
} icm42688_acc_range_enum;

typedef enum
{
    ICM42688_AODR_32000HZ, ICM42688_AODR_16000HZ, ICM42688_AODR_8000HZ, ICM42688_AODR_4000HZ,
    ICM42688_AODR_2000HZ, ICM42688_AODR_1000HZ,   ICM42688_AODR_200HZ,  ICM42688_AODR_100HZ,
    ICM42688_AODR_50HZ,   ICM42688_AODR_25HZ,     ICM42688_AODR_12_5HZ, // ... and so on
} icm42688_acc_odr_enum;

// 定义陀螺仪量程和数据输出率的枚举
typedef enum
{
    ICM42688_GFS_2000DPS, // default
    ICM42688_GFS_1000DPS, ICM42688_GFS_500DPS,  ICM42688_GFS_250DPS,
    ICM42688_GFS_125DPS,  ICM42688_GFS_62_5DPS, // ... and so on
} icm42688_gyro_range_enum;

typedef enum
{
    ICM42688_GODR_32000HZ, ICM42688_GODR_16000HZ, ICM42688_GODR_8000HZ, ICM42688_GODR_4000HZ,
    ICM42688_GODR_2000HZ, ICM42688_GODR_1000HZ,   ICM42688_GODR_200HZ,  ICM42688_GODR_100HZ, //... and so on
} icm42688_gyro_odr_enum;


// 在此设置初始化时使用的默认量程和数据输出率
#define ICM42688_ACC_RANGE_DEFAULT      (ICM42688_AFS_16G)
#define ICM42688_ACC_ODR_DEFAULT        (ICM42688_AODR_4000HZ)
#define ICM42688_GYRO_RANGE_DEFAULT     (ICM42688_GFS_2000DPS)
#define ICM42688_GYRO_ODR_DEFAULT       (ICM42688_GODR_4000HZ)

#define ICM42688_TIMEOUT_COUNT      ( 50 )                                    // IMU660RA 初始化超时计数 (ms)

//================================================定义 ICM42688 内部地址================================================
#define ICM42688_SPI_R              (0x80)
#define ICM42688_SPI_W              (0x00)

#define ICM42688_WHO_AM_I           (0x75)
#define ICM42688_PWR_MGMT0          (0x4E)
#define ICM42688_GYRO_CONFIG0       (0x4F)
#define ICM42688_ACCEL_CONFIG0      (0x50)
#define ICM42688_ACCEL_DATA_X1      (0x1F)
#define ICM42688_GYRO_DATA_X1       (0x25)
// 其他寄存器地址可根据需要添加...
//================================================定义 ICM42688 内部地址================================================

// -------- 数据接口声明 --------
// 外部可访问的原始数据变量
extern int16 icm42688_acc_x_raw,  icm42688_acc_y_raw,  icm42688_acc_z_raw;
extern int16 icm42688_gyro_x_raw, icm42688_gyro_y_raw, icm42688_gyro_z_raw;
// 外部可访问的转换系数
extern float icm42688_transition_factor[2]; // [0] for Acc, [1] for Gyro

// -------- 函数接口声明 --------
uint8 icm42688_init                 (void);                                   // 初始化 ICM42688
void  icm42688_get_acc              (void);                                   // 获取 ICM42688 加速度计原始数据
void  icm42688_get_gyro             (void);                                   // 获取 ICM42688 陀螺仪原始数据

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     将 ICM42688 加速度计原始数据转换为实际物理数据
// 参数说明     raw_value       任意轴的加速度计原始数据
// 返回参数     float           单位为 g (g≈9.8 m/s^2)
// 使用示例     float data = icm42688_acc_transition(icm42688_acc_x_raw);
//-------------------------------------------------------------------------------------------------------------------
#define icm42688_acc_transition(raw_value)      ((float)(raw_value) / icm42688_transition_factor[0])

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     将 ICM42688 陀螺仪原始数据转换为实际物理数据
// 参数说明     raw_value       任意轴的陀螺仪原始数据
// 返回参数     float           单位为 °/s (dps)
// 使用示例     float data = icm42688_gyro_transition(icm42688_gyro_x_raw);
//-------------------------------------------------------------------------------------------------------------------
#define icm42688_gyro_transition(raw_value)    ((float)(raw_value) / icm42688_transition_factor[1])


#endif // _zf_device_icm42688_h_
