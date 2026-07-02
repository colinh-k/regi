#pragma once

#include "regi/constexpr_string.hpp"
#include "regi/mputils.hpp"

namespace regi
{

// contains a value representing the register, and tracks which register it
// came from
template <typename RegisterT> struct register_with_value
{
    using register_type = RegisterT;
    using storage_type = typename register_type::storage_type;

    storage_type value;
};

template <typename RegisterBlock, ConstexprString... BitRangeLabels>
struct write_request
{
    // a tuple where each type is a wrapped version of the given bit range
    // labels in the request
    using wrapped_bit_range_labels = std::tuple<
        std::integral_constant<decltype(BitRangeLabels), BitRangeLabels>...>;

    template <typename WrappedBitRangeLabelT>
    using wrapped_label_to_register_type = decltype([]() {
        using x = RegisterBlock::template find_bit_range_by_label<WrappedBitRangeLabelT::value>;

        static_assert(std::tuple_size_v<x> == 1, "requested bit range label must appear in the requested register block (appears zero times)");

        using register_type_tuple = std::tuple_element_t<0, x>;
        static_assert(std::tuple_size_v<register_type_tuple> == 1, "uhoh; we found multiple (or zero) registers to which this bit range belongs (must be exactly one)");
        using register_type = std::tuple_element_t<0, register_type_tuple>;

        return register_type{};
    });

    template <typename RegisterTypeT>
    using to_register_with_value
        = decltype([]() { return register_with_value<RegisterTypeT>{}; });

    // idea:
    // 1. for each bit range label, get the register type to which it belongs
    // 2. remove duplicate register types from above list
    // 3. instantiate a tuple of RegisterValue, one for each unique register
    // type found. this will hold the actual register value
    static constexpr auto foo = []()
    {
        using register_types
            = regi::mputils::transform<wrapped_label_to_register_type,
                                       wrapped_bit_range_labels>;
        using unique_register_types
            = regi::mputils::make_unique_typelist<register_types>;
        using register_types_with_values
            = regi::mputils::transform<to_register_with_value,
                                       unique_register_types>;

        return register_types_with_values{};
    };
    using registers_with_values = decltype(foo());

    // ACTUALLY, i believe the lookup step below needs to happen in the
    // register_block_proxy... since the user will be calling get<label> to
    // retrieve a bit range proxy
    // 4. when a user asks for a reference to a bit range by label:
    //      1. iterate over RegisterValue tuple and ask each register_type if
    //      it contains the requested bit range by label
    //      2. ALSO: make sure to check that the requested label exists in the
    //      BitRangeLabels pack; if it does not, then it is a user error, since
    //      the
    //      2. if found, return a bit range proxy using the value stored with
    //      that register_type. otherwise, assert an error has occurred
};

};  // namespace regi
