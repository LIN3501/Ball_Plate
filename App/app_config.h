/**
  ******************************************************************************
  * @file    app_config.h
  * @brief   应用层编译期配置
  ******************************************************************************
  * 只放调度周期、试转参数和功能开关，不放引脚/外设寄存器细节。
  ******************************************************************************
  */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* BMI088 采样与姿态解算：5ms 一次，与原来的 TIM3 200Hz 中断一致 */
#define APP_IMU_SAMPLE_PERIOD_MS     5U
#define APP_IMU_CALIB_SAMPLES        256U

/* VOFA+ FireWater 遥测：200Hz / 5 = 40Hz */
#define APP_TELEMETRY_PERIOD_MS      25U

/* OLED 界面刷新周期 */
#define APP_UI_REFRESH_MS            100U

/* 临时 CAN 诊断界面：1 时在 OLED 显示 LEC/TEC/REC/TX/ABT 等总线诊断信息；
 * 定位完成后改为 0 即可恢复姿态角界面。 */
#define APP_CAN_DIAG_UI              1

/* 设为 1 可开启 CAN1 内部回环自测（不走外部 TJA1050 总线），用于区分片内故障与外部接线问题。 */
#define APP_CAN_LOOPBACK_TEST        0

/* 上电后是否运行张大头 X42S_V2 的 CAN 自检序列。
 * 设为 0 可关闭电机试转，但不影响 OLED / 姿态解算 / 串口遥测。 */
#define APP_STEPPER_DEMO_ENABLE      1
#define APP_STEPPER_ADDR             1U
#define APP_STEPPER_TEST_RPM         60U
#define APP_STEPPER_TEST_ACC         10U
#define APP_STEPPER_RUN_MS           2500U
#define APP_STEPPER_STOP_MS          1000U
#define APP_STEPPER_BOOT_WAIT_MS     500U
#define APP_STEPPER_REPLY_TIMEOUT_MS 200U

#endif /* APP_CONFIG_H */
