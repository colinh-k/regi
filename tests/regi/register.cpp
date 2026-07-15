#include "regi/register.hpp"
#include "regi/bit_range.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

// TODO: make tests which check that registers can be given labels, and that we
// can successfully lookup the register type given its label by querying itself
// eg: tersely:
// register_t<"R", ...>::lookup_by_bit_range_label<"R"> == register_t<"R", ...>

TEST(register_t, find_bit_range_by_label)
{
    // check that we can extract bit range types from registers, and that
    // lookup fails for bit ranges that do not exist in those containers

    using A = regi::bit_range<"A", std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B", std::uint8_t, 5, 1>;
    using R = regi::register_description<"R", std::uint8_t, 9u, A, B>;

    using R_A = R::find_bit_range_by_label<"A">;
    static_assert(std::is_same_v<R_A, A>);

    using R_B = R::find_bit_range_by_label<"B">;
    static_assert(std::is_same_v<R_B, B>);

    // "C" does not exist
    using R_C = R::find_bit_range_by_label<"C">;
    static_assert(std::is_same_v<R_C, tmcpp::not_found>);
}

TEST(register_t, allow_zero_sub_ranges)
{
    using R = regi::register_description<"R", std::uint16_t, 0x67u>;
    // arbitrarily use the type so all its static_asserts() are evaluated
    static_assert(R::address == 0x67u);
}

// TEST(register_t, require_unique_labels_within_register)
// {
//     using X = regi::bit_range<"X", std::uint16_t, 13, 9>;
//     using XX = regi::bit_range<"X", std::uint16_t, 7, 0>;
//
//     using R = regi::register_description<"R", std::uint16_t, 0x34u, X, XX>;
//     static_assert(requires { R{}; });
// }
