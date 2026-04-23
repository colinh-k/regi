#include "main.hpp"
#include "gpio.h"
#include "stm32f303x8.h"
#include "stm32f3xx_hal.h"
#include "system_stm32f3xx.h"

#include <stdint.h>
#include <stm32f3xx_hal_def.h>
#include <stm32f3xx_hal_gpio.h>
#include <stm32f3xx_hal_gpio_ex.h>
#include <stm32f3xx_hal_i2c.h>

#include <array>

#if 0
troubleshooting:

- the pins are wired incorrectly
- the stm32 docs only say which stm32 pins can be used as sda/scl. it does not say which nucleo physical gpio pins correspond to those internal pins. so i have to guess
- incorrect pull up resistor value (i started at 10K ohms)
#endif

// #include "mpu6050.h"

// in this example, we define the following pins for i2c
// NOTE: to find out which physical pin each of these is connected to on the
// nucleo board, consult user manual um1956 from stm, specifically page 26 for
// my board. in this example, scl is pin A5 and sda is pin A4 (note the AX pins
// refer to the pins marked on the nucleo board itself, not the
// stm32-designated gpio pin number)
// NOTE: these pins use the GPIO A port
#if 0
static constexpr auto I2C1_SCL = GPIO_PIN_6;
static constexpr auto I2C1_SDA = GPIO_PIN_5;
static const auto I2C1_GPIO_PORT = GPIOA;
#endif
// static constexpr auto I2C1_SCL = GPIO_PIN_15;
// static constexpr auto I2C1_SDA = GPIO_PIN_14;
//
// NOTE: this configuration used in the stm32 hal example code uses the GPIO B
// port. nucleo board physical pins D5=SCL, D4=SDA
// TODO: YOU MUST use resistors to pull up both i2c lines. usually between
// 4K-10K is ok
static constexpr auto I2C1_SCL_GPIO_PIN = GPIO_PIN_6;
static constexpr auto I2C1_SDA_GPIO_PIN = GPIO_PIN_7;
static const auto I2C1_GPIO_PORT = GPIOB;

// NOTE: in this example, we tie the AD0 pin on the mpu6050 to GROUND, which
// implies this i2c device address: (the LSBit is the logical value of AD0)
static constexpr auto MPU6050_I2C_DEVICE_ADDRESS = uint16_t{ 0x68 };
// the address on the device of the who-am-i register
static constexpr auto MPU6050_REGISTER_ADDRESS_WHO_AM_I = uint16_t{ 0x75 };
// the value we expect to find in the who-am-i register after a reset
static constexpr auto MPU6050_REGISTER_WHO_AM_I_RESET_VALUE = uint8_t{ 0x68 };

void SystemClock_Config(void);

static auto hi2c = I2C_HandleTypeDef{};

auto
i2c1_init(void)
{
    // TODO: figure out if the hal requires the struct to be zero-initialized.
    // then figure out if this line achieves zero-initialization (i believe it
    // does)
    // we only have i2c1 instance available on my mcu
    hi2c.Instance = I2C1;
    // NOTE: the 'OwnAddress' parameters are used in slave mode only (so we
    // dont care about their value here since we are configuring i2c for master
    // mode)
    hi2c.Init
        = { // the appropriate values for this struct was computed by stm32MX
            .Timing = 0x00201D2B,
            .OwnAddress1 = 0,
            .AddressingMode = I2C_ADDRESSINGMODE_7BIT,
            .DualAddressMode = I2C_DUALADDRESS_DISABLE,
            .OwnAddress2 = 0,
            .OwnAddress2Masks = I2C_OA2_NOMASK,
            .GeneralCallMode = I2C_GENERALCALL_DISABLE,
            .NoStretchMode = I2C_NOSTRETCH_DISABLE
          };

    // TODO: what happens if one of these hal functions fails after at least
    // one before it succeeded ? do we have to somehow reverse the successful
    // step ? idk. for now, im pretty sure main just jumps to an infinite loop
    // if any error occurs, so idk if it really matters what happens on a
    // partial success.
    // TODO: return the specific error returned from each hal function on error
    if (HAL_I2C_Init(&hi2c) != HAL_OK)
    {
        return HAL_ERROR;
    }
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        return HAL_ERROR;
    }
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c, 0) != HAL_OK)
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

void
HAL_I2C_MspInit(I2C_HandleTypeDef *i2cHandle)
{

    if (i2cHandle->Instance == I2C1)
    {
        // here, we configure 2 gpio pins as the sda and scl signals for i2c.
        // the exact pins used depends on the i2c interface used and the
        // specific mcu used
        /**I2C1 GPIO Configuration
        PA14     ------> I2C1_SDA
        PA15     ------> I2C1_SCL
        */
        // NOTE: only enable the correct port according to the i2c gpio pins
        // chosen. in this example, we use i2c pins on port B
        __HAL_RCC_GPIOB_CLK_ENABLE();
        auto GPIO_InitStruct = GPIO_InitTypeDef{
            // NOTE: the OR performed here is only possible since the sda and
            // scl pins HAPPEN to be on the same gpio port. otherwise we'd have
            // to make two gpio init calls
            .Pin = I2C1_SDA_GPIO_PIN | I2C1_SCL_GPIO_PIN,
            .Mode = GPIO_MODE_AF_OD,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_HIGH,
            .Alternate = GPIO_AF4_I2C1
        };
        HAL_GPIO_Init(I2C1_GPIO_PORT, &GPIO_InitStruct);

        // TODO: enable i2c interrupts here
        // TODO: enable dma here (as needed)

        __HAL_RCC_I2C1_CLK_ENABLE();
    }
}

int
main(void)
{
    /* MCU
     * Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the
     * Systick.
     */
    HAL_Init();

    /* Configure the system clock */
    SystemClock_Config();

    /* Initialize all configured peripherals */
    MX_GPIO_Init();

    if (i2c1_init() != HAL_OK)
    {
        Error_Handler();
    }

    uint32_t delay_value = 5000;

#if 0
    // check if i2c can get an ack from the device via its address. this should
    // help us understand how to format the device's address as expected by the
    // hal interface
    if (HAL_I2C_IsDeviceReady(&hi2c, MPU6050_I2C_DEVICE_ADDRESS, 1,
                              HAL_MAX_DELAY)
        == HAL_OK)
    {
        delay_value = 100;
    }
    if (HAL_I2C_IsDeviceReady(&hi2c, MPU6050_I2C_DEVICE_ADDRESS << 0x1, 1,
                              HAL_MAX_DELAY)
        == HAL_OK)
    {
        delay_value = 1000;
    }
#endif

#if 1
    // simple test that we can connect to the device correctly
    auto who_am_i_register = uint8_t{ 0x12 };
    // TODO: the hal code requires knowing the 'size' of the memory address.
    // does that mean the size of the device's itnernal register ? in that
    // case, it would be 1 byte. but maybe it refers to the size of the address
    // of the register ? in that case,
    // TODO: it could be either I2C_MEMADD_SIZE_8BIT or I2C_MEMADD_SIZE_16BIT
    static constexpr auto MPU6050_REGISTER_ADDRESS_SIZE = I2C_MEMADD_SIZE_8BIT;

    // initial small delay just to see if it helps the i2c bus
    HAL_Delay(1000);

    // we will try a bunch of times then give up
    for (auto i = 0; i < 20; i++)
    {
        // wait for i2c to be ready
        while (HAL_I2C_GetState(&hi2c) != HAL_I2C_STATE_READY)
        {
        }

        const auto status = HAL_I2C_Mem_Read(
            &hi2c, MPU6050_I2C_DEVICE_ADDRESS << 0x1,
            MPU6050_REGISTER_ADDRESS_WHO_AM_I, MPU6050_REGISTER_ADDRESS_SIZE,
            &who_am_i_register, 1, HAL_MAX_DELAY);
        if (HAL_I2C_GetError(&hi2c) == HAL_I2C_ERROR_AF)
        {
            // try again until we dont get this specific error
            continue;
        }

        // some other unrecoverable error occured
        if (status != HAL_OK)
        {
            delay_value = 2000;
            break;
        }
    }

    if (who_am_i_register != MPU6050_REGISTER_WHO_AM_I_RESET_VALUE)
    {
        delay_value = 100;
    }
#endif

    while (1)
    {
#if 0
        // check if the pin is pulled low or high, and decide if the led
        // should blink fast or slow based on that
        uint32_t delay_value
            = (HAL_GPIO_ReadPin(Input_GPIO_Port, Input_Pin) == GPIO_PIN_RESET)
                  ? 1000
                  : 100;
#endif

        HAL_GPIO_TogglePin(Builtin_LED_GPIO_Port, Builtin_LED_Pin);
        HAL_Delay(delay_value);
    }
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void
SystemClock_Config(void)
{
    // TODO: previously, these structs were initialized as '= { 0 }'. a C
    // compiler would initialize all fields of the struct as 0 (as far as i
    // know). however, a C++ compiler will default initialize all members of a
    // struct with the new syntax '= {}'. i believe this should result in the
    // SAME behavior as in the old C case, but im not 100% sure...
    RCC_OscInitTypeDef RCC_OscInitStruct = {};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

    /** Initializes the RCC Oscillators according to the specified parameters
     * in the RCC_OscInitTypeDef structure.
     */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
     */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
    {
        Error_Handler();
    }
}

#if __cplusplus
extern "C"
{
#endif

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void
Error_Handler(void)
{
    /* User can add his own implementation to report the HAL error return state
     */
    __disable_irq();
    while (1)
    {
    }
}

#if __cplusplus
}
#endif

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void
assert_failed(uint8_t *file, uint32_t line)
{
    /* User can add his own implementation to report the file name and line
       number, ex: printf("Wrong parameters value: file %s on line %d\r\n",
       file, line) */
}
#endif /* USE_FULL_ASSERT */
