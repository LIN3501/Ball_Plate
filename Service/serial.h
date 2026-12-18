/**
  ******************************************************************************
  * @file    serial.h
  * @brief   USART2 发送服务：字符串与 VOFA+ FireWater 6 通道
  ******************************************************************************
  * 只负责把数据发出去，不理解姿态、PID 或任务状态。
  * 全工程只有 SerialTask 调用发送接口，因此波形行不会被调试文本切开。
  ******************************************************************************
  */

#ifndef SERIAL_SERVICE_H
#define SERIAL_SERVICE_H

#ifdef __cplusplus
extern "C" {
#endif

/* 发一个以 NUL 结尾的字符串（阻塞发送，115200 8N1） */
void Serial_SendString(const char *str);

/* 发一帧 6 通道浮点波形："c0,c1,c2,c3,c4,c5\n" */
void Serial_SendFireWater(float ch0, float ch1, float ch2,
                          float ch3, float ch4, float ch5);

#ifdef __cplusplus
}
#endif

#endif /* SERIAL_SERVICE_H */
