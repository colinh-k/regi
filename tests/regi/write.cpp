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

    using wr = regi::write_request<B, "X">;

    auto request = wr{};
    request["X"_i] = 0b101;

    const auto result = regi::write(request);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(bus::data[R::address], 0b1010);
}
