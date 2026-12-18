/**
  ******************************************************************************
  * @file    ui_task.c
  * @brief   UITask：OLED 唯一所有者，100ms 刷新姿态/CAN 状态
  ******************************************************************************
  * 界面布局（128x64，页地址 0~7）：
  *   page 0~1  "Ball Plate"  16 号字
  *   page 2    "IMU:CAL/OK/ERR"
  *   page 3    "P:+  0.00"
  *   page 4    "R:+  0.00"
  *   page 5    "Y:+  0.00"
  *   page 6    "MOT:WAIT/EN/CW/..."
  *   page 7    "CAN:OK RX:123"
  * 不碰 SPI/CAN/串口，只读 g_sensor / g_stepper 快照。
  ******************************************************************************
  */

#include "cmsis_os.h"
#include "app_config.h"
#include "app_types.h"
#include "ui_task.h"
#include "oled.h"
#include <stdio.h>
#include <stdint.h>

/* 一行固定写满 16 个 8x8 字符，长度变短时用空格覆盖旧内容 */
static void UI_ShowLine(uint8_t page, const char *text)
{
    char padded[17];

    (void)snprintf(padded, sizeof(padded), "%-16.16s", text);
    OLED_ShowString(0U, page, padded, 8U);
}

#if !APP_CAN_DIAG_UI
static const char *UI_SensorLabel(uint8_t state)
{
    switch (state)
    {
        case SENSOR_STATE_READY: return "OK";
        case SENSOR_STATE_ERROR: return "ERR";
        case SENSOR_STATE_CALIBRATING:
        default:                 return "CAL";
    }
}
#endif

static const char *UI_StepperLabel(uint8_t state)
{
    switch (state)
    {
        case STEPPER_STATE_BOOT_WAIT:        return "WAIT";
        case STEPPER_STATE_ENABLING:         return "EN";
        case STEPPER_STATE_CW:               return "CW";
        case STEPPER_STATE_STOP_AFTER_CW:
        case STEPPER_STATE_STOP_AFTER_CCW:   return "STOP";
        case STEPPER_STATE_CCW:              return "CCW";
        case STEPPER_STATE_ERROR:            return "ERR";
        case STEPPER_STATE_DISABLED:
        default:                             return "OFF";
    }
}

#if APP_CAN_DIAG_UI
static const char *UI_CanLecLabel(uint32_t lec)
{
    switch (lec)
    {
        case 0U: return "NONE";
        case 1U: return "STUF";
        case 2U: return "FORM";
        case 3U: return "ACK ";
        case 4U: return "BIT1";
        case 5U: return "BIT0";
        case 6U: return "CRC ";
        case 7U: return "SET ";
        default: return "?   ";
    }
}
#endif

void StartUITask(void *argument)
{
    char line[24];

    (void)argument;

    /* 初始化序列内部包含 200ms 上电延时；失败时 HAL_I2C 会按短超时返回 */
    OLED_Init();
    OLED_Clear();
    OLED_ShowString(0U, 0U, "Ball Plate", 16U);

    for (;;)
    {
#if APP_CAN_DIAG_UI
        uint32_t esr = g_stepper.can_esr;
        uint32_t lec = (esr >> 4) & 0x7U;
        uint32_t tec = (esr >> 16) & 0xFFU;
        uint32_t rec = (esr >> 24) & 0xFFU;
        uint32_t boff = (esr >> 2) & 0x1U;
        uint32_t epvf = (esr >> 1) & 0x1U;

        (void)snprintf(line, sizeof(line), "CAN:%s %s",
                       (g_stepper.can_started == APP_SET) ? "OK" : "NO",
                       (g_stepper.loopback == APP_SET) ? "LOOP" : "NORM");
        UI_ShowLine(2U, line);

        (void)snprintf(line, sizeof(line), "MOT:%-4s ACK:%u",
                       UI_StepperLabel(g_stepper.state),
                       (unsigned)(g_stepper.last_cmd_ok == APP_SET));
        UI_ShowLine(3U, line);

        (void)snprintf(line, sizeof(line), "TX:%-4lu RX:%-4lu",
                       (unsigned long)g_stepper.tx_count,
                       (unsigned long)g_stepper.rx_count);
        UI_ShowLine(4U, line);

        (void)snprintf(line, sizeof(line), "ABT:%-3lu ERR:%-4lu",
                       (unsigned long)g_stepper.tx_abort_count,
                       (unsigned long)g_stepper.tx_err_count);
        UI_ShowLine(5U, line);

        (void)snprintf(line, sizeof(line), "LEC:%s B:%lu P:%lu",
                       UI_CanLecLabel(lec),
                       (unsigned long)boff,
                       (unsigned long)epvf);
        UI_ShowLine(6U, line);

        (void)snprintf(line, sizeof(line), "TEC:%-3lu REC:%-3lu",
                       (unsigned long)tec,
                       (unsigned long)rec);
        UI_ShowLine(7U, line);
#else
        (void)snprintf(line, sizeof(line), "IMU:%s", UI_SensorLabel(g_sensor.state));
        UI_ShowLine(2U, line);

        (void)snprintf(line, sizeof(line), "P:%+7.2f", (double)g_sensor.pitch);
        UI_ShowLine(3U, line);

        (void)snprintf(line, sizeof(line), "R:%+7.2f", (double)g_sensor.roll);
        UI_ShowLine(4U, line);

        (void)snprintf(line, sizeof(line), "Y:%+7.2f", (double)g_sensor.yaw);
        UI_ShowLine(5U, line);

        (void)snprintf(line, sizeof(line), "MOT:%s", UI_StepperLabel(g_stepper.state));
        UI_ShowLine(6U, line);

        (void)snprintf(line, sizeof(line), "CAN:%s RX:%lu",
                       (g_stepper.can_started == APP_SET) ? "OK" : "NO",
                       (unsigned long)g_stepper.rx_count);
        UI_ShowLine(7U, line);
#endif

        osDelay(APP_UI_REFRESH_MS);
    }
}
