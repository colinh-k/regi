#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "stm32f3xx_hal.h"
#include "stm32f3xx_hal_uart.h"

// extern UART_HandleTypeDef huart2;

HAL_StatusTypeDef MX_USART2_UART_Init(UART_HandleTypeDef *huart2);

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */
