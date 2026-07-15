#include "mpu6050.hpp"

#include "mock_i2c_bus.hpp"
#include "mock_mpu6050_registers.hpp"

#include <gtest/gtest.h>

// TODO: i did not implement all the tests in this file yet; it is just mostly
// a copy of the set_power_mode tests rn

// gtest fixture. always reset the static registers of the test bus class
// before running any tests
class set_gyroscope_full_scale_range : public testing::Test
{
  protected:
    set_gyroscope_full_scale_range()
    {
        mock_i2c_bus::registers.reset();
    }
};

TEST_F(set_gyroscope_full_scale_range, normal)
{
    auto device = mpu6050::mpu6050<mock_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_gyroscope_full_scale_range(
        mpu6050::gyroscope_full_scale_range::pm_250_deg_per_sec);
    const auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

TEST_F(set_gyroscope_full_scale_range, low)
{
    auto device = mpu6050::mpu6050<mock_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::low);
    const auto expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

TEST_F(set_gyroscope_full_scale_range, cycle)
{
    auto device = mpu6050::mpu6050<mock_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    const auto status = device.set_power_mode(mpu6050::power_mode::cycle);
    const auto expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}

// TODO: make another test like this one that tests in various orders
TEST_F(set_gyroscope_full_scale_range, each_in_order)
{
    auto device = mpu6050::mpu6050<mock_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };

    auto status = device.set_power_mode(mpu6050::power_mode::normal);
    auto expected_value = mpu6050::register_value_type{ 0b0000'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::low);
    expected_value = mpu6050::register_value_type{ 0b0100'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);

    status = device.set_power_mode(mpu6050::power_mode::cycle);
    expected_value = mpu6050::register_value_type{ 0b0010'0000 };

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(expected_value,
              mock_i2c_bus::registers
                  [mpu6050::register_address::power_management_1]);
}
