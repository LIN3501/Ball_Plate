/**
  ******************************************************************************
  * @file    stepper_task.c
  * @brief   StepperTask：张大头 X42S_V2 CAN 自检任务
  ******************************************************************************
  * 将原来的 main.c 在 osKernelStart() 之后永远执行不到的电机演示搬到任务中：
  * 使能 -> 正转 60RPM 2.5s -> 停 1s -> 反转 60RPM 2.5s -> 停 1s，循环。
  *
  * 本任务只通过 BSP/ZhangDatou_Stepper/ 下的封装接口操作电机；
  * 所有张大头协议/命令表/CAN 扩展帧打包都在该目录内隔离。
  * 应答等待使用 osDelay(2ms) 让出 CPU，而不是忙等，保证串口/OLED 不被卡死。
  ******************************************************************************
  */

#include "cmsis_os.h"
#include "app_config.h"
#include "app_types.h"
#include "stepper_task.h"
#include "ZhangDatou_Stepper/Emm_V5.h"
#include "ZhangDatou_Stepper/zd_can.h"

StepperSnapshot g_stepper;

#if APP_STEPPER_DEMO_ENABLE
static void Stepper_PublishLinkState(void)
{
    ZD_CAN_Diag diag;

    ZD_CAN_GetDiag(&diag);
    g_stepper.rx_count = diag.rx_count;
    g_stepper.tx_count = diag.tx_count;
    g_stepper.tx_err_count = diag.tx_err_count;
    g_stepper.tx_abort_count = diag.tx_abort_count;
    g_stepper.can_esr = diag.esr;
}

static void Stepper_FlushRx(void)
{
    ZD_CAN_Frame frame;

    while (ZD_CAN_TakeFrame(&frame))
    {
    }
    Stepper_PublishLinkState();
}

/* 等待一帧应答；data[1]==0x02 表示厂商协议的成功状态码 */
static bool Stepper_WaitAck(uint32_t timeout_ms)
{
    uint32_t start = osKernelGetTickCount();
    ZD_CAN_Frame frame;

    g_stepper.last_cmd_ok = APP_RESET;

    while ((osKernelGetTickCount() - start) < timeout_ms)
    {
        if (ZD_CAN_TakeFrame(&frame))
        {
            if ((frame.dlc >= 2U) && (frame.data[1] == 0x02U))
            {
                g_stepper.last_cmd_ok = APP_SET;
            }
            Stepper_PublishLinkState();
            return (g_stepper.last_cmd_ok == APP_SET);
        }
        osDelay(2U);
    }

    Stepper_PublishLinkState();
    return false;
}
#endif /* APP_STEPPER_DEMO_ENABLE */

void StartStepperTask(void *argument)
{
    (void)argument;

    g_stepper.state = STEPPER_STATE_DISABLED;
    g_stepper.can_started = APP_RESET;
    g_stepper.last_cmd_ok = APP_RESET;
    g_stepper.loopback = APP_CAN_LOOPBACK_TEST ? APP_SET : APP_RESET;

#if APP_STEPPER_DEMO_ENABLE
    if ((APP_CAN_LOOPBACK_TEST ? ZD_CAN_StartLoopback() : ZD_CAN_Start()) != HAL_OK)
    {
        g_stepper.state = STEPPER_STATE_ERROR;
        for (;;)
        {
            osDelay(1000U);
        }
    }

    g_stepper.can_started = APP_SET;
    Stepper_PublishLinkState();
    g_stepper.state = STEPPER_STATE_BOOT_WAIT;
    osDelay(APP_STEPPER_BOOT_WAIT_MS);

    for (;;)
    {
        /* 1. 使能 */
        g_stepper.state = STEPPER_STATE_ENABLING;
        Stepper_FlushRx();
        Emm_V5_En_Control(APP_STEPPER_ADDR, true, false);
        Stepper_PublishLinkState();
        (void)Stepper_WaitAck(APP_STEPPER_REPLY_TIMEOUT_MS);
        osDelay(20U);

        /* 2. 正转 */
        g_stepper.state = STEPPER_STATE_CW;
        Stepper_FlushRx();
        Emm_V5_Vel_Control(APP_STEPPER_ADDR, 0U,
                           APP_STEPPER_TEST_RPM, APP_STEPPER_TEST_ACC, false);
        Stepper_PublishLinkState();
        (void)Stepper_WaitAck(APP_STEPPER_REPLY_TIMEOUT_MS);
        Stepper_PublishLinkState();
        osDelay(APP_STEPPER_RUN_MS);

        /* 3. 立即停止 */
        g_stepper.state = STEPPER_STATE_STOP_AFTER_CW;
        Stepper_FlushRx();
        Emm_V5_Stop_Now(APP_STEPPER_ADDR, false);
        Stepper_PublishLinkState();
        (void)Stepper_WaitAck(APP_STEPPER_REPLY_TIMEOUT_MS);
        Stepper_PublishLinkState();
        osDelay(APP_STEPPER_STOP_MS);

        /* 4. 反转 */
        g_stepper.state = STEPPER_STATE_CCW;
        Stepper_FlushRx();
        Emm_V5_Vel_Control(APP_STEPPER_ADDR, 1U,
                           APP_STEPPER_TEST_RPM, APP_STEPPER_TEST_ACC, false);
        Stepper_PublishLinkState();
        (void)Stepper_WaitAck(APP_STEPPER_REPLY_TIMEOUT_MS);
        Stepper_PublishLinkState();
        osDelay(APP_STEPPER_RUN_MS);

        /* 5. 立即停止，回到第 1 步循环 */
        g_stepper.state = STEPPER_STATE_STOP_AFTER_CCW;
        Stepper_FlushRx();
        Emm_V5_Stop_Now(APP_STEPPER_ADDR, false);
        Stepper_PublishLinkState();
        (void)Stepper_WaitAck(APP_STEPPER_REPLY_TIMEOUT_MS);
        Stepper_PublishLinkState();
        osDelay(APP_STEPPER_STOP_MS);
    }
#else
    for (;;)
    {
        osDelay(1000U);
    }
#endif
}
