/**
  ******************************************************************************
  * @file    sensor_task.c
  * @brief   SensorTask：BMI088 唯一所有者，200Hz 姿态采样/解算
  ******************************************************************************
  * 原来姿态解算和校准在 TIM3 中断里执行；现在固定节拍跑在最高优先级任务中，
  * 通过 g_sensor 只读快照供 UITask/SerialTask 使用。本任务不碰 OLED/串口/CAN。
  ******************************************************************************
  */

#include "cmsis_os.h"
#include "app_config.h"
#include "app_types.h"
#include "sensor_task.h"
#include "angle_sensor.h"

SensorSnapshot g_sensor;

static void SensorTask_Publish(void)
{
    float pitch = 0.0f;
    float roll = 0.0f;
    float yaw = 0.0f;

    AngleSensor_GetEuler(&pitch, &roll, &yaw);

    g_sensor.pitch = pitch;
    g_sensor.roll = roll;
    g_sensor.yaw = yaw;
    g_sensor.state = (uint8_t)AngleSensor_GetState();
    g_sensor.init_error = AngleSensor_InitFailed();
    g_sensor.acc_id = AngleSensor_GetAccId();
    g_sensor.gyro_id = AngleSensor_GetGyroId();
}

void StartSensorTask(void *argument)
{
    uint32_t next;

    (void)argument;

    /* BMI088 初始化内部用 HAL_Delay 等芯片复位时序，放在最高优先级任务入口，
     * 其他任务等调度器开始运行后再启动，因此不会在初始化阶段读半成品状态。 */
    (void)AngleSensor_Init();
    SensorTask_Publish();

    next = osKernelGetTickCount() + APP_IMU_SAMPLE_PERIOD_MS;

    for (;;)
    {
        AngleSensor_Update();
        SensorTask_Publish();

        osDelayUntil(next);
        next += APP_IMU_SAMPLE_PERIOD_MS;

        /* 被长时间打断后重新对齐节拍，避免连续补跑 */
        if ((int32_t)(next - osKernelGetTickCount()) < 0)
        {
            next = osKernelGetTickCount() + APP_IMU_SAMPLE_PERIOD_MS;
        }
    }
}
