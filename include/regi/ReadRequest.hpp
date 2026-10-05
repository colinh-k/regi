#pragma once

#include "regi/concepts.hpp"
#include "regi/utility.hpp"

#include "tmcpp/algorithm.hpp"
#include "tmcpp/tmcpp.hpp"
#include <type_traits>

namespace regi
{

// i dont think this approach will work
#if 0
// TODO: maybe this should be moved to tmcpp
// NOTE: takes a list of lists and returns a list of types in the inner lists
template <typename ListOfLists>
using flatten = decltype(
    []<typename... Lists>(tmcpp::list<Lists...>)
    {
        return []<typename... Types>(tmcpp::list<tmcpp::list<Types...>>)
        {
            return std::declval<tmcpp::list<Types...>>();
        }();
    }());

template <typename WrappedLabel> struct EqualsLabel
{
    template <concepts::Labeled T>
    using invoke = std::bool_constant<WrappedLabel::value == T::label>;
};

// given a list of labeled containers, returns the first element
// whose label matches the given wrapped label (wrapped bc metafns must use
// typenames, ie NOT NTTPs)
template <typename LabeledContainers> struct LabelToContainer
{
    template <typename WrappedLabel>
    using invoke
        = tmcpp::find_if<EqualsLabel<WrappedLabel>, LabeledContainers>;
};
#endif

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
    // helpers
    // yields the register
    template <typename Block> struct label_to_register
    {
        // NOTE: we need to use the typename version of labels (aka
        // std::integral_constant<>) since invokable metafunctions require type
        // template params (ie NOT nttp)
        // TODO: currently, we rely on the find_register_by_label<> fn to abort
        // if the label is not found, since we dont check that here
        template <typename WrappedRangeLabel>
        using invoke = find_register_for_range_in_block_by_label<
            Block,
            WrappedRangeLabel::value>;
        // using invoke = typename Block::template find_register_by_label<
        //     WrappedRangeLabel::value>;
    };

    template <typename Block> struct label_to_range
    {
        // NOTE: we need to use the typename version of labels (aka
        // std::integral_constant<>) since invokable metafunctions require type
        // template params (ie NOT nttp)
        // TODO: currently, we rely on the find_register_by_label<> fn to abort
        // if the label is not found, since we dont check that here
        template <typename WrappedRangeLabel>
        using invoke
            = find_range_in_block_by_label<Block, WrappedRangeLabel::value>;
        // using invoke = typename Block::template find_bit_range_by_label<
        //     WrappedRangeLabel::value>;
    };

    // static constexpr auto label_to_range_lambda
    //     = []<typename WrappedRangeLabel>() ->
    //     typename BlockType::template find_bit_range_by_label<
    //         WrappedRangeLabel::value> {};

    struct register_to_storage_type
    {
        template <typename Register>
        using invoke = typename Register::storage_type;
    };

    struct is_not_unique_or_not_found
    {
        template <typename T>
        using invoke = std::bool_constant<std::is_same_v<T, not_unique>
                                          or std::is_same_v<T, not_found>>;
    };

    template <typename... Others> struct helper
    {
        template <typename T>
        using invoke
            = std::bool_constant<(std::is_same_v<T, Others> or ... or false)>;
    };

    template <typename A, typename B>
    using set_intersection = std::invoke_result_t<
        decltype([]<typename... ATypes, typename... BTypes>(
                     tmcpp::list<ATypes...>, tmcpp::list<BTypes...>)
                 { return tmcpp::filter<helper<BTypes...>, tmcpp::list<ATypes...>>{}; }),
        A,
        B>;

    // metafn. takes a (parent) register and returns all the (child) ranges
    // which belong to the register
    template <typename RangeTypes> struct parent_to_children_in
    {
        template <typename RegisterType>
        using invoke
            = set_intersection<RangeTypes, typename RegisterType::range_types>;
    };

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
    using unique_register_types = tmcpp::remove_duplicates<
        tmcpp::transform<label_to_register<block_type>, labels_as_types>>;
    using register_types
        = tmcpp::transform<label_to_register<block_type>, labels_as_types>;

    // check that all labels were successfully converted to their register
    // types (programmer error if not)
    // we do this by checking we cannot find any types which are not_unique or
    // not_found
    static_assert(
        std::is_same_v<
            tmcpp::find_if<is_not_unique_or_not_found, register_types>,
            tmcpp::not_found>,
        "at least one provided label was either not found in this block or "
        "was not unique among labels in this block");

    // TODO: for now, we reserve one spot in this list for each register we
    // are going to read; but that is inefficient. it would be much better
    // to coalesce reads to the same register into a single read, which
    // would require refactoring this code
    using register_storage_types_list
        = tmcpp::transform<register_to_storage_type, register_types>;
    // NOTE: register_types and this list are parallel lists
    using register_storage_types
        = tmcpp::rename<register_storage_types_list, std::tuple>;

    // new:
    // in order to combine all reads from the same register into a single read,
    // we can group labels belonging to the same register as follows:
    //
    // let range_types be the list of all range types involved in the request
    //
    // let register_types be the list of all register involved in the request
    // (parallel list to range_types)
    //
    // then, for each register_type in register_types, compute
    // set_intersection(range_types, register_type::range_types)
    //
    // the above will return exactly the range types which are involed with the
    // request AND belong to a particular register
    //
    // TODO: perhaps it would be easier to express the set-transformations by
    // label instead of by range/register type
    using range_types
        = tmcpp::transform<label_to_range<BlockType>, labels_as_types>;
    using groups = tmcpp::transform<parent_to_children_in<range_types>,
                                    unique_register_types>;
};

};  // namespace regi
