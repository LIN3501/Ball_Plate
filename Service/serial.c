/**
  ******************************************************************************
  * @file    serial.c
  * @brief   USART2 发送服务实现
  ******************************************************************************
  * 硬件：USART2（PA2=TX，PA3=RX），115200 8N1；本工程当前只使用发送。
  * 发送采用阻塞 HAL_UART_Transmit，单次最多等 100ms；不要在 ISR 里调用。
  ******************************************************************************
  */

#include "serial.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

#define SERIAL_UART              (&huart2)
#define SERIAL_TX_TIMEOUT_MS     100U

void Serial_SendString(const char *str)
{
    if (str == NULL)
    {
        return;
    }

    (void)HAL_UART_Transmit(SERIAL_UART,
                            (uint8_t *)str,
                            (uint16_t)strlen(str),
                            SERIAL_TX_TIMEOUT_MS);
}

void Serial_SendFireWater(float ch0, float ch1, float ch2,
                          float ch3, float ch4, float ch5)
{
    char line[128];
    int n;

    n = snprintf(line, sizeof(line), "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                 (double)ch0, (double)ch1, (double)ch2,
                 (double)ch3, (double)ch4, (double)ch5);

    if (n <= 0)
    {
        return;
    }

    if ((size_t)n >= sizeof(line))
    {
        n = (int)(sizeof(line) - 1U);
    }

    (void)HAL_UART_Transmit(SERIAL_UART,
                            (uint8_t *)line,
                            (uint16_t)n,
                            SERIAL_TX_TIMEOUT_MS);
}
