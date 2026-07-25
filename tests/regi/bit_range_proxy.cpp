#include "regi/regi.hpp"

#include <gtest/gtest.h>

// TODO: test that a proxy object can only be value initialized with an lvalue
// (?) reference, it it must refer to something with persistent storage

TEST(bit_range_proxy, implicitly_converts_to_bit_range_storage_type)
{
    using A = regi::bit_range<"A", std::uint8_t, 2, 1>;
    using RegisterStorageType = std::uint16_t;

    auto register_value = RegisterStorageType{ 0b0110 };
    using Proxy = regi::bit_range_proxy<A, RegisterStorageType>;

    auto proxy = Proxy{ register_value };

    // implicit conversion should occur here
    ASSERT_TRUE(proxy == 0b11);

    // TODO: test that it automaticlly converts when used as a fn parameter
    // TODO: is it possible to make it convert when used as a parameter to
    // printf() (with the appropriate format specifier ofc) ?
    //
    // constexpr auto foo = [](std::uint8_t x) { return x++; };
    // foo(proxy);
}

TEST(bit_range_proxy, assignment)
{
    using A = regi::bit_range<"A", std::uint8_t, 2, 1>;
    using RegisterStorageType = std::uint16_t;

    auto register_value = RegisterStorageType{ 0b0110 };
    using Proxy = regi::bit_range_proxy<A, RegisterStorageType>;

    auto proxy = Proxy{ register_value };

    proxy = 0b10;
    ASSERT_TRUE(proxy == 0b10);
    ASSERT_EQ(register_value, 0b0100);

    proxy = 0b01;
    ASSERT_TRUE(proxy == 0b01);
    ASSERT_EQ(register_value, 0b0010);

    proxy = 0b11;
    ASSERT_TRUE(proxy == 0b11);
    ASSERT_EQ(register_value, 0b0110);
}

TEST(bit_range_proxy, assignment_ignores_bits_outside_bit_range)
{
    using A = regi::bit_range<"A", std::uint8_t, 2, 1>;
    using RegisterStorageType = std::uint16_t;

    auto register_value = RegisterStorageType{ 0b0110 };
    using Proxy = regi::bit_range_proxy<A, RegisterStorageType>;

    auto proxy = Proxy{ register_value };

    proxy = 0b100;
    ASSERT_TRUE(proxy == 0b00);
    ASSERT_EQ(register_value, 0b0000);

    proxy = 0b111;
    ASSERT_TRUE(proxy == 0b11);
    ASSERT_EQ(register_value, 0b0110);

    proxy = 0b101;
    ASSERT_TRUE(proxy == 0b01);
    ASSERT_EQ(register_value, 0b0010);
}

TEST(bit_range_proxy, assignment_with_scoped_enum_storage_type)
{
    enum class E : std::uint8_t
    {
        W = 0,
        X,
        Y,
        Z
    };

    using A = regi::bit_range<"A", E, 2, 1>;
    using RegisterStorageType = std::uint16_t;

    auto register_value = RegisterStorageType{ 0b0110 };
    using Proxy = regi::bit_range_proxy<A, RegisterStorageType>;

    auto proxy = Proxy{ register_value };

    proxy = E::W;
    ASSERT_EQ(register_value, 0b0000);

    proxy = E::Y;
    ASSERT_EQ(register_value, 0b0100);
}
