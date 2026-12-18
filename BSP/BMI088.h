#ifndef __BMI088_H
#define __BMI088_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * BMI088 驱动核心（平台无关）
 *
 * 本文件只依赖 C99 标准库，不依赖 HAL / CubeMX / 任何 MCU 头文件。
 * 硬件相关的 SPI 收发、片选、延时由 bmi088_port.h 中的三个函数提供。
 *
 * 典型用法：
 *   BMI088 imu;
 *   BMI088_init(&imu);                  // 初始化 + ID 校验
 *   // 周期性（建议 100~200Hz）调用：
 *   BMI088_Get_Angle_Plus(&imu);        // 更新欧拉角/四元数
 *   // 然后读取 imu.pitch / imu.roll / imu.yaw 或 imu.q0~q3
 * ========================================================================== */

/**
 * @brief BMI088 数据对象：原始数据、校准值、姿态结果都放在这里
 */
typedef struct
{
    /* ---------- 传感器原始数据 ---------- */
    int16_t acc_x;      /**< X 轴加速度原始值 */
    int16_t acc_y;      /**< Y 轴加速度原始值 */
    int16_t acc_z;      /**< Z 轴加速度原始值 */
    int16_t gyro_x;     /**< X 轴角速度原始值 */
    int16_t gyro_y;     /**< Y 轴角速度原始值 */
    int16_t gyro_z;     /**< Z 轴角速度原始值 */
    int16_t rawTemp;    /**< 温度传感器原始值 */

    /* ---------- 校准值 ---------- */
    int16_t gyro_zero_x;    /**< X 轴陀螺零偏（由 BMI088_calibration 写入） */
    int16_t gyro_zero_y;    /**< Y 轴陀螺零偏 */
    int16_t gyro_zero_z;    /**< Z 轴陀螺零偏 */

    /* ---------- 姿态结果：欧拉角（单位：度） ---------- */
    float yaw;      /**< 偏航角（解卷绕后的连续值，可能超出 ±180） */
    float roll;     /**< 横滚角 */
    float pitch;    /**< 俯仰角 */
    float temp;     /**< 温度（摄氏度，当前版本未填充） */

    /* ---------- 姿态结果：四元数 ---------- */
    float q0;       /**< w */
    float q1;       /**< x */
    float q2;       /**< y */
    float q3;       /**< z */

    /* ---------- 预留：机体坐标系三轴速度（m/s，当前版本未计算） ---------- */
    float vel_x;
    float vel_y;
    float vel_z;
} BMI088;

/* ---------- 常用接口 ---------- */

/**
 * @brief  初始化芯片：软复位、配置量程/ODR/滤波、校验 ID
 * @retval 0=成功, -1=ID 校验失败
 */
int8_t BMI088_init(BMI088 *this);

/**
 * @brief  更新姿态：读原始数据 + Mahony 互补滤波 + 转欧拉角
 * @note   建议以固定周期（100~200Hz）调用
 */
void BMI088_Get_Angle_Plus(BMI088 *this);

/* ---------- 较少用的接口 ---------- */

/**
 * @brief  陀螺仪零偏校准（以固定周期调用 sample_count 次）
 * @retval 0=校准完成, 1=校准中
 * @note   校准期间必须保持传感器静止
 */
uint8_t BMI088_calibration(BMI088 *this, uint16_t sample_count);

/** @brief 只读取加速度/陀螺原始数据（自动减去零偏） */
void BMI088_Get_raw_data(BMI088 *this);

/** @brief 保留接口：SPI 模式下无 I2C 地址可扫描 */
void BMI088_Scan_Add(void);

/** @brief 让加速度计进入休眠 */
void bmi088_suspend(void);

/** @brief 读取加速度计芯片 ID（应为 0x1E） */
uint8_t BMI088_get_acc_id(void);

/** @brief 读取陀螺仪芯片 ID（应为 0x0F） */
uint8_t BMI088_get_gyro_id(void);

#ifdef __cplusplus
}
#endif

#endif /* __BMI088_H */
