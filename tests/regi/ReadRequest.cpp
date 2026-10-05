#include <cstdint>
#include <gtest/gtest.h>

#include "regi/regi.hpp"

#include "NullBus.hpp"

TEST(ReadRequest, converts_labels_to_tuple_of_register_types)
{
    using A = regi::Register<"A", std::uint8_t, 67u,
                             regi::Range<"AA", std::uint8_t, 7, 6>,
                             regi::Range<"AB", std::uint8_t, 5, 3>
                             // regi::Range<"AC", std::uint8_t, 1>,
                             // regi::Range<"AD", std::uint8_t, 0>
                             >;
    using B = regi::Register<"B", std::uint8_t, 60u,
                             regi::Range<"BA", std::uint8_t, 7, 5>,
                             regi::Range<"BB", std::uint8_t, 4, 3>>;
    // regi::Range<"BC", std::uint8_t, 2>,
    // regi::Range<"BD", std::uint8_t, 0>>;
    using block = regi::Block<NullBus<A::storage_type, int>, A, B>;
    using request = regi::ReadRequest<block, "AA", "BB", "BA">;

    static_assert(
        not std::is_same_v<request::register_types, tmcpp::list<A, B>>);
    // static_assert(std::is_void_v<request::block_register_types>);

    // static_assert(std::is_void_v<request::range_types>);
    // static_assert(std::is_void_v<request::groups>);
}
