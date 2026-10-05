#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>

#include "regi/Range.hpp"
#include "regi/concepts.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

// TODO: (general) is there some way to static assert with the format library ?
// it would be nicer to emit specific debug information, like which id did not
// belong to the register

// a collection of bit_range's with an address which describe a hardware
// register represented with type StorageType
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality.
//
// TODO: add functionality to describe how bits are written, ie read only,
// write only, etc
template <tmcpp::consteval_string Label,
          concepts::register_storage StorageType,
          std::unsigned_integral auto Address,
          typename... RangeTypes>
struct Register : Range<Label,
                        StorageType,
                        std::numeric_limits<StorageType>::digits - 1,
                        0>
{
    using storage_type = StorageType;
    using address_type = decltype(Address);
    static constexpr auto address = Address;

    // include this register in the list of bit ranges governed by this
    // register
    using range_types = tmcpp::list<Register, RangeTypes...>;

    // TODO: in the fucntions below, there may be some redundancy, since we
    // assert at declaration that all ids are unique, so any id that is found
    // later via lookup is guaranteed to be unique. therefore, we cannot have
    // any id ambiguity. idk how to best organize these assertions for
    // performance

    using unique_range_types
        = tmcpp::remove_duplicates_if_with<[]<typename T, typename U>
                                           { return T::label == U::label; },
                                           range_types>;
    static_assert(
        range_types::size == unique_range_types::size,
        "all bit ranges within this register must have unique labels");

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or tmcpp::not_found if no such bit range
    // exists
    // template <tmcpp::consteval_string RangeLabel>
    // using find_bit_range_by_label
    //     = tmcpp::find_if_with<[]<typename T>
    //                           { return T::label == RangeLabel; },
    //                           range_types>;
};

};  // namespace regi
