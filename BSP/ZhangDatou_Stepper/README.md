# 张大头步进电机隔离目录

本目录集中放置张大头（ZHANGDATOU）Emm_V5 / X42S_V2 步进闭环驱动的全部厂商相关内容，
目的是把它们从 CubeMX 生成代码和球板业务代码里彻底分离出来。

## 文件职责

| 文件 | 职责 |
|---|---|
| `Emm_V5.c/h` | 原厂 Emm_V5.0 命令表：使能、速度/位置/快速位置、回零、参数读写、多电机命令等 |
| `zd_can.c/h` | CAN1 扩展帧收发层：滤波器与启动、`(addr << 8)` 与包序号拼接、FIFO0 中断回调、单帧应答缓存、接收/发送错误计数 |

依赖关系：

```text
Emm_V5.c -> Emm_V5.h -> zd_can.h
Emm_V5.c ------------> ZD_CAN_SendCmd()
zd_can.c -> Core/Inc/can.h -> HAL CAN1（hcan）
```

目录内不包含 `App` / `Service` 头文件，也不认识 OLED、BMI088 或任务状态。

## 外部接口

```c
#include "ZhangDatou_Stepper/Emm_V5.h"
#include "ZhangDatou_Stepper/zd_can.h"

/* 1. 启动 CAN1，配置滤波器并打开 FIFO0 接收中断 */
ZD_CAN_Start();

/* 2. 发厂商命令；应答在任务里用非阻塞接口取 */
Emm_V5_En_Control(1U, true, false);

ZD_CAN_Frame frame;
if (ZD_CAN_TakeFrame(&frame) && (frame.dlc >= 2U) && (frame.data[1] == 0x02U))
{
    /* 厂商协议成功状态码 0x02 */
}
```

`Core/Src/main.c` 只调用 CubeMX 的 `MX_CAN_Init()`；CAN 滤波器、启动和 FIFO0 回调都在
`zd_can.c`。`Core/Src/can.c` 里不再有 `can_SendCmd()`、`USER_CAN1_*` 或厂商应答结构。

当前唯一使用者在 [`App/Tasks/stepper_task.c`](../../App/Tasks/stepper_task.c)，只做上电自检：

```text
使能 -> 正转 60RPM 2.5s -> 停止 1s -> 反转 60RPM 2.5s -> 停止 1s -> 循环
```

参数在 [`App/app_config.h`](../../App/app_config.h)：

- `APP_STEPPER_DEMO_ENABLE`：是否启用该自检（默认 1）；
- `APP_STEPPER_ADDR`：电机地址（默认 1）；
- `APP_STEPPER_TEST_RPM` / `APP_STEPPER_TEST_ACC`：速度/加速度；
- `APP_STEPPER_RUN_MS` / `APP_STEPPER_STOP_MS`：运行/停止保持时间；
- `APP_STEPPER_REPLY_TIMEOUT_MS`：等待 CAN 应答超时。

## 隔离规则

- 任何张大头命令、CAN 扩展帧格式、应答码判断（`data[1] == 0x02`）都不要写回
  `Core/` 或 `Service/`。
- 外部只通过 `ZhangDatou_Stepper/` 前缀包含头文件；不要把本目录加入额外的全局
  include 路径，保持“看到前缀就知道是厂商驱动”。
- 升级厂商 `Emm_V5` 源文件时，只需把新文件覆盖到本目录并保留
  `ZD_CAN_SendCmd(const volatile uint8_t *, uint8_t)` 这一传输接口。
- 如果完全不用张大头电机：把 `APP_STEPPER_DEMO_ENABLE` 设为 `0` 可关闭运行；
  要彻底移除模块，则删除本目录和 `App/Tasks/stepper_task.*`，并同步删除
  `CMakeLists.txt` 中对应的源文件项、`.ioc`/`freertos.c` 中的 `StepperTask`，
  以及 `App/app_types.h` 中的 `StepperState` / `StepperSnapshot` 声明。

## 协议备注

- CAN 扩展帧 ID：`(uint32_t)addr << 8 | pack_num`；
- 首字节 `Data[0]` 为功能码，后续最多 7 字节为数据/校验字节；
- 接收滤波器只放行扩展帧到 FIFO0；
- 应答缓存只有单帧，演示/单电机场景足够；若将来多电机高频同时应答，应在
  `zd_can.c` 内改成环形队列，而不是把缓存暴露到任务层。
