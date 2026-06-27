#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>

#include "regi/bit_range.hpp"
#include "regi/concepts.hpp"
#include "regi/mputils.hpp"

namespace regi
{

// a collection of bit_range's with an address which describe a hardware
// register represented with type T
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality
template <ConstexprString Label,
          std::unsigned_integral StorageType,
          std::unsigned_integral auto Address,
          typename... BitRanges>
struct register_description
    : bit_range<Label,
                StorageType,
                std::numeric_limits<StorageType>::digits - 1,
                0,
                BitRanges...>
{
    using storage_type = StorageType;
    using address_type = decltype(Address);
    static constexpr auto address = Address;

    using bit_ranges_type = std::tuple<BitRanges...>;

    // TODO: in the fucntions below, there may be some redundancy, since we
    // assert at declaration that all ids are unique, so any id that is found
    // later via lookup is guaranteed to be unique. therefore, we cannot have
    // any id ambiguity. idk how to best organize these assertions for
    // performance

    // TODO: this check might be redudant if we also check later when reading
    // that the requested bit range exists in this register by id; that check
    // will also probably be able to determine if multiple ranges with the same
    // id exist in this register
    static_assert(mputils::typelist<BitRanges...>::contains_unique_ids(),
                  "the bit ranges in this register must all have unique ids");

#if 0
    template <ConstexprString BitRangeLabel>
    static consteval auto
    contains_bit_range()
    {
        // the requested bit range id might belong to this register (since
        // registers are also bit ranges)
        if constexpr (BitRangeLabel == Label)
        {
            return true;
        }
        else
        {
            // search fn potentially returns multiple bit ranges with the same
            // id, so the test reduces to checking this list is singular
            auto found = mputils::typelist<BitRanges...>::template get_by_id<
                BitRangeId>();
            using found_type = decltype(found);
            return std::tuple_size_v<found_type> == 1;
        }
    }
#endif

    template <concepts::IsIdentifier BitRangeId>
    static consteval auto
    get_bit_range_by_id()
    {
        // TODO: is there some way to static assert with the format library ?
        // it
        // would be nicer to emit specific debug information, like which id did
        // not belong to the register

        auto found = mputils::typelist<BitRanges...>::template get_by_id<
            BitRangeId>();
        using found_type = decltype(found);
        static constexpr auto n_found = std::tuple_size_v<found_type>;

        static_assert(
            n_found == 1,
            "the requested bit range does not belong to this register, or the "
            "bit ranges in this register do not have unique ids");

        using bit_range_type = std::tuple_element_t<0, found_type>;
        return bit_range_type{};
    }
};

};  // namespace regi
