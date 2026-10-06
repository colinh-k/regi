#pragma once

#include "regi/concepts.hpp"
#include "regi/utility.hpp"

#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"
#include <type_traits>

namespace regi
{

// TODO: move to utility ? or tmcpp ?
template <typename A, typename B>
    using set_intersection = std::invoke_result_t<
        decltype([]<typename... ATypes, typename... BTypes>(
                     tmcpp::list<ATypes...>, tmcpp::list<BTypes...>)
                 { return tmcpp::filter_with<[]<typename T>{
            return (std::is_same_v<T, BTypes> or ...);
        }, tmcpp::list<ATypes...>>{}; }),
        A,
        B>;

// TODO: perhaps we could move all/most of the type aliases computed in this
// read_request to a new 'request' type, since write_request will also need to
// compute these types. this would allow register_block_proxy to depend on
// 'request', instead of read_request, which makes more sense considering
// register_block_proxy can also be initialized from a write_request

// TODO: we should probably check at compile time if the list of given ids is
// unique
// TODO: check each label exists in the block
template <typename BlockType, tmcpp::consteval_string... Labels>
struct ReadRequest
{
    using block_type = BlockType;

#if 0
    // new approach:
    // we will create a tuple of register storage types, one for each register
    // we need to read to satisfy the request of Ranges
    //
    // we also need a list of register types corresponding to each storage type
    // in the tuple
    //
    // TODO: should the register storage types tuple be sorted by increasing
    // address ? it might help spacial locality depending on how the user
    // accesses the values
    // NOTE: if the user requires certain reads to happen
    // before others, they should make separate read requests and separate
    // read() calls to ensure that behavior
#endif

#if 0
    // new approach: combine all registers in the block into a single list.
    // then search over all of them to find matches by label
    using block_register_types = block_type::register_types;
    // list of lists of range types in the block
    using block_range_types = block_type::range_types;
    // list of all range types in the block (including Register types since
    // they are also Range types)
    using flattened_block_range_types = flatten<block_range_types>;

    // using range_types = ;
#endif

    using labels_as_types
        = tmcpp::list<std::integral_constant<decltype(Labels), Labels>...>;
    // we will execute a single read for each unique register type in the
    // request, so we collapse the list of registers to just a list of unique
    // registers. for example, if Ranges AA, AB both belong to register A, then
    // reading AA and AB should only read A once, hence
    // unique_register_types=[A] whereas register_types=[A,A]

    // using unique_register_types = tmcpp::remove_duplicates<
    //     tmcpp::transform<label_to_register<block_type>, labels_as_types>>;
    // using register_types
    // = tmcpp::transform<label_to_register<block_type>, labels_as_types>;

// TODO: clangd crashes when parsing this (type is encoded as the trailing
// return type of the lambda, so i just moved it to the body for now...)
#if 0
    using register_types = tmcpp::transform_with<
        []<typename WrappedLabel> -> find_register_for_range_in_block_by_label<
                                      block_type,
                                      WrappedLabel::value> {},
        labels_as_types>;
#else
    using register_types = tmcpp::transform_with<
        []<typename WrappedLabel>
        {
            return find_register_for_range_in_block_by_label<
                block_type, WrappedLabel::value>{};
        },
        labels_as_types>;
#endif
    using unique_register_types = tmcpp::remove_duplicates<register_types>;

    // check that all labels were successfully converted to their register
    // types (programmer error if not)
    // we do this by checking we cannot find any types which are not_found
    static_assert(
        std::is_same_v<tmcpp::find_if_with<
                           []<typename RegisterType>
                           { return tmcpp::is_not_found_v<RegisterType>; },
                           register_types>,
                       tmcpp::not_found>,
        "at least one provided label was not found in this block");
    // TODO: add a check that each label is unique among labels in the request,
    // since it is redundant to read twice from the same Range

    // TODO: for now, we reserve one spot in this list for each register we
    // are going to read; but that is inefficient. it would be much better
    // to coalesce reads to the same register into a single read, which
    // would require refactoring this code
    using register_storage_types_list
        = tmcpp::transform_with<[]<typename RegisterType>
                                {
                                    return
                                        typename RegisterType::storage_type{};
                                },
                                register_types>;
    // NOTE: register_types and this list are parallel lists
    using register_storage_types
        = tmcpp::rename<register_storage_types_list, std::tuple>;

    // new:
    // in order to combine all reads from the same register into a single read,
    // we can group labels belonging to the same register as follows:
    //
    // let range_types be the list of all range types involved in the request
    // (assumed to be unique, but we must check that)
    //
    // let register_types be the list of all register involved in the request
    // (also unique, to avoid duplicate groups of registers)
    //
    // then, for each register_type in register_types, compute
    // set_intersection(range_types, register_type::range_types)
    //
    // the above will return exactly the range types which are involved with
    // the request AND belong to a particular register
    //
    // TODO: perhaps it would be easier to express the set-transformations by
    // label instead of by range/register type
    using range_types
        // = tmcpp::transform<label_to_range<BlockType>, labels_as_types>;
        = tmcpp::transform_with<[]<typename WrappedLabel>
                                {
                                    return find_range_in_block_by_label<
                                        block_type, WrappedLabel::value>{};
                                },
                                labels_as_types>;
    // each element in this list is a list of Ranges all belonging to the same
    // register, in the corresponding index of the unique_register_types list
    // TODO: we MUST ensure range_types contains only unique Range types !!!!
    // mainly for efficiency
    // NOTE: element at index I in this list contains all Range types which are
    // involved with the request AND which belong to the Register type at index
    // I in unique_register_types
    using range_types_grouped_by_register
        // = tmcpp::transform_with<parent_to_children_in<range_types>,
        = tmcpp::transform_with<[]<typename RegisterType>
                                {
                                    return set_intersection<
                                        range_types,
                                        typename RegisterType::range_types>{};
                                },
                                unique_register_types>;
};

};  // namespace regi
