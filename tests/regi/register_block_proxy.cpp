#include <cstdint>
#include <gtest/gtest.h>

#include "regi/regi.hpp"

#include "null_bus.hpp"

TEST(register_block_proxy, can_assign_to_single_bit_range)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using R = regi::register_description<"R", std::uint8_t, 0x5u, X>;

    using bus = null_bus<R::storage_type, int>;
    using B = regi::register_block<bus, R>;

    using request_type = regi::read_request<B, "X">;
    using proxy_type = regi::register_block_proxy<request_type>;

    auto proxy = proxy_type{};
    proxy["X"_i] = 0b101;

    // notice X's value appears in R shifted 1 bit to the left, due to how X's
    // range is defined
    ASSERT_EQ(proxy["X"_i], 0b101);
    ASSERT_EQ(proxy["R"_i], 0b0000'1010);
}

TEST(register_block_proxy, can_assign_to_single_register)
{
    using namespace regi::literals;

    using R = regi::register_description<"R", std::uint8_t, 0x5u>;

    using bus = null_bus<R::storage_type, int>;
    using B = regi::register_block<bus, R>;
    static constexpr auto block = B{};

    constexpr auto request = block("R"_i = 0b0110'1001);

    static_assert(request["R"_i] == 0b0110'1001);
}

TEST(register_block_proxy,
     can_assign_to_multiple_bit_ranges_in_single_register)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using Y = regi::bit_range<"Y", std::uint8_t, 6, 4>;
    using R = regi::register_description<"R", std::uint8_t, 0x5u, X, Y>;

    using bus = null_bus<R::storage_type, int>;
    using B = regi::register_block<bus, R>;

    using request_type = regi::read_request<B, "Y", "X">;
    using proxy_type = regi::register_block_proxy<request_type>;

    auto proxy = proxy_type{};
    proxy["Y"_i] = 0b111;
    proxy["X"_i] = 0b101;

    // notice X's value appears in R shifted 1 bit to the left, due to how X's
    // range is defined
    ASSERT_EQ(proxy["X"_i], 0b101);
    ASSERT_EQ(proxy["Y"_i], 0b111);
    ASSERT_EQ(proxy["R"_i], 0b0111'1010);
}

TEST(register_block_proxy,
     can_assign_to_multiple_bit_ranges_in_multiple_registers)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using Y = regi::bit_range<"Y", std::uint8_t, 6, 4>;
    using W = regi::bit_range<"W", std::uint8_t, 5, 2>;
    using Z = regi::bit_range<"Z", std::uint8_t, 7>;
    using R1 = regi::register_description<"R1", std::uint8_t, 0x5u, X, Y>;
    using R2 = regi::register_description<"R2", std::uint8_t, 0x5u, Z, W>;

    using bus = null_bus<std::uint8_t, int>;
    using B = regi::register_block<bus, R1, R2>;

    using request_type = regi::read_request<B, "Y", "W", "X", "Z">;
    using proxy_type = regi::register_block_proxy<request_type>;

    auto proxy = proxy_type{};
    proxy["Z"_i] = 0b1;
    proxy["Y"_i] = 0b111;
    proxy["X"_i] = 0b101;
    proxy["W"_i] = 0b1011;

    // notice X's value appears in R shifted 1 bit to the left, due to how X's
    // range is defined
    ASSERT_EQ(proxy["X"_i], 0b101);
    ASSERT_EQ(proxy["Y"_i], 0b111);
    ASSERT_EQ(proxy["W"_i], 0b1011);
    ASSERT_EQ(proxy["Z"_i], 0b1);
    ASSERT_EQ(proxy["R1"_i], 0b0111'1010);
    ASSERT_EQ(proxy["R2"_i], 0b1010'1100);
}

TEST(register_block_proxy, supports_scoped_enum_as_bit_range_storage_type)
{
    using namespace regi::literals;

    enum struct E : std::uint8_t
    {
        zeroth = 0x0,
        first,
        second,
        third,
        fourth
    };

    using X = regi::bit_range<"X", E, 3, 1>;
    using R = regi::register_description<"R", std::uint8_t, 0x5u, X>;

    using bus = null_bus<R::storage_type, int>;
    using B = regi::register_block<bus, R>;

    static constexpr auto block = B{};
    constexpr auto proxy = block("X"_i = E::third);

    static_assert(proxy["X"_i] == E::third);
    static_assert(proxy["R"_i] == 0b0000'0110);
}
