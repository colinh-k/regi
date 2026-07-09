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
#include "regi/read.hpp"
#include "regi/read_request.hpp"
#include "regi/register.hpp"
#include "regi/register_block.hpp"
#include "regi/register_proxy.hpp"
#include "regi/write.hpp"
#include "regi/write_request.hpp"

#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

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

// TODO: decide a better place to put this definition. i dont rlly want to put
// it in its own literals.hpp since this is the only udl we envision
// defining...
namespace literals
{

// essentially just an alias for ""_cs but ""_L for 'Label', the indented
// use-case in this library
template <tmcpp::consteval_string Str>
consteval auto
operator""_L()
{
    return tmcpp::literals::operator""_cs < Str>();
}

};  // namespace literals

};  // namespace regi
