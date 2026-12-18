/**
  ******************************************************************************
  * @file    angle_sensor.c
  * @brief   BMI088 姿态传感器业务封装：初始化、零偏校准、姿态解算
  ******************************************************************************
  * 本模块不直接操作 SPI/GPIO：底层收发在 BSP/bmi088_port.c，
  * 平台无关的寄存器协议与 Mahony 解算在 BSP/BMI088.c。
  *
  * 上电后前 256 个采样点做陀螺零偏校准，校准期间不输出姿态；
  * 若 ID 校验失败，沿用原 main.c 的行为：不阻塞启动，继续读原始姿态，
  * 但状态置 ERROR，由 OLED 明确显示，避免静默输出错误数据。
  ******************************************************************************
  */

#include "angle_sensor.h"
#include "app_config.h"
#include "BMI088.h"
#include <stddef.h>

static BMI088 s_imu;
static SensorState s_state = SENSOR_STATE_CALIBRATING;
static uint8_t s_init_error = APP_SET;
static uint8_t s_acc_id = 0U;
static uint8_t s_gyro_id = 0U;

int8_t AngleSensor_Init(void)
{
    int8_t ret = BMI088_init(&s_imu);

    s_acc_id = BMI088_get_acc_id();
    s_gyro_id = BMI088_get_gyro_id();
    s_init_error = (ret == 0) ? APP_RESET : APP_SET;

    if (ret == 0)
    {
        s_state = SENSOR_STATE_CALIBRATING;
    }
    else
    {
        /* 不进入 Error_Handler，让 OLED/串口仍可工作，便于现场排查接线 */
        s_state = SENSOR_STATE_ERROR;
    }

    return ret;
}

void AngleSensor_Update(void)
{
    if (s_init_error == APP_SET)
    {
        BMI088_Get_Angle_Plus(&s_imu);
        s_state = SENSOR_STATE_ERROR;
        return;
    }

    if (s_state == SENSOR_STATE_CALIBRATING)
    {
        if (BMI088_calibration(&s_imu, APP_IMU_CALIB_SAMPLES) == 0)
        {
            s_state = SENSOR_STATE_READY;
        }
        return;
    }

    BMI088_Get_Angle_Plus(&s_imu);
    s_state = SENSOR_STATE_READY;
}

SensorState AngleSensor_GetState(void)
{
    return s_state;
}

uint8_t AngleSensor_InitFailed(void)
{
    return s_init_error;
}

void AngleSensor_GetEuler(float *pitch, float *roll, float *yaw)
{
    if (pitch != NULL)
    {
        *pitch = s_imu.pitch;
    }
    if (roll != NULL)
    {
        *roll = s_imu.roll;
    }
    if (yaw != NULL)
    {
        *yaw = s_imu.yaw;
    }
}

uint8_t AngleSensor_GetAccId(void)
{
    return s_acc_id;
}

uint8_t AngleSensor_GetGyroId(void)
{
    return s_gyro_id;
}
