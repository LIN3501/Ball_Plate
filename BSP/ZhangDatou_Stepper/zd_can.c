/**
  ******************************************************************************
  * @file    zd_can.c
  * @brief   张大头步进电机 CAN1 扩展帧收发层实现
  ******************************************************************************
  * 协议：CAN 扩展帧 ID = (电机地址 << 8) | 包序号，
  *       Data[0] = 功能码，后续最多 7 字节为数据/校验字节。
  * 接收：HAL CAN FIFO0 中断只更新单帧缓存和计数，任务侧用关中断短临界区取走。
  ******************************************************************************
  */

#include "zd_can.h"
#include "can.h"
#include <stddef.h>

/* FIFO0 中断只写，任务只读；更新时关闭中断防止读到半帧 */
static volatile ZD_CAN_Frame s_rx_frame;
static volatile bool s_rx_pending = false;
static volatile uint32_t s_rx_count = 0U;
static volatile uint32_t s_tx_count = 0U;
static volatile uint32_t s_tx_err_count = 0U;
static volatile uint32_t s_tx_abort_count = 0U;
static volatile HAL_StatusTypeDef s_last_tx_status = HAL_OK;

static HAL_StatusTypeDef ZD_CAN_ConfigureFilter(void)
{
    CAN_FilterTypeDef filter = {0};

    filter.FilterBank = 0U;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0x0000U;
    filter.FilterIdLow = CAN_ID_EXT;
    filter.FilterMaskIdHigh = 0x0000U;
    filter.FilterMaskIdLow = CAN_ID_EXT;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14U;

    return HAL_CAN_ConfigFilter(&hcan, &filter);
}

static HAL_StatusTypeDef ZD_CAN_StartWithMode(uint32_t mode)
{
    if (hcan.Init.Mode != mode)
    {
        hcan.Init.Mode = mode;
        if (HAL_CAN_Init(&hcan) != HAL_OK)
        {
            return HAL_ERROR;
        }
    }

    if (ZD_CAN_ConfigureFilter() != HAL_OK)
    {
        return HAL_ERROR;
    }

    if (HAL_CAN_Start(&hcan) != HAL_OK)
    {
        return HAL_ERROR;
    }

    return HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING);
}

HAL_StatusTypeDef ZD_CAN_Start(void)
{
    return ZD_CAN_StartWithMode(CAN_MODE_NORMAL);
}

HAL_StatusTypeDef ZD_CAN_StartLoopback(void)
{
    return ZD_CAN_StartWithMode(CAN_MODE_LOOPBACK);
}

void ZD_CAN_SendCmd(const volatile uint8_t *cmd, uint8_t len)
{
    uint8_t i = 0U;
    uint8_t j;
    uint8_t pack_num = 0U;

    if ((cmd == NULL) || (len < 3U))
    {
        return;
    }

    j = (uint8_t)(len - 2U);

    while (i < j)
    {
        uint8_t remaining = (uint8_t)(j - i);
        uint8_t copy_len = (remaining < 8U) ? remaining : 7U;
        CAN_TxHeaderTypeDef tx_header = {0};
        uint8_t tx_buf[8] = {0};
        uint32_t tx_mailbox = 0U;
        HAL_StatusTypeDef status;

        tx_header.StdId = 0x00U;
        tx_header.ExtId = ((uint32_t)cmd[0] << 8) | (uint32_t)pack_num;
        tx_header.IDE = CAN_ID_EXT;
        tx_header.RTR = CAN_RTR_DATA;
        tx_header.TransmitGlobalTime = DISABLE;
        tx_header.DLC = (uint32_t)(copy_len + 1U);

        tx_buf[0] = cmd[1];
        for (uint8_t k = 0U; k < copy_len; k++, i++)
        {
            tx_buf[k + 1U] = cmd[i + 2U];
        }

        /* 上一次发送若因无 ACK 卡在邮箱，超时后主动中止，避免邮箱永久堵死 */
        uint32_t wait_start = HAL_GetTick();
        while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U)
        {
            if ((HAL_GetTick() - wait_start) >= 10U)
            {
                (void)HAL_CAN_AbortTxRequest(&hcan,
                                             CAN_TX_MAILBOX0 |
                                             CAN_TX_MAILBOX1 |
                                             CAN_TX_MAILBOX2);
                s_tx_abort_count++;
                uint32_t abort_start = HAL_GetTick();
                while ((HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U) &&
                       ((HAL_GetTick() - abort_start) < 2U))
                {
                }
                break;
            }
        }

        status = HAL_CAN_AddTxMessage(&hcan, &tx_header, tx_buf, &tx_mailbox);
        s_last_tx_status = status;
        if (status != HAL_OK)
        {
            s_tx_err_count++;
            break;
        }

        s_tx_count++;
        pack_num++;
    }
}

bool ZD_CAN_TakeFrame(ZD_CAN_Frame *frame)
{
    bool got = false;
    uint32_t primask;

    if (frame == NULL)
    {
        return false;
    }

    primask = __get_PRIMASK();
    __disable_irq();

    if (s_rx_pending)
    {
        frame->ext_id = s_rx_frame.ext_id;
        frame->dlc = s_rx_frame.dlc;
        for (uint8_t i = 0U; i < 8U; i++)
        {
            frame->data[i] = s_rx_frame.data[i];
        }
        s_rx_pending = false;
        got = true;
    }

    if (primask == 0U)
    {
        __enable_irq();
    }

    return got;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan_ptr)
{
    CAN_RxHeaderTypeDef rx_header = {0};
    uint8_t rx_buf[8] = {0};
    uint32_t primask;

    if (hcan_ptr->Instance != CAN1)
    {
        return;
    }

    if (HAL_CAN_GetRxMessage(hcan_ptr, CAN_RX_FIFO0, &rx_header, rx_buf) != HAL_OK)
    {
        return;
    }

    primask = __get_PRIMASK();
    __disable_irq();

    s_rx_frame.ext_id = rx_header.ExtId;
    s_rx_frame.dlc = (uint8_t)rx_header.DLC;
    for (uint8_t i = 0U; i < 8U; i++)
    {
        s_rx_frame.data[i] = (i < rx_header.DLC) ? rx_buf[i] : 0U;
    }
    s_rx_pending = true;
    s_rx_count++;

    if (primask == 0U)
    {
        __enable_irq();
    }
}

uint32_t ZD_CAN_GetRxCount(void)
{
    return s_rx_count;
}

uint32_t ZD_CAN_GetTxErrorCount(void)
{
    return s_tx_err_count;
}

HAL_StatusTypeDef ZD_CAN_GetLastTxStatus(void)
{
    return s_last_tx_status;
}

void ZD_CAN_GetDiag(ZD_CAN_Diag *diag)
{
    if (diag == NULL)
    {
        return;
    }

    diag->tx_count = s_tx_count;
    diag->tx_err_count = s_tx_err_count;
    diag->tx_abort_count = s_tx_abort_count;
    diag->rx_count = s_rx_count;
    diag->esr = hcan.Instance->ESR;
}
