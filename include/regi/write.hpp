#pragma once

#include <tuple>

#include "regi/BlockProxy.hpp"
#include "regi/utility.hpp"

namespace regi
{

// perform a write of the given value to the bit range with the given label
// inside the given block
#if 0
template <typename BlockType, tmcpp::consteval_string Label>
auto
write_single(const auto &proxy)
{
    using bus_type = typename BlockType::bus_type;
    using register_type
        = find_register_for_range_in_block_by_label<BlockType, Label>;
    using bit_range_type = find_range_in_block_by_label<BlockType, Label>;
    using register_storage_type = typename register_type::storage_type;

    // lookup the REGISTER (not bit_range) value from the proxy, which is what
    // we want to send on the bus
    const auto value = proxy[identifier<register_type::label>{}];

    return bus_type::template write<
        bit_range_type::template mask<register_storage_type>>(
        register_type::address, value);
};
#endif

// the write mask is computed as the bitwise-OR of all the masks in the given range types. the range types should all belong to the given register type (of course)
template <typename BlockType, typename RegisterType, typename... RangeTypes>
auto
write_single(const auto &proxy, tmcpp::list<RangeTypes...>)
{
    using bus_type = typename BlockType::bus_type;
    using register_storage_type = typename RegisterType::storage_type;

    // lookup the REGISTER (not bit_range) value from the proxy, which is what
    // we want to send on the bus
    const auto value = proxy[identifier<RegisterType::label>{}];

    constexpr auto total_mask
        = (RangeTypes::template mask<register_storage_type> | ...);

    return bus_type::template write<total_mask>(
        RegisterType::address, value);
};

// since this is intended to combine std::expected objects from several write()
// calls, we know the value type is void for each of them.
// NOTE: this implenmtation assumes all error types are the same (namely, E)
// TODO: we should rename this fn. it does almost the same thing as
// evaluate_expecteds from read.hpp. we disambiguate these functions via the
// requires() clause, since std::expected from write() calls have void value
// type
template <typename... Ts, typename E>
    requires(std::is_void_v<Ts> and ... and true)
[[nodiscard]] auto
evaluate_expecteds(const std::expected<Ts, E>... expecteds)
    -> std::expected<void, E>
{
    auto first_error = E{};
    const auto all_are_valid
        = ((expecteds.has_value() or (first_error = expecteds.error(), false))
           and ...);

    if (all_are_valid)
    {
        return {};
    }

    return std::unexpected(first_error);
}

// TODO: decide if we want to use a requires() clause or static_assert() to
// assert the list of labels is nonempty. static assert lets us emit an
// error message, so that might be better, but requires is cooler imo
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
[[nodiscard]] auto
write(const BlockProxy<ReadRequest<RegisterBlock, Labels...>> proxy)
{
    static_assert(sizeof...(Labels) > 0,
                  "at least 1 label is required to perform a write");

    // TODO: extracting the value from proxy via operator[] by constructing
    // identifier<>{} seems very hacky... find a better design. rn i dont like
    // the whole identifier<> concept
    // return evaluate_expecteds((write_single<RegisterBlock, Labels>(proxy))...);

    using request_type = ReadRequest<RegisterBlock, Labels...>;
    using range_types_grouped_by_register =
        typename request_type::range_types_grouped_by_register;
    using register_types = typename request_type::register_types;

    return [&proxy]<std::size_t... I>(std::index_sequence<I...>)
    {
        return evaluate_expecteds((write_single<RegisterBlock, tmcpp::at<I, register_types>>(proxy, tmcpp::at<I, range_types_grouped_by_register>{}))...);
    }(std::make_index_sequence<range_types_grouped_by_register::size>{});


    // TODO: when we implment access policies, check before writing that the
    // requested configuration does not result in a read-modify-write if the
    // register is write-only. a rmw happens when the mask does not extend to
    // the entire register, so the bus will see that we do not touch some bits,
    // which means the bus must first read the current register value so
    // unintended bits do not get overwritten
    // TODO: find out if it is guaranteed that all unsigned_integral types are
    // initialzed to 0 with {} initialization (i think they are)
}

};  // namespace regi
