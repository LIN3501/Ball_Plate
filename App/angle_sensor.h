/**
  ******************************************************************************
  * @file    angle_sensor.h
  * @brief   BMI088 姿态传感器业务封装
  ******************************************************************************
  * 数据链路：SPI1 -> BSP/bmi088_port -> BSP/BMI088 -> 本模块 -> SensorTask。
  ******************************************************************************
  */

#ifndef ANGLE_SENSOR_H
#define ANGLE_SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "common.h"
#include "app_types.h"

/* 初始化 BMI088 并读取 ID；返回 0=成功，-1=ID 校验失败 */
int8_t AngleSensor_Init(void);

/* 固定周期调用：校准中进行零偏累计，校准完成后解算姿态 */
void AngleSensor_Update(void);

SensorState AngleSensor_GetState(void);
uint8_t AngleSensor_InitFailed(void);
void AngleSensor_GetEuler(float *pitch, float *roll, float *yaw);
uint8_t AngleSensor_GetAccId(void);
uint8_t AngleSensor_GetGyroId(void);

#ifdef __cplusplus
}
#endif

#endif /* ANGLE_SENSOR_H */
