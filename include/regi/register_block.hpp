#pragma once

#include "regi/concepts.hpp"
#include <type_traits>

#include "tmcpp/algorithm.hpp"
#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename Bus, typename... RegisterDescriptions>
// TODO: enabling this requires() clause fails to compile due to 'error: no
// template named "fn"'
//
    requires(concepts::register_bus<Bus, RegisterDescriptions> and ...)
struct register_block
{
    using bus_type = Bus;
    using registers = tmcpp::list<RegisterDescriptions...>;

    // returns a  bit range type belonging to the
    // given register that has a label equal to the given
    // wrapped label (NOTE: the label is wrapped since we intend to use this
    // metafn with bind_front<> which requires the template param is a type (id
    // not an nttp))
    template <typename WrappedLabelT, typename RegisterT>
    struct to_bit_range_for_register
    {

        // since the register is also a bit range, we must check if the
        // register's label matches the requested label
        // TODO: i had to move this check from inside the register template
        // metafn to here, in the register_block. this seems strange, since i
        // would rather the register take care of deciding which register type
        // to return, but that is not possible due to the fact the register
        // type is incomplete until the '}'; note the register type is complete
        // in this context, so we can just do this check here
        using type = decltype([]() {
            if constexpr (WrappedLabelT::value == RegisterT::label)
            {
                return RegisterT{};
            }
            else
            {
                using found = RegisterT::template find_bit_range_by_label<
                    WrappedLabelT::value>;

                // NOTE: must use if constexpr() since 'found' might be 'void', and it is illegal to write 'return void{};'
                // TODO: there must be a better design !!
                if constexpr (std::is_void_v<found>) {
                    return;
                } else {
                    return found{};
                }
            }
        }());
    };

    template <typename T>
    using is_not_void = std::bool_constant<not std::is_void_v<T>>;

    template <tmcpp::consteval_string BitRangeLabel> struct has_label_equal_to
    {
        template <typename Register>
        using invoke = std::bool_constant<not std::is_same_v<
            typename Register::template find_bit_range_by_label<BitRangeLabel>,
            tmcpp::not_found>>;
    };

    // returns the bit range type that has the given label, or tmcpp::not_found
    // if not found in this block
    template <tmcpp::consteval_string BitRangeLabel>
    using find_bit_range_by_label = decltype([](){
        // first find the registers which contain the given label (might be multiple, which is a user error)
        using found_registers = tmcpp::filter<has_label_equal_to<BitRangeLabel>, registers>;

        if constexpr (found_registers::size > 1) {
            throw "multiple bit ranges have the same label in this block; bit range labels must be unique within blocks";
        } else if constexpr (found_registers::size == 1) {
            // use the found register type to lookup the bit range
            using found_register = found_registers::template at<0>;
            return typename found_register::template find_bit_range_by_label<BitRangeLabel>{};
        } else {
            return tmcpp::not_found{};
        }

#if 0
        using WrappedBitRangeLabel = std::integral_constant<decltype(BitRangeLabel), BitRangeLabel>;
        using FindBitRangeLabel = tmcpp::bind_front<to_bit_range_for_register, WrappedBitRangeLabel>;
        // a tuple of tuples, where each tuple is a list of bit ranges within the correspoding register matching the requested label. presumably, only one of these lists will have nonzer length, in particular, there will be a single list with 1 element, if found
        // a tuple of bit range types, or void types (if the id was not found for a particular register).
        using FoundBitRanges = tmcpp::transform<FindBitRangeLabel::template fn, registers>;
        // find whichever type is non void (should be only one)
        // TODO: make sure we enforce uniqueness of ids somewhere before here (like in the register type itself)
        using FoundBitRange = tmcpp::find_type_if<is_not_void, FoundBitRanges>;

        if constexpr (std::is_void_v<FoundBitRange>) {
            return;
        } else {
            return FoundBitRange{};
        }
#endif

    }());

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
