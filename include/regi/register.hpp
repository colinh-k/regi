#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>

#include "regi/bit_range.hpp"
#include "regi/concepts.hpp"
#include "regi/mputils.hpp"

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
// more generic. for now, i dont need that kind of functionality. if we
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

    using bit_ranges = mputils::typelist<BitRanges...>;

    // TODO: in the fucntions below, there may be some redundancy, since we
    // assert at declaration that all ids are unique, so any id that is found
    // later via lookup is guaranteed to be unique. therefore, we cannot have
    // any id ambiguity. idk how to best organize these assertions for
    // performance

    // TODO: this check might be redudant if we also check later when reading
    // that the requested bit range exists in this register by id; that check
    // will also probably be able to determine if multiple ranges with the same
    // id exist in this register
    // static_assert(mputils::typelist<BitRanges...>::contains_unique_ids(),
    // "the bit ranges in this register must all have unique ids");

    // with the updated mputils, it takes a lil more effort to check all bit
    // ranges are unique by label
    template <typename A, typename B>
    using LabelComparator = std::bool_constant<A::label == B::label>;

    // TODO: i kind of want to rename 'Typelist' to just 'List'. it is clear
    // List is a list of types since it is a typename template parameter
    template <typename Typelist>
    using TypesAreUniqueByLabel = std::bool_constant<
        Typelist::size()
        == regi::mputils::make_unique_typelist_if<LabelComparator,
                                                  Typelist>::size()>;

    static_assert(TypesAreUniqueByLabel<bit_ranges>::value);

    //

    template <typename WrappedBitRangeLabel, typename BitRangeT>
    using HasLabelEqualTo
        = std::bool_constant<BitRangeT::label == WrappedBitRangeLabel::value>;
    // template <ConstexprString BitRangeLabel> struct HasLabelEqualTo
    // {
    //     template <typename BitRangeT>
    //     using fn = std::bool_constant<BitRangeT::label == BitRangeLabel>;
    // };

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or void if no such bit range exists
    template <ConstexprString BitRangeLabel>
    using find_bit_range_by_label = decltype(
        []()
        {
            // // since this register is also a bit range, we must check if this label matches the requested label
            // if constexpr (BitRangeLabel == Label)
            // {
            //     return std::declval<register_description>();
            //     // return register_description{};
            // }
            // else
            // {
                // otherwise, search our sub ranges for any matches
                using WrappedBitRangeLabel = std::integral_constant<decltype(BitRangeLabel), BitRangeLabel>;
                using HasLabelEqualToTarget
                    = regi::mputils::bind_front<HasLabelEqualTo, WrappedBitRangeLabel>;
                // using FoundT
                //     = regi::mputils::find_type_if_q<HasLabelEqualTo<BitRangeLabel>, bit_ranges>;
                using FoundT
                    = typename regi::mputils::find_type_if<HasLabelEqualToTarget::template fn, bit_ranges>;

                if constexpr (std::is_same_v<FoundT, void>) {
                    return;
                }
                else
                {
                    return FoundT{};
                }
            // }
        }()
    );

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

    template <concepts::IsIdentifier BitRangeId>
    static consteval auto
    get_bit_range_by_id()
    {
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
#endif
};

};  // namespace regi
