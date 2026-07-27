#pragma once

#include "regi/concepts.hpp"

#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"
#include <type_traits>

namespace regi
{

// TODO: perhaps we could move all/most of the type aliases computed in this
// read_request to a new 'request' type, since write_request will also need to
// compute these types. this would allow register_block_proxy to depend on
// 'request', instead of read_request, which makes more sense considering
// register_block_proxy can also be initialized from a write_request

// TODO: we should probably check at compile time if the list of given ids is
// unique
// TODO: check each label exists in the block
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
struct read_request
{
    // helpers
    // yields the register
    template <typename Block> struct label_to_register
    {
        // NOTE: we need to use the typename version of labels (aka
        // std::integral_constant<>) since invokable metafunctions require type
        // template params (ie NOT nttp)
        // TODO: currently, we rely on the find_register_by_label<> fn to abort
        // if the label is not found, since we dont check that here
        template <typename WrappedBitRangeLabel>
        using invoke = typename Block::template find_register_by_label<
            WrappedBitRangeLabel::value>;
    };

    struct register_to_storage_type
    {
        template <typename Register>
        using invoke = typename Register::storage_type;
    };

    struct is_not_unique_or_not_found
    {
        template <typename T>
        using invoke = std::bool_constant<std::is_same_v<T, not_unique>
                                          or std::is_same_v<T, not_found>>;
    };

    using block_type = RegisterBlock;

    using labels_as_types
        = tmcpp::list<std::integral_constant<decltype(Labels), Labels>...>;
    using registers
        = tmcpp::transform<label_to_register<block_type>, labels_as_types>;

    // check that all labels were successfully converted to their register
    // types (programmer error if not)
    // we do this by checking we cannot find any types which are not_unique or
    // not_found
    static_assert(
        std::is_same_v<tmcpp::find_if<is_not_unique_or_not_found, registers>,
                       tmcpp::not_found>,
        "at least one provided label was either not found in this block or "
        "was not unique among labels in this block");

    // TODO: for now, we reserve one spot in this list for each register we
    // are going to read; but that is inefficint. it would be much better
    // to coalese reads to the same register into a single read, which
    // would require refactoring this code
    using register_storage_types
        = tmcpp::transform<register_to_storage_type, registers>;

    using register_storage_types_tuple
        = tmcpp::rename<register_storage_types, std::tuple>;
};

};  // namespace regi
