#include <gtest/gtest.h>

#include "regi/regi.hpp"

#include "NullBus.hpp"

TEST(write_request, simple)
{
    using namespace regi::literals;

    using X = regi::Range<"X", std::uint8_t, 3, 1>;
    using R = regi::Register<"R", std::uint8_t, 0x67u, X>;
    using bus = NullBus<R::storage_type, int>;
    using B = regi::Block<bus, R>;

    using request_type = regi::WriteRequest<B, "X">;

    auto request = request_type{};
    request["X"_i] = 0b101;
}
