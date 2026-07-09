#include "regi/regi.hpp"

#include <gtest/gtest.h>

// does nothing but implement the read/write interface for uint8_t
// registers
struct NullBus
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
    using namespace regi::literals;

    using A = regi::bit_range<"A"_L, std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B"_L, std::uint8_t, 5, 1>;
    using R = regi::register_description<"R"_L, std::uint8_t, 9u, A, B>;
    using RB = regi::register_block<NullBus, R>;

    using RB_A = RB::find_bit_range_by_label<"A"_L>;
    static_assert(std::is_same_v<RB_A, A>);

    using RB_B = RB::find_bit_range_by_label<"B"_L>;
    static_assert(std::is_same_v<RB_B, B>);

    // "C" does not exist in these containers
    using RB_C = RB::find_bit_range_by_label<"C"_L>;
    static_assert(std::is_same_v<RB_C, tmcpp::not_found>);
}
