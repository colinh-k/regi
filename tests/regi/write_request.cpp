#include <gtest/gtest.h>

#include "regi/regi.hpp"
#include "regi/register.hpp"

#include "null_bus.hpp"

TEST(write_request, simple)
{
    using namespace regi::literals;

    using X = regi::bit_range<"X", std::uint8_t, 3, 1>;
    using R = regi::register_description<"R", std::uint8_t, 0x67u, X>;
    using bus = null_bus<R::storage_type, int>;
    using B = regi::register_block<bus, R>;

    using request_type = regi::write_request<B, "X">;

    auto request = request_type{};
    request["X"_i] = 0b101;
}
