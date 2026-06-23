#pragma once

#include "regi/read_request.hpp"

namespace regi
{

// returns the bits of BitRange from the given register, using the given bus
// interface
// TODO: shouldnt the return type be the same as the BitRange's storage type ?
// so it can be an enum ?
// NOTE: to support multiple reads, we return a tuple (inside the
// std::expected) of the bit ranges in order, so users should use structured
// bindings to unpack
// TODO: returning a tuple is error prone: the user must refer to values in the
// same order as provided in the template parameter pack. it would be better to
// return an object that can perform lookups by name or by id/tag (this would
// require bit ranges to have an id/tag)
template <typename RegisterDescription, typename Bus, typename... IdPairs>
auto
read(read_request<IdPairs...>)
// -> std::expected<
//     typename BitRanges::register_description_type::storage_type,
//     bus_error>
{
    static_assert(sizeof...(IdPairs) > 0,
                  "at least 1 id pair is required to perform a read");

#if 0
    // TODO: omg this looks so hacky..
    constexpr auto bit_ranges = std::tuple_cat(
        std::tuple<decltype(RegisterDescription::template get_bit_range_by_id<
                            BitRangeIds>())>{}...);

    // note: we wrap this in an immediately-invoked lambda since we
    // want to use BitRanges as a parameter pack
    // TODO: since updating to return a proxy, we no longer actually need the
    // bit range ids (the caller needs them to read the ranges of interest from
    // the proxy). we can probably remove this lambda wrapper, and the
    // BitRangeIds param. UPDATE: actually we still need it to calculate the
    // bit mask
    // TODO: when we refactor to allow reg-id/range-id pairs, we might need the
    // bit range ids back but idk,,,,
    // TODO: perhaps a better interface would be: the caller asks for a certain
    // list of registers to be read, then we return a register proxy for each
    // register. then the caller can extract the ranges from their register...
    // but this goes against everything we have been building toward
    //
    // TODO: what happens when a caller asks for an id from the proxy that was
    // not specified in the read() call ? idk; it seems like it should be an
    // error, but currently, there is no way to prevent a user from doing that
    // TODO: (about above todo) it SHOULD be an error, since ranges which are
    // not specified in the read request will NOT be read via the bus, provided
    // the bus is implemented as expected by the user (ie only returning the
    // regsiter value after applying the mask)
    return []<typename... BitRanges>(std::tuple<BitRanges...>)
    {
        constexpr auto total_mask = (BitRanges::mask | ...);

        return Bus::template read<total_mask>(RegisterDescription::address)
            .transform(
                [](const auto reg_value)
                {
                    return register_proxy<RegisterDescription,
                                          read_request<BitRangeIds...>>{
                        reg_value
                    };
                });
    }(bit_ranges);
#endif

#if 0
    // TODO: add functionality to allow reading from multiple registers

    // TODO: if we make register_description inherit from bit_range, we should
    // add a note that register_descriptions are also accepted to perform a
    // read
    static_assert(sizeof...(BitRanges) > 0,
                  "at least 1 bit range is required to perform a read");

    using FirstBitRange = std::tuple_element_t<0, std::tuple<BitRanges...>>;
    // NOTE: for now, we assume register_descriptions with the same address are
    // equivalent.
    // TODO: is there a better test to check all the ranges belong to the same
    // register ?
    static_assert(((BitRanges::register_description_type::address
                    == FirstBitRange::register_description_type::address)
                   and ...),
                  "all bit ranges must belong to the same register for a read "
                  "operation");

    // TODO: do we have to set a default value for the mask expansion, ie
    // storage_type{} ? i think this is only necessary if we pass zero bit
    // ranges... remember to chagne this in write() if we change it here
    constexpr auto total_mask = (BitRanges::mask | ...);

    return Bus::template read<total_mask>(
               FirstBitRange::register_description_type::address)
        .transform(
            [](const auto reg_value)
            {
                // read each bit range from the register value
                return std::tuple{ BitRanges::get(reg_value)... };
            });
#endif
}

};  // namespace regi
