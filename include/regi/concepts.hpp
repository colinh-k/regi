#pragma once

#include <concepts>
#include <expected>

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

};  // namespace concepts

};  // namespace regi
