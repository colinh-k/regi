#include "regi/regi.hpp"

#include <gtest/gtest.h>

// TODO: make tests which check that registers can be given labels, and that we
// can successfully lookup the register type given its label by querying itself
// eg: tersely:
// register_t<"R", ...>::lookup_by_bit_range_label<"R"> == register_t<"R", ...>

// does nothing but implement the read/write interface for uint8_t
// registers
struct NullBus
{
    using error_type = int;

    template <auto...>
    static auto
    read(auto...) -> std::expected<std::uint8_t, error_type>
    {
        return {};
    }

    template <auto...>
    static auto
    write(auto...) -> std::expected<void, error_type>
    {
        return {};
    }
};

TEST(register_t, find_bit_range_by_label)
{
    // check that we can extract bit range types from registers, and that
    // lookup fails for bit ranges that do not exist in those containers
    using namespace regi::literals;

    using A = regi::bit_range<"A"_L, std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B"_L, std::uint8_t, 5, 1>;
    using R = regi::register_description<"R"_L, std::uint8_t, 9u, A, B>;

    using R_A = R::find_bit_range_by_label<"A"_L>;
    static_assert(std::is_same_v<R_A, A>);

    using R_B = R::find_bit_range_by_label<"B"_L>;
    static_assert(std::is_same_v<R_B, B>);

    // "C" does not exist
    using R_C = R::find_bit_range_by_label<"C"_L>;
    static_assert(std::is_same_v<R_C, tmcpp::not_found>);
}
