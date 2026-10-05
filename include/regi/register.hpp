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

    // TODO: this check might be redudant if we also check later when reading
    // that the requested bit range exists in this register by id; that check
    // will also probably be able to determine if multiple ranges with the same
    // id exist in this register
    // static_assert(tmcpp::typelist<BitRanges...>::contains_unique_ids(),
    // "the bit ranges in this register must all have unique ids");

    // this looks hacky but all it does is make sure the labels are unique for
    // all bit ranges in this register
    struct label_comparator
    {
        template <typename A, typename B>
        using invoke = std::bool_constant<A::label == B::label>;
    };
    // TODO: i kind of want to rename 'Typelist' to just 'List'. it is clear
    // List is a list of types since it is a typename template parameter
    template <typename Typelist>
    using types_are_unique_by_label = std::bool_constant<
        Typelist::size
        == tmcpp::remove_duplicates_if_with<[]<typename T, typename U>
                                            { return T::label == U::label; },
                                            Typelist>::size>;
    // == tmcpp::remove_duplicates_if<label_comparator, Typelist>::size>;
    static_assert(
        types_are_unique_by_label<range_types>::value,
        "all bit ranges within this register must have unique labels");

    template <tmcpp::consteval_string BitRangeLabel> struct has_label_equal_to
    {
        template <typename BitRange>
        using invoke = std::bool_constant<BitRange::label == BitRangeLabel>;
    };

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or tmcpp::not_found if no such bit range
    // exists
    template <tmcpp::consteval_string BitRangeLabel>
    using find_bit_range_by_label
        = tmcpp::find_if<has_label_equal_to<BitRangeLabel>, range_types>;
};

};  // namespace regi
