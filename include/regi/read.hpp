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
    using register_storage_type = typename register_t::storage_type;

    return bus_type::template read<
        bit_range_t::template mask<register_storage_type>>(
        register_t::address);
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
}

// returns the bits of BitRange from the given register, using the given
// bus interface
// TODO: shouldnt the return type be the same as the BitRange's storage
// type ? so it can be an enum ?
// NOTE: to support multiple reads, we return
// a tuple (inside the std::expected) of the bit ranges in order, so users
// should use structured bindings to unpack
// TODO: returning a tuple is error prone: the user must refer to values in
// the same order as provided in the template parameter pack. it would be
// better to return an object that can perform lookups by name or by id/tag
// (this would require bit ranges to have an id/tag)
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
auto
read(read_request<RegisterBlock, Labels...>) -> std::expected<
    register_block_proxy<read_request<RegisterBlock, Labels...>>,
    typename RegisterBlock::bus_type::error_type>
{
    static_assert(sizeof...(Labels) > 0,
                  "at least 1 label is required to perform a read");

    // NOTE: for now, we issue a read on the bus for each bit range, which is
    // inefficient but yields correct behavior for now
    // TODO: figure out a way to coalesce multiple requests from the same
    // register but different ranges; ie a user could ask for "A"_L, "B"_L both
    // from register "R"_L, and we should issue a single read on the bus for
    // that register

    using request_type = read_request<RegisterBlock, Labels...>;

    return evaluate_expecteds(read_single<RegisterBlock, Labels>()...)
        .transform(
            [](const auto register_values_tuple)
            {
                return register_block_proxy<request_type>{
                    register_values_tuple
                };
            });

    // old todo comments but might be relevant still:
    // TODO: what happens when a caller asks for an id from the proxy that was
    // not specified in the read() call ? idk; it seems like it should be an
    // error, but currently, there is no way to prevent a user from doing that
    // TODO: (about above todo) it SHOULD be an error, since ranges which are
    // not specified in the read request will NOT be read via the bus, provided
    // the bus is implemented as expected by the user (ie only returning the
    // regsiter value after applying the mask)

    // TODO: if we make register_description inherit from bit_range, we should
    // add a note that register_descriptions are also accepted to perform a
    // read
}

};  // namespace regi
