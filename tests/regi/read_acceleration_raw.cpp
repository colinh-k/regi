#include "mpu6050.hpp"

#include "mock_i2c_bus.hpp"
#include "mock_mpu6050_registers.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <utility>

// gtest fixture. always reset the static registers of the test bus class
// before running any tests
class read_acceleration_raw : public testing::Test
{
  protected:
    read_acceleration_raw()
    {
        mock_i2c_bus::registers.reset();
    }
};

TEST_F(read_acceleration_raw, simple)
{
    // initialize the data registers with some test data
    // layout: [highx, lowx, highy, lowy, highz, lowz]
    const auto expected
        = std::array<std::uint16_t, 6>{ 0x67, 0x68, 0x69, 0x70, 0x71, 0x72 };
    static_assert(expected.size() == 6,
                  "oops; you should probably initialize all 6 accel. "
                  "registers (no more, no less)");
    // the accel data registers are contiguous starting at x-high byte
    std::ranges::copy(
        expected,
        std::next(std::begin(mock_i2c_bus::registers),
                  std::to_underlying(mpu6050::register_address::
                                         accelerometer_measurements_x_high)));

    auto device = mpu6050::mpu6050<mock_i2c_bus>{
        mpu6050::i2c_device_address::ad0_low
    };
    const auto actual = device.read_acceleration_raw();

    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(actual->x, 0x67'68);
    ASSERT_EQ(actual->y, 0x69'70);
    ASSERT_EQ(actual->z, 0x71'72);
}
