#pragma once

#include "regi/concepts.hpp"
#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"

namespace regi
{

// returns a Range type that has the given label belonging to the given
// Register, or tmcpp::not_found if no such Range exists in the Register
template <typename RegisterType, tmcpp::consteval_string RangeLabel>
using find_range_in_register_by_label
    = tmcpp::find_if_with<[]<typename T> { return T::label == RangeLabel; },
                          typename RegisterType::range_types>;

// yields the first register which contains a range with the given label in the
// given block
// TODO: it should be an invariant of the block type that all labels are
// unique, so we should not have to check for uniqueness here...
#if 0
template <typename BlockType, tmcpp::consteval_string RangeLabel>
    using find_register_in_block_by_label = decltype([](){
        // first find the registers which contain the given label (might be multiple, which is a user error)
        using found_registers = tmcpp::filter_with<[]<typename RegisterType>{
        return not tmcpp::is_not_found_v<find_range_in_register_by_label<RegisterType, RangeLabel>>;
    }, typename BlockType::register_types>;

        if constexpr (found_registers::size > 1) {
            // "multiple registers in this block contain the same label; labels must be unique across all registers and bit ranges in this block
            return not_unique{};
        } else {
            return tmcpp::front_or<found_registers, not_found>{};
        }
    }());
#endif
// NOTE: assumes labels are unique:
template <typename BlockType, tmcpp::consteval_string RangeLabel>
using find_register_for_range_in_block_by_label = tmcpp::find_if_with<
    []<typename RegisterType>
    {
        return not tmcpp::is_not_found_v<
            find_range_in_register_by_label<RegisterType, RangeLabel>>;
    },
    typename BlockType::register_types>;

// returns the Range with the given label if it exists in any Register in the
// given block, or not_found if such a Range does not exist
// NOTE: assumes labels are unique:
// NOTE: we cant just use std::conditional_t<> since we dont want to
// instantiate the 'else' branch if the condition fails
template <typename BlockType, tmcpp::consteval_string RangeLabel>
using find_range_in_block_by_label = std::invoke_result_t<decltype([]
    {
        using register_type =
            find_register_for_range_in_block_by_label<BlockType, RangeLabel>;
        if constexpr (tmcpp::is_not_found_v<register_type>)
        {
            return tmcpp::not_found{};
        }
        else
        {
            return find_range_in_register_by_label<register_type, RangeLabel>{};
        }
    })>;
// std::conditional_t<
//     tmcpp::is_not_found_v<
//         find_register_for_range_in_block_by_label<BlockType, RangeLabel>>,
//     tmcpp::not_found,
//     // if we found a register type which has the range, then lookup the
//     range
//     // type by label within that register (guaranteed to not be not_found)
//     find_range_in_register_by_label<
//         find_register_for_range_in_block_by_label<BlockType, RangeLabel>,
//         RangeLabel>>;

};  // namespace regi
