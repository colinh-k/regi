#pragma once

#include <expected>
#include <optional>

#include "regi/read_request.hpp"

#include "regi/register_block_proxy.hpp"

#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{

// yields the register
template <typename RegisterBlock> struct label_to_register
{
    // NOTE: we need to use the typename version of labels (aka
    // std::integral_constant<>) since invokable metafunctions require type
    // template params (ie NOT nttp)
    // TODO: currently, we rely on the find_register_by_label<> fn to abort if
    // the label is not found, since we dont check that here
    template <typename WrappedBitRangeLabel>
    using invoke = typename RegisterBlock::template find_register_by_label<
        WrappedBitRangeLabel::value>;
};

struct register_to_storage_type
{
    template <typename Register>
    using invoke = typename Register::storage_type;
};

// perform a read of the bit range with the given label inside the given block
template <typename BlockType, tmcpp::consteval_string Label>
auto
read_single()
{
    using bus_type = typename BlockType::bus_type;
    using register_t =
        typename BlockType::template find_register_by_label<Label>;
    using bit_range_t =
        typename BlockType::template find_bit_range_by_label<Label>;

    return bus_type::template read<bit_range_t::mask>(register_t::address);
};

// assumes all expecteds have the same error type E
// returns a tuple of all the expecteds' values, or the first error value if an
// error exists
// NOTE: this approach evaluates all read() calls on the bus, then
// processes their results (ie deal with value or error)
// TODO: see if there is a better approach that avoids evaluating a read() call
// on the bus if a previous read failed, which is essentially short-circuit
// evaulation; chances are if one read() call fails, then subsequent calls in a
// short time window will also fail, so short circuit might save time
// TODO: rename to some clever, monadic-sounding name, like all_or, or and_all,
// or smthn like that
template <typename... Ts, typename E>
auto
evaluate_expecteds(const std::expected<Ts, E>... expecteds)
    -> std::expected<std::tuple<Ts...>, E>
{
    auto first_error = E{};
    const auto all_are_valid
        = ((expecteds.has_value() or (first_error = expecteds.error(), false))
           and ...);

    if (all_are_valid)
    {
        return std::make_tuple(std::move(expecteds.value())...);
    }

    return std::unexpected(first_error);

#if 0
    // check if there is any expected with an error. if so, return that error
    const auto error_opt
        = ((expecteds.has_value() ? std::nullopt
                                  : std::optional{ expecteds.error() })
           or ...);
    if (error_opt)
    {
        return std::unexpected(*error_opt);
    }

    return std::make_tuple(std::move(expecteds.value())...);
#endif
}

// returns the bits of BitRange from the given register, using the given
// bus interface
// TODO: shouldnt the return type be the same as the BitRange's storage
// type ? so it can be an enum ? NOTE: to support multiple reads, we return
// a tuple (inside the std::expected) of the bit ranges in order, so users
// should use structured bindings to unpack
// TODO: returning a tuple is error prone: the user must refer to values in
// the same order as provided in the template parameter pack. it would be
// better to return an object that can perform lookups by name or by id/tag
// (this would require bit ranges to have an id/tag)
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
auto
read(read_request<RegisterBlock, Labels...>)
// -> std::expected<
//     typename BitRanges::register_description_type::storage_type,
//     bus_error>
{
#if 0
    static_assert(sizeof...(Label) > 0,
                  "at least 1 label is required to perform a read");
#endif

    // NOTE: for now, we issue a read on the bus for each bit range, which is
    // inefficient but yields correct behavior for now
    // TODO: figure out a way to coalesce multiple requests from the same
    // register but different ranges; ie a user could ask for "A"_L, "B"_L both
    // from register "R"_L, and we should issue a single read on the bus for
    // that register

    using request_type = read_request<RegisterBlock, Labels...>;
    // using block_type = RegisterBlock;
    // using bus_type = typename block_type::bus_type;

    return evaluate_expecteds(read_single<RegisterBlock, Labels>()...)
        .transform(
            [](const auto register_values_tuple)
            {
                return register_block_proxy<request_type>{
                    register_values_tuple
                };
            });

#if 0
    // NOTE: for now, we only allow the user to read from a single bit range
    // (ie we are given 1 label). this is meant to make it easier to figure out
    // how to handle multi-label reading
    using register1_t =
        typename block_type::template find_register_by_label<Label1>;
    using bit_range1_t =
        typename block_type::template find_bit_range_by_label<Label1>;
    auto exp1
        = bus_type::template read<bit_range1_t::mask>(register1_t::address);

    using register2_t =
        typename block_type::template find_register_by_label<Label2>;
    using bit_range2_t =
        typename block_type::template find_bit_range_by_label<Label2>;
    auto exp2 = exp1.and_then(
        [](const auto exp1_value)
        {
            return bus_type::template read<bit_range2_t::mask>(
                       register2_t::address)
                .transform(
                    [&exp1_value](const auto register_value)
                    {
                        return register_block_proxy<request_type>{
                            { exp1_value, register_value }
                        };
                    });
        });

    return exp2;
#endif

    // code from attempts to implement multi-label reading
#if 0
    using request = read_request<RegisterBlock, Labels...>;

    // get a list<> of register types within the block, one for each of the
    // given labels
    // TODO: is it possible to perform a single tmcpp::transform<> on a metafn
    // that takes a label and yields the storage type for its container
    // register ? might be cleaner
    using labels_as_types
        = tmcpp::list<std::integral_constant<decltype(Labels), Labels>...>;
    using registers
        = tmcpp::transform<label_to_register<block_type>, labels_as_types>;
    using storage_types
        = tmcpp::transform<register_to_storage_type, registers>;
    // convert to std::tuple<> since we need concrete storage to save values
    auto concrete_storage_types = tmcpp::rename<storage_types, std::tuple>{};

    auto proxy = register_block_proxy<request>{};

    return bus_type{};
#endif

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
