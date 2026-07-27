#pragma once

#include <tuple>

#include "regi/bit_range_proxy.hpp"
#include "regi/concepts.hpp"
#include "regi/identifier.hpp"
#include "regi/read_request.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

template <typename ReadRequest> struct register_block_proxy
{
    using block_type = typename ReadRequest::block_type;

    // we maintain a tuple<> of register values with their corresponding
    // storage types. then, upon accessing a particular bit range by label, we
    // return a bit_range_proxy referecning the element of the tuple<>
    // TODO: this syntax is a lil weird; see if we can write it more cleanly.
    // the issue is that the read request organizes the storage types as a
    // tmcpp::list<> but we want to use it as a tuple<> here, so hence the
    // rename<>, which is kinda ugly
    ReadRequest::register_storage_types_tuple register_values;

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
    //
    // TODO: see if its possible to factor out some of the common code between
    // the const and non-const versions of operator[]
    template <tmcpp::consteval_string Label>
    [[nodiscard]] constexpr auto
    operator[](identifier<Label>) const
    {
        // TODO: it feels a lil weird to reach into the register_block
        // implementation to access register_has_label_equal_to<>, but the
        // alternative is to re-define the same metafunction in this scope,
        // which is redundant. decide if this is fine. im thinking its weird
        // but overall ok
        using index = tmcpp::find_index_if<
            typename block_type::template register_has_label_equal_to<Label>,
            typename ReadRequest::registers>;

        // TODO: this if constexpr block could probably be refactored as just
        // an assert
        if constexpr (std::is_same_v<index, tmcpp::not_found>)
        {
            static_assert(false, "the requested label was not found within "
                                 "this register block");
        }
        else
        {
            using register_type =
                typename ReadRequest::registers::template at<index::value>;
            using bit_range_type =
                typename register_type::template find_bit_range_by_label<
                    Label>;

            auto &value = std::get<index::value>(register_values);

            return bit_range_type::get(value);
        }
    }

    // non-const version returns a bit_range_proxy, which supports assignment
    template <tmcpp::consteval_string Label>
    [[nodiscard]] constexpr auto
    operator[](identifier<Label>)
    {
        using index = tmcpp::find_index_if<
            typename block_type::template register_has_label_equal_to<Label>,
            typename ReadRequest::registers>;

        if constexpr (std::is_same_v<index, tmcpp::not_found>)
        {
            static_assert(false, "the requested label was not found within "
                                 "this register block");
        }
        else
        {
            using register_type =
                typename ReadRequest::registers::template at<index::value>;
            using bit_range_type =
                typename register_type::template find_bit_range_by_label<
                    Label>;

            auto &value = std::get<index::value>(register_values);

            return bit_range_proxy<
                bit_range_type, typename register_type::storage_type>{ value };
        }
    }
};

};  // namespace regi
