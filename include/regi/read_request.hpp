#pragma once

#include "regi/concepts.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

// TODO: we should probably check at compile time if the list of given ids is
// unique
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

    using block_type = RegisterBlock;
    // using labels = tmcpp::list<(
    //     std::integral_constant<decltype(BitRangeLabels),
    //     BitRangeLabels>)...>;

    using labels_as_types
        = tmcpp::list<std::integral_constant<decltype(Labels), Labels>...>;
    using registers
        = tmcpp::transform<label_to_register<block_type>, labels_as_types>;
    // TODO: for now, we reserve one spot in this list for each register we are
    // going to read; but that is inefficint. it would be much better to
    // coalese reads to the same register into a single read, which would
    // require refactoring this code
    using register_storage_types
        = tmcpp::transform<register_to_storage_type, registers>;

#if 0
    using labels = std::tuple<BitRangeLabels...>;

    template <typename Id>
    consteval static auto
    contains()
    {
        // TODO: is it possible to use std::is_same_v<> since we are comparing
        // types ? idk if it will recognize when two pairs are equivalent (ie
        // if and only if their ids are the same)
        return ((Id::id == Ids::id) or ... or false);
    }

    consteval static auto
    group_by_register()
    {
        return mputils::group_by_id<Ids...>();
    }
#endif
};

};  // namespace regi
