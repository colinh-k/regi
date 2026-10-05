#pragma once

#include <tuple>

#include "regi/RangeProxy.hpp"
#include "regi/ReadRequest.hpp"
#include "regi/concepts.hpp"
#include "regi/identifier.hpp"
#include "regi/utility.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

template <typename ReadRequestType> struct BlockProxy
{
    using block_type = typename ReadRequestType::block_type;

    // we maintain a tuple<> of register values with their corresponding
    // storage types. then, upon accessing a particular bit range by label, we
    // return a bit_range_proxy referecning the element of the tuple<>
    ReadRequestType::register_storage_types register_values;

    // both operator[] versions use the following type aliases
    template <tmcpp::consteval_string Label> struct Lookup
    {
        // TODO: it feels a lil weird to reach into the register_block
        // implementation to access register_has_label_equal_to<>, but the
        // alternative is to re-define the same metafunction in this scope,
        // which is redundant. decide if this is fine. im thinking its weird
        // but overall ok
        using index = tmcpp::find_index_if_with<
            []<typename RegisterType>
            {
                return not tmcpp::is_not_found_v<
                    find_range_in_register_by_label<RegisterType, Label>>;
            },
            typename ReadRequestType::register_types>;
        // using index = tmcpp::find_index_if<
        //     typename block_type::template
        //     register_has_label_equal_to<Label>, typename
        //     ReadRequestType::register_types>;

        static_assert(not std::is_same_v<index, tmcpp::not_found>,
                      "the requested label was not found within "
                      "this register block");

        // TODO: this if constexpr block could probably be refactored as just
        // an assert
        using register_type =
            typename ReadRequestType::register_types::template at<
                index::value>;
        using range_type
            = find_range_in_register_by_label<register_type, Label>;
        // using range_type =
        //     typename register_type::template find_bit_range_by_label<Label>;
    };

    // returns a bit range proxy referencing the register value stored in this
    // proxy for the given bit range label
    //
    // const-version returns a copy of the bit_range value
    //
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
    template <tmcpp::consteval_string Label>
    [[nodiscard]] constexpr auto
    operator[](identifier<Label>) const
    {
        using lookup_type = Lookup<Label>;
        auto &value = std::get<lookup_type::index::value>(register_values);
        return lookup_type::range_type::get(value);
    }

    // non-const version returns a bit_range_proxy, which supports assignment
    template <tmcpp::consteval_string Label>
    [[nodiscard]] constexpr auto
    operator[](identifier<Label>)
    {
        using lookup_type = Lookup<Label>;
        auto &value = std::get<lookup_type::index::value>(register_values);
        return RangeProxy<typename lookup_type::range_type,
                          typename lookup_type::register_type::storage_type>{
            value
        };
    }
};

};  // namespace regi
