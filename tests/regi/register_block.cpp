#include "regi/read_request.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

#include "null_bus.hpp"

// these tests happen to all use the same bus
using bus = null_bus<std::uint8_t, int>;

TEST(register_block, find_bit_range_by_label)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint8_t, 9u, A, B>;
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
    using RB = regi::register_block<bus, R>;

    static constexpr auto rb = RB{};

    const auto expected = regi::read_request<RB, "A", "B">{};
    const auto actual = rb("A"_i, "B"_i);

    static_assert(std::is_same_v<decltype(expected), decltype(actual)>);
}
