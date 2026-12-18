/**
  ******************************************************************************
  * @file    serial_task.c
  * @brief   SerialTask：USART2 唯一发送者，40Hz VOFA+ FireWater
  ******************************************************************************
  * 输出通道（与整改前一致）：
  *   pitch, roll, yaw, 0, 0, 0
  * 校准期间不输出波形，避免把未稳定的零偏数据送到上位机。
  * 上电不再发文本提示：USART2 因 ADC/OLED 调试需要保持纯 FireWater，
  * 设备状态改由 OLED 显示。
  ******************************************************************************
  */

#include "cmsis_os.h"
#include "app_config.h"
#include "app_types.h"
#include "serial_task.h"
#include "serial.h"

void StartSerialTask(void *argument)
{
    uint32_t next;

    (void)argument;

    next = osKernelGetTickCount() + APP_TELEMETRY_PERIOD_MS;

    for (;;)
    {
        if (g_sensor.state != SENSOR_STATE_CALIBRATING)
        {
            Serial_SendFireWater(g_sensor.pitch,
                                 g_sensor.roll,
                                 g_sensor.yaw,
                                 0.0f, 0.0f, 0.0f);
        }

        osDelayUntil(next);
        next += APP_TELEMETRY_PERIOD_MS;

        if ((int32_t)(next - osKernelGetTickCount()) < 0)
        {
            next = osKernelGetTickCount() + APP_TELEMETRY_PERIOD_MS;
        }
    }
}
