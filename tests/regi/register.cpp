#include "regi/Register.hpp"
#include "regi/regi.hpp"

#include <cstdint>
#include <gtest/gtest.h>

// TODO: make tests which check that registers can be given labels, and that we
// can successfully lookup the register type given its label by querying itself
// eg: tersely:
// register_description<"R", ...>::lookup_by_bit_range_label<"R"> ==
// register_description<"R", ...>

TEST(Register, allow_zero_bit_ranges)
{
    using R = regi::Register<"R", std::uint16_t, 0x67u>;
    // arbitrarily use the type so all its internal static_asserts() are
    // evaluated
    static_assert(R::address == 0x67u);
}
