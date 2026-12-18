/**
  ******************************************************************************
  * @file    zd_can.h
  * @brief   张大头步进电机 CAN1 扩展帧收发层
  ******************************************************************************
  * 这里只处理张大头协议的 CAN 扩展帧打包、应答缓存和统计。
  * 厂商命令表在 Emm_V5.c/h，本文件不包含任何球板控制业务。
  * 硬件：CAN1，PA11=RX / PA12=TX，500kbps（CubeMX MX_CAN_Init 配置）。
  ******************************************************************************
  */

#ifndef ZD_CAN_H
#define ZD_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "main.h"

typedef struct {
    uint32_t ext_id;      /* CAN 扩展帧 ID */
    uint8_t dlc;          /* 0~8 */
    uint8_t data[8];
} ZD_CAN_Frame;

typedef struct {
    uint32_t tx_count;          /* 提交到发送邮箱的帧数 */
    uint32_t tx_err_count;      /* HAL_CAN_AddTxMessage 返回失败次数 */
    uint32_t tx_abort_count;    /* 发送邮箱超时被中止次数（常见于总线无 ACK） */
    uint32_t rx_count;          /* FIFO0 收到的帧数 */
    uint32_t esr;               /* CAN1->ESR 寄存器值（含 LEC/TEC/REC/BOFF） */
} ZD_CAN_Diag;

/* 配置接收全部扩展帧的滤波器、启动 CAN1 并打开 FIFO0 中断 */
HAL_StatusTypeDef ZD_CAN_Start(void);

/* 以内部回环模式启动 CAN1，仅用于不接外部总线时的片内收发自检 */
HAL_StatusTypeDef ZD_CAN_StartLoopback(void);

/* 按张大头协议分包发送：[addr, func, data..., checksum]
 * 厂商命令表的缓冲是 __IO 类型，接口保留 volatile 限定避免丢弃限定符警告。 */
void ZD_CAN_SendCmd(const volatile uint8_t *cmd, uint8_t len);

/* 任务上下文非阻塞取一帧应答；返回 true 表示取到并清掉待处理标志 */
bool ZD_CAN_TakeFrame(ZD_CAN_Frame *frame);

/* 诊断计数，UI/调试器可读 */
uint32_t ZD_CAN_GetRxCount(void);
uint32_t ZD_CAN_GetTxErrorCount(void);
HAL_StatusTypeDef ZD_CAN_GetLastTxStatus(void);
void ZD_CAN_GetDiag(ZD_CAN_Diag *diag);

#ifdef __cplusplus
}
#endif

#endif /* ZD_CAN_H */
