#pragma once

#include <array>
#include <concepts>
#include <cstdint>
#include <expected>
#include <span>
#include <stdexcept>

#include "regi/regi.hpp"

auto foo(void) -> int;

// TODO: should i mark most functions (with return values) as [[no_discard]] ?
namespace mpu6050
{

// represents the value of a single register inside the mpu6050
using register_value_type = std::uint8_t;

enum class error_code : std::uint8_t
{
    error = 0,
    timeout = 1,
    // TODO: add more error codes for all error conditions that can result from
    // using this driver
};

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
    self_test_x = 0x0D,
    self_test_y = 0x0E,
    self_test_z = 0x0F,
    self_test_a = 0x10,

    sample_rate_divider = 0x19,

    gyroscope_configuration = 0x1B,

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
#if 0
static_assert(sizeof(register_address) == I2C_MEMADD_SIZE_8BIT,
              "the size of the device's register addresses must match the "
              "size expected by the stm32 hal. NOTE: the hal supports only 8- "
              "or 16-bit address sizes");
#endif

// all device registers have reset value 0, except these registers:
namespace register_reset_values
{
static constexpr auto who_am_i = register_value_type{ 0x68 };
// technically, this value indicates a default setting. i think by default,
// this sets the sleep bit to 1, and everything else in this register is 0. so,
// instead of using this constant, i think it would be more practical to set
// the default value of this register in the driver class's configuration
static constexpr auto power_management_1 = register_value_type{ 0x40 };
};  // namespace register_reset_values

enum class sample_rate_divider : std::uint8_t
{
    // the device's sample rate is determined by dividing the gyro's output
    // rate by this register's value (as an unsigned integer):
    // sample_rate = gyro_output_rate / (1 + sample_rate_divider)
    // NOTE: this register can take on any uint8_t value
};

enum class digital_low_pass_filter_mode : std::uint8_t
{
    accelerometer_bandwidth_260_hz = 0,
    accelerometer_bandwidth_184_hz = 0,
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

enum class gyroscope_full_scale_range : std::uint8_t
{
    pm_250_deg_per_sec = 0,
    pm_500_deg_per_sec,
    pm_1000_deg_per_sec,
    pm_2000_deg_per_sec,
};

struct acceleration_data_raw
{
    std::uint16_t x;
    std::uint16_t y;
    std::uint16_t z;
};

namespace concepts
{

// TODO: this could be a generic/non-i2c bus concept if we remove the i2c
// device address. in a concrete bus class, we could store the i2c address as a
// static member and use it in the read/write implmentations, thereby freeing
// us from having to mess with an extra i2c addr paramter
template <typename T>
concept i2c_bus = requires(T t,
                           i2c_device_address da,
                           register_address ra,
                           std::span<register_value_type> data,
                           std::span<const register_value_type> cdata) {
    { t.read(da, ra, data) } -> std::same_as<std::expected<void, error_code>>;
    {
        t.write(da, ra, cdata)
    } -> std::same_as<std::expected<void, error_code>>;

    // TODO: idea: if we want to allow async calls, we should further constrain
    // the bus to have a read_async() fn, or something like that, then provide
    // class methods to use the async version of the bus. but maybe there is a
    // better design method for adding that functionality
};

};  // namespace concepts

// helpful functions that dont really belong to any class
namespace utility
{

auto concatenate_bytes(const std::uint8_t high, const std::uint8_t low)
    -> std::uint16_t;

};

// TODO: figure out how we want to abstract the idea of using a HAL (template
// param ?)
// TODO: figure out how we want to return errors when something went wrong with
// communication or with the HAL
// TODO: somehow allow the user to set timeout delay for all communication. if
// we do it at a class-level, then we wont have to specify a timeout value
// every time we want to call something
// template <i2c_bu
template <concepts::i2c_bus Bus> class mpu6050
{
  public:
    struct config
    {
    };

  public:
    // NOTE: the device begins in low power mode after reset. so, to enable its
    // usual operation, set its power mode to 'normal' using this class
    mpu6050(i2c_device_address i2c_address) : m_i2c_address{ i2c_address }
    {
    }

    // TODO: for now, this function performs the self-test for all 3 axes of
    // both the gyro and accelerometer. in future, provide an interface to test
    // a subset of axes on either the gyro or accel. this way, we can
    // accommodate users who dont need to test all axes for their application
    // (but that is unusual, so i only support the full test for now)
    // TODO: actually implement this (it is complex)
    //
#if 0
    auto
    perform_self_test()
    {
    }
#endif

#if 0
    // TODO: make a test that checks read-modify-write works properly
    auto
    set_sample_rate_divider(sample_rate_divider divider_value)
        -> std::expected<void, error_code>
    {
        return read_modify_write_register(
            register_address::sample_rate_divider, divider_value, 0b1111'1111);
    }

    auto
    set_digital_low_pass_filter_mode(sample_rate_divider divider_value)
        -> std::expected<void, error_code>
    {
        return read_modify_write_register(
            register_address::sample_rate_divider, divider_value, 0b1111'1111);
    }
#endif

    // NOTE: testing if the device is present can probably be implemented just
    // using the read functionality of the bus concept. or we could add a
    // constriant to that concept that requires it to have an is_present
    // function
#if 0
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
#endif

    // TODO: i suspect there is a problem setting the power mode out of sleep
    // mode, since i cant seem to read any data. there might be a problem with
    // the read-modify-write command
    auto
    set_power_mode(power_mode mode) -> std::expected<void, error_code>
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
            return std::unexpected(error_code::error);
        }

        return read_modify_write_register(register_address::power_management_1,
                                          bits, 0b11 << 5);

        // const auto status = HAL_I2C_Mem_Write(
        //     m_i2c_handle, m_hal_i2c_address,
        //     std::to_underlying(register_address::power_management_1),
        //     sizeof(register_address), &bits, 1, HAL_MAX_DELAY);
        // return status;
    }

#if 0
    auto
    set_wake_frequency(wake_frequency freq)
    {
    }

    auto
    reset()
    {
    }
#endif

#if 0
    auto
    set_clock_source(clock_source source) -> std::expected<void, error_code>
    {
        auto reg = std::to_underlying(source);

        return status;
    }
#endif

    auto
    set_gyroscope_full_scale_range(gyroscope_full_scale_range range)
        -> std::expected<void, error_code>
    {
        // using fs_sel = regi::bit_range<std::uint8_t, 4, 3>;
        // using gyroscope_configuration_register
        //     = regi::register_description<std::uint8_t, 0x1Bu, fs_sel>;
        //
        // auto R = gyroscope_configuration_register{};
        // auto value = regi::read(R);
        // fs_sel::set(value, 0b11);
        // regi::write(R, value);

        return read_modify_write_register(
            register_address::gyroscope_configuration, range, 0b0001'1000);
    }

    // TODO: for now, we always read all 3 axes when calling this fn.
    // performing a 'burst read' like this is preferred, since it guarantees
    // all 3 axes' data was sampled at the same time (see datasheet). but the
    // user might only be interested in a subset of axes. so, we should add
    // functionality to select which axes to read so their code is more
    // efficient. for now, this is a sensible default
    auto
    read_acceleration_raw() -> std::expected<acceleration_data_raw, error_code>
    {
        constexpr auto N = sizeof(acceleration_data_raw::x)
                           + sizeof(acceleration_data_raw::y)
                           + sizeof(acceleration_data_raw::z);
        static_assert(N == 6, "the device requires 6 bytes of data to form "
                              "the raw acceleration data (see datasheet)");
        // all accelerometer measurements occupy a contiguous block of
        // registers
        auto data_raw = std::array<register_value_type, N>{};
        const auto status = read_registers(
            register_address::accelerometer_measurements_x_high, data_raw);
        if (!status.has_value())
        {
            return std::unexpected(status.error());
        }

        return acceleration_data_raw{
            .x = utility::concatenate_bytes(data_raw[0], data_raw[1]),
            .y = utility::concatenate_bytes(data_raw[2], data_raw[3]),
            .z = utility::concatenate_bytes(data_raw[4], data_raw[5]),
        };
    }

  private:
    // TODO: perhaps we could provide a templated version that returns a fixed
    // size std::array. the templated version could only be used if we know the
    // size of data at compile time, which we probably will since we are the
    // driver, and the driver defines how many device registers it will read
    // TODO: is there ANY way we can make this return a fixed size array ? i
    // think that would be safe right ? as long as we know the size at compile
    // time (which we would, since we are the driver). actually, perhaps we
    // should make that a requirement of the bus concept ? idk tho...
    auto
    read_registers(register_address address, std::span<std::uint8_t> data)
        -> std::expected<void, error_code>
    {
        return m_i2c_bus.read(m_i2c_address, address, data);
#if 0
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
#endif
    }

    auto
    write_registers(register_address address,
                    std::span<const std::uint8_t> data)
        -> std::expected<void, error_code>
    {
        return m_i2c_bus.write(m_i2c_address, address, data);
#if 0
        const auto status = HAL_I2C_Mem_Write(
            m_i2c_handle, m_hal_i2c_address, std::to_underlying(address),
            sizeof(register_address), &reg, 1, HAL_MAX_DELAY);
        return status;
#endif
    }

    // sets the bits in the register according to the bits in the given value.
    // only the bits set in the mask are modified
    // NOTE: this means we assume (value & ~mask) == 0, ie value has only bits
    // set if the corresponding bits are set in the mask
    auto
    read_modify_write_register(register_address address,
                               std::uint8_t value,
                               std::uint8_t mask)
        -> std::expected<void, error_code>
    {
        auto data = std::uint8_t{};
        const auto status = this->read_registers(
            address, std::span<std::uint8_t>{ &data, 1 });
        if (!status.has_value())
        {
            return std::unexpected(status.error());
        }

        data = static_cast<std::uint8_t>(((data) & ~mask) | value);
        return this->write_registers(
            address, std::span<const std::uint8_t>{ &data, 1 });
    }

  private:
    Bus m_i2c_bus;
    i2c_device_address m_i2c_address;
#if 0
    I2C_HandleTypeDef *m_i2c_handle;
    // the hal requires the device's i2c address to be left shifted by 1 when
    // passed to hal functions. this member stores that shifted value so we
    // dont have to keep shifting the address at every hal function call site
    std::uint16_t m_hal_i2c_address;
#endif
};  // class mpu6050

};  // namespace mpu6050
