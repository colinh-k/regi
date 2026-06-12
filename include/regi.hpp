#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <span>

#include <expected>

#include <algorithm>
#include <array>

// MetaProgramming Utils
namespace mputils
{

template <typename... T> struct list
{
};

};  // namespace mputils

// hardware register abstractions
namespace regi
{

// error code type returned by the bus when it cannot complete the io operation
// TODO: add more generic error cases
// TODO: is there some way to specify the error code type returned by the bus
// concept functions ? (maybe a template parameter)
enum class bus_error : std::uint8_t
{
    error,
    timeout,
};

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
template <typename T, typename RegisterDescription>
concept register_bus = requires(
    typename RegisterDescription::storage_type value,
    typename RegisterDescription::address_type address) {
    {
        T::template read<RegisterDescription::mask>(address)
    } -> std::same_as<
        std::expected<typename RegisterDescription::storage_type, bus_error>>;
    {
        T::template write<RegisterDescription::mask>(address, value)
    } -> std::same_as<std::expected<void, bus_error>>;
};

// creates a mask of integral type T in which the range of bits between index
// MSB (most sig bit, ie leftmost) and index LSB (least sig bit, ie rightmost)
// are set to 1; all other bits are 0.
// NOTE: MSB, LSB are 0-based indices, and they are inclusive
template <std::unsigned_integral StorageType, std::size_t MSB, std::size_t LSB>
[[nodiscard]] consteval auto
make_contiguous_bit_mask() -> StorageType
{
    static_assert(std::numeric_limits<StorageType>::digits > MSB,
                  "the leftmost bit index (MSB) must be less than the number "
                  "of bits in the underlying type T");
    static_assert(MSB >= LSB, "MSB and LSB must define a non-empty range");

    // algorithm explanation:
    // consider an invocation with T=uint8_t, MSB=3, LSB=1
    // (1) 0b1111'1111 [all bits mask]
    // (2) 0b0000'0111 [right shift by (8-3=5)]
    // (3) 0b0000'1110 [left shift by LSB=1]
    // done

    // TODO: i think this could be simplified to ((T{1} << (MSB - LSB)) - 1)

    const auto n_set_bits = MSB - LSB + 1;
    const auto n_unset_bits
        = std::numeric_limits<StorageType>::digits - n_set_bits;
    const auto all_bits_mask = std::numeric_limits<StorageType>::max();
    const auto lower_n_bits_mask = all_bits_mask >> n_unset_bits;
    const auto final_mask = lower_n_bits_mask << LSB;
    return final_mask;
}

// T must be big enough to fit the range [MSB,LSB]. RegisterType must be big
// enough to fit the range as well, but it can be larger, which is conveneient
// for combining ranges of smaller sizes into a larger register size
// TODO: instead of MSB/LSB, maybe we should specify the range with LSB and
// size ?
// TODO: i think we actually need the storage type for bit ranges, so we can
// specify enum values. if an enum is provided, then reading or writing enum
// values should work better with user code
template <std::unsigned_integral StorageType,
          std::size_t MSB,
          std::size_t LSB,
          has_mask... BitRanges>
struct bit_range
{
    using storage_type = StorageType;
    using subranges_type_list = mputils::list<BitRanges...>;

    // NOTE: StorageType must be at least big enough to fit the range
    // [MSB,LSB]
    // TODO: find some way to assert this is true. this way, we can provide a
    // nicer compiler error message for the user. currently, the error happens
    // inside the function, but the user probably doesnt know about those kinds
    // of details, so it would be hard to diagnose
    // TODO: the mask calcualtion should probably be templated on the
    // register's storage type. the storage type for this bit range might be an
    // enum, so templating the mask allows it to be the same type as the
    // register, which is useful since the mask and register value will be
    // operated on bitwise
    static constexpr auto mask
        = make_contiguous_bit_mask<StorageType, MSB, LSB>();
    // assert that the subranges fit within this range
    static_assert(((BitRanges::mask | ... | StorageType{ 0 }) & ~mask) == 0,
                  "sub ranges must fit inside this range");

    // read the bits of this range from the given value. bits of this range
    // are shifted to align with the LSB of the storage type
    [[nodiscard]] static constexpr auto
    read_range(StorageType value)
    {
        return static_cast<StorageType>((value & mask) >> LSB);
    }

    // sets the bits of this range to the given value in the given storage type
    // instance.
    // NOTE: the bits in value are relative to the range, ie if the range is
    // [5,3] in an 8-bit integer, then value=0b0000'0101 will set this bit
    // pattern: 0bXX10'1XXX and leave the other bits (marked X) unchanged
    //             [54 3] <- bit range indices
    // it is probably an error if value has bits set outside this bit range
    // TODO: perhsps instead of taking a reference to the target, we should
    // take a copy, and return a new instance with the bits written into the
    // target. this would require users to assign the return value back to
    // their target variable
    static constexpr auto
    write_range(StorageType &target, StorageType value)
    {
        target = static_cast<StorageType>(
            static_cast<StorageType>(target & ~mask)
            | static_cast<StorageType>(value << LSB));
    }
};

// a collection of bit_range's with an address which describe a hardware
// register represented with type T
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality
template <std::unsigned_integral StorageType,
          std::unsigned_integral auto Address,
          has_mask... BitRanges>
struct register_description
    : public bit_range<StorageType,
                       std::numeric_limits<StorageType>::digits - 1,
                       0,
                       BitRanges...>
{
    using storage_type = StorageType;
    using address_type = decltype(Address);
    static constexpr auto address = Address;

    template <typename X>
    static constexpr auto
    make_read_request()
    {
    }
};

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename T, typename Bus, typename... RegisterDescriptions>
    requires(register_bus<Bus, RegisterDescriptions> and ...)
struct register_block
{
    using bus_type = Bus;
};

template <typename RegisterBlock, typename Paths> struct read_request
{
};

template <typename RegisterDescription, register_bus<RegisterDescription> Bus>
auto
read() -> std::expected<typename RegisterDescription::storage_type, bus_error>
{
    return Bus::template read<RegisterDescription::mask>(
        RegisterDescription::address);
}

// returns the bits of BitRange from the given register, using the given bus
// interface
// TODO: shouldnt the return type be the same as the BitRange's storage type ?
// so it can be an enum ?
// TODO: shouldnt there be some kind of static check that the requested bit
// range(s) all belong to the given register ?
template <typename RegisterDescription, typename Bus, typename BitRange>
auto
read() -> std::expected<typename BitRange::storage_type, bus_error>
{
    return Bus::template read<BitRange::mask>(RegisterDescription::address)
        .transform(
            [](const auto reg_value)
            {
                // read the bit range from the register value
                return BitRange::read_range(reg_value);
            });
}

};  // namespace regi
