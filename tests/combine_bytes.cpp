#include "mpu6050.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <limits>

TEST(combine_bytes_test, basic)
{
    auto expected = std::uint16_t{ 0 };
    // NOTE: this tests every possible input of two 8-bit values. notice the
    // for-loop limits are selected carefully; each loop variable is bigger
    // than a u8 so that we can detect when that value has reached the u8 max
    // value
    for (auto high = std::uint16_t{ 0 };
         high <= std::numeric_limits<std::uint8_t>::max(); high++)
    {
        for (auto low = std::uint16_t{ 0 };
             low <= std::numeric_limits<std::uint8_t>::max(); low++)
        {
            const auto actual = mpu6050::utility::concatenate_bytes(
                static_cast<std::uint8_t>(high),
                static_cast<std::uint8_t>(low));
            ASSERT_EQ(actual, expected);

            expected++;
        }
    }
}
