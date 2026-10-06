#pragma once

#include <tuple>

#include "regi/RangeProxy.hpp"
#include "regi/ReadRequest.hpp"
#include "regi/concepts.hpp"
#include "regi/identifier.hpp"
#include "regi/utility.hpp"

#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{

template <typename ReadRequestType> struct BlockProxy
{
    using block_type = typename ReadRequestType::block_type;
    using register_types = typename ReadRequestType::register_types;

    // we maintain a tuple<> of register values with their corresponding
    // storage types. then, upon accessing a particular bit range by label, we
    // return a bit_range_proxy referecning the element of the tuple<>
    // NOTE: we assume register_types and register_storage_types are parallel
    // lists, so the storage type at index I in register_storage_types must be
    // the storage type for register type at index I in register_types
    ReadRequestType::register_storage_types register_values;

    // TODO: for consistency, we MUST assert that the lookup label is found
    // within the read request. this might be taken care of by querying the
    // registers type alias from the request type itself instead of querying
    // the full block, but im not sure; think about it hard then decide if this
    // accomplishes what we want
    //
    // TODO: we can probably achieve the same behaviour witout
    // regi::identifier<>, at least as long as we require unique labels for all
    // bit ranges and registers in the block; maybe use <std::size_t N> as the
    // template param, then template the operator on
    // (tmcpp::consteval_string<N> Label) ?

    // returns a bit range proxy referencing the register value stored in this
    // proxy for the given bit range label
    //
    // const-version returns a copy of the bit_range value
    //
    // using deducing this from c++23, we can combine const and non-const
    // operators
    template <tmcpp::consteval_string Label>
    [[nodiscard]] constexpr auto
    operator[](this auto &&self, identifier<Label>)
    {
        // in order for an access of this proxy to be valid, the label must
        // either (1) be one of the labels used to construct the ReadRequest
        // for this proxy, or (2) be the label of one of the registers in the
        // ReadRequest for this proxy
        //
        // any other kind of label would not have any meaningful data in this
        // proxy
        using requested_labels = typename ReadRequestType::labels_as_types;
        constexpr auto is_label_from_request
            = not tmcpp::is_not_found_v<tmcpp::find_if_with<
                []<typename WrappedLabel>
                { return WrappedLabel::value == Label; }, requested_labels>>;
        constexpr auto is_label_of_register_from_request
            = not tmcpp::is_not_found_v<tmcpp::find_if_with<
                []<typename RegisterType>
                { return RegisterType::label == Label; }, register_types>>;
        static_assert(
            is_label_from_request or is_label_of_register_from_request,
            "either the requested label was not provided to the "
            "ReadRequest that created this proxy, or the requested label is "
            "not the label of a register present in the ReadRequest");

        using index = tmcpp::find_index_if_with<
            []<typename RegisterType>
            {
                return not tmcpp::is_not_found_v<
                    find_range_in_register_by_label<RegisterType, Label>>;
            },
            register_types>;

        static_assert(not std::is_same_v<index, tmcpp::not_found>,
                      "the requested label was not found within "
                      "this register block");

        using register_type = tmcpp::at<index::value, register_types>;
        using range_type
            = find_range_in_register_by_label<register_type, Label>;

        auto &value = std::get<index::value>(self.register_values);

        // NOTE: is_const of a reference type is always false, so we must first
        // remove a potential reference from the type
        if constexpr (std::is_const_v<std::remove_reference_t<decltype(self)>>)
        {
            return range_type::get(value);
        }
        else
        {
            return RangeProxy<range_type,
                              typename register_type::storage_type>{ value };
        }
    }
};

};  // namespace regi
