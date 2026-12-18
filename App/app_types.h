/**
  ******************************************************************************
  * @file    app_types.h
  * @brief   跨任务数据契约：传感器/电机状态与只读快照
  ******************************************************************************
  * 单写多读、不加锁，仅用于显示/遥测；多字段允许轻微撕裂。
  *   - SensorTask 写 g_sensor；
  *   - StepperTask 写 g_stepper；
  *   - UITask / SerialTask 只读。
  ******************************************************************************
  */

#ifndef APP_TYPES_H
#define APP_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "common.h"

/* ---- BMI088 姿态传感器 ---- */
typedef enum {
    SENSOR_STATE_CALIBRATING = 0,   /* 零偏校准进行中，串口暂不输出波形 */
    SENSOR_STATE_READY,             /* 校准完成，姿态数据有效 */
    SENSOR_STATE_ERROR              /* 初始化 ID 校验失败，仍尝试输出原始姿态 */
} SensorState;

typedef struct {
    volatile uint8_t state;         /* SensorState */
    volatile uint8_t init_error;    /* APP_SET=BMI088 ID 校验失败 */
    volatile uint8_t acc_id;        /* 读到的加速度计 ID，正常应为 0x1E */
    volatile uint8_t gyro_id;       /* 读到的陀螺仪 ID，正常应为 0x0F */
    volatile float pitch;           /* 俯仰角（°） */
    volatile float roll;            /* 横滚角（°） */
    volatile float yaw;             /* 偏航角（°，未解卷绕前为 ±180°） */
} SensorSnapshot;

/* ---- 张大头步进电机自检状态 ---- */
typedef enum {
    STEPPER_STATE_DISABLED = 0,     /* APP_STEPPER_DEMO_ENABLE=0 */
    STEPPER_STATE_BOOT_WAIT,        /* CAN 已启动，等待电机上电稳定 */
    STEPPER_STATE_ENABLING,
    STEPPER_STATE_CW,
    STEPPER_STATE_STOP_AFTER_CW,
    STEPPER_STATE_CCW,
    STEPPER_STATE_STOP_AFTER_CCW,
    STEPPER_STATE_ERROR             /* CAN 启动失败 */
} StepperState;

typedef struct {
    volatile uint8_t state;         /* StepperState */
    volatile uint8_t can_started;   /* APP_SET=CAN1 已启动 */
    volatile uint8_t last_cmd_ok;   /* APP_SET=最近一条命令收到 0x02 应答 */
    volatile uint8_t loopback;      /* APP_SET=当前运行在 CAN 内部回环模式 */
    volatile uint32_t rx_count;
    volatile uint32_t tx_count;
    volatile uint32_t tx_err_count;
    volatile uint32_t tx_abort_count;
    volatile uint32_t can_esr;      /* CAN1->ESR：TEC[23:16]/REC[31:24]/LEC[6:4]/BOFF[2] */
} StepperSnapshot;

extern SensorSnapshot g_sensor;
extern StepperSnapshot g_stepper;

#ifdef __cplusplus
}
#endif

#endif /* APP_TYPES_H */
