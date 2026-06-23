#pragma once

#include <tuple>

namespace regi
{

// NOTE: value is the value of the bit range that will be written (not shifted
// to the range's position in the register)
// TODO: decide if we want to use a requires() clause or static_assert() to
// assert the list of bitranges is nonempty. static assert lets us emit an
// error message, so that might be better, but requires is cooler imo
template <typename Bus, typename... BitRanges>
    requires(sizeof...(BitRanges) > 0)
auto
write(typename BitRanges::storage_type... values)
{
    using FirstBitRange = std::tuple_element_t<0, std::tuple<BitRanges...>>;
    static_assert(
        ((BitRanges::register_description_type::address
          == FirstBitRange::register_description_type::address)
         and ...),
        "all bit ranges must belong to the same register for a write "
        "operation");

    // TODO: when we implment access policies, check before writing that the
    // requested configuration does not result in a read-modify-write if the
    // register is write-only. a rmw happens when the mask does not extend to
    // the entire register, so the bus will see that we do not touch some bits,
    // which means the bus must first read the current register value so
    // unintended bits do not get overwritten
    // TODO: find out if it is guaranteed that all unsigned_integral types are
    // initialzed to 0 with {} initialization (i think they are)
    auto reg_value =
        typename FirstBitRange::register_description_type::storage_type{};
    (BitRanges::set(reg_value, values), ...);
    constexpr auto total_mask = (BitRanges::mask | ...);

    return Bus::template write<total_mask>(
        FirstBitRange::register_description_type::address, reg_value);
}

};  // namespace regi
