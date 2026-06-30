#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <span>

#include <expected>

#include <tuple>

#include "regi/bit_range.hpp"
#include "regi/bit_range_proxy.hpp"
#include "regi/concepts.hpp"
#include "regi/mputils.hpp"
#include "regi/read.hpp"
#include "regi/read_request.hpp"
#include "regi/register.hpp"
#include "regi/register_block.hpp"
#include "regi/register_proxy.hpp"
#include "regi/write.hpp"
#include "regi/write_request.hpp"
#include "regi/constexpr_string.hpp"

// TODO: add funcionality to specify access policy of bit fields, ie readonly,
// writeonly, etc. currently, everything is read-write
// TODO: we could also model more complex access behavior, like write to clear
// (? actually idk if this is a reasonable idea...)
// TODO: see if we can replace some static_assert() calls with c++20 concepts
// for nicer error messages
//
// TODO: note: when building the agregate read request type, remember that
// a user may read an entire register, in which case the bit_range id field
// would be empty. be sure to allow for this case
//
// TODO: look into using declval() and std::apply() in meta functions

// hardware register abstractions
namespace regi
{

// error code type returned by the bus when it cannot complete the io operation
// TODO: add more generic error cases
// TODO: is there a way to let the user specify the bus error type (in the bus
// concept below) ? (maybe a template parameter). if so, it would allow the
// user to create their own types for their application, without having to rely
// on this type
enum class bus_error : std::uint8_t
{
    error,
    timeout,
};

template <auto RegisterId, auto BitRangeId> struct register_identifier
{
    // TODO: this id field can be renamed after we refactor the group_by_id()
    // fn to accept a comparator to work with types without an explicit 'id'
    // field
    static constexpr std::size_t id = RegisterId;
    static constexpr std::size_t bit_range_id = BitRangeId;
};

};  // namespace regi
