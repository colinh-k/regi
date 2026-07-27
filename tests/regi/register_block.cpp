#include "regi/read_request.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

#include "null_bus.hpp"

// TODO: more often than not, specifying two regiseters with the same address
// is a programmer error; should we throw an error (static assert in register
// block) when a block detects it contains two registers with the same address
// ? the user might intentially do this tho, so we should provide a way to
// disable that behavior, but the default should be error

TEST(register_block, find_bit_range_by_label)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint8_t, 9u, A, B>;
    using bus = null_bus<std::uint8_t, int>;
    using RB = regi::register_block<bus, R>;

    using RB_A = RB::find_bit_range_by_label<"A">;
    static_assert(std::is_same_v<RB_A, A>);

    using RB_B = RB::find_bit_range_by_label<"B">;
    static_assert(std::is_same_v<RB_B, B>);

    // "C" does not exist in these containers
    using RB_C = RB::find_bit_range_by_label<"C">;
    static_assert(std::is_same_v<RB_C, tmcpp::not_found>);
}

TEST(register_block, build_a_read_request_with_operator_call)
{
    using namespace regi::literals;

    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint8_t, 9u, A, B>;
    using bus = null_bus<std::uint8_t, int>;
    using RB = regi::register_block<bus, R>;

    static constexpr auto rb = RB{};

    const auto expected = regi::read_request<RB, "A", "B">{};
    const auto actual = rb("A"_i, "B"_i);

    static_assert(std::is_same_v<decltype(expected), decltype(actual)>);
}

TEST(register_block,
     operator_call_can_initialize_constexpr_register_block_proxy)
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
    static constexpr auto block = B{};

    // NOTE: proxy can be created as a constexpr variable, if we know all its
    // values at compile-time, and we dont need to change those values later
    constexpr auto proxy
        = block("Z"_i = 0b1, "Y"_i = 0b111, "X"_i = 0b101, "W"_i = 0b1011);

    static_assert(proxy["X"_i] == 0b101);
    static_assert(proxy["Y"_i] == 0b111);
    static_assert(proxy["W"_i] == 0b1011);
    static_assert(proxy["Z"_i] == 0b1);
    static_assert(proxy["R1"_i] == 0b0111'1010);
    static_assert(proxy["R2"_i] == 0b1010'1100);
}

TEST(register_block, operator_call_with_runtime_values)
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
    static constexpr auto block = B{};

    // construct a proxy using a runtime value
    auto w_value = W::storage_type{ 0b1011 };
    auto proxy
        = block("Z"_i = 0b1, "Y"_i = 0b111, "X"_i = 0b101, "W"_i = w_value);

    ASSERT_EQ(proxy["X"_i], 0b101);
    ASSERT_EQ(proxy["Y"_i], 0b111);
    ASSERT_EQ(proxy["W"_i], 0b1011);
    ASSERT_EQ(proxy["Z"_i], 0b1);
    ASSERT_EQ(proxy["R1"_i], 0b0111'1010);
    ASSERT_EQ(proxy["R2"_i], 0b1010'1100);

    // change the value in the proxy, and check these changes actually worked
    proxy["W"_i] = 0b0100;
    ASSERT_EQ(proxy["W"_i], 0b0100);
    ASSERT_EQ(proxy["R2"_i], 0b1001'0000);
}

// TODO: put this in the compile failure test section
#if 0
TEST(register_block, operator_call_should_fail_for_string_literal)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using R = regi::register_description<"R", std::uint8_t, 0x5u, X>;

    using bus = null_bus<std::uint8_t, int>;
    using B = regi::register_block<bus, R>;
    static constexpr auto block = B{};

    auto request = block("X"_i, "R");
}
#endif
