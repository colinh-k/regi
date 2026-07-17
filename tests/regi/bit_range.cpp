#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

// TODO: make tests for every type of unsigned integral available just to be
// sure it works. it should be easy to write a big loop that checks a bunch of
// different mask ranges for each unsigned integral type
//
// TODO: make tests that check what happens when setting a value in a bit range
// where the value itself has bits that extend outside the bit range. the
// expected behavior is that those bits do not get set, but we really should
// check that
//
// TODO: write tests to verify making bit ranges with a single MSB parameter
// (which should make a range with length 1)
//
// (todo commenta found near a bus::write() implementation)
// TODO: should we guarantee that (~Mask & value) == 0 ? ie, that the value
// only has bits set that are also set in the mask ? if we guarantee this,
// then the impleented of the bus doesnt have to perform that operation
// again
// TODO: using the Mask information, we can check if we are asked to
// write the entire register. if so, then we can skip doing a read
// first since we are about to overwrite all bits in the register. if
// the mask says we only need to write a strict subset of bits, then we
// will have to do a full read-modify-write

TEST(bit_range, make_contiguous_bit_mask_basic)
{
    constexpr auto mask = regi::make_contiguous_bit_mask<std::uint8_t, 3, 1>();

    static_assert(mask == 0b0000'1110);
}

TEST(bit_range, make_contiguous_bit_mask_full_range)
{
    constexpr auto mask
        = regi::make_contiguous_bit_mask<std::uint16_t, 15, 0>();

    static_assert(mask == 0b1111'1111'1111'1111);
}

TEST(bit_range, bit_range_mask)
{
    // test out some arbitrary combinations
    using A = regi::bit_range<"A", std::uint8_t, 5, 3>;
    using B = regi::bit_range<"B", std::uint8_t, 7, 0>;
    using C = regi::bit_range<"C", std::uint16_t, 15, 1>;

    // the mask should should be the same type as the register storage type
    // whenever its needed, so they can be operated on together without further
    // casting
    static_assert(A::mask<std::uint8_t> == 0b0011'1000);
    static_assert(B::mask<std::uint16_t> == 0b1111'1111);
    static_assert(C::mask<std::uint32_t> == 0b1111'1111'1111'1110);
}

TEST(register_description,
     bit_range_mask_is_relative_to_container_storage_type)
{
    // the range [MSB,LSB] is relative to the register's storage type, which is
    // decided later when computing the mask
    using A = regi::bit_range<"A", std::uint8_t, 27, 20>;
    using B = regi::bit_range<"B", std::uint8_t, 13, 6>;
    using register_storage_type = std::uint32_t;

    static_assert(A::mask<register_storage_type> == 0xFF00000);
    static_assert(B::mask<register_storage_type> == 0x3FC0);
}

TEST(bit_range, bit_range_get)
{
    using A = regi::bit_range<"A", std::uint8_t, 5, 3>;
    constexpr auto value1 = std::uint8_t{ 0b1111'1111 };
    constexpr auto value2 = std::uint8_t{ 0b0000'0000 };
    constexpr auto value3 = std::uint8_t{ 0b0011'1000 };
    constexpr auto value4 = std::uint8_t{ 0b0010'1000 };
    constexpr auto value5 = std::uint8_t{ 0b0010'1010 };

    static_assert(A::get(value1) == 0b0000'0111);
    static_assert(A::get(value2) == 0b0000'0000);
    static_assert(A::get(value3) == 0b0000'0111);
    static_assert(A::get(value4) == 0b0000'0101);
    static_assert(A::get(value5) == 0b0000'0101);
}

// TODO: test for idempotency
TEST(bit_range, bit_range_set)
{
    using A = regi::bit_range<"A", std::uint8_t, 6, 2>;

    auto target1 = std::uint8_t{ 0b1111'1111 };
    const auto value1 = std::uint8_t{ 0b0000'0000 };

    auto target2 = std::uint8_t{ 0b1111'1111 };
    const auto value2 = std::uint8_t{ 0b0000'1011 };

    auto target3 = std::uint8_t{ 0b1111'0000 };
    const auto value3 = std::uint8_t{ 0b0001'0100 };

    A::set(target1, value1);
    ASSERT_EQ(target1, 0b1000'0011);

    A::set(target2, value2);
    ASSERT_EQ(target2, 0b1010'1111);

    A::set(target3, value3);
    ASSERT_EQ(target3, 0b1101'0000);
}

TEST(bit_range, set_where_range_is_smaller_than_container)
{
    // set the bits of a range where the extent of the range is smaller than
    // the storage / container type
    // this checks that erroneous narrowing conversions are not performed
    // (which was a previous bug)

    using A = regi::bit_range<"A", std::uint8_t, 15, 8>;
    auto target = std::uint16_t{ 0 };
    constexpr auto value = A::storage_type{ 0xFF };

    A::set(target, value);
    ASSERT_EQ(target, 0xFF00);
}

TEST(bit_range, lsb_defaults_to_msb)
{
    // if we only specify MSB, then the range is a single bit, ie [MSB,MSB]
    using A = regi::bit_range<"A", std::uint32_t, 17>;
    static_assert(A::mask<A::storage_type> == (1 << 17));
}

// for now, we removed the ability to nest bit_ranges
#if 0
TEST(bit_range, single_nested)
{
    using B = regi::bit_range<"B", std::uint8_t, 31, 24>;
    using C = regi::bit_range<"C", std::uint8_t, 23, 16>;

    using A = regi::bit_range<"A", std::uint16_t, 31, 16, B, C>;
    using RegisterStorageType = std::uint32_t;

    static_assert(B::mask<RegisterStorageType> == 0xFF'00'00'00);
    static_assert(C::mask<RegisterStorageType> == 0x00'FF'00'00);
    static_assert(A::mask<RegisterStorageType> == 0xFF'FF'00'00);
}
#endif

// TEST(bit_range, allows_enum_as_storage_type)
// {
//     enum class E : std::uint8_t
//     {
//         X,
//         Y,
//         Z
//     };
//
//     using A = regi::bit_range<"A", E, 7, 0>;
// }
