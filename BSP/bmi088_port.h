#ifndef __BMI088_PORT_H
#define __BMI088_PORT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * BMI088 驱动移植层（平台相关部分）
 *
 * BMI088.c / BMI088.h 是平台无关的驱动核心，只调用下面三个函数。
 * 换工程/换 MCU 时，只需要重新实现这三个函数，驱动核心不用改。
 *
 * 下表是 STM32 HAL 的参考实现（见 bmi088_port.c）：
 *   SPI   : SPI1, Mode 3 (CPOL=1, CPHA=1), MSB first, 4.5MHz
 *   CS    : 加速度计 PB0, 陀螺仪 PB1
 *   延时  : HAL_Delay()
 * ========================================================================== */

/**
 * @brief  控制片选引脚
 * @param  is_acc : 1=加速度计, 0=陀螺仪
 * @param  level  : 0=拉低(选中器件), 1=拉高(释放器件)
 */
void BMI088_Port_CS(uint8_t is_acc, uint8_t level);

/**
 * @brief  SPI 全双工收发指定字节数（驱动核心只负责协议，不关心硬件细节）
 * @param  tx  : 发送缓冲区（长度 len）
 * @param  rx  : 接收缓冲区（长度 len）
 * @param  len : 字节数
 * @retval 0=成功, -1=失败
 * @note   BMI088 加速度计读数据需要多读一个哑字节，这个协议细节在
 *         BMI088.c 内部处理，移植层只管原样收发字节。
 */
int8_t BMI088_Port_SPI_Transfer(const uint8_t *tx, uint8_t *rx, uint16_t len);

/**
 * @brief  毫秒延时（驱动初始化/复位时序用）
 */
void BMI088_Port_DelayMs(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* __BMI088_PORT_H */
