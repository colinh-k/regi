#include "mpu6050.hpp"

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <utility>

// equivalent test cases, which shows why this macro is useful:
// MAKE_TEST_BYTES(1100'0101, 0011'1010)
// { 0b1100'0101, 0b0011'1010, 0b1100'0101'0011'1010 }
#define MAKE_TEST_BYTES(high, low) { 0b##high, 0b##low, 0b##high##low }

TEST(combine_bytes_test, basic)
{
    constexpr auto N = 5;
    constexpr auto bytes
        = std::array<std::tuple<std::uint8_t, std::uint8_t, std::uint16_t>, N>{
              {
                  MAKE_TEST_BYTES(1100'0101, 0011'1010),
                  MAKE_TEST_BYTES(1111'1111, 1111'1111),
                  MAKE_TEST_BYTES(1011'1011, 1111'1111),
                  MAKE_TEST_BYTES(0110'1111, 0011'1111),
                  MAKE_TEST_BYTES(0000'0000, 0000'0000),
              }
          };

    for (const auto &[high, low, expected] : bytes)
    {
        const auto actual = mpu6050::utility::concatenate_bytes(high, low);
        EXPECT_EQ(actual, expected);
    }
}
