# Ball_Plate

STM32F103C8T6 板球系统固件（BMI088 姿态传感器 + SSD1306 OLED + CAN 步进电机），按
[LIN3501/Inverted_Pendulum](https://github.com/LIN3501/Inverted_Pendulum) 的工程组织方式整改：
**App 任务层 / Service 服务层 / BSP 板级驱动层 / CubeMX Core 层**，由 FreeRTOS 任务独占各类硬件。

当前工程完成的是**姿态采集、OLED 显示、FireWater 遥测和张大头步进电机 CAN 自检**；
板球位置检测与闭环控制尚未实现，因此没有虚构 AppTask/ControlTask 的业务逻辑。

## 本次整改要点

- 修复原 `main.c` 的编译错误（`while` 循环与 `main` 函数括号不配对）。
- 原代码把 FireWater 遥测放在 `osKernelStart()` 之后，实际永远执行不到；现改为
  `SensorTask`（200Hz 采样）+ `SerialTask`（40Hz 发送），由 FreeRTOS 调度。
- 张大头步进电机的电机演示从 `main.c` 移到 `StepperTask`，同时把厂商命令表、
  CAN 扩展帧打包、FIFO0 回调和应答缓存全部收进
  [`BSP/ZhangDatou_Stepper/`](BSP/ZhangDatou_Stepper/README.md) 一个目录。
- 新增 SSD1306 OLED 库（[`BSP/oled.c/h`](BSP/oled.c)、[`BSP/oledfont.c/h`](BSP/oledfont.c)），
  并新增 `UITask` 显示 IMU、姿态角、电机状态和 CAN 计数。
- 按参考工程拆分出 `App/Tasks`、`Service`、`BSP`、`common.h`，CMake 只登记分层后的源文件，
  include 路径固定为根目录 + 四个层目录，禁止反向包含。
- FreeRTOS 堆由 3KB 提到 8KB，开启栈溢出检查（方式 2）和 malloc 失败钩子，并关闭
  原先只做空循环的 `defaultTask`。
- 原 `printf` 重定向已移除；USART2 现在是纯 VOFA+ FireWater 输出，设备状态统一由 OLED 显示。
- I2C1 由 100kHz 提到 400kHz，供 OLED 快速刷新（PB8/PB9 是 I2C1 重映射引脚）。

## 硬件与引脚

| 功能 | 引脚 | 外设 / 配置 |
|---|---|---|
| MCU / 时钟 | HSE PD0/PD1 | STM32F103C8T6，72MHz |
| BMI088 | SCK PA5 / MISO PA6 / MOSI PA7 | SPI1，Mode 3，4.5MHz，软件片选 |
| BMI088 片选 | ACC_CS PB0 / GYRO_CS PB1 | GPIO 推挽，空闲拉高 |
| OLED | SCL PB8 / SDA PB9 | I2C1 重映射到 PB8/PB9，400kHz，地址 `0x78` |
| 张大头步进电机 | CAN_RX PA11 / CAN_TX PA12 | CAN1，500kbps，扩展帧 |
| 调试串口（FireWater） | PA2 / PA3 | USART2，115200 8N1 |
| 预留串口 | PA9 / PA10 | USART1，115200 8N1，当前未使用 |
| SWD | PA13 / PA14 | 保留 SWD，CubeMX 已配置 |
| 预留 EXTI | PA0 / PB10 / PB11 | GPIO 配为上升沿 EXTI，但 NVIC 与中断处理未实现，当前不参与逻辑 |
| 预留 ADC | PA1 | ADC1_IN1，已初始化，当前无采样业务 |

> OLED 与参考工程不同：参考工程使用 I2C1 默认映射 PB6/PB7；本板 `.ioc`/`i2c.c`
> 显式 **开启 I2C1 remap**，所以硬件实际接线是 PB8/PB9。OLED 模块需自带上拉电阻。

## 目录与依赖

```text
common.h                         公共契约：APP_RESET / APP_SET
App/                             应用层：任务入口 + 业务组合
  app_config.h                   采样/显示/遥测周期、电机自检开关与参数
  app_types.h                    跨任务快照（g_sensor / g_stepper）
  angle_sensor.c/h               BMI088 业务封装：初始化、零偏校准、姿态更新
  Tasks/
    sensor_task.c/h              BMI088 唯一所有者，5ms 周期
    stepper_task.c/h             张大头电机 CAN 自检，应答等待会 osDelay 让出 CPU
    serial_task.c/h              USART2 唯一发送者，25ms FireWater
    ui_task.c/h                  OLED 唯一调用者，100ms 刷新
Service/                         服务层：可复用协议/算法，不依赖任务与业务
  serial.c/h                     USART2 字符串 / 6 通道 FireWater 发送
  filter.c/h                     原二阶低通 + 卡尔曼滤波（保留，当前无调用者）
BSP/                             板级驱动：只包一层硬件
  BMI088.c/h                     平台无关 BMI088 驱动 + Mahony 解算
  bmi088_port.c/h                SPI1 / 片选 / 延时移植层
  oled.c/h                       SSD1306 I2C 显示驱动（128x64）
  oledfont.c/h                   ASCII 6x8 / 8x16 字库
  ZhangDatou_Stepper/            张大头步进电机隔离目录，见目录内 README
    Emm_V5.c/h                   厂商命令表/参数命令
    zd_can.c/h                   CAN1 滤波器、扩展帧打包、FIFO0 应答缓存
Core/                            CubeMX 生成：时钟/GPIO/CAN/I2C/SPI/USART/TIM/FreeRTOS 启动
Drivers/                         ST HAL / CMSIS
Middlewares/                     FreeRTOS 内核 + CMSIS-RTOS V2
sim/                             MATLAB 3D 动力学仿真，与固件无关
CMakeLists.txt                   按分层登记的源文件 + 4 个用户 include 路径
```

依赖方向（只允许向下）：

```text
App/Tasks, App/*  →  Service  →  BSP  →  Core/HAL
        ↘_____________↘___________↘
                   common.h
```

- `App` 可以包含 `Service` / `BSP`；`BSP` 不包含 `App`、`Service`。
- 任务之间的数据契约只放在 `App/app_types.h`，模块私有句柄不跨任务共享。
- `BSP/ZhangDatou_Stepper/` 只依赖 HAL 和 `Core/Inc/can.h`，不依赖 App 层。

## FreeRTOS 任务

| 任务 | 优先级 | 周期/节拍 | 栈 | 职责 |
|---|---:|---:|---:|---|
| `SensorTask` | 40 | 5ms | 1024B | `AngleSensor_Init`、零偏校准、Mahony 解算，发布 `g_sensor` |
| `StepperTask` | 24 | 事件驱动 | 1024B | 启动 CAN、等待应答、使能/正转/停止/反转自检 |
| `SerialTask` | 16 | 25ms | 1280B | 校准完成后发送 6 通道 FireWater |
| `UITask` | 8 | 100ms | 1280B | 初始化 OLED、刷新 6 行状态 |

FreeRTOS 配置：tick 1kHz、heap 8192B、`configCHECK_FOR_STACK_OVERFLOW=2`、
`configUSE_MALLOC_FAILED_HOOK=1`。任务的优先级和栈大小在
[`Core/Src/freertos.c`](Core/Src/freertos.c) 与 [`Ball_Plate.ioc`](Ball_Plate.ioc)
的 `FREERTOS.Tasks01` 保持一致，便于 CubeMX 重新生成。

数据流：

```text
BMI088(SPI1) -> SensorTask --g_sensor--> SerialTask -> USART2 FireWater
                                   \-----> UITask
CAN1 -> StepperTask -> 张大头驱动 --g_stepper--> UITask
```

`g_sensor` / `g_stepper` 是单写多读的 volatile 快照，不加锁，显示/遥测偶尔可能读到
不同字段的相邻时刻值；控制算法落地时应改用队列/互斥或专用控制快照。

### 启动流程

1. `main` 初始化 GPIO / CAN / SPI1 / TIM3 / USART1 / I2C1 / USART2 / ADC1。
2. `osKernelInitialize` → `MX_FREERTOS_Init` 创建 4 个任务 → `osKernelStart`。
3. `SensorTask` 最高优先级，先初始化 BMI088 并进入校准（约 1.3s）。
4. `StepperTask` 启动 CAN 并等待 X42S_V2 上电稳定，然后开始 4 段自检循环。
5. `SerialTask` 在传感器状态离开 `CALIBRATING` 后输出 FireWater；`UITask` 最后刷新屏幕。

## OLED 库

[`BSP/oled.h`](BSP/oled.h) / [`BSP/oled.c`](BSP/oled.c) 提供：

```c
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t y, char ch, uint8_t font_size);
void OLED_ShowString(uint8_t x, uint8_t y, const char *str, uint8_t font_size);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t font_size);
```

- 坐标 `x` 是像素列，`y` 是**页地址**（0~7，每页 8 像素高），不是像素纵坐标。
- `font_size` 使用 `8`（6x8 字库）或 `16`（8x16 字库，占两页）。
- 同一行连续字符合并成一次 I2C 数据事务；写满一行后自动换页。
- 字库由参考工程的 `BSP/oledfont.c` 整理而来，只保留 ASCII 部分；6x8 字库覆盖
  ASCII `0x20~0x7B`，8x16 字库覆盖 `0x20~0x7D`，超出范围的字符显示为 `?`。
- 当前屏幕布局：

```text
Ball Plate        (16 号字，page 0~1)
IMU:CAL / OK / ERR
P:+  0.00
R:+  0.00
Y:+  0.00
MOT:WAIT / EN / CW / STOP / CCW / ERR / OFF
CAN:OK RX:123
```

OLED 初始化内部含 200ms 延时，I2C 单次传输超时 20ms；若 OLED 未接，最坏情况只是
`UITask` 变慢，不会阻塞更高优先级任务。

## 张大头步进电机隔离

所有张大头相关内容集中在 [`BSP/ZhangDatou_Stepper/`](BSP/ZhangDatou_Stepper/README.md)：

- `Emm_V5.c/h`：原厂命令表（使能、速度、位置、回零、参数读写等）；
- `zd_can.c/h`：CAN1 滤波器/启动、`(addr << 8) | pack_num` 扩展帧打包、
  FIFO0 中断回调、单帧应答缓存、诊断计数；
- `Core/Src/can.c` 已恢复为仅 CubeMX 生成的 CAN1 初始化，不再包含厂商函数；
- `Core/Src/freertos.c` 不包含任何 `Emm_V5` 头文件；
- 唯一的使用入口是 [`App/Tasks/stepper_task.c`](App/Tasks/stepper_task.c)，
  它通过 `"ZhangDatou_Stepper/..."` 前缀调用，不接触协议细节。

关闭电机试转：把 [`App/app_config.h`](App/app_config.h) 中
`APP_STEPPER_DEMO_ENABLE` 改为 `0`。电机地址、转速、加减速、运行/停止时间也都在该文件中。
如果要彻底移除该驱动，需要同时删除 `App/Tasks/stepper_task.*`、同步
`CMakeLists.txt` 和 `.ioc` 的任务项，以及 `app_types.h` 里的 `StepperSnapshot`；
不要只删文件夹而留下编译引用。

## 构建

环境：CMake ≥ 3.22、Ninja、`arm-none-eabi-gcc`。本工程 `CMakePresets.json` 使用
[`cmake/gcc-arm-none-eabi.cmake`](cmake/gcc-arm-none-eabi.cmake) 工具链文件，
需要 `arm-none-eabi-` 在 PATH 中，Ninja 在 PATH 中或在 CLion 中直接加载。
Debug 使用 `-Og -g3`、Release 使用 `-Os -g0`（与参考工程一致），避免 `-O0` 挤爆 64KB Flash。

```bash
cmake --preset Debug
cmake --build build/Debug

cmake --preset Release
cmake --build build/Release
```

也可以在 CLion / STM32CubeIDE 中重新加载 CMake 工程。`.ioc` 中已登记 4 个任务；
CubeMX 修改外设后重新生成时，用户源文件清单仍在根 [`CMakeLists.txt`](CMakeLists.txt)。

### 最近一次构建结果（GCC 15.2.1）

| 构建 | RAM | FLASH |
|---|---:|---:|
| Debug（`-Og`） | 14,736 B / 20 KB（71.95%） | 48,192 B / 64 KB（73.54%） |
| Release | 14,720 B / 20 KB（71.88%） | 44,392 B / 64 KB（67.74%） |

Debug 的 Flash 仍有约 17KB 余量，可以继续加入控制算法。

## 已知限制

- **没有板球位置传感器，也没有闭环控制**。`StepperTask` 当前只做张大头电机自检，
  不会根据 IMU 或球位置调节平板倾角；`Service/filter.c` 也尚未接入。
- 没有按键、菜单和 `AppTask`；PA0/PB10/PB11 的 EXTI 目前只在 CubeMX 中配置。
- 没有串口接收/调参协议。USART2 只发 FireWater，USART1 未使用；上电不再发送
  调试文本，以免污染 VOFA+ 波形。
- TIM3 由 CubeMX 初始化但没有启动；ADC1 初始化为固定配置，当前无采样业务。
- BMI088 初始化失败时不会停机，OLED 显示 `IMU:ERR`，串口仍会输出读到的姿态值；
  这样便于排查接线，但此时数据不能当作有效姿态使用。
- 未连接实机进行烧录验证；以上内存数据来自链接结果，任务栈余量需要在调试器中
  用 `uxTaskGetStackHighWaterMark()` 或栈溢出钩子实测确认。
- 电机自检默认开启（沿用原 `MOTOR_CAN_DEMO_ENABLE=1`），上电可能转动电机；
  不接电机时请把 `APP_STEPPER_DEMO_ENABLE` 设为 `0`。

## 参考与字库来源

- 工程分层、任务独占硬件、`common.h` 和 README 结构参考：
  <https://github.com/LIN3501/Inverted_Pendulum>
- OLED 字模与初版 SSD1306 命令序列来源于该工程的 `BSP/oled.c`、`BSP/oledfont.c`，
  已按本板 I2C1 PB8/PB9、400kHz 配置重写驱动接口与按行批量写入逻辑。
