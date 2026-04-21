#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

#define Builtin_LED_GPIO_Port GPIOB
#define Builtin_LED_Pin GPIO_PIN_3
// the input pin for our simple test application. the behavior of the led
// changes when this pin is low or high. it was chosen since this pin is next
// to the ground pin on the board, so a user can easily tie it low when needed
#define Input_GPIO_Port GPIOA
#define Input_Pin GPIO_PIN_12

void MX_GPIO_Init(void);

#ifdef __cplusplus
}
#endif

#endif /*__ GPIO_H__ */

