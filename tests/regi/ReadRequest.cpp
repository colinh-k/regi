#include <cstdint>
#include <gtest/gtest.h>

#include "regi/regi.hpp"

#include "NullBus.hpp"

// TODO: we should make a note in the docs somewhere that the order of labels
// in the request DOES matter
//
// for example: let labels A, B belongs to register R1 and label C belongs to
// register R2. then a request with labels [A,C,B] (in that order) reads from
// R1 then R2 (in that order). a request with [C,A,B] reads from R2 then R1. a
// request with [A,B,C] reads from R1 then R2
//
// essentially, we convert the ranges into their register types. then read the
// registers in the order in which any of there ranges were specified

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

    static_assert(std::is_same_v<request::register_types, tmcpp::list<A, B>>);
}
