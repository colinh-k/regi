#pragma once

namespace regi
{

// NOTE: an object which represents a single bit range in a single register.
// the underlying register value must exist for the lifetime of this object
template <typename BitRange, typename RegisterStorageType> struct RangeProxy
{
    using storage_type = typename BitRange::storage_type;

    RegisterStorageType &register_value;

    constexpr explicit RangeProxy(RegisterStorageType &r) : register_value{ r }
    {
    }

    // TODO: determine if this is necessary; idk but i think by deleting this
    // ctor, we forbid users from constructing this object using a temporary,
    // which will go out of scope probably before we ever attempt to use this
    // object (right ?)
    constexpr RangeProxy(RegisterStorageType &&r) = delete;

    [[nodiscard]] constexpr
    operator storage_type() const
    {
        return BitRange::get(register_value);
    }

    [[nodiscard]] constexpr auto
    operator=(const storage_type bit_range_value)
    {
        BitRange::set(register_value, bit_range_value);
    }
};

};  // namespace regi
