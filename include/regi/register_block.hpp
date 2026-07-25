#pragma once

#include "regi/concepts.hpp"
#include "regi/identifier.hpp"
#include "regi/read_request.hpp"

#include <type_traits>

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
template <typename Bus, typename... RegisterDescriptions>
    requires(concepts::register_bus<Bus, RegisterDescriptions> and ...)
struct register_block
{
    using bus_type = Bus;
    using registers = tmcpp::list<RegisterDescriptions...>;

    template <tmcpp::consteval_string BitRangeLabel>
    struct register_has_label_equal_to
    {
        // invokable template metafunction; takes a register type and returns
        // true if that register contains the outer label template param
        template <typename Register>
        using invoke = std::bool_constant<not std::is_same_v<
            typename Register::template find_bit_range_by_label<BitRangeLabel>,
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
        using found_registers = tmcpp::filter<register_has_label_equal_to<BitRangeLabel>, registers>;

        if constexpr (found_registers::size > 1) {
            throw "multiple bit ranges have the same label in this block; bit range labels must be unique within blocks";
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
        using found_registers = tmcpp::filter<register_has_label_equal_to<BitRangeLabel>, registers>;

        if constexpr (found_registers::size > 1) {
            throw "multiple registers in this block contain the same label; labels must be unique across all registers and bit ranges in this block";
        } else if constexpr (found_registers::size == 1) {
            // use the found register type to lookup the bit range
            using found_register = typename found_registers::template at<0>;
            return found_register{};
        } else {
            throw "the given label does not belong to any register in this block";
            // return tmcpp::not_found{};
        }
    }());

    template <tmcpp::consteval_string... Labels>
    auto
    operator()(identifier<Labels>...) const
    {
        // TODO: should we perform some checks here so the user gets nicer
        // error messages ? like if we pass multiple labels (which would be a
        // redundant read), or if user passes labels that dont exist ? for now,
        // those checks happen in read_request<>
        return read_request<register_block, Labels...>{};
    }

#if 0
    // returns a register type to which the given bit range id belongs (note it
    // may be the register itself, and thats ok)
    template <concepts::IsIdentifier Id>
    static consteval auto
    get_register_by_bit_range_id()
    {
        using found_type
            = tmcpp::find_type_if<tmcpp::bind_front<P, Id>::template fn,
                                    std::tuple<RegisterDescriptions...>>;

        // auto found = tmcpp::typelist<
        //     RegisterDescriptions...>::template get_by_id<Id>();
        // using found_type = decltype(found);
        static constexpr auto n_found = std::tuple_size_v<found_type>;

        static_assert(
            n_found == 1,
            "the requested bit range does not belong to "
            "this register block, or the "
            "registers in this register block do not have unique ids");

        using register_description_type = std::tuple_element_t<0, found_type>;
        return register_description_type{};
    }

    template <concepts::IsIdentifier Id>
    static consteval auto
    get_bit_range_by_id()
    {
        static_assert(false, "not yet implmeneted");
    }
#endif
};

};  // namespace regi
