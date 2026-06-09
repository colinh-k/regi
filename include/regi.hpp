#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <span>

#include <expected>

#include <algorithm>
#include <array>

// hardware register abstractions
namespace regi
{

// error code type returned by the bus when it cannot complete the io operation
// TODO: add more generic error cases
enum class bus_error : std::uint8_t
{
    error,
    timeout,
};

// TODO: rename to bit_range_interface ?
template <typename T, typename R>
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
template <typename T, typename RegisterDescription>
concept register_bus = requires(
    typename RegisterDescription::value_type value,
    typename RegisterDescription::address_type address) {
    {
        T::template read<RegisterDescription::mask>(address)
    } -> std::same_as<
        std::expected<typename RegisterDescription::value_type, bus_error>>;
    {
        T::template write<RegisterDescription::mask>(address, value)
    } -> std::same_as<std::expected<void, bus_error>>;
};

// creates a mask of integral type T in which the range of bits between index
// MSB (most sig bit, ie leftmost) and index LSB (least sig bit, ie rightmost)
// are set to 1; all other bits are 0.
// NOTE: MSB, LSB are 0-based indices, and they are inclusive
template <std::unsigned_integral T, std::size_t MSB, std::size_t LSB>
[[nodiscard]] consteval auto
make_contiguous_bit_mask() -> T
{
    static_assert(std::numeric_limits<T>::digits > MSB,
                  "the leftmost bit index (MSB) must be less than the number "
                  "of bits in the underlying type T");
    static_assert(MSB >= LSB, "MSB and LSB must define a non-empty range");

    // algorithm explanation:
    // consider an invocation with T=uint8_t, MSB=3, LSB=1
    // (1) 0b1111'1111 [all bits mask]
    // (2) 0b0000'0111 [right shift by (8-3=5)]
    // (3) 0b0000'1110 [left shift by LSB=1]
    // done

    const auto n_set_bits = MSB - LSB + 1;
    const auto n_unset_bits = std::numeric_limits<T>::digits - n_set_bits;
    const auto all_bits_mask = std::numeric_limits<T>::max();
    const auto lower_n_bits_mask = all_bits_mask >> n_unset_bits;
    const auto final_mask = lower_n_bits_mask << LSB;
    return final_mask;
}

// T must be big enough to fit the range [MSB,LSB]. RegisterType must be big
// enough to fir the range as well, but it can be larger, which is conveneient
// for combining ranges of smaller sizes into a larger register size
// TODO: instead of MSB/LSB, maybe we should specify the range with LSB and
// size ?
template <std::unsigned_integral T,
          std::size_t MSB,
          std::size_t LSB,
          has_mask<T>... BitRanges>
struct bit_range
{
    using value_type = T;

    // NOTE: RegisterType must be at least big enough to fit the range
    // [MSB,LSB]
    // TODO: find some way to assert this is true. this way, we can provide a
    // nicer compiler error message for the user. currently, the error happens
    // inside the function, but the user probably doesnt know about those kinds
    // of details, so it would be hard to diagnose
    constexpr static auto mask = make_contiguous_bit_mask<T, MSB, LSB>();

    // read the bits of this range from the given value
    [[nodiscard]] constexpr static auto
    read_range(T value)
    {
        return static_cast<T>((value & mask) >> LSB);
    }

    // sets the bits of this range to the given value in the given RegisterType
    // instance.
    // NOTE: the bits in value are relative to the range, ie if the range is
    // [5,3] in an 8-bit integer, then value=0b0000'0101 will set this bit
    // pattern: 0bXX10'1XXX and leave the other bits (marked X) unchanged
    //             [54 3] <- bit range indices
    // it is probably an error if value has bits set outside this bit range
    constexpr static auto
    write_range(T &target, T value)
    {
        target = static_cast<T>(static_cast<T>(target & ~mask)
                                | static_cast<T>(value << LSB));
    }
};

// a collection of bit_range's with an address which describe a hardware
// register represented with type T
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic
template <std::unsigned_integral T,
          std::unsigned_integral auto Address,
          has_mask<T>... BitRanges>
struct register_description
    : public bit_range<T, std::numeric_limits<T>::digits - 1, 0, BitRanges...>
{
    using value_type = T;
    using address_type = decltype(Address);
    constexpr static auto address = Address;
};

// a collection of registers all belonging to the same block, ie the same
// peripheral
template <typename T, typename Bus, typename... RegisterDescriptions>
    requires(... and register_bus<Bus, RegisterDescriptions>)
struct register_block
{
    using bus_type = Bus;
};

template <typename RegisterDescription, register_bus<RegisterDescription> Bus>
constexpr auto
read() -> std::expected<typename RegisterDescription::value_type, bus_error>
{
    return Bus::template read<RegisterDescription::mask>(
        RegisterDescription::address);
}

};  // namespace regi
