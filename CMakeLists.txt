cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME Ball_Plate)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# --------------------------------------------------------------------------
# 分层约定（依赖只能向下，禁止反向 include）：
#
#   App/Tasks, App/*.c    应用层：任务入口、业务组合
#        ↓
#   Service/              服务层：串口发送、滤波算法（不碰任务/外设寄存器）
#        ↓
#   BSP/                  板级驱动：BMI088 / OLED / 张大头步进电机
#        ↓
#   Core/ Drivers/ Middlewares/   CubeMX 生成 + HAL/CMSIS + FreeRTOS
#
#   common.h              公共契约（全工程之下，零依赖），只放二值标志
#
#   张大头步进电机相关内容全部隔离在 BSP/ZhangDatou_Stepper/，
#   上报路径为 "ZhangDatou_Stepper/xxx.h"，具体说明见该目录 README.md。
#
# 新增 .c 时：按层登记到下面对应的 source 列表；include 路径不要再加新层。
# --------------------------------------------------------------------------

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        # ---- 公共契约 ----
        common.h

        # ---- App：任务 ----
        App/Tasks/sensor_task.c
        App/Tasks/sensor_task.h
        App/Tasks/stepper_task.c
        App/Tasks/stepper_task.h
        App/Tasks/serial_task.c
        App/Tasks/serial_task.h
        App/Tasks/ui_task.c
        App/Tasks/ui_task.h

        # ---- App：业务 ----
        App/app_config.h
        App/app_types.h
        App/angle_sensor.c
        App/angle_sensor.h

        # ---- Service：协议 / 算法 ----
        Service/serial.c
        Service/serial.h
        Service/filter.c
        Service/filter.h

        # ---- BSP：板级驱动 ----
        BSP/BMI088.c
        BSP/BMI088.h
        BSP/bmi088_port.c
        BSP/bmi088_port.h
        BSP/oled.c
        BSP/oled.h
        BSP/oledfont.c
        BSP/oledfont.h

        # ---- BSP：张大头步进电机（隔离目录） ----
        BSP/ZhangDatou_Stepper/Emm_V5.c
        BSP/ZhangDatou_Stepper/Emm_V5.h
        BSP/ZhangDatou_Stepper/zd_can.c
        BSP/ZhangDatou_Stepper/zd_can.h)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
)

# Add include paths（五层各一个，common.h 在根目录）
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    App
    App/Tasks
    Service
    BSP
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# newlib-nano 默认不支持 printf 的 %f，需要链接浮点的 printf 实现
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE "LINKER:-u,_printf_float")
