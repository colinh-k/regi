#pragma once

#include <concepts>
#include <expected>
#include <utility>

#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{
// TODO: move these to their own file
struct not_found final
{
};

struct not_unique final
{
};
};  // namespace regi

namespace regi
{

namespace concepts
{

// TODO: rename to bit_range_interface ?
template <typename T>
concept has_mask = requires {
    { T::mask };
};

// a concept for a type that can read and write registers of the given type.
// the register type contains within it information about the underlying
// register value type (ie uint8,uint16, etc) and address type which can be
// used to address a particular register on the bus
// TODO: write the bus concept to allow reading and writing multiple registers
// at once, ie allow 'burst' io operations. for now, we only allow single
// registers to be read/written
// TODO: rename to register_bus_interface ?
// NOTE: we now require that the bus type T has an error_type member which
// defines what type is returned when the bus encounters an error
template <typename T, typename RegisterDescription>
concept register_bus = requires(
    typename RegisterDescription::storage_type value,
    typename RegisterDescription::address_type address) {
    typename T::error_type;
    // the error_type must be constructible via {}
    { typename T::error_type{} };
    {
        T::template read<RegisterDescription::template mask<
            typename RegisterDescription::storage_type>>(address)
    } -> std::same_as<std::expected<typename RegisterDescription::storage_type,
                                    typename T::error_type>>;
    {
        T::template write<RegisterDescription::template mask<
            typename RegisterDescription::storage_type>>(address, value)
    } -> std::same_as<std::expected<void, typename T::error_type>>;
};

// storage types must be either integral types or scoped enum (ie 'enum
// class/struct'). signed integral types are allowed since it allows the user
// to use a signed register value in an expression more easily (TODO: test
// this)
//
// TODO: actually, i think we might try requiring the register storage type to
// be unsgined integral.
//
// enums are allowed since a register/bitrange might represent a set of
// enumerated values, and its easier for users to work with enum types. scoped
// enums in particular are required to better encourage users to use best
// practices (scped enums do not automaticlly convert to their underlying type)
template <typename T>
concept bit_range_storage = std::integral<T> or std::is_scoped_enum_v<T>;

template <typename T>
concept register_storage = std::unsigned_integral<T>;

// true if converting From to To results in a narrowing conversion (usually
// only relevant for integral types)
template <typename From, typename To>
concept narrows_to = not requires(From f) { To{ f }; };

// TODO: we should probably write a new concept (like
// compatible_storage_types<From, To>) which checks that either (1) the pair
// satisfy 'not narrows_to<From, To>' AND they are both integral (but note To
// must be unsigned_integral) types, or (2) the From type is a scoped enum AND
// its underlying type satisfies 'not narrows_to<UnderlyingFrom, To>'
//
// ultimately, we want to disallow a situation where From is an enum and its
// underlying type narrowly converts to the To type
// NOTE: precondition: From is bit_range_storage and To is register_storage
template <typename From, typename To>
concept compatible_storage_types
    = (std::is_scoped_enum_v<From>
       and (not narrows_to<std::underlying_type_t<From>, To>))
      or (std::integral<From> and (not narrows_to<From, To>));

// TODO: figure out a way to check it is a consteval_string
template <typename T>
concept Labeled = requires { T::label; };
// TODO: when implementing scoped labels, perhaps use the name QualifiedLabel
// to indicate a full label, ie a range within a register, or any nested range
// within a register or another range
// this way, we could make the udl into _ql ? for qualified label ?

};  // namespace concepts

};  // namespace regi
