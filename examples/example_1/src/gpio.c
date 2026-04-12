#include "gpio.h"
// TODO: it doesnt look like we use stdm32f3xx_hal.h in gpio.h, but maybe we
// should keep it in gpio.h in case we need it in there later..., not just here
#include "stm32f303x8.h"
#include "stm32f3xx_hal_gpio.h"
#include "stm32f3xx_hal_rcc.h"

void
MX_GPIO_Init(void)
{
    /* GPIO Ports Clock Enable */
    // __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();

    // configure the builtin user led connected to stm32 io PB3 (port B, pin 3)
    // refer to this document:
    // https://www.st.com/resource/en/user_manual/um1956-stm32-nucleo32-boards-mb1180-stmicroelectronics.pdf
    GPIO_InitTypeDef builtin_led_gpio_config = {
        .Pin = Builtin_LED_Pin,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_PULLUP,
        .Speed = GPIO_SPEED_FREQ_LOW,
        // .Alternate = // dont care
    };
    HAL_GPIO_Init(Builtin_LED_GPIO_Port, &builtin_led_gpio_config);

    GPIO_InitTypeDef input_gpio_config = {
        .Pin = Input_Pin,
        .Mode = GPIO_MODE_INPUT,
        .Pull = GPIO_PULLUP,
        .Speed = GPIO_SPEED_FREQ_LOW,
        // .Alternate = // dont care
    };
    HAL_GPIO_Init(Input_GPIO_Port, &input_gpio_config);
}
