#include "regi/regi.hpp"

#include <gtest/gtest.h>

// TODO: test that a proxy object can only be value initialized with an lvalue
// (?) reference, it it must refer to something with persistent storage

TEST(bit_range_proxy, implicitly_converts_to_bit_range_storage_type)
{
    using A = regi::bit_range<"A", std::uint8_t, 6, 3>;
    using RegisterStorageType = std::uint16_t;
    auto register_value = RegisterStorageType{ 0 };

    using Proxy = regi::bit_range_proxy<A, RegisterStorageType>;

    auto proxy = Proxy{ register_value };
}
