#include "regi/register.hpp"
#include "regi/bit_range.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

// TODO: make tests which check that registers can be given labels, and that we
// can successfully lookup the register type given its label by querying itself
// eg: tersely:
// register_description<"R", ...>::lookup_by_bit_range_label<"R"> ==
// register_description<"R", ...>

TEST(register_description, find_bit_range_by_label_one_bit_range)
{
    // check that we can extract bit range types from registers, and that
    // lookup fails for bit ranges that do not exist in those containers

    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A>;

    using R_A = R::find_bit_range_by_label<"A">;
    static_assert(std::is_same_v<R_A, A>);
}

TEST(register_description, find_bit_range_by_label_two_bit_ranges)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A, B>;

    using R_A = R::find_bit_range_by_label<"A">;
    static_assert(std::is_same_v<R_A, A>);

    using R_B = R::find_bit_range_by_label<"B">;
    static_assert(std::is_same_v<R_B, B>);
}

TEST(register_description, find_bit_range_by_label_that_does_not_exist)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A, B>;

    // "C" does not exist
    using R_C = R::find_bit_range_by_label<"C">;
    static_assert(std::is_same_v<R_C, tmcpp::not_found>);
}

TEST(register_description, find_bit_range_by_label_returns_self)
{
    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A, B>;

    // since a register_description is also a bit_range, we can find R by
    // querying R
    using R_R = R::find_bit_range_by_label<"R">;
    static_assert(std::is_same_v<R_R, R>);
}

// TODO: instead of implementing 'find_bit_range_by_label<>' on every relevant
// type, how about we create a global 'find_bit_range_by_label<>' that accepts
// a container type to search inside of ? this way, we can remove duplicate
// code for searching all of these containers

#if 0
TEST(register_description, find_bit_range_by_label_finds_nested_bit_range)
{
    using B = regi::bit_range<"B", std::uint8_t, 31, 24>;
    using C = regi::bit_range<"C", std::uint8_t, 23, 16>;

    using A = regi::bit_range<"A", std::uint16_t, 31, 16, B, C>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A>;

    using R_B = R::find_bit_range_by_label<"B">;
    static_assert(std::is_same_v<R_B, B>);

    using R_C = R::find_bit_range_by_label<"C">;
    static_assert(std::is_same_v<R_C, C>);
}
#endif

TEST(register_description, allow_zero_bit_ranges)
{
    using R = regi::register_description<"R", std::uint16_t, 0x67u>;
    // arbitrarily use the type so all its internal static_asserts() are
    // evaluated
    static_assert(R::address == 0x67u);
}
