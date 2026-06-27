#pragma once

#include <algorithm>
#include <array>
#include <string>

namespace regi
{

template <std::size_t N> struct ConstexprString
{
    // TODO: would move semantics help when transferring the char buffer to
    // this object ?
    constexpr ConstexprString(char const (&str)[N])
    {
        std::copy_n(std::begin(str), N, std::begin(data));
    }

    template <std::size_t M>
    constexpr auto
    operator==(const ConstexprString<M> &other) const
    {
        // NOTE: we must use 'if constexpr' (instead of a single, compound
        // boolean expression) since operator== is not defined for std::array
        // with different sizes
        if constexpr (M == N)
        {
            return this->data == other.data;
        }
        else
        {
            return false;
        }
    }

    std::array<char, N> data{};
};

// TODO: should literals namespace be in a separate file ?
namespace literals
{

template <ConstexprString str>
constexpr auto
operator""_cs()
{
    return str;
}

};  // namespace literals

};  // namespace regi
