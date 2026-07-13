#pragma once

#include "tmcpp/tmcpp.hpp"

namespace regi
{

template <tmcpp::consteval_string Label> struct identifier
{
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
