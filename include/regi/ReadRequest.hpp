#pragma once

#include "regi/concepts.hpp"
#include "regi/utility.hpp"

#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"
#include <type_traits>

namespace regi
{

// returns a list containing only the types that appear in both lists, as
// decided by std::is_same_v<>
// TODO: move to utility ? or tmcpp ?
template <typename A, typename B>
using intersection = std::invoke_result_t<
    decltype([]<typename... ATypes, typename... BTypes>(
                 tmcpp::list<ATypes...>, tmcpp::list<BTypes...>)
             { return tmcpp::filter<tmcpp::list<ATypes...>, []<typename T>{
        return (std::is_same_v<T, BTypes> or ...);
    }>{}; }), A, B>;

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

    // TODO: should the register storage types tuple be sorted by increasing
    // address ? it might help spacial locality depending on how the user
    // accesses the values
    // NOTE: if the user requires certain reads to happen
    // before others, they should make separate read requests and separate
    // read() calls to ensure that behavior

    using labels_as_types
        = tmcpp::list<std::integral_constant<decltype(Labels), Labels>...>;

    // NOTE: precondition: the same label cannot appear multiple times in the
    // request. for now, it just doesnt make sense to read the same register
    // twice in one request; i just cant think of a good use case to allow
    // that. so im going to forbid such behavior
    using unique_labels
        = tmcpp::remove_duplicates_if<labels_as_types,
                                      []<typename T, typename U>
                                      { return T::value == U::value; }>;
    static_assert(tmcpp::size_v<labels_as_types>
                      == tmcpp::size_v<unique_labels>,
                  "at least one label was repeated in this request; all "
                  "labels must appear at most once");

    // we will execute a single read for each unique register type in the
    // request, so we collapse the list of registers to just a list of unique
    // registers. for example, if Ranges AA, AB both belong to register A, then
    // reading AA and AB should only read A once, hence
    // unique_register_types=[A] whereas register_types=[A,A]

    // TODO: clangd crashes when parsing this lambda when the trailing return
    // type is used as the return type in the metafunction so i just moved it
    // to the body for now...

    // remove duplicates since we dont want to read from the same register
    // multiple times. all ranges belonging to the same register can use the
    // same register value once we read it
    using register_types = tmcpp::remove_duplicates<
        tmcpp::transform<labels_as_types,
                         []<typename WrappedLabel>
                         {
                             return find_register_for_range_in_block_by_label<
                                 block_type, WrappedLabel::value>{};
                         }>>;

    // check that all labels were successfully converted to their register
    // types (programmer error if not)
    // we do this by checking we cannot find any types which are not_found
    static_assert(
        std::is_same_v<
            tmcpp::find_if<register_types,
                           []<typename RegisterType>
                           { return tmcpp::is_not_found_v<RegisterType>; }>,
            tmcpp::not_found>,
        "at least one provided label was not found in this block");

    using register_storage_types_list
        = tmcpp::transform<register_types,
                           []<typename RegisterType> ->
                           typename RegisterType::storage_type {}>;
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
    using range_types = tmcpp::transform<
        labels_as_types,
        []<typename WrappedLabel> -> find_range_in_block_by_label<
                                      block_type,
                                      WrappedLabel::value> {}>;
    // each element in this list is a list of Ranges all belonging to the same
    // register, in the corresponding index of the unique_register_types list
    // TODO: we MUST ensure range_types contains only unique Range types !!!!
    // mainly for efficiency
    // NOTE: element at index I in this list contains all Range types which are
    // involved with the request AND which belong to the Register type at index
    // I in unique_register_types
    using range_types_grouped_by_register = tmcpp::transform<
        register_types,
        []<typename RegisterType> -> intersection<
                                      range_types,
                                      typename RegisterType::range_types> {}>;

    static_assert(tmcpp::size_v<register_types>
                      == tmcpp::size_v<range_types_grouped_by_register>,
                  "sanity check");
};

};  // namespace regi
