#include "mpu6050.hpp"

#include "simulated_i2c_bus.hpp"
#include "simulated_mpu6050_registers.hpp"

#include <gtest/gtest.h>

// gtest fixture. always reset the static registers of the test bus class
// before running any tests
class set_power_mode : public testing::Test
{
  protected:
    set_power_mode() { g_simulated_registers.reset(); }
};

TEST_F(set_power_mode, normal)
{
    auto device = mpu6050::mpu6050<simulated_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::normal);
    const auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);
}

TEST_F(set_power_mode, low)
{
    auto device = mpu6050::mpu6050<simulated_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::low);
    const auto expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);
}

TEST_F(set_power_mode, cycle)
{
    auto device = mpu6050::mpu6050<simulated_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::cycle);
    const auto expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);
}

// TODO: make another test like this one that tests in various orders
TEST_F(set_power_mode, each_in_order)
{
    auto device = mpu6050::mpu6050<simulated_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    auto status = device.set_power_mode(mpu6050::power_mode::normal);
    auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::low);
    expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::cycle);
    expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    EXPECT_EQ(status, mpu6050::status_code::ok);
    EXPECT_EQ(
        expected_value,
        g_simulated_registers[mpu6050::register_address::power_management_1]);
}

