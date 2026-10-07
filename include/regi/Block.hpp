#pragma once

#include "regi/BlockProxy.hpp"
#include "regi/ReadRequest.hpp"
#include "regi/concepts.hpp"
#include "regi/identifier.hpp"

#include <type_traits>

#include "regi/utility.hpp"
#include "tmcpp/algorithm.hpp"
#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename BusType, typename... RegisterTypes>
    requires(concepts::register_bus<BusType, RegisterTypes> and ...)
struct Block
{
    using bus_type = BusType;
    using register_types = tmcpp::list<RegisterTypes...>;

  private:
    // NOTE: invariant: the labels of all ranges within this block must be
    // unique, even across different registers. we can check that by computing
    // a list of all Ranges by concatenating across all the lists of ranges in
    // the Registers. then compare the size of this list to the size of the
    // same list with duplicates removed; these will be the same size iff each
    // Range has a unique label
    using flattened_range_types
        = tmcpp::concatenate<typename RegisterTypes::range_types...>;
    using unique_range_types_by_label
        = tmcpp::remove_duplicates_if<flattened_range_types,
                                      []<typename T, typename U>
                                      { return T::label == U::label; }>;
    static_assert(tmcpp::size_v<flattened_range_types>
                      == tmcpp::size_v<unique_range_types_by_label>,
                  "the labels of all ranges within this block must be unique, "
                  "even across different registers");

  public:
    template <tmcpp::consteval_string... Labels>
    [[nodiscard]] constexpr auto
    operator()(identifier<Labels>...) const
    {
        static_assert(sizeof...(Labels) > 0,
                      "creating a read request requires at least one label");

        // TODO: should we perform some checks here so the user gets nicer
        // error messages ? like if we pass multiple of the same label (which
        // would be a redundant read), or if user passes labels that dont exist
        // ? for now, those checks happen in read_request<>
        return ReadRequest<Block, Labels...>{};
    }

    // build a register block proxy using the given values. usually
    // subsequently passed to regi::write()
    //
    // NOTE: whatever value you specify for a given label will be statically
    // cast to the bit_range's storage type, which might yield truncation or
    // other strange behavior so BE MINDFUL
    // TODO: (about above note): is it possible to check at compile time that
    // the provided value type does NOT get truncated when cast ? it would only
    // be able to check based on type, like providing a uint32 value for a
    // Range with storage type uint8 should obviously be an error (right ??)
    //
    // TODO: maybe create a function make_write_request() and call that from
    // this operator, so the user has an alternative method to obtain a
    // write_request without using operator()
    // perhaps make_write_request() can take in pairs of Label-Value instead of
    // requiring the user to use the udl, which is a bit cumbersome
    //
    // TODO: find some way to emit a nice error when the user passes labels AND
    // labels-with-values to operator(). i think currently the compiler will
    // fail with a poor quality message, and the user might get confused whats
    // wrong. it only makes sense to pass just labels (which invokes the other
    // overload) or labels-with-values (this overload), but not mixing both
    template <tmcpp::consteval_string... Labels,
              concepts::bit_range_storage... ValueTypes>
    [[nodiscard]] constexpr auto
    operator()(
        identifier_with_value<Labels, ValueTypes>... value_containers) const
    {
        static_assert(sizeof...(value_containers) > 0,
                      "creating a write request requires at least one label");

        using request_type = ReadRequest<Block, Labels...>;
        auto proxy = BlockProxy<request_type>{};

        // some fold-expression magic to insert all the values into the proxy
        const auto assign_to_proxy
            = [&proxy]<tmcpp::consteval_string Label,
                       concepts::bit_range_storage ValueType>(
                  identifier_with_value<Label, ValueType> &value_container)
        {
            using range_type = find_range_in_block_by_label<Block, Label>;
            using range_storage_type = typename range_type::storage_type;
            proxy[identifier<Label>{}]
                = static_cast<range_storage_type>(value_container.value);
        };

        (assign_to_proxy(value_containers), ...);

        return proxy;
    }

    // NOTE: this is not very useful if the user mixes udl and string literals
    // in a single call, since the compiler will match none of our overloads,
    // which gives the user the error: "no matching function call" (or similar)
    // instead of telling them to use the udl
    template <std::size_t... N>
    constexpr auto
    operator()(const char (&...str)[N]) const
    {
        static_assert(false, "did you forget to use the udl '_i' ?");
    }
};

};  // namespace regi
