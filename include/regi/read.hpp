#pragma once

#include <expected>
#include <optional>

#include "regi/BlockProxy.hpp"
#include "regi/ReadRequest.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

// perform a read of the bit range with the given label inside the given block
template <typename BlockType, tmcpp::consteval_string Label>
auto
read_single()
{
    using bus_type = typename BlockType::bus_type;
    using register_type
        = find_register_for_range_in_block_by_label<BlockType, Label>;
    // using register_type =
    //     typename BlockType::template find_register_by_label<Label>;
    using bit_range_type = find_range_in_block_by_label<BlockType, Label>;
    // using bit_range_type =
    //     typename BlockType::template find_bit_range_by_label<Label>;
    using register_storage_type = typename register_type::storage_type;

    return bus_type::template read<
        bit_range_type::template mask<register_storage_type>>(
        register_type::address);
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
        // TODO: is std::move() really necessary here ?
        return std::make_tuple(std::move(expecteds.value())...);
    }

    return std::unexpected(first_error);
}

// returns a proxy object containing each of the registers that contain the
// given bit ranges (specified by label). read occurs over the register block's
// bus
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
[[nodiscard]] auto
read(ReadRequest<RegisterBlock, Labels...>)
{
    static_assert(sizeof...(Labels) > 0,
                  "at least 1 label is required to perform a read");

    // NOTE: for now, we issue a read on the bus for each bit range, which is
    // inefficient but yields correct behavior for now
    // TODO: figure out a way to coalesce multiple requests from the same
    // register but different ranges; ie a user could ask for "A"_L, "B"_L both
    // from register "R"_L, and we should issue a single read on the bus for
    // that register

    using request_type = ReadRequest<RegisterBlock, Labels...>;

    // TODO: we need to combine all labels from the same register into a single
    // read. all we need is a combined mask and the common parent register to
    // perform the read on the bus
    // TODO: (related to above) first we should group together labels from the
    // same register. then fold over those groups ? then for each group,
    // compute the combined mask ?

    return evaluate_expecteds(read_single<RegisterBlock, Labels>()...)
        .transform(
            [](const auto register_values_tuple)
            {
                static_assert(
                    std::is_same_v<
                        std::remove_cvref_t<decltype(register_values_tuple)>,
                        typename request_type::register_storage_types>,
                    "uhoh !!");
                return BlockProxy<request_type>{ register_values_tuple };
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
