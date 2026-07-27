#pragma once

#include "tmcpp/tmcpp.hpp"

#include "regi/concepts.hpp"

namespace regi
{

// TODO: a better name for these might be label_container ? and
// label_container_with_value ?

// TODO: is it possible to add an overload that checks assignment to a 'const
// *char[N]' (or whatever the string literal type is) ? then, we could static
// assert false to generate an error telling the user they probably forgot to
// use the udl _i
template <tmcpp::consteval_string Label, concepts::bit_range_storage T>
struct identifier_with_value
{
    T value;
};

template <tmcpp::consteval_string Label> struct identifier
{
    template <concepts::bit_range_storage T>
    constexpr auto
    operator=(const T &value) const
    {
        return identifier_with_value<Label, T>{ value };
    }
};

// TODO: decide a better place to put this definition. i dont rlly want to put
// it in its own literals.hpp since this is the only udl we envision
// defining...
namespace literals
{

// ""_i, shorthand for identifier
template <tmcpp::consteval_string Str>
consteval auto
operator""_i()
{
    return identifier<Str>{};
    // return tmcpp::literals::operator""_cs < Str>();
}

};  // namespace literals

};  // namespace regi
