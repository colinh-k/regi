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

// TODO: we should check globally (ie at the struct-level) that each register
// has a unique label in this block. note that each register internally asserts
// its bit ranges are unique by label.
// TODO: we need a way to assert that all labels in the entire block are unique
// NOTE: following these todo's should allow us to simplify our code, since we
// wont need to error check for multiple matches during tmcpp search algorithms
// since we will already know the label either exists once or not at all in
// this block

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename BusType, typename... RegisterTypes>
    requires(concepts::register_bus<BusType, RegisterTypes> and ...)
struct Block
{
    using bus_type = BusType;
    using register_types = tmcpp::list<RegisterTypes...>;
    // this is only rlly used by the read request for now, but its so much
    // easier to declare this type here than to use tmp to construct it
    // TODO: itll take more thought, but itd be cleaner to just derive this
    // type where it is needed, perhaps using tmcpp::transform on
    // register_types
    // NOTE: this is a list of lists of Range types
    using range_types = tmcpp::list<typename RegisterTypes::range_types...>;

    // NOTE: invariant: the labels of all ranges within this block must be
    // unique, even across different registers
    // TODO: perform a check that the invariant holds before proceeding

#if 0
    template <tmcpp::consteval_string BitRangeLabel>
    struct register_has_label_equal_to
    {
        // invokable template metafunction; takes a register type and returns
        // true if that register contains the outer label template param
        template <typename RegisterType>
        using invoke = std::bool_constant<not std::is_same_v<
            typename RegisterType::template find_bit_range_by_label<
                BitRangeLabel>,
            tmcpp::not_found>>;
    };

    // returns the bit range type that has the given label, or tmcpp::not_found
    // if not found in this block
    // TODO: this fn could probably be written in terms of
    // find_register_by_label<> since it's mostly the same code except here, we
    // call find_bit_range_by_label<> on the found register
    template <tmcpp::consteval_string BitRangeLabel>
    using find_bit_range_by_label = decltype([](){
        // first find the registers which contain the given label (might be multiple, which is a user error)
        using found_registers = tmcpp::filter<register_has_label_equal_to<BitRangeLabel>, register_types>;

        if constexpr (found_registers::size > 1) {
            // static_assert(found_registers::size > 1, "multiple bit ranges have the same label in this block; bit range labels must be unique within blocks");
            return not_unique{};
        } else if constexpr (found_registers::size == 1) {
            // use the found register type to lookup the bit range
            using found_register = found_registers::template at<0>;
            return typename found_register::template find_bit_range_by_label<BitRangeLabel>{};
        } else {
            return tmcpp::not_found{};
        }
    }());

    template <tmcpp::consteval_string BitRangeLabel>
    using find_register_by_label = decltype([](){
        // first find the registers which contain the given label (might be multiple, which is a user error)
        using found_registers = tmcpp::filter<register_has_label_equal_to<BitRangeLabel>, register_types>;

        if constexpr (found_registers::size > 1) {
            // static_assert(found_registers::size > 1, "multiple registers in this block contain the same label; labels must be unique across all registers and bit ranges in this block");
            return not_unique{};
        } else if constexpr (found_registers::size == 1) {
            // use the found register type to lookup the bit range
            using found_register = typename found_registers::template at<0>;
            return found_register{};
        } else {
            // static_assert(found_registers::size == 0, "the given label does not belong to any register in this block");
            return not_found{};
        }
    }());
#endif

    template <tmcpp::consteval_string... Labels>
    [[nodiscard]] constexpr auto
    operator()(identifier<Labels>...) const
    {
        static_assert(sizeof...(Labels) > 0,
                      "creating a read request requires at least one label");

        // TODO: should we perform some checks here so the user gets nicer
        // error messages ? like if we pass multiple labels (which would be a
        // redundant read), or if user passes labels that dont exist ? for now,
        // those checks happen in read_request<>
        return ReadRequest<Block, Labels...>{};
    }

    // build a register block proxy using the given values. usually
    // subsequently passed to regi::write()
    //
    // NOTE: whatever value you specify for a given label will be statically
    // cast to the bit_range's storage type, which might yield truncation or
    // other strange behavior so BE MINDFUL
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

        // TODO: should we perform some checks here so the user gets nicer
        // error messages ? like if we pass multiple labels (which would be a
        // redundant read), or if user passes labels that dont exist ? for now,
        // those checks happen in read_request<>

        using request_type = ReadRequest<Block, Labels...>;
        auto proxy = BlockProxy<request_type>{};

        // some fold-expression magic to insert all the values into the proxy
        const auto assign_to_proxy
            = [&proxy]<tmcpp::consteval_string Label,
                       concepts::bit_range_storage ValueType>(
                  identifier_with_value<Label, ValueType> &value_container)
        {
            using range_type = find_range_in_block_by_label<Block, Label>;
            // using range_type = find_bit_range_by_label<Label>;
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
