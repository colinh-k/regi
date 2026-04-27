#include "main.hpp"
#include "gpio.h"
#include "usart.h"

#include "stm32f303x8.h"
#include "stm32f3xx_hal.h"
#include "system_stm32f3xx.h"

#include <stm32f3xx_hal_def.h>
#include <stm32f3xx_hal_gpio.h>
#include <stm32f3xx_hal_gpio_ex.h>
#include <stm32f3xx_hal_i2c.h>

#include <array>
#include <cstdint>
#include <expected>
#include <format>
#include <string>
#include <utility>  // to_underlying()

// #include "mpu6050.h"

// in this example, we define the following pins for i2c
// NOTE: this configuration used in the stm32 hal example code uses the GPIO B
// port. nucleo board physical pins D5=SCL, D4=SDA
// NOTE: YOU MUST use resistors to pull up both i2c lines. usually between
// 4K-10K is ok
static constexpr auto I2C1_SCL_GPIO_PIN = GPIO_PIN_6;
static constexpr auto I2C1_SDA_GPIO_PIN = GPIO_PIN_7;
static const auto I2C1_GPIO_PORT = GPIOB;

namespace mpu6050
{
// the size of a single register inside the mpu6050
using register_value_type = std::uint8_t;

enum class i2c_device_address : std::uint8_t
{
    // NOTE: the i2c address of the device is determined by the logical value
    // of the AD0 pin. please make sure AD0 is pulled either high or low in
    // your circuit
    ad0_low = 0x68,
    ad0_high = 0x69,
};

// addresses on the device of user-accessible registers
enum class register_address : std::uint8_t
{
    // each acceleration measurement is 2 bytes of data
    accelerometer_measurements_x_high = 0x3B,
    accelerometer_measurements_x_low = 0x3C,
    accelerometer_measurements_y_high = 0x3D,
    accelerometer_measurements_y_low = 0x3E,
    accelerometer_measurements_z_high = 0x3F,
    accelerometer_measurements_z_low = 0x40,

    power_management_1 = 0x6B,
    who_am_i = 0x75,
};
static_assert(sizeof(register_address) == I2C_MEMADD_SIZE_8BIT,
              "the size of the device's register addresses must match the "
              "size expected by the stm32 hal. NOTE: the hal supports only 8- "
              "or 16-bit address sizes");

// all device registers have reset value 0, except these registers:
namespace register_reset_values
{
static constexpr auto who_am_i = register_value_type{ 0x68 };
// technically, this value indicates a default setting. i think by default,
// this sets the sleep bit to 1, and everything else in this register is 0. so,
// instead of using this constant, i think it would be more practical to set
// the default value of this register in the driver class's configuration
static constexpr auto power_management_1 = register_value_type{ 0x40 };
};

enum class power_mode
{
    normal,
    low,
    cycle,
};

enum class wake_frequency
{
    _1_25_hz,
    _5_hz,
    _20_hz,
    _40_hz,
};

enum class clock_source : std::uint8_t
{
    internal = 0,
    x_axis_gyroscope = 1,
    y_axis_gyroscope = 2,
    z_axis_gyroscope = 3,
    // TODO: for now, idk what these external clock sources mean, so i dont
    // support them
    //
    // external_32_768_khz = 4,
    // external_19_2_mhz = 5,
    // NOTE: this means something special
    stop = 7,
};

struct acceleration_data_raw
{
    std::uint16_t x;
    std::uint16_t y;
    std::uint16_t z;
};

// TODO: figure out how we want to abstract the idea of using a HAL (template
// param ?)
// TODO: figure out how we want to return errors when something went wrong with
// communication or with the HAL
// TODO: somehow allow the user to set timeout delay for all communication. if
// we do it at a class-level, then we wont have to specify a timeout value
// every time we want to call something
class mpu6050
{
  public:
    struct config
    {
    };

  public:
    // NOTE: the device begins in low power mode after reset. so, to enable its
    // usual operation, set its power mode to 'normal' using this class
    mpu6050(I2C_HandleTypeDef *i2c_handle, i2c_device_address i2c_address)
        : m_i2c_handle{ i2c_handle }, m_i2c_address{ i2c_address },
          m_hal_i2c_address{ static_cast<std::uint16_t>(
              std::to_underlying(m_i2c_address) << 0x1) }
    {
    }

    auto
    read_register(register_address address)
        -> std::expected<register_value_type, HAL_StatusTypeDef>
    {
        auto reg = register_value_type{};
        const auto status = HAL_I2C_Mem_Read(
            m_i2c_handle, m_hal_i2c_address, std::to_underlying(address),
            sizeof(register_address), &reg, 1, HAL_MAX_DELAY);
        if (status == HAL_OK)
        {
            return reg;
        }
        else
        {
            return std::unexpected(status);
        }
    }

    // read a contiguous group of register values, from address to (address +
    // N)
    // returns an array of values of registers whos address correspond to
    // [address, address + 1, address + 2, ..., address + N - 1]
    template <std::size_t N>
    auto
    read_registers(register_address address)
        -> std::expected<std::array<register_value_type, N>, HAL_StatusTypeDef>
    {
        auto reg = std::array<register_value_type, N>{};
        const auto status = HAL_I2C_Mem_Read(
            m_i2c_handle, m_hal_i2c_address, std::to_underlying(address),
            sizeof(register_address), reg.data(), reg.size(), HAL_MAX_DELAY);

        if (status == HAL_OK)
        {
            return reg;
        }
        else
        {
            return std::unexpected(status);
        }
    }

    auto
    write_register(register_address address, std::uint8_t reg)
    {
        const auto status = HAL_I2C_Mem_Write(
            m_i2c_handle, m_hal_i2c_address, std::to_underlying(address),
            sizeof(register_address), &reg, 1, HAL_MAX_DELAY);
        return status;
    }

    // sets the bits in the register according to the bits in the given value.
    // only the bits set in the mask are modified
    // NOTE: this means we assume (value & ~mask) == 0, ie value has only bits
    // set if the corresponding bits are set in the mask
    auto
    read_modify_write_register(register_address address,
                               std::uint8_t value,
                               std::uint8_t mask)
    {
        auto reg = read_register(address);
        if (!reg.has_value())
        {
            return reg.error();
        }
        *reg = static_cast<std::uint8_t>(((*reg) & ~mask) | value);
        return write_register(address, *reg);
    }

    // check if we can communicate with the device on the bus. this is useful
    // to check if the mcu can detect the device on the i2c bus during project
    // development
    // returns true if we can ping the device. false if there was a timeout
    // (which usually indicates the device is not connected properly, or there
    // was some hardware configuration error). otherwise returns unexpected
    // error indicating the hal error that occurred
    // TODO: allow the user to specify n-trials and timeout parameters
    // TODO: create a new type to represent the errors that can occur in this
    // function instead of using hal_statustypedef
    auto
    is_present() -> std::expected<bool, HAL_StatusTypeDef>
    {
        const auto status
            = HAL_I2C_IsDeviceReady(m_i2c_handle, m_hal_i2c_address, 5, 1'000);
        if (status == HAL_OK)
        {
            return true;
        }
        else
        {
            const auto i2c_status = HAL_I2C_GetError(m_i2c_handle);
            if (i2c_status == HAL_I2C_ERROR_AF)
            {
                // the hal did not recieve an ack from any device on the bus
                // using the device's address, so it must not be present
                return false;
            }
            else
            {
                // some other error occurred, which doesnt indicate if the
                // device is present or not, ie perhaps a timeout occurred
                return std::unexpected(status);
            }
        }
    }

    // TODO: i suspect there is a problem setting the power mode out of sleep
    // mode, since i cant seem to read any data. there might be a problem with the read-modify-write command
    auto
    set_power_mode(power_mode mode)
    {
        auto bits = std::uint8_t{ 0 };
        if (mode == power_mode::normal)
        {
            // disable both cycle and sleep bits
            bits |= 0b00 << 5;
        }
        else if (mode == power_mode::low)
        {
            bits |= 0b10 << 5;
        }
        else if (mode == power_mode::cycle)
        {
            // NOTE: you must configure the wakeup rate used in cycle mode by a
            // separate function call
            bits |= 0b01 << 5;
        }
        else
        {
            // TODO: is this good practice ? can the compiler instead tell us
            // if we exhausted the enum options ?
            std::unreachable();
        }

        return read_modify_write_register(register_address::power_management_1,
                                          bits, 0b11 << 5);

        // const auto status = HAL_I2C_Mem_Write(
        //     m_i2c_handle, m_hal_i2c_address,
        //     std::to_underlying(register_address::power_management_1),
        //     sizeof(register_address), &bits, 1, HAL_MAX_DELAY);
        // return status;
    }

    auto
    set_wake_frequency([[maybe_unused]] wake_frequency freq)
    {
    }

    auto
    reset()
    {
    }

    auto
    set_clock_source(clock_source source)
    {
        auto reg = std::to_underlying(source);

        const auto status = HAL_I2C_Mem_Read(
            m_i2c_handle, m_hal_i2c_address,
            std::to_underlying(register_address::power_management_1),
            sizeof(register_address), &reg, 1, HAL_MAX_DELAY);

        return status;
    }

    auto
    read_acceleration_data_raw()
        -> std::expected<acceleration_data_raw, HAL_StatusTypeDef>
    {
        constexpr auto N = sizeof(acceleration_data_raw::x)
                           + sizeof(acceleration_data_raw::y)
                           + sizeof(acceleration_data_raw::z);
        static_assert(N == 6,
                      "expected 6 bytes of data to form the raw accel. data");
        // all accelerometer measurements occupy a contiguous block of
        // registers
        const auto register_buffer = read_registers<N>(
            register_address::accelerometer_measurements_x_high);
        if (!register_buffer.has_value())
        {
            return std::unexpected(register_buffer.error());
        }

        const auto &data = *register_buffer;

        const auto combine_2_bytes = [](const auto high, const auto low)
        { return static_cast<std::uint16_t>((high << 8) | low); };

        return acceleration_data_raw{
            .x = combine_2_bytes(data[0], data[1]),
            .y = combine_2_bytes(data[2], data[3]),
            .z = combine_2_bytes(data[4], data[5]),
        };
    }

  private:
    I2C_HandleTypeDef *m_i2c_handle;
    i2c_device_address m_i2c_address;
    // the hal requires the device's i2c address to be left shifted by 1 when
    // passed to hal functions. this member stores that shifted value so we
    // dont have to keep shifting the address at every hal function call site
    std::uint16_t m_hal_i2c_address;
};  // class mpu6050

};  // namespace mpu6050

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

auto huart2 = UART_HandleTypeDef{};
auto delay_value = std::uint32_t{ 1'000 };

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
    if (MX_USART2_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
    if (i2c1_init() != HAL_OK)
    {
        Error_Handler();
    }

    auto device
        = mpu6050::mpu6050{ &hi2c, mpu6050::i2c_device_address::ad0_low };

    const auto status = device.set_power_mode(mpu6050::power_mode::normal);
    if (status != HAL_OK)
    {
        Error_Handler();
    }

#if 1
    const auto is_present = device.is_present();
    if ((!is_present.has_value()) || !(*is_present))
    {
        Error_Handler();
    }

    // (!A) or (A and B)
#endif
#if 0
    // simple test that we can connect to the device correctly
    auto who_am_i_register = std::uint8_t{ 0x12 };

    // initial small delay just to see if it helps the i2c bus
    HAL_Delay(1000);

    // we will try a bunch of times then give up
    for (auto i = 0; i < 20; i++)
    {
        // wait for i2c to be ready
        while (HAL_I2C_GetState(&hi2c) != HAL_I2C_STATE_READY)
        {
        }

        // NOTE: the leftshift by 1 here is required to use the stm32 hal
        // interface. all i2c addresses passed to hal functions should have
        // this shift
        const auto status = HAL_I2C_Mem_Read(
            &hi2c,
            std::to_underlying(mpu6050::i2c_device_address::ad0_low) << 0x1,
            std::to_underlying(mpu6050::register_address::who_am_i),
            sizeof(mpu6050::register_address), &who_am_i_register, 1,
            HAL_MAX_DELAY);
        if (HAL_I2C_GetError(&hi2c) == HAL_I2C_ERROR_AF)
        {
            // try again until we dont get this specific error
            continue;
        }

        // some other unrecoverable error occured
        if (status != HAL_OK)
        {
            delay_value = 2000;
        }
        break;
    }

    if (who_am_i_register != mpu6050::register_reset_values::who_am_i)
    {
        delay_value = 100;
    }
#endif

    while (1)
    {
#if 0
        // check if the pin is pulled low or high, and decide if the led
        // should blink fast or slow based on that
        std::uint32_t delay_value
            = (HAL_GPIO_ReadPin(Input_GPIO_Port, Input_Pin) == GPIO_PIN_RESET)
                  ? 1000
                  : 100;
#endif
        const auto data = device.read_acceleration_data_raw();
        if (!data.has_value())
        {
            delay_value = 500;
        }
        else
        {
            const auto msg = "acceleration (raw) [x,y,z]=["
                             + std::to_string(data->x) + ", "
                             + std::to_string(data->y) + ", "
                             + std::to_string(data->z) + "]\n\r";
            // we must wait to send a transmission until uart is ready
            if (HAL_UART_GetState(&huart2) == HAL_UART_STATE_READY)
            {
                if (HAL_UART_Transmit_DMA(
                        &huart2, (std::uint8_t *)msg.data(),
                        static_cast<std::uint16_t>(msg.size()))
                    != HAL_OK)
                {
                    Error_Handler();
                }
            }
        }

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
assert_failed(std::uint8_t *file, std::uint32_t line)
{
    /* User can add his own implementation to report the file name and line
       number, ex: printf("Wrong parameters value: file %s on line %d\r\n",
       file, line) */
}
#endif /* USE_FULL_ASSERT */
