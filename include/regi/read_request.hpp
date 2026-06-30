#pragma once

#include "regi/concepts.hpp"
#include "regi/constexpr_string.hpp"
#include "regi/mputils.hpp"

namespace regi
{

// TODO: we should probably check at compile time if the list of given ids is
// unique
template <typename RegisterBlock, ConstexprString... BitRangeLabels>
struct read_request
{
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
