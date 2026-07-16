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

// represents a type with an id field
template <typename T>
concept IsIdentifier = requires() {
    { T::id } -> std::convertible_to<std::size_t>;
};

};  // namespace concepts

};  // namespace regi
