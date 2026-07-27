#include <cstdint>
#include <gtest/gtest.h>

#include <array>

#include "regi/regi.hpp"

struct simple_bus
{
    using error_type = int;

    inline static std::array<std::uint8_t, 10> data;

    template <std::uint8_t Mask>
    static auto
    read(std::size_t address) -> std::expected<std::uint8_t, error_type>
    {
        return data.at(address);
    }

    template <std::uint8_t Mask>
    static auto
    write(std::size_t address, std::uint8_t value)
        -> std::expected<void, error_type>
    {
        data.at(address) = value;

        return {};
    }
};

// TODO: just remember to eventually add a check in register_block<> that
// asserts each register is unique by label, since duplicate labels is
// ambiguous
TEST(read, read_two_separate_bit_ragnes)
{
    using namespace regi::literals;

    // fill with some arbitrary data
    constexpr auto address = 5u;
    simple_bus::data.at(address) = 0b0011'1010;

    using X = regi::bit_range<"X", std::uint8_t, 5, 3>;
    using Y = regi::bit_range<"Y", std::uint8_t, 2, 1>;

    using R = regi::register_description<"R", std::uint8_t, address, X, Y>;
    using B = regi::register_block<simple_bus, R>;

    using Q = regi::read_request<B, "X", "Y">;
    auto actual = regi::read(Q{});

    ASSERT_TRUE(actual.has_value());

    auto &actual_proxy = actual.value();

    ASSERT_EQ(actual_proxy["X"_i], 0b111);
    ASSERT_EQ(actual_proxy["Y"_i], 0b001);
}

TEST(read, read_two_separate_bit_ragnes_with_operator_call)
{
    using namespace regi::literals;

    // fill with some arbitrary data
    constexpr auto address = 5u;
    simple_bus::data.at(address) = 0b0011'1010;

    using X = regi::bit_range<"X", std::uint8_t, 5, 3>;
    using Y = regi::bit_range<"Y", std::uint8_t, 2, 1>;

    using R = regi::register_description<"R", std::uint8_t, address, X, Y>;
    using B = regi::register_block<simple_bus, R>;
    static constexpr auto block = B{};

    constexpr auto request = block("Y"_i, "X"_i);

    auto actual = regi::read(request);

    ASSERT_TRUE(actual.has_value());

    auto &actual_proxy = actual.value();

    ASSERT_EQ(actual_proxy["X"_i], 0b111);
    ASSERT_EQ(actual_proxy["Y"_i], 0b001);
}

#if 0
TEST(read, read_a_register_by_label)
{
    using namespace regi::literals;

    // fill with some arbitrary data
    constexpr auto address = 5u;
    simple_bus::data.at(address) = 0b1010'1010;

    using R = regi::register_description<"R", std::uint8_t, address>;
    using B = regi::register_block<simple_bus, R>;

    using Q = regi::read_request<B, "R">;
    auto actual = regi::read(Q{});

    ASSERT_TRUE(actual.has_value());

    auto &actual_proxy = actual.value();

    ASSERT_EQ(actual_proxy["X"_i], 0b1010'1010);
}
#endif
