#pragma once

#include <concepts>
#include <cstdint>
#include <limits>

#include "regi/concepts.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

// creates a mask that fits in given storage type in which the range of bits
// between index MSB (most sig bit, ie leftmost) and index LSB (least sig bit,
// ie rightmost) are set to 1; all other bits are 0.
// NOTE: MSB, LSB are 0-based indices, and they are inclusive
template <std::unsigned_integral StorageType, std::size_t MSB, std::size_t LSB>
[[nodiscard]] consteval auto
make_contiguous_bit_mask() -> StorageType
{
    static_assert(std::numeric_limits<StorageType>::digits > MSB,
                  "the leftmost bit index (MSB) must be less than the number "
                  "of bits in the underlying storage type");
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
//
// TODO: the user interface would be better if instead of requiring the user to
// specify the register to which each bit range belongs, we require the user to
// specify which bit ranges belong to the register descipriton during the
// declaration of that register. this way we can avoid passing the register
// type to each bit range, and instead only pass each bit range type once to
// the register. the only issue is idk how to access the register descipriotn
// from the bit range, ie the user will call read() on a field type, and we
// must somehow determine which register to which the range belongs in order to
// call read() on the bus and ultimately read the bit range value
//
// TODO: somehow we need to constrain what types Id is allowed to be... it
// should be unique among ranges in a register, right ? it should not be types
// like int, double, etc; it should be a struct like 'struct MyBitRangeId1'
//
// TODO: i noticed that when MSB < LSB, the static assertion occurs when the
// register_description type gets used, which is a bit strange. i would prefere
// if it occurred when the bit_range type alias gets declared, but that might
// not be possible
//
// NOTE: the [MSB,LSB] range is relative to the register's storage type, which
// is known eventually when this bit range gets combined into a register type.
// therefore, the storage type of this bit range may be smaller than the
// containing register storage type
template <tmcpp::consteval_string Label,
          std::unsigned_integral StorageType,
          std::size_t MSB,
          std::size_t LSB,
          typename... SubBitRanges>
struct bit_range
{
    static constexpr auto label = Label;

    // using register_description_type = RegisterDescription;
    using storage_type = StorageType;
    // TODO: assert that the sub ranges all fit within this range. make sure
    // that all the sub range's storage types also fit within this storage type
    using sub_bit_ranges = std::tuple<SubBitRanges...>;

    // NOTE: StorageType must be at least big enough to fit the range
    // [MSB,LSB]
    // TODO: the mask calcualtion should probably be templated on the
    // register's storage type. the storage type for this bit range might be an
    // enum, so templating the mask allows it to be the same type as the
    // register, which is useful since the mask and register value will be
    // operated on bitwise
    template <typename RegisterStorageType>
    static constexpr auto mask
        = make_contiguous_bit_mask<RegisterStorageType, MSB, LSB>();

    // read the bits of this range from the given value. bits of this range
    // are shifted to align with the LSB of the storage type
    template <typename RegisterStorageType>
    [[nodiscard]] static constexpr auto
    get(RegisterStorageType value)
    {
        return static_cast<StorageType>((value & mask<RegisterStorageType>)
                                        >> LSB);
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
    template <typename RegisterStorageType>
    static constexpr auto
    set(RegisterStorageType &target, StorageType value)
    {
        // TODO: we should do (mask & (value << LSB)) instead of just (value <<
        // LSB) so that the provided value is guaranteed to not affect other
        // bits outside this range
        target = static_cast<StorageType>(
            static_cast<StorageType>(target & ~mask<RegisterStorageType>)
            | static_cast<StorageType>(value << LSB));
    }
};

};  // namespace regi
