/* ============================================================================
 * BMI088 移植层 —— STM32 HAL / SPI1 实现示例
 *
 * 这是唯一和具体工程/芯片相关的文件。换成其他工程或 MCU 时：
 *   1) 复制 bmi088_port.h 和 BMI088.c/.h 到新工程；
 *   2) 按新工程的 SPI 句柄和片选引脚改写本文件；
 *   3) BMI088.c/.h 不需要任何改动。
 *
 * 当前接线：
 *   SCK=PA5, MISO=PA6, MOSI=PA7, ACC_CS=PB0, GYRO_CS=PB1
 *   SPI1: Mode 3 (CPOL=1, CPHA=1), 4.5MHz, 软件 NSS
 * ========================================================================== */

#include "bmi088_port.h"
#include "main.h"   /* ACC_CS_Pin / GYRO_CS_Pin / ACC_CS_GPIO_Port / GYRO_CS_GPIO_Port */
#include "spi.h"    /* hspi1 */

/**
 * @brief  拉低/拉高对应器件的片选
 */
void BMI088_Port_CS(uint8_t is_acc, uint8_t level)
{
    GPIO_PinState pin = level ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (is_acc)
        HAL_GPIO_WritePin(ACC_CS_GPIO_Port, ACC_CS_Pin, pin);
    else
        HAL_GPIO_WritePin(GYRO_CS_GPIO_Port, GYRO_CS_Pin, pin);
}

/**
 * @brief  SPI 全双工收发（阻塞方式）
 * @note   HAL_SPI_TransmitReceive 的第一个参数不是 const，这里做一次强转，
 *         HAL 库不会修改发送缓冲区内容。
 */
int8_t BMI088_Port_SPI_Transfer(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)tx, rx, len, HAL_MAX_DELAY) != HAL_OK)
        return -1;
    return 0;
}

/**
 * @brief  毫秒延时
 */
void BMI088_Port_DelayMs(uint32_t ms)
{
    HAL_Delay(ms);
}
