#include <cstdint>
#include <gtest/gtest.h>

#include "regi/regi.hpp"

#include "mock_bus.hpp"

TEST(write, single_bit_range_in_single_register)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using R = regi::register_description<"R", std::uint8_t, 0x5u, X>;

    using bus = mock_bus<R::storage_type, int, 11>;
    using B = regi::register_block<bus, R>;
    static constexpr auto block = B{};

    constexpr auto request = block("X"_i = 0b101);

    const auto result = regi::write(request);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(bus::data[R::address], 0b1010);
}

TEST(write, multiple_bit_ranges_in_multiple_registers)
{
    using namespace regi::literals;

    using W = regi::bit_range<"W", std::uint8_t, 9, 7>;
    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using Y = regi::bit_range<"Y", std::uint8_t, 15, 10>;
    using Z = regi::bit_range<"Z", std::uint8_t, 4, 0>;
    using R1 = regi::register_description<"R1", std::uint16_t, 0x5u, W, X>;
    using R2 = regi::register_description<"R2", std::uint16_t, 0x7u, Z, Y>;
    using R3 = regi::register_description<"R3", std::uint16_t, 0x2u>;

    using bus = mock_bus<R1::storage_type, int, 11>;
    using B = regi::register_block<bus, R1, R2, R3>;
    static constexpr auto block = B{};

    constexpr auto request
        = block("X"_i = 0b101, "W"_i = 0b111, "Y"_i = 0b110101,
                "Z"_i = 0b10011, "R3"_i = 0xDEAD);

    const auto result = regi::write(request);
    ASSERT_TRUE(result.has_value());

    ASSERT_EQ(bus::data[R1::address], 0x03'8A);
    ASSERT_EQ(bus::data[R2::address], 0xD4'13);
    ASSERT_EQ(bus::data[R3::address], 0xDE'AD);
}

// TODO: test with enum storage type
TEST(write, multiple_bit_ranges_with_enum_storage_type_in_multiple_registers)
{
    using namespace regi::literals;

    enum struct E : std::uint8_t
    {
        red = 0x0,
        orange,
        yellow,
        green,
        blue,
        indigo,
        violet
    };

    using W = regi::bit_range<"W", std::uint8_t, 9, 7>;
    using X = regi::bit_range<"X", E, 3, 1>;
    using Y = regi::bit_range<"Y", std::uint8_t, 15, 10>;
    using Z = regi::bit_range<"Z", E, 4, 2>;
    using R1 = regi::register_description<"R1", std::uint16_t, 0x5u, W, X>;
    using R2 = regi::register_description<"R2", std::uint16_t, 0x7u, Z, Y>;
    using R3 = regi::register_description<"R3", std::uint16_t, 0x2u>;

    using bus = mock_bus<R1::storage_type, int, 11>;
    using B = regi::register_block<bus, R1, R2, R3>;
    static constexpr auto block = B{};

    constexpr auto request
        = block("X"_i = E::violet, "W"_i = 0b111, "Y"_i = 0b110101,
                "Z"_i = E::blue, "R3"_i = 0xDEAD);

    const auto result = regi::write(request);
    ASSERT_TRUE(result.has_value());

    ASSERT_EQ(bus::data[R1::address], 0x03'8C);
    ASSERT_EQ(bus::data[R2::address], 0xD4'10);
    ASSERT_EQ(bus::data[R3::address], 0xDE'AD);
}
