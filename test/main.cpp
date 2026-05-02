#include "mpu6050.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <print>
#include <span>

#include <gtest/gtest.h>
#include <utility>

// TODO: the current big bug is the fact the device driver class makes a copy
// of the test bus, so any actions on the coyp by the driver are NOT reflected
// in the test code's test bus. idk what the best path forward is...

struct test_mpu6050_registers
{
    test_mpu6050_registers() { this->reset(); }

    auto
    reset() -> void
    {
        std::ranges::fill(registers, 0);
        // ensure the registers start in the expected state
        registers[std::to_underlying(mpu6050::register_address::who_am_i)]
            = mpu6050::register_reset_values::who_am_i;

        registers[std::to_underlying(
            mpu6050::register_address::power_management_1)]
            = mpu6050::register_reset_values::power_management_1;
    }

    auto
    begin()
    {
        return registers.begin();
    }

    auto
    operator[](mpu6050::register_address address)
    {
        return registers[std::to_underlying(address)];
    }

    // one entry for each internal register in the device +1 since the last
    // register has address 117
    std::array<mpu6050::register_value_type, 117 + 1> registers;
};

struct test_i2c_bus
{
    auto
    read([[maybe_unused]] mpu6050::i2c_device_address d_addr,
         mpu6050::register_address r_addr,
         std::span<mpu6050::register_value_type> data)
    {
        auto first = std::begin(registers) + std::to_underlying(r_addr);
        auto last
            = std::begin(registers) + std::to_underlying(r_addr) + data.size();
        std::copy(first, last, std::begin(data));
        return mpu6050::status_code::ok;
    }

    auto
    write([[maybe_unused]] mpu6050::i2c_device_address d_addr,
          mpu6050::register_address r_addr,
          std::span<const mpu6050::register_value_type> data)
    {
        std::ranges::copy(data, std::begin(registers)
                                    + static_cast<std::size_t>(r_addr));
        return mpu6050::status_code::ok;
    }

    static test_mpu6050_registers registers;
};
auto test_i2c_bus::registers = test_mpu6050_registers{};

// gtest fixture. always reset the static registers of the test bus class
// before running any tests
class MPU6050Test : public testing::Test
{
  protected:
    MPU6050Test() { test_i2c_bus::registers.reset(); }
};

TEST_F(MPU6050Test, set_power_mode_normal)
{
    auto device = mpu6050::mpu6050<test_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::normal);
    const auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

TEST_F(MPU6050Test, set_power_mode_low)
{
    auto device = mpu6050::mpu6050<test_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::low);
    const auto expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

TEST_F(MPU6050Test, set_power_mode_cycle)
{
    auto device = mpu6050::mpu6050<test_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::cycle);
    const auto expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

// TODO: make another test like this one that tests in various orders
TEST_F(MPU6050Test, set_power_mode_each_in_order)
{
    auto device = mpu6050::mpu6050<test_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    auto status = device.set_power_mode(mpu6050::power_mode::normal);
    auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::low);
    expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::cycle);
    expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(expected_value,
              test_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}
