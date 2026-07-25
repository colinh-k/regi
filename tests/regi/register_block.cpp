#include "regi/read_request.hpp"
#include "regi/regi.hpp"

#include <gtest/gtest.h>

// does nothing but implement the read/write interface for uint8_t
// registers
struct simple_bus
{
    using error_type = int;

    template <auto...>
    static auto
    read(auto...) -> std::expected<std::uint8_t, error_type>
    {
        return {};
    }

    template <auto...>
    static auto
    write(auto...) -> std::expected<void, error_type>
    {
        return {};
    }
};

TEST(register_block, find_bit_range_by_label)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint8_t, 9u, A, B>;
    using RB = regi::register_block<simple_bus, R>;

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
    using RB = regi::register_block<simple_bus, R>;

    static constexpr auto rb = RB{};

    const auto expected = regi::read_request<RB, "A", "B">{};
    const auto actual = rb("A"_i, "B"_i);

    static_assert(std::is_same_v<decltype(expected), decltype(actual)>);
}
