#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "stm32f3xx_hal.h"

    void Error_Handler(void);

#define Builtin_LED_GPIO_Port GPIOB
#define Builtin_LED_Pin GPIO_PIN_3
// the input pin for our simple test application. the behavior of the led
// changes when this pin is low or high. it was chosen since this pin is next
// to the ground pin on the board, so a user can easily tie it low when needed
#define Input_GPIO_Port GPIOA
#define Input_Pin GPIO_PIN_12

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
