/**
  ******************************************************************************
  * @file    common.h
  * @brief   全工程公共契约：二值标志取值
  ******************************************************************************
  * 本头文件位于所有层之下，只依赖 C 标准库，不依赖 HAL / CMSIS / RTOS / 任何模块。
  *
  *   APP_RESET = 0   未置位 / 关闭 / 未完成 / 空闲 / 无效
  *   APP_SET   = 1   已置位 / 开启 / 完成 / 触发 / 有效
  ******************************************************************************
  */

#ifndef COMMON_H
#define COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum {
    APP_RESET = 0,
    APP_SET   = 1
} AppFlag;

#ifdef __cplusplus
}
#endif

#endif /* COMMON_H */
