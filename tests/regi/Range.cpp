#include "regi/Range.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <limits>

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

TEST(Range, make_contiguous_bit_mask_basic)
{
    constexpr auto mask = regi::make_contiguous_bit_mask<std::uint8_t, 3, 1>();

    static_assert(mask == 0b0000'1110);
}

TEST(Range, make_contiguous_bit_mask_full_range)
{
    constexpr auto mask
        = regi::make_contiguous_bit_mask<std::uint16_t, 15, 0>();

    static_assert(mask == 0b1111'1111'1111'1111);

    // TODO: using the quick formula ((T{1} << (MSB - LSB)) - 1) causes this to
    // yield an error, but the above uint16 check does not cause an error. i
    // suspect this is due to the implicit integer promotion rules, which
    // silently allow a uint16 value to exceed the 16bit limit (since it gets
    // promoted to 32bit int during the calculation)
    // to solve this issue, i reverted the implementation to a more verbose,
    // but more correct (seeming) algorithm
    static_assert(regi::make_contiguous_bit_mask<std::uint32_t, 31, 0>()
                  == std::numeric_limits<std::uint32_t>::max());
}

TEST(Range, bit_range_mask)
{
    // test out some arbitrary combinations
    using A = regi::Range<"A", std::uint8_t, 5, 3>;
    using B = regi::Range<"B", std::uint8_t, 7, 0>;
    using C = regi::Range<"C", std::uint16_t, 15, 1>;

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
    using A = regi::Range<"A", std::uint8_t, 27, 20>;
    using B = regi::Range<"B", std::uint8_t, 13, 6>;
    using register_storage_type = std::uint32_t;

    static_assert(A::mask<register_storage_type> == 0xFF00000);
    static_assert(B::mask<register_storage_type> == 0x3FC0);
}

TEST(Range, get_simple)
{
    using A = regi::Range<"A", std::uint8_t, 5, 3>;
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
TEST(Range, set_simple)
{
    using A = regi::Range<"A", std::uint8_t, 6, 2>;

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

TEST(Range, set_where_range_is_smaller_than_container)
{
    // set the bits of a range where the extent of the range is smaller than
    // the storage / container type
    // this checks that erroneous narrowing conversions are not performed
    // (which was a previous bug)

    using A = regi::Range<"A", std::uint8_t, 15, 8>;
    auto target = std::uint16_t{ 0 };
    constexpr auto value = A::storage_type{ 0xFF };

    A::set(target, value);
    ASSERT_EQ(target, 0xFF00);
}

TEST(Range, lsb_defaults_to_msb)
{
    // if we only specify MSB, then the range is a single bit, ie [MSB,MSB]
    using A = regi::Range<"A", std::uint32_t, 17>;
    static_assert(A::mask<A::storage_type> == (1 << 17));
}

// for now, we removed the ability to nest bit_ranges
#if 0
TEST(Range, single_nested)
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

TEST(Range, allows_scoped_enum_as_storage_type)
{
    enum class E : std::uint8_t
    {
        W = 0,
        X,
        Y,
        Z
    };

    using A = regi::Range<"A", E, 8, 7>;
    // just use A arbitarily so it gets instantiated and all its static_asserts
    // are evaluated
    [[maybe_unused]] auto a = A{};

    // should NOT compile (F is not a scoped enum):
#if 0
    enum F
    {
        X,
        Y,
        Z
    };

    using B = regi::bit_range<"B", F, 7, 0>;
#endif
}

TEST(Range, get_with_scoped_enum_storage_type)
{
    enum class E : std::uint8_t
    {
        W = 0,
        X,
        Y,
        Z
    };

    using A = regi::Range<"A", E, 8, 7>;

    ASSERT_EQ(A::get(0xFE'7Fu), E::W);
    ASSERT_EQ(A::get(0xFE'FFu), E::X);
    ASSERT_EQ(A::get(0xFF'7Fu), E::Y);
    ASSERT_EQ(A::get(0xFF'FFu), E::Z);
}

TEST(Range, set_with_scoped_enum_storage_type)
{
    enum class E : std::uint8_t
    {
        W = 0,
        X,
        Y,
        Z
    };

    using A = regi::Range<"A", E, 8, 7>;
    using RegisterStorageType = std::uint16_t;

    auto target = RegisterStorageType{ 0xFE'7F };

    A::set(target, E::W);
    ASSERT_EQ(target, 0xFE'7F);

    A::set(target, E::X);
    ASSERT_EQ(target, 0xFE'FF);

    A::set(target, E::Y);
    ASSERT_EQ(target, 0xFF'7F);

    A::set(target, E::Z);
    ASSERT_EQ(target, 0xFF'FF);

    // just for extra thoroughness, check that we can set the bits to a
    // previous value (idk if this actually tests anything new, but it makes me
    // feel better ok)
    A::set(target, E::W);
    ASSERT_EQ(target, 0xFE'7F);

// should NOT compile (E underlying type u16 is larger than target storage type
// u8, which would incur a narrowing conversion)
#if 0
    enum class E : std::uint16_t
    {
        X = 0,
        Y,
        Z
    };

    using A = regi::bit_range<"A", E, 3, 2>;

    auto target = std::uint8_t{ 0xFF };
    auto value = A::storage_type{ 0 };

    A::set(target, value);
#endif
}

TEST(Range, set_and_get_with_scoped_enum_storage_type)
{
    enum class E : std::uint8_t
    {
        W = 0,
        X,
        Y,
        Z
    };

    using A = regi::Range<"A", E, 8, 7>;
    using RegisterStorageType = std::uint16_t;

    auto target = RegisterStorageType{ 0xFE'7F };

    // i didnt make a test case for each enum value bc i got bored :/
    A::set(target, E::Y);
    ASSERT_EQ(A::get(target), E::Y);
}

TEST(Range, set_ignores_bits_outside_bit_range)
{
    using A = regi::Range<"A", std::uint8_t, 2, 1>;
    using RegisterStorageType = std::uint16_t;

    auto register_value = RegisterStorageType{ 0b0110 };

    A::set(register_value, 0b110);
    ASSERT_EQ(register_value, 0b0100);

    A::set(register_value, 0b100);
    ASSERT_EQ(register_value, 0b0000);
}

// TODO: add test to check what happens when we try to assign an enum value to
// a bit range (using set()) whose storage type is (1) not an enum (ie an
// integral type), (2) a different enum type. also try assigning an integral
// type to a bit range with underlying type that is (1) an enum with the same
// underlying integral type, (2) an enum with different underlying integral
// type. i think the expected behaviour should be that all these cases FAIL to
// compile
